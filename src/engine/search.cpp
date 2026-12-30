#include "engine/search.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>

namespace imperion {
namespace {

constexpr std::array<int, 6> PieceValue{100, 320, 335, 500, 900, 0};
constexpr int MateThreshold = 30000 - 64;

struct ZobristKeys {
    std::array<std::array<std::array<std::uint64_t, 64>, 6>, 2> pieces{};
    std::array<std::uint64_t, 16> castling{};
    std::array<std::uint64_t, 65> enPassant{};
    std::uint64_t side{0};
};

std::uint64_t nextRandom(std::uint64_t& state) noexcept {
    state += 0x9e3779b97f4a7c15ULL;
    std::uint64_t value = state;
    value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}

const ZobristKeys& zobristKeys() noexcept {
    static const ZobristKeys keys = [] {
        ZobristKeys result;
        std::uint64_t state = 0x494d504552494f4eULL;
        for (auto& color : result.pieces)
            for (auto& type : color)
                for (auto& square : type) square = nextRandom(state);
        for (auto& value : result.castling) value = nextRandom(state);
        for (auto& value : result.enPassant) value = nextRandom(state);
        result.side = nextRandom(state);
        return result;
    }();
    return keys;
}

int pieceValue(char piece) noexcept {
    switch (static_cast<char>(piece >= 'a' && piece <= 'z' ? piece - 'a' + 'A' : piece)) {
    case 'P': return PieceValue[0];
    case 'N': return PieceValue[1];
    case 'B': return PieceValue[2];
    case 'R': return PieceValue[3];
    case 'Q': return PieceValue[4];
    default: return 0;
    }
}

int relativeRank(mychess::Color color, mychess::Square square) noexcept {
    const int rank = mychess::rankOf(square);
    return color == mychess::Color::White ? rank : 7 - rank;
}

int centerDistance(mychess::Square square) noexcept {
    const int file = mychess::fileOf(square);
    const int rank = mychess::rankOf(square);
    int best = 100;
    for (const int centerFile : {3, 4}) {
        for (const int centerRank : {3, 4}) {
            best = std::min(best, std::abs(file - centerFile) + std::abs(rank - centerRank));
        }
    }
    return best;
}

} // namespace

std::uint64_t Search::positionKey(const mychess::Position& position) noexcept {
    const ZobristKeys& keys = zobristKeys();
    std::uint64_t key = 0;
    for (const mychess::Color color : {mychess::Color::White, mychess::Color::Black}) {
        const std::size_t colorIndex = static_cast<std::size_t>(color);
        for (int type = 0; type < 6; ++type) {
            mychess::Bitboard pieces = position.pieces(
                color, static_cast<mychess::PieceType>(type));
            while (pieces != 0) {
                const mychess::Square square = mychess::popLeastSignificantBit(pieces);
                key ^= keys.pieces[colorIndex][static_cast<std::size_t>(type)][square];
            }
        }
    }
    key ^= keys.castling[position.castlingRights()];
    const mychess::Square ep = position.enPassantSquare();
    key ^= keys.enPassant[ep < 64 ? ep : 64];
    if (position.sideToMove() == mychess::Color::Black) key ^= keys.side;
    return key;
}

int Search::scoreToTable(int score, int ply) noexcept {
    if (score > MateThreshold) return score + ply;
    if (score < -MateThreshold) return score - ply;
    return score;
}

int Search::scoreFromTable(int score, int ply) noexcept {
    if (score > MateThreshold) return score - ply;
    if (score < -MateThreshold) return score + ply;
    return score;
}

bool Search::isCapture(const mychess::Position& position,
                       const mychess::Move& move) noexcept {
    if (position.pieceAt(move.to) != '.') return true;
    return position.pieceAt(move.from) == (position.sideToMove() == mychess::Color::White ? 'P' : 'p')
        && move.to == position.enPassantSquare();
}

int Search::moveOrderScore(const mychess::Position& position,
                           const mychess::Move& move,
                           const mychess::Move& tableMove, int ply) const noexcept {
    if (ply < MaxPly && move == tableMove) return 2'000'000;

    const char attacker = position.pieceAt(move.from);
    char victim = position.pieceAt(move.to);
    if (victim == '.' && isCapture(position, move))
        victim = position.sideToMove() == mychess::Color::White ? 'p' : 'P';

    if (victim != '.') return 1'000'000 + pieceValue(victim) * 16 - pieceValue(attacker);
    if (move.isPromotion) return 900'000 + PieceValue[static_cast<std::size_t>(move.promotion)];

    if (ply < MaxPly) {
        if (move == killers_[static_cast<std::size_t>(ply)][0]) return 800'000;
        if (move == killers_[static_cast<std::size_t>(ply)][1]) return 790'000;
    }

    const std::size_t color = static_cast<std::size_t>(position.sideToMove());
    return history_[color][move.from][move.to];
}

void Search::orderMoves(const mychess::Position& position, mychess::MoveList& moves,
                        const mychess::Move& tableMove, int ply) const noexcept {
    std::array<int, 256> scores{};
    for (std::size_t index = 0; index < moves.size(); ++index)
        scores[index] = moveOrderScore(position, moves[index], tableMove, ply);

    for (std::size_t index = 0; index < moves.size(); ++index) {
        std::size_t best = index;
        for (std::size_t candidate = index + 1; candidate < moves.size(); ++candidate) {
            if (scores[candidate] > scores[best]) best = candidate;
        }
        std::swap(moves[index], moves[best]);
        std::swap(scores[index], scores[best]);
    }
}

void Search::rememberQuietMove(const mychess::Position& position,
                               const mychess::Move& move, int depth, int ply) noexcept {
    if (ply >= MaxPly) return;
    auto& killers = killers_[static_cast<std::size_t>(ply)];
    if (!(move == killers[0])) {
        killers[1] = killers[0];
        killers[0] = move;
    }
    const std::size_t color = static_cast<std::size_t>(position.sideToMove());
    int& historyScore = history_[color][move.from][move.to];
    historyScore = std::min(500'000, historyScore + depth * depth);
}

int Search::evaluate(const mychess::Position& position) noexcept {
    int score = 0;
    int nonPawnMaterial = 0;
    for (const mychess::Color color : {mychess::Color::White, mychess::Color::Black}) {
        for (int type = 1; type <= 4; ++type) {
            nonPawnMaterial += mychess::popcount(
                position.pieces(color, static_cast<mychess::PieceType>(type)))
                * PieceValue[static_cast<std::size_t>(type)];
        }
    }

    for (const mychess::Color color : {mychess::Color::White, mychess::Color::Black}) {
        const int sign = color == mychess::Color::White ? 1 : -1;
        std::array<int, 8> ownPawnsByFile{};
        std::array<int, 8> enemyPawnsByFile{};
        mychess::Bitboard pawns = position.pieces(color, mychess::PieceType::Pawn);
        mychess::Bitboard enemyPawns = position.pieces(
            color == mychess::Color::White ? mychess::Color::Black : mychess::Color::White,
            mychess::PieceType::Pawn);
        mychess::Bitboard scan = pawns;
        while (scan != 0) ++ownPawnsByFile[static_cast<std::size_t>(
            mychess::fileOf(mychess::popLeastSignificantBit(scan)))];
        scan = enemyPawns;
        while (scan != 0) ++enemyPawnsByFile[static_cast<std::size_t>(
            mychess::fileOf(mychess::popLeastSignificantBit(scan)))];

        for (int type = 0; type < 6; ++type) {
            mychess::Bitboard pieces = position.pieces(color, static_cast<mychess::PieceType>(type));
            const int count = mychess::popcount(pieces);

            if (type == 2 && count >= 2) score += sign * 25; // Bishop pair.

            while (pieces != 0) {
                const mychess::Square square = mychess::popLeastSignificantBit(pieces);
                const int file = mychess::fileOf(square);
                const int rank = relativeRank(color, square);
                int positional = 0;

                if (type == 0) {
                    positional += rank * 8;
                    if (file >= 2 && file <= 5) positional += 4;

                    if (ownPawnsByFile[static_cast<std::size_t>(file)] > 1)
                        positional -= 12;

                    const bool isolated =
                        (file == 0 || ownPawnsByFile[static_cast<std::size_t>(file - 1)] == 0)
                        && (file == 7 || ownPawnsByFile[static_cast<std::size_t>(file + 1)] == 0);
                    if (isolated) positional -= 10;

                    bool passed = true;
                    mychess::Bitboard enemyScan = enemyPawns;
                    while (enemyScan != 0) {
                        const mychess::Square enemySquare =
                            mychess::popLeastSignificantBit(enemyScan);
                        const bool sameOrAdjacentFile =
                            std::abs(mychess::fileOf(enemySquare) - file) <= 1;
                        const bool ahead = color == mychess::Color::White
                            ? mychess::rankOf(enemySquare) > mychess::rankOf(square)
                            : mychess::rankOf(enemySquare) < mychess::rankOf(square);
                        if (sameOrAdjacentFile && ahead) { passed = false; break; }
                    }
                    if (passed) positional += rank * rank * 3;
                } else if (type == 1 || type == 2) {
                    positional += (7 - centerDistance(square)) * (type == 1 ? 7 : 4);
                } else if (type == 3) {
                    if (ownPawnsByFile[static_cast<std::size_t>(file)] == 0) {
                        positional += enemyPawnsByFile[static_cast<std::size_t>(file)] == 0
                            ? 18 : 10;
                    }
                } else if (type == 5) {
                    if (nonPawnMaterial < 2600) {
                        positional += (7 - centerDistance(square)) * 4;
                    } else {
                        positional += rank == 0 ? 10 : (rank == 1 ? 4 : 0);
                    }
                }

                score += sign * (PieceValue[static_cast<std::size_t>(type)] + positional);
            }
        }
    }
    return position.sideToMove() == mychess::Color::White ? score : -score;
}

int Search::quiescence(const mychess::Position& position,
                       int alpha, int beta, int ply, int qply) {
    ++nodes_;
    if (ply >= MaxPly - 1) return evaluate(position);

    const bool inCheck = position.inCheck(position.sideToMove());
    int standPat = -Infinity;
    if (!inCheck) {
        standPat = evaluate(position);
        if (standPat >= beta) return standPat;
        alpha = std::max(alpha, standPat);
    }

    mychess::MoveList moves = position.legalMoves();
    if (moves.empty()) return inCheck ? -MateScore + ply : 0;
    if (!inCheck && qply >= MaxQuiescencePly) return alpha;

    orderMoves(position, moves, mychess::Move{}, ply);
    for (const mychess::Move move : moves) {
        if (!inCheck && !isCapture(position, move) && !move.isPromotion) continue;

        mychess::Position child = position;
        if (!child.makeMove(move)) continue;
        const int score = -quiescence(child, -beta, -alpha, ply + 1, qply + 1);
        if (score >= beta) return score;
        alpha = std::max(alpha, score);
    }
    return alpha;
}

int Search::negamax(const mychess::Position& position, int depth,
                    int alpha, int beta, int ply) {
    ++nodes_;
    pvLength_[static_cast<std::size_t>(ply)] = ply;
    if (ply >= MaxPly - 1) return evaluate(position);
    if (depth <= 0) return quiescence(position, alpha, beta, ply, 0);

    const int originalAlpha = alpha;
    const std::uint64_t key = positionKey(position);
    TableEntry& entry = table_[static_cast<std::size_t>(key) & (TableSize - 1)];
    mychess::Move tableMove{};
    if (entry.bound != Bound::None && entry.key == key) {
        tableMove = entry.bestMove;
        if (ply > 0 && entry.depth >= depth) {
            const int cachedScore = scoreFromTable(entry.score, ply);
            if (entry.bound == Bound::Exact) return cachedScore;
            if (entry.bound == Bound::Lower && cachedScore >= beta) return cachedScore;
            if (entry.bound == Bound::Upper && cachedScore <= alpha) return cachedScore;
        }
    }

    mychess::MoveList moves = position.legalMoves();
    if (moves.empty()) return position.inCheck(position.sideToMove()) ? -MateScore + ply : 0;
    orderMoves(position, moves, tableMove, ply);

    int bestScore = -Infinity;
    mychess::Move bestMove = moves[0];
    for (const mychess::Move move : moves) {
        mychess::Position child = position;
        if (!child.makeMove(move)) continue;

        const int score = -negamax(child, depth - 1, -beta, -alpha, ply + 1);
        if (score > bestScore) {
            bestScore = score;
            bestMove = move;
        }
        if (score > alpha) {
            alpha = score;
            pvTable_[static_cast<std::size_t>(ply)][static_cast<std::size_t>(ply)] = move;
            for (int next = ply + 1;
                 next < pvLength_[static_cast<std::size_t>(ply + 1)]; ++next) {
                pvTable_[static_cast<std::size_t>(ply)][static_cast<std::size_t>(next)] =
                    pvTable_[static_cast<std::size_t>(ply + 1)][static_cast<std::size_t>(next)];
            }
            pvLength_[static_cast<std::size_t>(ply)] =
                pvLength_[static_cast<std::size_t>(ply + 1)];
        }

        if (alpha >= beta) {
            if (!isCapture(position, move)) rememberQuietMove(position, move, depth, ply);
            break;
        }
    }

    entry.key = key;
    entry.bestMove = bestMove;
    entry.score = scoreToTable(bestScore, ply);
    entry.depth = depth;
    entry.bound = bestScore <= originalAlpha ? Bound::Upper
        : (bestScore >= beta ? Bound::Lower : Bound::Exact);
    return bestScore;
}

SearchResult Search::findBestMove(const mychess::Position& position, int depth) {
    SearchResult result;
    if (depth < 1 || depth > 12) return result;

    nodes_ = 0;
    killers_ = {};
    history_ = {};
    pvLength_ = {};
    std::fill(table_.begin(), table_.end(), TableEntry{});

    if (position.legalMoves().empty()) return result;

    for (int currentDepth = 1; currentDepth <= depth; ++currentDepth) {
        pvLength_ = {};
        const int score = negamax(position, currentDepth, -Infinity, Infinity, 0);
        if (pvLength_[0] == 0) break;

        result.bestMove = pvTable_[0][0];
        result.scoreCp = score;
        result.completedDepth = currentDepth;
        result.hasMove = true;
        result.principalVariationLength = std::min(
            pvLength_[0], static_cast<int>(result.principalVariation.size()));
        for (int index = 0; index < result.principalVariationLength; ++index) {
            result.principalVariation[static_cast<std::size_t>(index)] =
                pvTable_[0][static_cast<std::size_t>(index)];
        }
    }
    result.nodes = nodes_;
    return result;
}

} // namespace imperion
