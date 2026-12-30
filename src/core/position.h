#pragma once
#include "core/bitboard.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <optional>

namespace mychess {

struct Move {
    Square from{0};
    Square to{0};
    PieceType promotion{PieceType::Queen};
    bool isPromotion{false};
    friend constexpr bool operator==(const Move&, const Move&) = default;
};

class MoveList {
public:
    using iterator = Move*;
    using const_iterator = const Move*;
    void push(Move move) noexcept;
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] Move& operator[](std::size_t i) noexcept { return moves_[i]; }
    [[nodiscard]] const Move& operator[](std::size_t i) const noexcept { return moves_[i]; }
    [[nodiscard]] iterator begin() noexcept { return moves_.data(); }
    [[nodiscard]] iterator end() noexcept { return moves_.data() + size_; }
    [[nodiscard]] const_iterator begin() const noexcept { return moves_.data(); }
    [[nodiscard]] const_iterator end() const noexcept { return moves_.data() + size_; }
private:
    std::array<Move, 256> moves_{};
    std::size_t size_{0};
};

class Position {
public:
    [[nodiscard]] static Position startingPosition() noexcept;
    [[nodiscard]] static std::optional<Position> fromFen(std::string_view fen);
    [[nodiscard]] std::string toFen() const;
    [[nodiscard]] Bitboard pieces(Color color, PieceType type) const noexcept;
    [[nodiscard]] Bitboard occupancy(Color color) const noexcept;
    [[nodiscard]] Bitboard occupied() const noexcept;
    [[nodiscard]] char pieceAt(Square square) const noexcept;
    [[nodiscard]] std::string toAscii() const;
    [[nodiscard]] Color sideToMove() const noexcept { return sideToMove_; }
    [[nodiscard]] std::uint8_t castlingRights() const noexcept { return castlingRights_; }
    [[nodiscard]] Square enPassantSquare() const noexcept { return enPassantSquare_; }
    [[nodiscard]] bool isSquareAttacked(Square square, Color by) const noexcept;
    [[nodiscard]] bool inCheck(Color color) const noexcept;
    [[nodiscard]] MoveList legalMoves() const;
    [[nodiscard]] bool makeMove(Move move) noexcept;
    [[nodiscard]] std::uint64_t perft(int depth) const;

private:
    std::array<std::array<Bitboard, 6>, 2> pieces_{};
    std::array<Bitboard, 2> occupancy_{};
    Color sideToMove_{Color::White};
    std::uint8_t castlingRights_{0x0F};
    Square enPassantSquare_{64};
    std::uint16_t halfmoveClock_{0};
    std::uint16_t fullmoveNumber_{1};

    void put(Color color, PieceType type, Square square) noexcept;
    void remove(Color color, PieceType type, Square square) noexcept;
    [[nodiscard]] PieceType typeAt(Square square) const noexcept;
    [[nodiscard]] Square kingSquare(Color color) const noexcept;
    void generatePseudoLegal(MoveList& moves) const;
};

} // namespace mychess
