#include "core/bitboard.h"
#include "core/position.h"
#include <iostream>
#include <string>
namespace { bool expect(bool ok,const std::string& msg) { if(!ok)std::cerr<<"FAIL: "<<msg<<'\n'; return ok; } }
int main() {
 using namespace mychess; bool ok=true;
 ok &= expect(squareBit(0)==1ULL,"a1 is bit zero"); ok &= expect(squareBit(63)==(1ULL<<63),"h8 is bit 63");
 ok &= expect(popcount(KnightAttacks[makeSquare(0,0)])==2,"a1 knight has two moves"); ok &= expect(popcount(KnightAttacks[makeSquare(3,3)])==8,"d4 knight has eight moves");
 ok &= expect(popcount(KingAttacks[makeSquare(0,0)])==3,"a1 king has three moves"); ok &= expect(popcount(PawnAttacks[0][makeSquare(3,3)])==2,"white pawn attacks two squares"); ok &= expect(popcount(PawnAttacks[1][makeSquare(3,3)])==2,"black pawn attacks two squares");
 ok &= expect(east(FileH)==0,"east shift does not wrap"); ok &= expect(west(FileA)==0,"west shift does not wrap");
 Bitboard scan=0b1011000ULL; const Square first=popLeastSignificantBit(scan); ok &= expect(first==3&&scan==0b1010000ULL,"pop-LSB returns and clears the least bit");
 const Position p=Position::startingPosition(); ok &= expect(popcount(p.occupied())==32,"32 occupied squares"); ok &= expect(popcount(p.occupancy(Color::White))==16,"16 white pieces"); ok &= expect(popcount(p.occupancy(Color::Black))==16,"16 black pieces");
 ok &= expect(p.pieceAt(makeSquare(4,0))=='K',"white king e1"); ok &= expect(p.pieceAt(makeSquare(3,0))=='Q',"white queen d1"); ok &= expect(p.pieceAt(makeSquare(4,7))=='k',"black king e8"); ok &= expect(p.pieceAt(makeSquare(3,7))=='q',"black queen d8"); ok &= expect(p.pieceAt(makeSquare(4,3))=='.',"e4 empty"); ok &= expect(p.sideToMove()==Color::White,"white moves first");
 if(!ok)return 1; std::cout<<"All bitboard and position tests passed.\n"; return 0;
}
