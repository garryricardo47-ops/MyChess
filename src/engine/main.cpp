#include "core/position.h"
#include <iostream>
int main()
{
    const mychess::Position position = mychess::Position::startingPosition();
    std::cout << "MyChess Engine v0.2.0\n";
    std::cout << "Bitboard position foundation is running.\n\n";
    std::cout << position.toAscii();
    return 0;
}
