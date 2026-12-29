#include "core/position.h"
#include <sstream>
namespace mychess {
void Position::put(Color c, PieceType p, Square s) noexcept {
 const auto ci=static_cast<std::size_t>(c), pi=static_cast<std::size_t>(p); const Bitboard b=squareBit(s); pieces_[ci][pi]|=b; occupancy_[ci]|=b;
}
Position Position::startingPosition() noexcept {
 Position p; constexpr PieceType back[]={PieceType::Rook,PieceType::Knight,PieceType::Bishop,PieceType::Queen,PieceType::King,PieceType::Bishop,PieceType::Knight,PieceType::Rook};
 for(int f=0;f<8;++f) { p.put(Color::White,back[f],static_cast<Square>(f)); p.put(Color::White,PieceType::Pawn,static_cast<Square>(8+f)); p.put(Color::Black,PieceType::Pawn,static_cast<Square>(48+f)); p.put(Color::Black,back[f],static_cast<Square>(56+f)); } return p;
}
Bitboard Position::pieces(Color c,PieceType p) const noexcept { return pieces_[static_cast<std::size_t>(c)][static_cast<std::size_t>(p)]; }
Bitboard Position::occupancy(Color c) const noexcept { return occupancy_[static_cast<std::size_t>(c)]; }
Bitboard Position::occupied() const noexcept { return occupancy_[0]|occupancy_[1]; }
char Position::pieceAt(Square s) const noexcept {
 if(s>=64)return '.'; constexpr char symbols[2][6]={{'P','N','B','R','Q','K'},{'p','n','b','r','q','k'}}; const Bitboard b=squareBit(s);
 for(std::size_t c=0;c<2;++c)for(std::size_t p=0;p<6;++p)if((pieces_[c][p]&b)!=0)return symbols[c][p]; return '.';
}
std::string Position::toAscii() const {
 std::ostringstream out;
 for(int rank=7;rank>=0;--rank) { out<<(rank+1)<<"  "; for(int file=0;file<8;++file) out<<pieceAt(makeSquare(file,rank))<<' '; out<<'\n'; }
 out<<"\n   a b c d e f g h\n"; return out.str();
}
} // namespace mychess
