# MyChess — IMPERION

**IMPERION** is the independent chess engine being developed inside MyChess. It is written in C++20 and selects its own moves; Stockfish is not used for move selection.

## Current desktop experience

The Qt 6 desktop app includes a custom 8×8 board, original Staunton-inspired vector piece artwork, legal-move highlights, click-to-move, move history, game status, and a move-explanation panel.

The visual direction takes inspiration from the clean, readable presentation of popular online chess interfaces. MyChess uses its own original piece drawings and styling rather than copying proprietary artwork.

The move-explanation panel gives immediate board-event context. After a game, **Review game** defaults to Mite Lite Review (~115 KB) and offers optional Stockfish 19 Deep Review and creates a move-by-move report with Brilliant, Great, Tricky, Best, Excellent, Good, Book, Inaccuracy, Mistake, Miss, and Blunder labels. The report includes the best alternative, evaluation change, estimated expected-points loss, and a per-side precision summary.

## IMPERION engine status

The engine now includes:
- Iterative deepening with negamax and alpha-beta pruning.
- A Zobrist-hashed transposition table with exact/lower/upper bounds.
- Quiescence search that resolves checks and tactical captures beyond the nominal depth.
- Move ordering using transposition-table moves, MVV-LVA-style capture scores, promotions, killer moves, and history heuristics.
- Material, bishop-pair, pawn-structure, passed-pawn, rook-file, and piece-square evaluation.
- A principal variation and node counter for search inspection.
- A Game Review analyzer that accepts an independent UCI search provider; the Windows desktop app uses Mite for Lite Review and optional Stockfish 19 for Deep Review.
- Expected-points-based move categories following Chess.com's published cutoffs, with special rules for Brilliant, Great, Tricky, and Miss.
- SAN move notation and opening-theory recognition using the CC0 Lichess chess-openings dataset.

This is an early search engine, not a claim of grandmaster strength. This remains an early search engine, not a claim of grandmaster strength. Game Review's expected-points conversion is a documented logistic approximation: Chess.com's rating-dependent conversion and CAPS2 accuracy formula are not fully public, so the report is inspired by Chess.com Game Review rather than numerically identical. Search time controls, deeper endgame and king-safety evaluation, and a larger tactical test suite remain future work.

Run a search from the initial position:

    .\\build\\Release\\MyChessEngine.exe --search 4

The output includes the selected move, score in centipawns, completed depth, searched nodes, and principal variation. You can test any supported position using its six-field FEN string:

    .\\build\\Release\\MyChessEngine.exe --search 5 --fen "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
    .\\build\\Release\\MyChessEngine.exe --perft 3 --fen "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"

The Qt app can also play Black: enable **Play against IMPERION** in the side panel. Search runs off the UI thread, and the selected move is checked against the current legal move list before it is played. Mite and Stockfish 19 are analysis-only; neither chooses moves for the IMPERION opponent.

## Build

Requirements: CMake 3.20+, a C++20 compiler, and Qt 6 Widgets for the desktop GUI.

Windows PowerShell (replace the Qt path with the installed kit):

    cmake -S . -B build -DCMAKE_PREFIX_PATH="C:\\Qt\\6.x.x\\msvc2022_64"
    cmake --build build --config Release --parallel
    ctest --test-dir build -C Release --output-on-failure
    .\\build\\Release\\MyChess.exe

Without Qt 6, CMake skips only the GUI target and still builds the engine and tests.

## Engine benchmark

    .\\build\\Release\\MyChessEngine.exe --perft 3

Expected starting-position perft depth 3: 8902 nodes.

## Project layout

    src/core/    Chess rules and position representation
    src/engine/  IMPERION search, engine-independent game review, and engine executable
    src/gui/     Qt desktop interface, generic UCI adapter for Mite/Stockfish, and board rendering
    tests/       Automated tests

## Roadmap

- [x] C++20 project foundation and bitboard position
- [x] Legal move generation and initial perft validation
- [x] Qt desktop board and custom piece rendering
- [x] IMPERION alpha-beta search foundation
- [x] FEN parsing and standard perft regression positions
- [x] Transposition table, quiescence, and first positional evaluation
- [x] IMPERION integration as a GUI opponent (initial depth-limited mode)
- [ ] UCI protocol and arbitrary-position input
- [x] Engine-backed move review and move classifications
- [x] Mite UCI adapter for default Lite Review; Mite is bundled with the main Windows download
- [x] Optional Stockfish 19 UCI adapter for Deep Review; IMPERION remains the playing engine
- [x] Optional Stockfish download package to keep the main Windows download smaller
- [x] Opening-theory recognition using a CC0 opening-name database
- [ ] Interactive retry mode and evaluation graph
- [ ] Engine-backed deeper tactical explanations
- [ ] Clocks, undo, and promotion chooser

## License

MIT. See LICENSE.
