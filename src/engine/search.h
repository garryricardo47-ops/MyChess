#pragma once

#include "core/position.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace imperion {

struct SearchResult {
    mychess::Move bestMove{};
    int scoreCp{0};
    int completedDepth{0};
    std::uint64_t nodes{0};
    bool hasMove{false};
    std::array<mychess::Move, 64> principalVariation{};
    int principalVariationLength{0};
};

/// Independent IMPERION search: iterative deepening, negamax, alpha-beta,
/// quiescence, move ordering, and a Zobrist-indexed transposition table.
class Search {
public:
    [[nodiscard]] SearchResult findBestMove(const mychess::Position& position, int depth);

private:
    static constexpr int MaxPly = 64;
    static constexpr int MaxQuiescencePly = 20;
    static constexpr std::size_t TableSize = 1U << 16U;
    static constexpr int Infinity = 32000;
    static constexpr int MateScore = 30000;

    enum class Bound : std::uint8_t { None, Exact, Lower, Upper };

    struct TableEntry {
        std::uint64_t key{0};
        mychess::Move bestMove{};
        int score{0};
        int depth{-1};
        Bound bound{Bound::None};
    };

    std::vector<TableEntry> table_{TableSize};
    std::array<std::array<mychess::Move, 2>, MaxPly> killers_{};
    std::array<std::array<std::array<int, 64>, 64>, 2> history_{};
    std::array<std::array<mychess::Move, MaxPly>, MaxPly> pvTable_{};
    std::array<int, MaxPly> pvLength_{};
    std::uint64_t nodes_{0};

    [[nodiscard]] int negamax(const mychess::Position& position, int depth,
                              int alpha, int beta, int ply);
    [[nodiscard]] int quiescence(const mychess::Position& position,
                                 int alpha, int beta, int ply, int qply);
    [[nodiscard]] static int evaluate(const mychess::Position& position) noexcept;
    [[nodiscard]] static std::uint64_t positionKey(const mychess::Position& position) noexcept;
    [[nodiscard]] static int scoreToTable(int score, int ply) noexcept;
    [[nodiscard]] static int scoreFromTable(int score, int ply) noexcept;
    [[nodiscard]] static bool isCapture(const mychess::Position& position,
                                        const mychess::Move& move) noexcept;
    [[nodiscard]] int moveOrderScore(const mychess::Position& position,
                                     const mychess::Move& move,
                                     const mychess::Move& tableMove, int ply) const noexcept;
    void orderMoves(const mychess::Position& position, mychess::MoveList& moves,
                    const mychess::Move& tableMove, int ply) const noexcept;
    void rememberQuietMove(const mychess::Position& position,
                           const mychess::Move& move, int depth, int ply) noexcept;
};

} // namespace imperion
