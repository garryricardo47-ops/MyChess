#pragma once

#include <array>
#include <string>

namespace mychess
{

/// A simple 8x8 board used by the v0.1 project foundation.
///
/// Coordinates are zero-based: file 0 is the a-file and rank 0 is rank 1.
/// White pieces use uppercase letters; black pieces use lowercase letters.
/// An empty square is represented by '.'.
class Board
{
public:
    [[nodiscard]] static Board startingPosition();

    /// Returns the piece on (file, rank), or '.' for an empty square.
    /// Throws std::out_of_range if either coordinate is outside [0, 7].
    [[nodiscard]] char pieceAt(int file, int rank) const;

    /// Returns a human-readable board with rank 8 at the top.
    [[nodiscard]] std::string toAscii() const;

private:
    std::array<char, 64> squares_{};
};

} // namespace mychess
