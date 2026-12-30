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
    ok &= (start.toFen() == "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    ok &= (start.perft(0) == 1);
    ok &= (start.perft(1) == 20);
    ok &= (start.perft(2) == 400);
    ok &= (start.perft(3) == 8902);
    ok &= expectPerft("Kiwipete depth 1", "r3k2r/p1ppqpb1/bn2pnp1/2pP4/1p2P3/2N2N2/PPQ1BPPP/R1B1K2R w KQkq - 0 1", 1, 48);
    ok &= expectPerft("Kiwipete depth 2", "r3k2r/p1ppqpb1/bn2pnp1/2pP4/1p2P3/2N2N2/PPQ1BPPP/R1B1K2R w KQkq - 0 1", 2, 2039);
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
