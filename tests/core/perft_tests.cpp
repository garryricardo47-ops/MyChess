#include "core/position.h"
#include <iostream>
int main() {
 const mychess::Position start=mychess::Position::startingPosition();
 const bool a=start.perft(1)==20,b=start.perft(2)==400,c=start.perft(3)==8902;
 if(!a)std::cerr<<"FAIL perft(1), expected 20\n";
 if(!b)std::cerr<<"FAIL perft(2), expected 400\n";
 if(!c)std::cerr<<"FAIL perft(3), expected 8902\n";
 if(!(a&&b&&c))return 1;
 std::cout<<"Start-position perft passed: 20, 400, 8902 nodes.\n"; return 0;
}
