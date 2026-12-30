#include "engine/game_review.h"

#include "engine/search.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <fstream>
#include <sstream>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace imperion {
namespace {

struct OpeningInfo {
    std::string eco;
    std::string name;
    std::size_t sequenceLength{0};
};

using OpeningIndex = std::unordered_map<std::string, OpeningInfo>;

constexpr int MateScore = 30000;
constexpr std::array<int, 6> MaterialValue{100, 320, 335, 500, 900, 20000};

char pieceLetter(char piece) noexcept {
    if (piece >= 'a' && piece <= 'z') return static_cast<char>(piece - 'a' + 'A');
    return piece;
}

char promotionLetter(mychess::PieceType type) noexcept {
    switch (type) {
    case mychess::PieceType::Knight: return 'N';
    case mychess::PieceType::Bishop: return 'B';
    case mychess::PieceType::Rook: return 'R';
    case mychess::PieceType::Queen: return 'Q';
    default: return 'Q';
    }
}

int pieceValue(char piece) noexcept {
    switch (pieceLetter(piece)) {
    case 'P': return MaterialValue[0];
    case 'N': return MaterialValue[1];
    case 'B': return MaterialValue[2];
    case 'R': return MaterialValue[3];
    case 'Q': return MaterialValue[4];
    default: return 0;
    }
}

std::string squareName(mychess::Square square) {
    std::string result;
    result.push_back(static_cast<char>('a' + mychess::fileOf(square)));
    result.push_back(static_cast<char>('1' + mychess::rankOf(square)));
    return result;
}

bool isCapture(const mychess::Position& position, const mychess::Move& move) noexcept {
    if (position.pieceAt(move.to) != '.') return true;
    const char moving = position.pieceAt(move.from);
    return pieceLetter(moving) == 'P' && move.to == position.enPassantSquare();
}

std::string sanForMove(const mychess::Position& position, const mychess::Move& move) {
    const char moving = position.pieceAt(move.from);
    const char kind = pieceLetter(moving);
    const bool capture = isCapture(position, move);
    std::string san;

    if (kind == 'K' &&
        std::abs(mychess::fileOf(move.to) - mychess::fileOf(move.from)) == 2) {
        san = mychess::fileOf(move.to) > mychess::fileOf(move.from) ? "O-O" : "O-O-O";
    } else {
        if (kind != 'P') {
            san.push_back(kind);
            bool sameFile = false;
            bool sameRank = false;
            bool ambiguous = false;
            for (const mychess::Move candidate : position.legalMoves()) {
                if (candidate == move || candidate.to != move.to ||
                    pieceLetter(position.pieceAt(candidate.from)) != kind) {
                    continue;
                }
                ambiguous = true;
                if (mychess::fileOf(candidate.from) == mychess::fileOf(move.from))
                    sameFile = true;
                if (mychess::rankOf(candidate.from) == mychess::rankOf(move.from))
                    sameRank = true;
            }
            if (ambiguous) {
                if (!sameFile) {
                    san.push_back(static_cast<char>('a' + mychess::fileOf(move.from)));
                } else if (!sameRank) {
                    san.push_back(static_cast<char>('1' + mychess::rankOf(move.from)));
                } else {
                    san += squareName(move.from);
                }
            }
        } else if (capture) {
            san.push_back(static_cast<char>('a' + mychess::fileOf(move.from)));
        }

        if (capture) san.push_back('x');
        san += squareName(move.to);
        if (move.isPromotion) {
            san.push_back('=');
            san.push_back(promotionLetter(move.promotion));
        }
    }

    mychess::Position after = position;
    if (after.makeMove(move) && after.inCheck(after.sideToMove())) {
        san.push_back(after.legalMoves().empty() ? '#' : '+');
    }
    return san;
}

std::string normalizeSan(std::string token) {
    while (!token.empty() &&
           (token.back() == '+' || token.back() == '#' ||
            token.back() == '!' || token.back() == '?')) {
        token.pop_back();
    }
    if (token == "0-0") token = "O-O";
    if (token == "0-0-0") token = "O-O-O";
    return token;
}

std::vector<std::string> parsePgnMoves(std::string_view pgn) {
    std::istringstream input{std::string(pgn)};
    std::vector<std::string> moves;
    std::string token;
    while (input >> token) {
        if (token == "1-0" || token == "0-1" || token == "1/2-1/2" || token == "*")
            continue;
        const std::size_t firstMoveCharacter = token.find_first_not_of("0123456789.");
        if (firstMoveCharacter == std::string::npos) continue;
        token.erase(0, firstMoveCharacter);
        token = normalizeSan(std::move(token));
        if (!token.empty()) moves.push_back(std::move(token));
    }
    return moves;
}

std::string prefixKey(const std::vector<std::string>& moves, std::size_t count) {
    std::string key;
    for (std::size_t i = 0; i < count; ++i) {
        if (i != 0) key.push_back(' ');
        key += normalizeSan(moves[i]);
    }
    return key;
}

OpeningIndex loadOpeningIndex(const std::filesystem::path& directory, bool& loaded) {
    OpeningIndex index;
    constexpr std::array<const char*, 5> files{"a.tsv", "b.tsv", "c.tsv", "d.tsv", "e.tsv"};
    for (const char* filename : files) {
        std::ifstream input(directory / filename);
        if (!input) continue;
        loaded = true;
        std::string row;
        (void)std::getline(input, row); // Header.
        while (std::getline(input, row)) {
            const std::size_t firstTab = row.find('\t');
            if (firstTab == std::string::npos) continue;
            const std::size_t secondTab = row.find('\t', firstTab + 1);
            if (secondTab == std::string::npos) continue;

            const std::string eco = row.substr(0, firstTab);
            const std::string name = row.substr(firstTab + 1, secondTab - firstTab - 1);
            const std::vector<std::string> sanMoves =
                parsePgnMoves(std::string_view(row).substr(secondTab + 1));
            if (sanMoves.empty()) continue;

            for (std::size_t count = 1; count <= sanMoves.size(); ++count) {
                const std::string key = prefixKey(sanMoves, count);
                auto found = index.find(key);
                if (found == index.end() || sanMoves.size() < found->second.sequenceLength) {
                    index.insert_or_assign(key, OpeningInfo{eco, name, sanMoves.size()});
                }
            }
        }
    }
    return index;
}

bool isLegalMove(const mychess::Position& position, const mychess::Move& chosen) {
    for (const mychess::Move move : position.legalMoves()) {
        if (move == chosen) return true;
    }
    return false;
}

int newlyAttackedValuablePieceCount(const mychess::Position& before,
                                      const mychess::Position& after,
                                      mychess::Color mover) {
    const mychess::Color enemy =
        mover == mychess::Color::White ? mychess::Color::Black : mychess::Color::White;
    int count = 0;
    for (const mychess::PieceType type : {
             mychess::PieceType::Knight, mychess::PieceType::Bishop,
             mychess::PieceType::Rook, mychess::PieceType::Queen}) {
        mychess::Bitboard pieces = after.pieces(enemy, type);
        while (pieces != 0) {
            const mychess::Square square = mychess::popLeastSignificantBit(pieces);
            if (after.isSquareAttacked(square, mover) &&
                !before.isSquareAttacked(square, mover)) {
                ++count;
            }
        }
    }
    return count;
}

bool createsTacticalThreat(const mychess::Position& before,
                           const mychess::Position& after,
                           mychess::Color mover,
                           const mychess::Move& bestMove) {
    const bool playedCheck = after.inCheck(after.sideToMove());
    mychess::Position bestAfter = before;
    const bool bestMoveApplied = bestAfter.makeMove(bestMove);
    const bool bestCheck = bestMoveApplied && bestAfter.inCheck(bestAfter.sideToMove());
    if (playedCheck && !bestCheck) return true;

    const int playedThreats = newlyAttackedValuablePieceCount(before, after, mover);
    const int bestThreats = bestMoveApplied
        ? newlyAttackedValuablePieceCount(before, bestAfter, mover) : 0;
    return playedThreats >= 2 && bestThreats < 2;
}

bool isImmediatePieceSacrifice(const mychess::Position& before,
                               const mychess::Position& after,
                               const mychess::Move& played,
                               const SearchResult& opponentReply) {
    const char sacrificedPiece = before.pieceAt(played.from);
    const int value = pieceValue(sacrificedPiece);
    if (value < MaterialValue[1] || !opponentReply.hasMove) {
        return false;
    }

    const mychess::Move reply = opponentReply.bestMove;
    return reply.to == played.to && after.pieceAt(reply.to) == sacrificedPiece &&
           isCapture(after, reply);
}

int scoreAfterMoveForMover(const mychess::Position& after,
                           const SearchResult& opponentSearch) noexcept {
    if (opponentSearch.hasMove) return -opponentSearch.scoreCp;
    return after.inCheck(after.sideToMove()) ? MateScore - 1 : 0;
}

std::string explain(MoveClassification classification, double loss,
                    double beforePoints, double afterPoints,
                    const std::string& engineName) {
    switch (classification) {
    case MoveClassification::Brilliant:
        return "Near-best piece sacrifice: " + engineName +
               " finds compensation for the sacrificed material.";
    case MoveClassification::Great:
        return "A critical move that changes the expected outcome in your favor.";
    case MoveClassification::Tricky:
        return "A tactical threat or check that gives the opponent a difficult practical problem.";
    case MoveClassification::Book:
        return "This move matches a recognized opening-theory line in the Lichess opening-name database.";
    case MoveClassification::Best:
        return engineName + "'s top move. The estimated expected-points loss is effectively zero.";
    case MoveClassification::Excellent:
        return "Very close to the best move, with only a small estimated loss.";
    case MoveClassification::Good:
        return "A sound move, although " + engineName + " found a slightly stronger continuation.";
    case MoveClassification::Inaccuracy:
        return "A small but meaningful loss of expected points. Review the stronger alternative.";
    case MoveClassification::Mistake:
        return "This move noticeably worsens the position. Compare it with " + engineName + "'s best move.";
    case MoveClassification::Miss:
        return "A winning opportunity was available, but the played move failed to preserve it.";
    case MoveClassification::Blunder:
        return "A major loss of expected points. Check the best move and the opponent's tactical reply.";
    }
    (void)loss;
    (void)beforePoints;
    (void)afterPoints;
    return "Move analyzed.";
}

} // namespace

