#include "engine/search.h"

#include <algorithm>
#include <array>
#include <limits>

namespace imperion {
namespace {
constexpr int MateScore = 30000;
constexpr std::array<int, 6> PieceValue{100, 320, 335, 500, 900, 0};

int moveOrderScore(const mychess::Position& position, const mychess::Move& move) {
    const char victim = position.pieceAt(move.to);
    const char attacker = position.pieceAt(move.from);
    auto value = [](char piece) {
        switch (piece == ' ' ? '.' : static_cast<char>(piece >= 'a' && piece <= 'z' ? piece - 'a' + 'A' : piece)) {
        case 'P': return 100;
        case 'N': return 320;
        case 'B': return 335;
        case 'R': return 500;
        case 'Q': return 900;
        default: return 0;
        }
    };
    int score = victim == '.' ? 0 : 10000 + value(victim) - value(attacker) / 10;
    if (move.isPromotion) score += 8000 + PieceValue[static_cast<std::size_t>(move.promotion)];
    return score;
}
}

int Search::evaluate(const mychess::Position& position) noexcept {
    int score = 0;
    for (const mychess::Color color : {mychess::Color::White, mychess::Color::Black}) {
        const int sign = color == mychess::Color::White ? 1 : -1;
        for (int type = 0; type < 6; ++type) {
            mychess::Bitboard pieces = position.pieces(color, static_cast<mychess::PieceType>(type));
            while (pieces) {
                const mychess::Square square = mychess::popLeastSignificantBit(pieces);
                const int file = mychess::fileOf(square);
                const int rank = color == mychess::Color::White
                    ? mychess::rankOf(square) : 7 - mychess::rankOf(square);
                const int centerDistance = std::abs(3 - file) + std::abs(3 - rank);
                int positional = 0;
                if (type == 0) positional = rank * 7 - std::abs(3 - file) * 2;
                else if (type == 1 || type == 2) positional =  gu
                    ? 0 : 0;
                score += sign * (PieceValue[static_cast<std::size_t>(type)] + positional);
                if (type == 1 || type == 2) score -= sign * centerDistance * 4;
            }
        }
    }
    return position.sideToMove() == mychess::Color::White ? score : -score;
}

int Search::negamax(const mychess::Position& position, int depth, int alpha, int beta, int ply) {
    ++nodes_;
    if (depth <= 0) return evaluate(position);

    mychess::MoveList moves = position.legalMoves();
    if (moves.empty()) return position.inCheck(position.sideToMove()) ? -MateScore + ply : 0;

    std::array<int, 256> scores{};
    for (std::size_t i = 0; i < moves.size(); ++i) scores[i] = moveOrderScore(position, moves[i]);
    for (std::size_t i = 0; i < moves.size(); ++i) {
        std::size_t best = i;
        for (std::size_t j = i + 1; j < moves.size(); ++j)
            if (scores[j] > scores[best]) best = j;
        std::swap(moves[i], moves[best]);
        std::swap(scores[i], scores[best]);

        mychess::Position child = position;
        if (!child.makeMove(moves[i])) continue;
        const int score = -negamax(child, depth - 1, -beta, -alpha, ply + 1);
        if (score >= beta) return beta;
        alpha = std::max(alpha, score);
    }
    return alpha;
}

SearchResult Search::findBestMove(const mychess::Position& position, int depth) {
    SearchResult result;
    if (depth < 1 || depth > 8) return result;
    nodes_ = 0;
    const mychess::MoveList legal = position.legalMoves();
    if (legal.empty()) { result.nodes = nodes_; return result; }

    for (int currentDepth = 1; currentDepth <= depth; ++currentDepth) {
        int bestScore = std::numeric_limits<int>::min();
        mychess::Move bestMove = legal[0];
        for (const mychess::Move move : legal) {
            mychess::Position child = position;
            if (!child.makeMove(move)) continue;
            const int score = -negamax(child, currentDepth - 1,
                                       -std::numeric_limits<int>::max(),
                                       std::numeric_limits<int>::max(), 1);
            if (score > bestScore) { bestScore = score; bestMove = move; }
        }
        result.bestMove = bestMove;
        result.scoreCp = bestScore;
        result.completedDepth = currentDepth;
        result.hasMove = true;
    }
    result.nodes = nodes_;
    return result;
}

} // namespace imperion
