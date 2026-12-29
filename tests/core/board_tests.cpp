#include "core/board.h"

#include <iostream>
#include <stdexcept>
#include <string>

namespace
{

bool expect(bool condition, const std::string& message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

} // namespace

int main()
{
    const mychess::Board board = mychess::Board::startingPosition();
    bool passed = true;

    passed &= expect(board.pieceAt(0, 0) == 'R', "a1 contains the white rook");
    passed &= expect(board.pieceAt(4, 0) == 'K', "e1 contains the white king");
    passed &= expect(board.pieceAt(3, 0) == 'Q', "d1 contains the white queen");
    passed &= expect(board.pieceAt(0, 1) == 'P', "a2 contains a white pawn");
    passed &= expect(board.pieceAt(4, 6) == 'p', "e7 contains a black pawn");
    passed &= expect(board.pieceAt(3, 7) == 'q', "d8 contains the black queen");
    passed &= expect(board.pieceAt(4, 4) == '.', "e5 is empty");

    const std::string display = board.toAscii();
    passed &= expect(display.find("8  r n b q k b n r") != std::string::npos,
                     "ASCII output displays the black back rank");
    passed &= expect(display.find("1  R N B Q K B N R") != std::string::npos,
                     "ASCII output displays the white back rank");

    bool rejectedInvalidCoordinate = false;
    try
    {
        (void)board.pieceAt(8, 0);
    }
    catch (const std::out_of_range&)
    {
        rejectedInvalidCoordinate = true;
    }
    passed &= expect(rejectedInvalidCoordinate, "out-of-range coordinates are rejected");

    if (!passed)
    {
        return 1;
    }

    std::cout << "All board foundation tests passed.\n";
    return 0;
}
