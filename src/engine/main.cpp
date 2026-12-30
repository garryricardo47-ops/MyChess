#include "core/position.h"
#include "engine/search.h"

#include <charconv>
#include <iostream>
#include <string_view>

namespace {
char fileChar(mychess::Square square) { return static_cast<char>('a' + mychess::fileOf(square)); }
char rankChar(mychess::Square square) { return static_cast<char>('1' + mychess::rankOf(square)); }
}

int main(int argc, char** argv) {
    const mychess::Position position = mychess::Position::startingPosition();
    if (argc == 3 && std::string_view(argv[1]) == "--perft") {
        int depth = 0;
        const std::string_view value(argv[2]);
        const auto [ptr, error] = std::from_chars(value.data(), value.data() + value.size(), depth);
        if (error != std::errc{} || ptr != value.data() + value.size() || depth < 0 || depth > 8) {
            std::cerr << "Usage: IMPERION --perft <depth 0..8>\n";
            return 2;
        }
        std::cout << "Nodes: " << position.perft(depth) << '\n';
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--search") {
        int depth = 0;
        const std::string_view value(argv[2]);
        const auto [ptr, error] = std::from_chars(value.data(), value.data() + value.size(), depth);
        if (error != std::errc{} || ptr != value.data() + value.size() || depth < 1 || depth > 12) {
            std::cerr << "Usage: IMPERION --search <depth 1..12>\n";
            return 2;
        }
        imperion::Search search;
        const imperion::SearchResult result = search.findBestMove(position, depth);
        if (!result.hasMove) {
            std::cout << "No legal move.\n";
            return 0;
        }
        const auto move = result.bestMove;
        std::cout << "IMPERION depth " << result.completedDepth
                  << " | score " << result.scoreCp << " cp | nodes " << result.nodes << '\n'
                  << "Best move: " << fileChar(move.from) << rankChar(move.from)
                  << fileChar(move.to) << rankChar(move.to) << '\n'
                  << "PV:";
        for (int index = 0; index < result.principalVariationLength; ++index) {
            const auto pvMove = result.principalVariation[static_cast<std::size_t>(index)];
            std::cout << ' ' << fileChar(pvMove.from) << rankChar(pvMove.from)
                      << fileChar(pvMove.to) << rankChar(pvMove.to);
        }
        std::cout << '\n';
        return 0;
    }

    std::cout << "IMPERION Chess Engine v0.2.0\n"
              << "Independent alpha-beta search is available with --search <depth 1..12>.\n\n";
    std::cout << position.toAscii();
    std::cout << "Legal moves from start: " << position.legalMoves().size() << '\n';
    std::cout << "Run with --perft <depth> to benchmark move generation.\n";
    return 0;
}
