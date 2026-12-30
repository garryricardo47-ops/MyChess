#include "core/position.h"
#include "engine/search.h"

#include <charconv>
#include <iostream>
#include <string_view>

namespace {
char fileChar(mychess::Square square) {
    return static_cast<char>('a' + mychess::fileOf(square));
}
char rankChar(mychess::Square square) {
    return static_cast<char>('1' + mychess::rankOf(square));
}
bool parseDepth(std::string_view text, int& depth) {
    const auto [ptr, error] = std::from_chars(text.data(), text.data() + text.size(), depth);
    return error == std::errc{} && ptr == text.data() + text.size();
}
void printUsage() {
    std::cerr << "IMPERION usage:\n"
              << "  MyChessEngine --search <depth 1..12> [--fen \"<FEN>\"]\n"
              << "  MyChessEngine --perft <depth 0..8> [--fen \"<FEN>\"]\n";
}
}

int main(int argc, char** argv) {
    if (argc != 3 && argc != 5) {
        printUsage();
        return 2;
    }

    const std::string_view command(argv[1]);
    const bool perftMode = command == "--perft";
    const bool searchMode = command == "--search";
    if (!perftMode && !searchMode) {
        printUsage();
        return 2;
    }

    int depth = 0;
    if (!parseDepth(argv[2], depth) ||
        (perftMode && (depth < 0 || depth > 8)) ||
        (searchMode && (depth < 1 || depth > 12))) {
        printUsage();
        return 2;
    }

    mychess::Position position = mychess::Position::startingPosition();
    if (argc == 5) {
        if (std::string_view(argv[3]) != "--fen") {
            printUsage();
            return 2;
        }
        const auto loaded = mychess::Position::fromFen(argv[4]);
        if (!loaded) {
            std::cerr << "Invalid FEN position. Please check all six FEN fields.\n";
            return 2;
        }
        position = *loaded;
    }

    if (perftMode) {
        std::cout << "Nodes: " << position.perft(depth) << '\n';
        return 0;
    }

    imperion::Search search;
    const imperion::SearchResult result = search.findBestMove(position, depth);
    if (!result.hasMove) {
        std::cout << (position.inCheck(position.sideToMove())
            ? "Checkmate: no legal move.\n"
            : "Draw or stalemate: no legal move.\n");
        return 0;
    }

    const mychess::Move move = result.bestMove;
    std::cout << "IMPERION depth " << result.completedDepth
              << " | score " << result.scoreCp << " cp | nodes " << result.nodes << '\n'
              << "Best move: " << fileChar(move.from) << rankChar(move.from)
              << fileChar(move.to) << rankChar(move.to);
    constexpr char promotionSymbols[] = {'q', 'n', 'b', 'r', 'q', 'k'};
    if (move.isPromotion)
        std::cout << promotionSymbols[static_cast<std::size_t>(move.promotion)];
    std::cout << "\nPV:";

    for (int index = 0; index < result.principalVariationLength; ++index) {
        const mychess::Move pvMove = result.principalVariation[static_cast<std::size_t>(index)];
        std::cout << ' ' << fileChar(pvMove.from) << rankChar(pvMove.from)
                  << fileChar(pvMove.to) << rankChar(pvMove.to);
        if (pvMove.isPromotion)
            std::cout << promotionSymbols[static_cast<std::size_t>(pvMove.promotion)];
    }
    std::cout << '\n';
    return 0;
}
