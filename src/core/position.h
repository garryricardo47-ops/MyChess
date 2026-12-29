#pragma once
#include "core/bitboard.h"
#include <array>
#include <string>
namespace mychess {
class Position {
public:
 [[nodiscard]] static Position startingPosition() noexcept;
 [[nodiscard]] Bitboard pieces(Color color, PieceType type) const noexcept;
 [[nodiscard]] Bitboard occupancy(Color color) const noexcept;
 [[nodiscard]] Bitboard occupied() const noexcept;
 [[nodiscard]] char pieceAt(Square square) const noexcept;
 [[nodiscard]] std::string toAscii() const;
 [[nodiscard]] Color sideToMove() const noexcept { return sideToMove_; }
 [[nodiscard]] std::uint8_t castlingRights() const noexcept { return castlingRights_; }
 [[nodiscard]] Square enPassantSquare() const noexcept { return enPassantSquare_; }
private:
 std::array<std::array<Bitboard,6>,2> pieces_{};
 std::array<Bitboard,2> occupancy_{};
 Color sideToMove_{Color::White};
 std::uint8_t castlingRights_{0x0F};
 Square enPassantSquare_{64};
 std::uint16_t halfmoveClock_{0};
 std::uint16_t fullmoveNumber_{1};
 void put(Color color, PieceType type, Square square) noexcept;
};
} // namespace mychess
