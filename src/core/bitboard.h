#pragma once
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
namespace mychess {
using Bitboard = std::uint64_t;
enum class Color : std::uint8_t { White = 0, Black = 1 };
enum class PieceType : std::uint8_t { Pawn = 0, Knight, Bishop, Rook, Queen, King };
using Square = std::uint8_t;
constexpr Bitboard squareBit(Square s) noexcept { return Bitboard{1} << s; }
constexpr int fileOf(Square s) noexcept { return s & 7; }
constexpr int rankOf(Square s) noexcept { return s >> 3; }
constexpr Square makeSquare(int f, int r) noexcept { return static_cast<Square>(r * 8 + f); }
constexpr Bitboard FileA=0x0101010101010101ULL, FileH=0x8080808080808080ULL;
constexpr Bitboard Rank1=0x00000000000000FFULL, Rank8=0xFF00000000000000ULL;
constexpr Bitboard north(Bitboard b) noexcept { return b << 8; }
constexpr Bitboard south(Bitboard b) noexcept { return b >> 8; }
constexpr Bitboard east(Bitboard b) noexcept { return (b & ~FileH) << 1; }
constexpr Bitboard west(Bitboard b) noexcept { return (b & ~FileA) >> 1; }
constexpr Bitboard northEast(Bitboard b) noexcept { return (b & ~FileH) << 9; }
constexpr Bitboard northWest(Bitboard b) noexcept { return (b & ~FileA) << 7; }
constexpr Bitboard southEast(Bitboard b) noexcept { return (b & ~FileH) >> 7; }
constexpr Bitboard southWest(Bitboard b) noexcept { return (b & ~FileA) >> 9; }
constexpr int popcount(Bitboard b) noexcept { return std::popcount(b); }
inline Square popLeastSignificantBit(Bitboard& b) noexcept {
 assert(b != 0); const Square s=static_cast<Square>(std::countr_zero(b)); b&=b-1; return s;
}
constexpr std::array<Bitboard,64> makeKnightAttacks() noexcept {
 std::array<Bitboard,64> t{}; constexpr int df[]={-2,-2,-1,-1,1,1,2,2}; constexpr int dr[]={-1,1,-2,2,-2,2,-1,1};
 for(int s=0;s<64;++s) for(int i=0;i<8;++i) { const int f=(s&7)+df[i],r=(s>>3)+dr[i]; if(f>=0&&f<8&&r>=0&&r<8)t[static_cast<std::size_t>(s)]|=squareBit(makeSquare(f,r)); } return t;
}
constexpr std::array<Bitboard,64> makeKingAttacks() noexcept {
 std::array<Bitboard,64> t{};
 for(int s=0;s<64;++s) for(int df=-1;df<=1;++df) for(int dr=-1;dr<=1;++dr) { if(df==0&&dr==0)continue; const int f=(s&7)+df,r=(s>>3)+dr; if(f>=0&&f<8&&r>=0&&r<8)t[static_cast<std::size_t>(s)]|=squareBit(makeSquare(f,r)); } return t;
}
constexpr std::array<std::array<Bitboard,64>,2> makePawnAttacks() noexcept {
 std::array<std::array<Bitboard,64>,2> t{};
 for(int s=0;s<64;++s) { const int f=s&7,r=s>>3; if(r<7) { if(f>0)t[0][static_cast<std::size_t>(s)]|=squareBit(makeSquare(f-1,r+1)); if(f<7)t[0][static_cast<std::size_t>(s)]|=squareBit(makeSquare(f+1,r+1)); } if(r>0) { if(f>0)t[1][static_cast<std::size_t>(s)]|=squareBit(makeSquare(f-1,r-1)); if(f<7)t[1][static_cast<std::size_t>(s)]|=squareBit(makeSquare(f+1,r-1)); } } return t;
}
inline constexpr auto KnightAttacks=makeKnightAttacks();
inline constexpr auto KingAttacks=makeKingAttacks();
inline constexpr auto PawnAttacks=makePawnAttacks();
} // namespace mychess