double GameReview::expectedPointsFromCentipawns(int scoreCp) noexcept {
    // The Chess.com EP mapping is rating-dependent and not publicly specified.
    // This smooth Elo-style logistic curve is our documented, rating-neutral approximation.
    const double bounded = std::clamp(static_cast<double>(scoreCp), -4000.0, 4000.0);
    return 1.0 / (1.0 + std::pow(10.0, -bounded / 400.0));
}

MoveClassification GameReview::classifyExpectedPointsLoss(double loss) noexcept {
    const double bounded = std::clamp(loss, 0.0, 1.0);
    if (bounded <= 0.005) return MoveClassification::Best;
    if (bounded < 0.02) return MoveClassification::Excellent;
    if (bounded < 0.05) return MoveClassification::Good;
    if (bounded < 0.10) return MoveClassification::Inaccuracy;
    if (bounded < 0.20) return MoveClassification::Mistake;
    return MoveClassification::Blunder;
}

const char* GameReview::classificationName(MoveClassification value) noexcept {
    switch (value) {
    case MoveClassification::Brilliant: return "Brilliant";
    case MoveClassification::Great: return "Great";
    case MoveClassification::Tricky: return "Tricky";
    case MoveClassification::Best: return "Best";
    case MoveClassification::Excellent: return "Excellent";
    case MoveClassification::Good: return "Good";
    case MoveClassification::Book: return "Book";
    case MoveClassification::Inaccuracy: return "Inaccuracy";
    case MoveClassification::Mistake: return "Mistake";
    case MoveClassification::Miss: return "Miss";
    case MoveClassification::Blunder: return "Blunder";
    }
    return "Unknown";
}

