#include "core/board.h"

#include <iostream>

int main()
{
    const mychess::Board board = mychess::Board::startingPosition();

    std::cout << "MyChess Engine v0.1.0\n";
    std::cout << "Project foundation is running.\n\n";
    std::cout << board.toAscii();

    return 0;
}
