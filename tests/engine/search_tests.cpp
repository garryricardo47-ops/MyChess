#include "engine/search.h"

#include <iostream>
#include <string>

namespace {

bool expect(bool condition, const std::string& message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}

bool play(mychess::Position& position, int fromFile, int fromRank,
          int toFile, int toRank) {
    const mychess::Square from = mychess::makeSquare(fromFile, fromRank);
    const mychess::Square to = mychess::makeSquare(toFile, toRank);
    for (const mychess::Move move : position.legalMoves()) {
        if (move.from == from && move.to == to) return position.makeMove(move);
    }
    return false;
}

} // namespace

int main() {
    bool ok = true;

    const mychess::Position start = mychess::Position::startingPosition();
    imperion::Search openingSearch;
    const imperion::SearchResult opening = openingSearch.findBestMove(start, 3);
    ok &= expect(opening.hasMove, "IMPERION finds a move in the starting position");
    ok &= expect(opening.completedDepth == 3, "IMPERION completes the requested depth");
    ok &= expect(opening.nodes > 0, "search visits nodes");
    bool openingMoveIsLegal = false;
    for (const mychess::Move move : start.legalMoves())
        if (move == opening.bestMove) openingMoveIsLegal = true;
    ok &= expect(openingMoveIsLegal, "IMPERION returns a legal opening move");
    ok &= expect(start.sideToMove() == mychess::Color::White,
                 "search does not mutate the supplied position");

    // Fool's Mate: IMPERION has mate in one with Qh4#.
    mychess::Position mateInOne = mychess::Position::startingPosition();
    ok &= expect(play(mateInOne, 5, 1, 5, 2), "play 1. f3");
    ok &= expect(play(mateInOne, 4, 6, 4, 4), "play 1... e5");
    ok &= expect(play(mateInOne, 6, 1, 6, 3), "play 2. g4");

    imperion::Search tacticalSearch;
    const imperion::SearchResult mate = tacticalSearch.findBestMove(mateInOne, 2);
    ok &= expect(mate.hasMove, "IMPERION finds a move in the mate-in-one position");
    if (mate.hasMove) {
        mychess::Position afterMate = mateInOne;
        ok &= expect(afterMate.makeMove(mate.bestMove), "mate move is accepted by the position");
        ok &= expect(afterMate.inCheck(mychess::Color::White),
                     "selected move gives check to White");
        ok &= expect(afterMate.legalMoves().empty(),
                     "selected move leaves White with no legal replies");
    }

    imperion::Search terminalSearch;
    const imperion::SearchResult terminal = terminalSearch.findBestMove(
        mate.hasMove ? [&] {
            mychess::Position finalPosition = mateInOne;
            (void)finalPosition.makeMove(mate.bestMove);
            return finalPosition;
        }() : mateInOne, 2);
    ok &= expect(!terminal.hasMove, "IMPERION reports no move in a checkmated position");

    if (!ok) return 1;
    std::cout << "IMPERION search tests passed.\n";
    return 0;
}
