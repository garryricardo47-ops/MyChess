#include "engine/game_review.h"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <stdexcept>
#include <vector>

namespace {
bool expect(bool condition, const std::string& message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}
bool play(mychess::Position& position, std::vector<mychess::Position>& positions,
          std::vector<mychess::Move>& moves, int fromFile, int fromRank,
          int toFile, int toRank) {
    const mychess::Square from = mychess::makeSquare(fromFile, fromRank);
    const mychess::Square to = mychess::makeSquare(toFile, toRank);
    for (const mychess::Move move : position.legalMoves()) {
        if (move.from == from && move.to == to && !move.isPromotion) {
            if (!position.makeMove(move)) return false;
            moves.push_back(move);
            positions.push_back(position);
            return true;
        }
    }
    return false;
}
}

int main() {
    bool ok = true;
    using imperion::GameReview;
    using imperion::MoveClassification;

    ok &= expect(GameReview::classifyExpectedPointsLoss(0.0) == MoveClassification::Best,
                 "zero expected-points loss is Best");
    ok &= expect(GameReview::classifyExpectedPointsLoss(0.01) == MoveClassification::Excellent,
                 "loss below 0.02 is Excellent");
    ok &= expect(GameReview::classifyExpectedPointsLoss(0.02) == MoveClassification::Good,
                 "loss at 0.02 enters Good");
    ok &= expect(GameReview::classifyExpectedPointsLoss(0.05) == MoveClassification::Inaccuracy,
                 "loss at 0.05 enters Inaccuracy");
    ok &= expect(GameReview::classifyExpectedPointsLoss(0.10) == MoveClassification::Mistake,
                 "loss at 0.10 enters Mistake");
    ok &= expect(GameReview::classifyExpectedPointsLoss(0.20) == MoveClassification::Blunder,
                 "loss at 0.20 enters Blunder");
    ok &= expect(std::abs(GameReview::expectedPointsFromCentipawns(0) - 0.5) < 1e-12,
                 "equal evaluation maps to 0.50 expected points");
    ok &= expect(std::abs(GameReview::expectedPointsFromCentipawns(400) -
                          (1.0 / 1.1)) < 1e-9,
                 "+400 cp maps through the documented logistic approximation");
    ok &= expect(GameReview::expectedPointsFromCentipawns(600) >
                     GameReview::expectedPointsFromCentipawns(200),
                 "larger positive evaluations yield higher expected points");
    ok &= expect(std::abs(GameReview::expectedPointsFromCentipawns(-400) +
                          GameReview::expectedPointsFromCentipawns(400) - 1.0) < 1e-9,
                 "expected points are symmetric around equality");

    mychess::Position position = mychess::Position::startingPosition();
    std::vector<mychess::Position> positions{position};
    std::vector<mychess::Move> moves;
    ok &= expect(play(position, positions, moves, 4, 1, 4, 3), "play 1. e4");
    ok &= expect(play(position, positions, moves, 4, 6, 4, 4), "play 1... e5");
    ok &= expect(play(position, positions, moves, 6, 0, 5, 2), "play 2. Nf3");
    ok &= expect(play(position, positions, moves, 1, 7, 2, 5), "play 2... Nc6");
    ok &= expect(play(position, positions, moves, 5, 0, 1, 4), "play 3. Bb5");

    imperion::GameReview review;
    std::size_t progressCalls = 0;
    const auto report = review.analyze(
        positions, moves, 2,
        std::filesystem::path(IMPERION_TEST_OPENINGS_DIR),
        [&progressCalls](std::size_t completed, std::size_t total) {
            if (completed <= total) ++progressCalls;
        });

    ok &= expect(report.complete, "review completes for a legal game");
    ok &= expect(report.error.empty(), "legal history produces no analysis error");
    ok &= expect(report.moves.size() == moves.size(), "one review row is produced per played move");
    ok &= expect(progressCalls == moves.size(), "progress callback runs once per analyzed move");
    ok &= expect(!report.openingName.empty(), "opening theory is recognized from the bundled database");
    ok &= expect(report.openingName.find("Ruy Lopez") != std::string::npos,
                 "the Ruy Lopez opening is recognized");
    ok &= expect(report.totalNodes > 0, "review aggregates search node counts");
    ok &= expect(report.whitePrecision >= 0.0 && report.whitePrecision <= 100.0,
                 "white precision is clamped to the 0-100 range");
    ok &= expect(report.blackPrecision >= 0.0 && report.blackPrecision <= 100.0,
                 "black precision is clamped to the 0-100 range");
    ok &= expect(positions.front().toFen() ==
                     "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                 "review does not mutate original game history");

    bool foundBookMove = false;
    bool foundSan = false;
    for (const auto& move : report.moves) {
        foundBookMove |= move.classification == MoveClassification::Book;
        foundSan |= move.san == "Bb5";
    }
    ok &= expect(foundBookMove, "opening-theory moves can receive the Book classification");
    ok &= expect(foundSan, "SAN notation is generated for the report");

    std::size_t externalSearchCalls = 0;
    const auto externalReport = review.analyze(
        positions, moves, 13,
        std::filesystem::path(IMPERION_TEST_OPENINGS_DIR),
        {},
        [&externalSearchCalls](const mychess::Position& current, int requestedDepth) {
            ++externalSearchCalls;
            imperion::SearchResult result;
            const mychess::MoveList legalMoves = current.legalMoves();
            if (!legalMoves.empty()) {
                result.bestMove = legalMoves[0];
                result.hasMove = true;
            }
            result.scoreCp = 0;
            result.completedDepth = requestedDepth;
            result.nodes = 7;
            return result;
        },
        "Mock UCI engine");
    ok &= expect(externalReport.complete,
                 "an injected UCI search provider can analyze a game at a deeper depth");
    ok &= expect(externalReport.engineName == "Mock UCI engine",
                 "the report records the selected analysis engine");
    ok &= expect(externalSearchCalls == moves.size() * 2,
                 "the injected engine is queried for best and played continuations");
    ok &= expect(externalReport.totalNodes == moves.size() * 14,
                 "nodes from injected best-move and reply searches are aggregated");

    const auto failedExternal = review.analyze(
        positions, moves, 2,
        std::filesystem::path(IMPERION_TEST_OPENINGS_DIR),
        {},
        [](const mychess::Position&, int) -> imperion::SearchResult {
            throw std::runtime_error("simulated UCI failure");
        },
        "Broken test engine");
    ok &= expect(!failedExternal.complete &&
                     failedExternal.error.find("simulated UCI failure") != std::string::npos,
                 "external search failures become a report error instead of escaping the analyzer");

    auto inconsistentPositions = positions;
    inconsistentPositions.back() = mychess::Position::startingPosition();
    const auto inconsistent = review.analyze(
        inconsistentPositions, moves, 2,
        std::filesystem::path(IMPERION_TEST_OPENINGS_DIR));
    ok &= expect(!inconsistent.complete && !inconsistent.error.empty(),
                 "review rejects a history whose moves do not reach its supplied positions");

    const auto badDepth = review.analyze(positions, moves, 0);
    ok &= expect(!badDepth.complete && !badDepth.error.empty(),
                 "review rejects unsupported analysis depth");

    const std::vector<mychess::Position> emptyHistory{mychess::Position::startingPosition()};
    const auto empty = review.analyze(
        emptyHistory, {}, 2, std::filesystem::path(IMPERION_TEST_OPENINGS_DIR));
    ok &= expect(empty.complete && empty.moves.empty(),
                 "a game with no moves returns a valid empty review");

    if (!ok) return 1;
    std::cout << "IMPERION game review tests passed.\n";
    return 0;
}
