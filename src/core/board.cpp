#include "core/board.h"

#include <sstream>
#include <stdexcept>

namespace mychess
{

Board Board::startingPosition()
{
    Board board;
    board.squares_.fill('.');

    constexpr char whiteBackRank[] = "RNBQKBNR";
    constexpr char blackBackRank[] = "rnbqkbnr";

    for (int file = 0; file < 8; ++file)
    {
        board.squares_[static_cast<std::size_t>(file)] = whiteBackRank[file];
        board.squares_[static_cast<std::size_t>(8 + file)] = 'P';
        board.squares_[static_cast<std::size_t>(48 + file)] = 'p';
        board.squares_[static_cast<std::size_t>(56 + file)] = blackBackRank[file];
    }

    return board;
}

char Board::pieceAt(int file, int rank) const
{
    if (file < 0 || file >= 8 || rank < 0 || rank >= 8)
    {
        throw std::out_of_range("Board coordinates must be between 0 and 7.");
    }

    const auto index = static_cast<std::size_t>(rank * 8 + file);
    return squares_[index];
}

std::string Board::toAscii() const
{
    std::ostringstream output;
    for (int rank = 7; rank >= 0; --rank)
    {
        output << (rank + 1) << "  ";
        for (int file = 0; file < 8; ++file)
        {
            output << pieceAt(file, rank) << ' ';
        }
        output << '\n';
    }
    output << "\n   a b c d e f g h\n";
    return output.str();
}

} // namespace mychess
