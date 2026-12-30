#include "core/position.h"

#include <cstdlib>
#include <charconv>
#include <limits>
#include <initializer_list>
#include <sstream>

namespace mychess {
namespace {
constexpr Color opposite(Color c) noexcept { return c == Color::White ? Color::Black : Color::White; }
constexpr std::size_t colorIndex(Color c) noexcept { return static_cast<std::size_t>(c); }
constexpr std::size_t typeIndex(PieceType p) noexcept { return static_cast<std::size_t>(p); }
constexpr std::uint8_t WhiteKingSide=1, WhiteQueenSide=2, BlackKingSide=4, BlackQueenSide=8;
void addPawnMove(MoveList& moves,Square from,Square to,bool promotion) {
 if(promotion) { moves.push({from,to,PieceType::Queen,true}); moves.push({from,to,PieceType::Rook,true}); moves.push({from,to,PieceType::Bishop,true}); moves.push({from,to,PieceType::Knight,true}); }
 else moves.push({from,to,PieceType::Queen,false});
}
}
void MoveList::push(Move move) noexcept { if(size_<moves_.size())moves_[size_++]=move; }
void Position::put(Color c,PieceType p,Square s) noexcept { const auto ci=colorIndex(c); const Bitboard b=squareBit(s); pieces_[ci][typeIndex(p)]|=b; occupancy_[ci]|=b; }
void Position::remove(Color c,PieceType p,Square s) noexcept { const auto ci=colorIndex(c); const Bitboard b=squareBit(s); pieces_[ci][typeIndex(p)]&=~b; occupancy_[ci]&=~b; }
std::optional<Position> Position::fromFen(std::string_view fen) {
 std::istringstream input{std::string(fen)};
 std::array<std::string,6> fields{};
 for(auto& field:fields) if(!(input>>field)) return std::nullopt;
 std::string extra; if(input>>extra) return std::nullopt;

 Position candidate;
 candidate.pieces_={}; candidate.occupancy_={};
 candidate.castlingRights_=0; candidate.enPassantSquare_=64;
 candidate.halfmoveClock_=0; candidate.fullmoveNumber_=1;

 int rank=7,file=0; std::array<int,2> kingCount{};
 for(const char symbol:fields[0]) {
  if(symbol=='/') { if(file!=8||rank==0)return std::nullopt; --rank; file=0; continue; }
  if(symbol>='1'&&symbol<='8') { file+=symbol-'0'; if(file>8)return std::nullopt; continue; }
  Color color=Color::White; PieceType type=PieceType::Pawn; bool valid=true;
  switch(static_cast<char>(symbol>='a'&&symbol<='z'?symbol-'a'+'A':symbol)) {
   case 'P':type=PieceType::Pawn;break; case 'N':type=PieceType::Knight;break;
   case 'B':type=PieceType::Bishop;break; case 'R':type=PieceType::Rook;break;
   case 'Q':type=PieceType::Queen;break; case 'K':type=PieceType::King;break;
   default:valid=false;break;
  }
  if(!valid||file>=8||rank<0)return std::nullopt;
  if(symbol>='a'&&symbol<='z')color=Color::Black;
  candidate.put(color,type,makeSquare(file,rank));
  if(type==PieceType::King)++kingCount[colorIndex(color)];
  ++file;
 }
 if(rank!=0||file!=8||kingCount[0]!=1||kingCount[1]!=1)return std::nullopt;

 if(fields[1]=="w")candidate.sideToMove_=Color::White;
 else if(fields[1]=="b")candidate.sideToMove_=Color::Black;
 else return std::nullopt;

 if(fields[2]!="-") {
  std::array<bool,4> seen{};
  for(const char right:fields[2]) {
   std::size_t index=4;
   std::uint8_t bit=0;
   switch(right) {
    case 'K':index=0;bit=WhiteKingSide;break;
    case 'Q':index=1;bit=WhiteQueenSide;break;
    case 'k':index=2;bit=BlackKingSide;break;
    case 'q':index=3;bit=BlackQueenSide;break;
    default:return std::nullopt;
   }
   if(seen[index])return std::nullopt;
   seen[index]=true; candidate.castlingRights_|=bit;
  }
 }
 if((candidate.castlingRights_&WhiteKingSide)&&
    (candidate.pieceAt(makeSquare(4,0))!='K'||candidate.pieceAt(makeSquare(7,0))!='R'))return std::nullopt;
 if((candidate.castlingRights_&WhiteQueenSide)&&
    (candidate.pieceAt(makeSquare(4,0))!='K'||candidate.pieceAt(makeSquare(0,0))!='R'))return std::nullopt;
 if((candidate.castlingRights_&BlackKingSide)&&
    (candidate.pieceAt(makeSquare(4,7))!='k'||candidate.pieceAt(makeSquare(7,7))!='r'))return std::nullopt;
 if((candidate.castlingRights_&BlackQueenSide)&&
    (candidate.pieceAt(makeSquare(4,7))!='k'||candidate.pieceAt(makeSquare(0,7))!='r'))return std::nullopt;

 if(fields[3]!="-") {
  if(fields[3].size()!=2||fields[3][0]<'a'||fields[3][0]>'h')return std::nullopt;
  const char expectedRank=candidate.sideToMove_==Color::White?'6':'3';
  if(fields[3][1]!=expectedRank)return std::nullopt;
  const Square ep=makeSquare(fields[3][0]-'a',fields[3][1]-'1');
  if(candidate.pieceAt(ep)!='.')return std::nullopt;
  const Square captured=static_cast<Square>(static_cast<int>(ep)+
      (candidate.sideToMove_==Color::White?-8:8));
  if(candidate.pieceAt(captured)!=(candidate.sideToMove_==Color::White?'p':'P'))return std::nullopt;
  candidate.enPassantSquare_=ep;
 }

 const auto parseClock=[](const std::string& text,std::uint16_t& value,bool allowZero) {
  unsigned int parsed=0;
  const auto [ptr,error]=std::from_chars(text.data(),text.data()+text.size(),parsed);
  if(error!=std::errc{}||ptr!=text.data()+text.size()||parsed>65535U||(!allowZero&&parsed==0U))return false;
  value=static_cast<std::uint16_t>(parsed);return true;
 };
 if(!parseClock(fields[4],candidate.halfmoveClock_,true)||
    !parseClock(fields[5],candidate.fullmoveNumber_,false))return std::nullopt;
 return candidate;
}

std::string Position::toFen() const {
 std::ostringstream out;
 for(int rank=7;rank>=0;--rank) {
  int empty=0;
  for(int file=0;file<8;++file) {
   const char piece=pieceAt(makeSquare(file,rank));
   if(piece=='.') { ++empty; continue; }
   if(empty>0) { out<<empty; empty=0; }
   out<<piece;
  }
  if(empty>0)out<<empty;
  if(rank>0)out<<'/';
 }
 out<<(sideToMove_==Color::White?" w ":" b ");
 if(castlingRights_==0)out<<'-';
 else {
  if(castlingRights_&WhiteKingSide)out<<'K';
  if(castlingRights_&WhiteQueenSide)out<<'Q';
  if(castlingRights_&BlackKingSide)out<<'k';
  if(castlingRights_&BlackQueenSide)out<<'q';
 }
 out<<' ';
 if(enPassantSquare_<64) {
  out<<static_cast<char>('a'+fileOf(enPassantSquare_))
     <<static_cast<char>('1'+rankOf(enPassantSquare_));
 } else out<<'-';
 out<<' '<<halfmoveClock_<<' '<<fullmoveNumber_;
 return out.str();
}

Position Position::startingPosition() noexcept {
 Position p; constexpr PieceType back[]={PieceType::Rook,PieceType::Knight,PieceType::Bishop,PieceType::Queen,PieceType::King,PieceType::Bishop,PieceType::Knight,PieceType::Rook};
 for(int f=0;f<8;++f) { p.put(Color::White,back[f],static_cast<Square>(f)); p.put(Color::White,PieceType::Pawn,static_cast<Square>(8+f)); p.put(Color::Black,PieceType::Pawn,static_cast<Square>(48+f)); p.put(Color::Black,back[f],static_cast<Square>(56+f)); } return p;
}
Bitboard Position::pieces(Color c,PieceType p) const noexcept { return pieces_[colorIndex(c)][typeIndex(p)]; }
Bitboard Position::occupancy(Color c) const noexcept { return occupancy_[colorIndex(c)]; }
Bitboard Position::occupied() const noexcept { return occupancy_[0]|occupancy_[1]; }
char Position::pieceAt(Square s) const noexcept {
 if(s>=64)return '.'; constexpr char symbols[2][6]={{'P','N','B','R','Q','K'},{'p','n','b','r','q','k'}}; const Bitboard b=squareBit(s);
 for(std::size_t c=0;c<2;++c)for(std::size_t p=0;p<6;++p)if((pieces_[c][p]&b)!=0)return symbols[c][p]; return '.';
}
PieceType Position::typeAt(Square s) const noexcept {
 const Bitboard b=squareBit(s); for(std::size_t p=0;p<6;++p)if(((pieces_[0][p]|pieces_[1][p])&b)!=0)return static_cast<PieceType>(p); return PieceType::Pawn;
}
Square Position::kingSquare(Color c) const noexcept { const Bitboard k=pieces(c,PieceType::King); return k?static_cast<Square>(std::countr_zero(k)):64; }
std::string Position::toAscii() const {
 std::ostringstream out; for(int r=7;r>=0;--r) { out<<(r+1)<<"  "; for(int f=0;f<8;++f)out<<pieceAt(makeSquare(f,r))<<' '; out<<'\n'; } out<<"\n   a b c d e f g h\n"; return out.str();
}
bool Position::isSquareAttacked(Square target,Color by) const noexcept {
 if(target>=64)return false; const Bitboard targetBit=squareBit(target); Bitboard scan=pieces(by,PieceType::Pawn);
 while(scan) { const Square from=popLeastSignificantBit(scan); if((PawnAttacks[colorIndex(by)][from]&targetBit)!=0)return true; }
 if((KnightAttacks[target]&pieces(by,PieceType::Knight))!=0)return true;
 if((KingAttacks[target]&pieces(by,PieceType::King))!=0)return true;
 constexpr int dirs[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
 for(int d=0;d<8;++d) { int f=fileOf(target)+dirs[d][0],r=rankOf(target)+dirs[d][1],distance=1;
  while(f>=0&&f<8&&r>=0&&r<8) { const Square s=makeSquare(f,r); const char pc=pieceAt(s);
   if(pc!='.') { const bool belongs=(by==Color::White?(pc>='A'&&pc<='Z'):(pc>='a'&&pc<='z'));
    if(belongs) { const PieceType t=typeAt(s); const bool diagonal=d>=4;
     if(t==PieceType::Queen||(diagonal&&t==PieceType::Bishop)||(!diagonal&&t==PieceType::Rook)||(distance==1&&t==PieceType::King))return true;
    } break;
   } ++distance; f+=dirs[d][0]; r+=dirs[d][1];
  }
 }
 return false;
}
bool Position::inCheck(Color c) const noexcept { const Square k=kingSquare(c); return k<64&&isSquareAttacked(k,opposite(c)); }

void Position::generatePseudoLegal(MoveList& moves) const {
 const Color us=sideToMove_,them=opposite(us); const Bitboard own=occupancy(us),enemy=occupancy(them);
 const int forward=us==Color::White?8:-8,startRank=us==Color::White?1:6,promotionRank=us==Color::White?7:0;
 Bitboard pawns=pieces(us,PieceType::Pawn);
 while(pawns) {
  const Square from=popLeastSignificantBit(pawns); const int one=static_cast<int>(from)+forward;
  if(one>=0&&one<64&&(occupied()&squareBit(static_cast<Square>(one)))==0) {
   const Square to=static_cast<Square>(one); addPawnMove(moves,from,to,rankOf(to)==promotionRank);
   const int two=one+forward; if(rankOf(from)==startRank&&(occupied()&squareBit(static_cast<Square>(two)))==0)moves.push({from,static_cast<Square>(two),PieceType::Queen,false});
  }
  Bitboard captures=PawnAttacks[colorIndex(us)][from]&enemy;
  while(captures) { const Square to=popLeastSignificantBit(captures); if(pieceAt(to)!=(them==Color::White?'K':'k'))addPawnMove(moves,from,to,rankOf(to)==promotionRank); }
  if(enPassantSquare_<64&&(PawnAttacks[colorIndex(us)][from]&squareBit(enPassantSquare_))!=0)moves.push({from,enPassantSquare_,PieceType::Queen,false});
 }
 for(PieceType type:{PieceType::Knight,PieceType::Bishop,PieceType::Rook,PieceType::Queen,PieceType::King}) {
  Bitboard sources=pieces(us,type);
  while(sources) { const Square from=popLeastSignificantBit(sources);
   if(type==PieceType::Knight||type==PieceType::King) { Bitboard targets=(type==PieceType::Knight?KnightAttacks[from]:KingAttacks[from])&~own;
    while(targets) { const Square to=popLeastSignificantBit(targets); if(pieceAt(to)!=(them==Color::White?'K':'k'))moves.push({from,to,PieceType::Queen,false}); } continue;
   }
   constexpr int dirs[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
   const int first=type==PieceType::Bishop?4:0,last=type==PieceType::Rook?4:8;
   for(int d=first;d<last;++d) { int f=fileOf(from)+dirs[d][0],r=rankOf(from)+dirs[d][1];
    while(f>=0&&f<8&&r>=0&&r<8) { const Square to=makeSquare(f,r); if(own&squareBit(to))break;
     if(pieceAt(to)!=(them==Color::White?'K':'k'))moves.push({from,to,PieceType::Queen,false});
     if(enemy&squareBit(to))break; f+=dirs[d][0]; r+=dirs[d][1];
    }
   }
  }
 }
 const Square king=kingSquare(us); const int home=us==Color::White?0:7;
 if(king==makeSquare(4,home)&&!inCheck(us)) {
  const std::uint8_t ks=us==Color::White?WhiteKingSide:BlackKingSide,qs=us==Color::White?WhiteQueenSide:BlackQueenSide;
  const char rook=us==Color::White?'R':'r'; const Square e=makeSquare(4,home);
  if((castlingRights_&ks)&&pieceAt(makeSquare(7,home))==rook&&pieceAt(makeSquare(5,home))=='.'&&pieceAt(makeSquare(6,home))=='.'&&!isSquareAttacked(makeSquare(5,home),them)&&!isSquareAttacked(makeSquare(6,home),them))moves.push({e,makeSquare(6,home),PieceType::Queen,false});
  if((castlingRights_&qs)&&pieceAt(makeSquare(0,home))==rook&&pieceAt(makeSquare(1,home))=='.'&&pieceAt(makeSquare(2,home))=='.'&&pieceAt(makeSquare(3,home))=='.'&&!isSquareAttacked(makeSquare(3,home),them)&&!isSquareAttacked(makeSquare(2,home),them))moves.push({e,makeSquare(2,home),PieceType::Queen,false});
 }
}
MoveList Position::legalMoves() const {
 MoveList pseudo,legal; generatePseudoLegal(pseudo);
 for(const Move m:pseudo) { Position next=*this; if(next.makeMove(m)&&!next.inCheck(sideToMove_))legal.push(m); }
 return legal;
}
bool Position::makeMove(Move m) noexcept {
 if(m.from>=64||m.to>=64)return false; const Color us=sideToMove_,them=opposite(us); const char moving=pieceAt(m.from);
 if(moving=='.')return false; const bool white=moving>='A'&&moving<='Z'; if(white!=(us==Color::White))return false;
 const PieceType movingType=typeAt(m.from); const bool pawn=movingType==PieceType::Pawn;
 const bool reachesBackRank=pawn&&(rankOf(m.to)==0||rankOf(m.to)==7);
 if(reachesBackRank&&(!m.isPromotion||(m.promotion!=PieceType::Queen&&m.promotion!=PieceType::Rook&&m.promotion!=PieceType::Bishop&&m.promotion!=PieceType::Knight)))return false;
 if(!reachesBackRank&&m.isPromotion)return false;
 char captured=pieceAt(m.to); Square captureSquare=m.to;
 if(pawn&&m.to==enPassantSquare_&&captured=='.') { captureSquare=static_cast<Square>(static_cast<int>(m.to)+(us==Color::White?-8:8)); captured=pieceAt(captureSquare); if(captured!=(us==Color::White?'p':'P'))return false; }
 if(captured==(us==Color::White?'K':'k'))return false;
 const bool castle=movingType==PieceType::King&&std::abs(static_cast<int>(m.to)-static_cast<int>(m.from))==2;
 Square rookFrom=64,rookTo=64;
 if(castle) { const bool kingSide=m.to>m.from; const int rank=us==Color::White?0:7; rookFrom=makeSquare(kingSide?7:0,rank); rookTo=makeSquare(kingSide?5:3,rank); if(pieceAt(rookFrom)!=(us==Color::White?'R':'r')||captured!='.')return false; }
 remove(us,movingType,m.from); if(captured!='.')remove(them,typeAt(captureSquare),captureSquare);
 put(us,reachesBackRank?m.promotion:movingType,m.to);
 if(castle) { remove(us,PieceType::Rook,rookFrom); put(us,PieceType::Rook,rookTo); }
 if(movingType==PieceType::King)castlingRights_&=us==Color::White?static_cast<std::uint8_t>(~3U):static_cast<std::uint8_t>(~12U);
 if(movingType==PieceType::Rook) { if(m.from==0)castlingRights_&=static_cast<std::uint8_t>(~WhiteQueenSide); if(m.from==7)castlingRights_&=static_cast<std::uint8_t>(~WhiteKingSide); if(m.from==56)castlingRights_&=static_cast<std::uint8_t>(~BlackQueenSide); if(m.from==63)castlingRights_&=static_cast<std::uint8_t>(~BlackKingSide); }
 if(captured=='R') { if(captureSquare==0)castlingRights_&=static_cast<std::uint8_t>(~WhiteQueenSide); if(captureSquare==7)castlingRights_&=static_cast<std::uint8_t>(~WhiteKingSide); }
 if(captured=='r') { if(captureSquare==56)castlingRights_&=static_cast<std::uint8_t>(~BlackQueenSide); if(captureSquare==63)castlingRights_&=static_cast<std::uint8_t>(~BlackKingSide); }
 enPassantSquare_=64; if(pawn&&std::abs(static_cast<int>(m.to)-static_cast<int>(m.from))==16)enPassantSquare_=static_cast<Square>((static_cast<int>(m.to)+static_cast<int>(m.from))/2);
 halfmoveClock_=(pawn||captured!='.')?0:static_cast<std::uint16_t>(halfmoveClock_+1); if(us==Color::Black)++fullmoveNumber_; sideToMove_=them; return true;
}
std::uint64_t Position::perft(int depth) const {
 if(depth<=0)return 1; const MoveList moves=legalMoves(); if(depth==1)return static_cast<std::uint64_t>(moves.size());
 std::uint64_t nodes=0; for(const Move m:moves) { Position next=*this; if(next.makeMove(m))nodes+=next.perft(depth-1); } return nodes;
}
} // namespace mychess
