#pragma once

#include "core/position.h"

#include <cstdint>

namespace imperion {

struct SearchResult {
    mychess::Move bestMove{};
    int scoreCp{0};
    int completedDepth{0};
    std::uint64_t nodes{0};
    bool hasMove{false};
};

/// A first playable IMPERION search: iterative-deepening negamax with alpha-beta pruning.
class Search {
public:
    [[nodiscard]] SearchResult findBestMove(const mychess::Position& position, int depth);

private:
    std::uint64_t nodes_{0};
    [[nodiscard]] int negamax(const mychess::Position& position, int depth,
                              int alpha, int beta, int ply);
    [[nodiscard]] static int evaluate(const mychess::Position& position) noexcept;
};

} // namespace imperion
