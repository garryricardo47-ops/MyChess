#include "core/position.h"
#include <charconv>
#include <iostream>
#include <string_view>
int main(int argc,char** argv) {
 const mychess::Position position=mychess::Position::startingPosition();
 if(argc==3&&std::string_view(argv[1])=="--perft") {
  int depth=0; const std::string_view value(argv[2]);
  const auto [ptr,error]=std::from_chars(value.data(),value.data()+value.size(),depth);
  if(error!=std::errc{}||ptr!=value.data()+value.size()||depth<0||depth>8) {
   std::cerr<<"Usage: MyChessEngine --perft <depth 0..8>\n"; return 2;
  }
  std::cout<<"Nodes: "<<position.perft(depth)<<'\n'; return 0;
 }
 std::cout<<"IMPERION Chess Engine v0.1.0\nIMPERION bitboard foundation is running.\n\n";
 std::cout<<position.toAscii();
 std::cout<<"Legal moves from start: "<<position.legalMoves().size()<<'\n';
 std::cout<<"Run with --perft <depth> to benchmark move generation.\n"; return 0;
}
