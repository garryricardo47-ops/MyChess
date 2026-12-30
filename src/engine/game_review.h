#pragma once

#include "core/position.h"
#include "engine/search.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace imperion {

enum class MoveClassification {
    Brilliant,
    Great,
    Tricky,
    Best,
    Excellent,
    Good,
    Book,
    Inaccuracy,
    Mistake,
    Miss,
    Blunder
};

struct MoveReview {
    std::size_t ply{0};
    mychess::Color side{mychess::Color::White};
    mychess::Move played{};
    mychess::Move bestMove{};
    std::string san;
    std::string bestSan;
    MoveClassification classification{MoveClassification::Good};
    int bestScoreCp{0};
    int playedScoreCp{0};
    double bestExpectedPoints{0.5};
    double playedExpectedPoints{0.5};
    double expectedPointsLost{0.0};
    std::uint64_t nodes{0};
    std::string explanation;
};

struct GameReviewReport {
    std::vector<MoveReview> moves;
    double whitePrecision{100.0};
    double blackPrecision{100.0};
    std::uint64_t totalNodes{0};
    std::string openingName;
    std::string openingEco;
    std::string warning;
    std::string engineName{"IMPERION"};
    std::string error;
    bool complete{false};
};

class GameReview {
public:
    using ProgressCallback = std::function<void(std::size_t completed, std::size_t total)>;
    using SearchCallback = std::function<SearchResult(const mychess::Position&, int)>;

    /// Analyze a complete legal game history. positions must contain the initial
    /// position followed by one position per played move.
    [[nodiscard]] GameReviewReport analyze(
        const std::vector<mychess::Position>& positions,
        const std::vector<mychess::Move>& moves,
        int depth = 3,
        const std::filesystem::path& openingsDirectory = "assets/openings",
        ProgressCallback progress = {},
        SearchCallback search = {},
        std::string engineName = "IMPERION") const;

    /// Converts an IMPERION centipawn score to an estimated expected score.
    /// This is a transparent logistic approximation, not Chess.com's private model.
    [[nodiscard]] static double expectedPointsFromCentipawns(int scoreCp) noexcept;
    [[nodiscard]] static MoveClassification classifyExpectedPointsLoss(double loss) noexcept;
    [[nodiscard]] static const char* classificationName(MoveClassification value) noexcept;
    [[nodiscard]] static const char* classificationSymbol(MoveClassification value) noexcept;
};

} // namespace imperion
