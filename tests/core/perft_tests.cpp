#include "core/position.h"

#include <iostream>
#include <string_view>

namespace {
bool expectPerft(std::string_view name, std::string_view fen, int depth,
                 std::uint64_t expected) {
    const auto position = mychess::Position::fromFen(fen);
    if (!position) {
        std::cerr << "FAIL " << name << ": FEN rejected\n";
        return false;
    }
    const std::uint64_t actual = position->perft(depth);
    if (actual != expected) {
        std::cerr << "FAIL " << name << " perft(" << depth << "): expected "
                  << expected << ", got " << actual << '\n';
        return false;
    }
    return true;
}
}

int main() {
    bool ok = true;
    const mychess::Position start = mychess::Position::startingPosition();
    const std::string startFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    ok &= (start.toFen() == startFen);
    const auto startRoundTrip = mychess::Position::fromFen(startFen);
    ok &= (startRoundTrip.has_value() && startRoundTrip->toFen() == startFen);

    mychess::Position afterE4 = start;
    bool e4Played = false;
    for (const mychess::Move move : afterE4.legalMoves()) {
        if (move.from == mychess::makeSquare(4, 1) &&
            move.to == mychess::makeSquare(4, 3)) {
            e4Played = afterE4.makeMove(move);
            break;
        }
    }
    ok &= e4Played;
    const std::string afterE4Fen =
        "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1";
    ok &= (afterE4.toFen() == afterE4Fen);
    const auto afterE4RoundTrip = mychess::Position::fromFen(afterE4Fen);
    ok &= (afterE4RoundTrip.has_value() && afterE4RoundTrip->toFen() == afterE4Fen);
    ok &= (start.perft(0) == 1);
    ok &= (start.perft(1) == 20);
    ok &= (start.perft(2) == 400);
    ok &= (start.perft(3) == 8902);
    ok &= expectPerft("Kiwipete depth 1", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 1, 48);
    ok &= expectPerft("Kiwipete depth 2", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 2, 2039);
    ok &= expectPerft("Kiwipete depth 3", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862);
    ok &= expectPerft("en passant and rook endgame", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 3, 2812);
    ok &= expectPerft("promotion and castling", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 2, 264);

    const auto invalid = mychess::Position::fromFen("8/8/8/8/8/8/8/8 w - - 0 1");
    if (invalid) {
        std::cerr << "FAIL invalid FEN without kings was accepted\n";
        ok = false;
    }

    if (!ok) return 1;
    std::cout << "FEN and standard perft regression tests passed.\n";
    return 0;
}