const char* GameReview::classificationSymbol(MoveClassification value) noexcept {
    switch (value) {
    case MoveClassification::Brilliant: return "!!";
    case MoveClassification::Great: return "!";
    case MoveClassification::Tricky: return "!?";
    case MoveClassification::Best: return "=";
    case MoveClassification::Excellent: return "!";
    case MoveClassification::Good: return "";
    case MoveClassification::Book: return "📖";
    case MoveClassification::Inaccuracy: return "?!";
    case MoveClassification::Mistake: return "?";
    case MoveClassification::Miss: return "✕";
    case MoveClassification::Blunder: return "??";
    }
    return "";
}

GameReviewReport GameReview::analyze(
    const std::vector<mychess::Position>& positions,
    const std::vector<mychess::Move>& moves,
    int depth,
    const std::filesystem::path& openingsDirectory,
    ProgressCallback progress,
    SearchCallback search,
    std::string engineName) const {
    GameReviewReport report;
    report.engineName = engineName;
    const int maximumDepth = search ? 24 : 12;
    if (depth < 2 || depth > maximumDepth) {
        report.error = "Analysis depth must be between 2 and " + std::to_string(maximumDepth) + ".";
        return report;
    }
    if (positions.size() != moves.size() + 1 || positions.empty()) {
        report.error = "Game history is inconsistent: expected one more position than played moves.";
        return report;
    }

    bool bookLoaded = false;
    const OpeningIndex openingIndex = loadOpeningIndex(openingsDirectory, bookLoaded);
    if (!bookLoaded) {
        report.warning = "Opening database not found. Book labels are unavailable; move analysis will continue.";
    }

    std::vector<std::string> playedSans;
    playedSans.reserve(moves.size());
    std::vector<double> whiteLosses;
    std::vector<double> blackLosses;
    whiteLosses.reserve(moves.size() / 2 + 1);
    blackLosses.reserve(moves.size() / 2 + 1);

    for (std::size_t index = 0; index < moves.size(); ++index) {
        if (!isLegalMove(positions[index], moves[index])) {
            report.error = "Game history contains an illegal move at ply " + std::to_string(index + 1) + ".";
            return report;
        }
        mychess::Position expectedAfter = positions[index];
        if (!expectedAfter.makeMove(moves[index]) ||
            expectedAfter.toFen() != positions[index + 1].toFen()) {
            report.error = "Game history does not match the supplied position at ply " +
                           std::to_string(index + 1) + ".";
            return report;
        }
        playedSans.push_back(sanForMove(positions[index], moves[index]));
    }

    report.moves.reserve(moves.size());
    for (std::size_t index = 0; index < moves.size(); ++index) {
        const mychess::Position& before = positions[index];
        const mychess::Position& after = positions[index + 1];
        const mychess::Color mover = before.sideToMove();

        SearchResult best;
        SearchResult reply;
        try {
            if (search) {
                best = search(before, depth);
                // Match the root search horizon by analyzing the resulting position
                // one ply shallower, just as the IMPERION-backed review does.
                reply = search(after, depth - 1);
            } else {
                Search bestSearch;
                best = bestSearch.findBestMove(before, depth);
                Search playedSearch;
                reply = playedSearch.findBestMove(after, depth - 1);
            }
        } catch (const std::exception& error) {
            report.error = engineName + " failed at ply " + std::to_string(index + 1) +
                           ": " + error.what();
            return report;
        }
        if (!best.hasMove) {
            report.error = engineName + " could not find a best move at ply " +
                           std::to_string(index + 1) + ".";
            return report;
        }

        const int playedScore = scoreAfterMoveForMover(after, reply);
        const double bestPoints = expectedPointsFromCentipawns(best.scoreCp);
        const double playedPoints = expectedPointsFromCentipawns(playedScore);
        const double loss = std::clamp(bestPoints - playedPoints, 0.0, 1.0);

        MoveClassification classification = classifyExpectedPointsLoss(loss);
        const bool nearBest = loss < 0.02;
        const bool tacticalThreat = createsTacticalThreat(
            before, after, mover, best.bestMove);
        const double beforePoints = index == 0
            ? 0.5 : 1.0 - report.moves.back().playedExpectedPoints;
        const bool sacrifice = isImmediatePieceSacrifice(
            before, after, moves[index], reply);

        // Special labels are applied before the ordinary expected-points bands.
        if (beforePoints >= 0.72 && playedPoints <= 0.52 && loss >= 0.15) {
            classification = MoveClassification::Miss;
        } else if (nearBest && sacrifice && playedPoints >= 0.35 && bestPoints < 0.88) {
            classification = MoveClassification::Brilliant;
        } else if (nearBest &&
                   ((beforePoints < 0.35 && playedPoints >= 0.50) ||
                    (beforePoints >= 0.45 && beforePoints <= 0.55 &&
                     playedPoints >= 0.70))) {
            classification = MoveClassification::Great;
        } else if (loss >= 0.02 && loss < 0.10 && tacticalThreat) {
            classification = MoveClassification::Tricky;
        } else {
            const std::string key = prefixKey(playedSans, index + 1);
            if (bookLoaded && loss < 0.05 && openingIndex.contains(key)) {
                classification = MoveClassification::Book;
                const OpeningInfo& info = openingIndex.at(key);
                report.openingName = info.name;
                report.openingEco = info.eco;
            }
        }

        MoveReview moveReview;
        moveReview.ply = index + 1;
        moveReview.side = mover;
        moveReview.played = moves[index];
        moveReview.bestMove = best.bestMove;
        moveReview.san = playedSans[index];
        moveReview.bestSan = sanForMove(before, best.bestMove);
        moveReview.classification = classification;
        moveReview.bestScoreCp = best.scoreCp;
        moveReview.playedScoreCp = playedScore;
        moveReview.bestExpectedPoints = bestPoints;
        moveReview.playedExpectedPoints = playedPoints;
        moveReview.expectedPointsLost = loss;
        moveReview.nodes = best.nodes + reply.nodes;
        moveReview.explanation = explain(classification, loss, bestPoints, playedPoints, engineName);
        report.totalNodes += moveReview.nodes;
        if (mover == mychess::Color::White) whiteLosses.push_back(loss);
        else blackLosses.push_back(loss);
        report.moves.push_back(std::move(moveReview));

        if (progress) progress(index + 1, moves.size());
    }

    const auto precision = [](const std::vector<double>& losses) {
        if (losses.empty()) return 100.0;
        double total = 0.0;
        for (const double loss : losses) total += loss;
        return 100.0 * (1.0 - total / static_cast<double>(losses.size()));
    };
    report.whitePrecision = precision(whiteLosses);
    report.blackPrecision = precision(blackLosses);
    report.complete = true;
    return report;
}

} // namespace imperion
