# MyChess — IMPERION

**IMPERION** is the independent chess engine being developed inside MyChess. It is written in C++20 and selects its own moves; Stockfish is not used for move selection.

## Current desktop experience

The Qt 6 desktop app includes a custom 8×8 board, original Staunton-inspired vector piece artwork, legal-move highlights, click-to-move, move history, game status, and a move-explanation panel.

The visual direction takes inspiration from the clean, readable presentation of popular online chess interfaces. MyChess uses its own original piece drawings and styling rather than copying proprietary artwork.

Move explanations are currently generated from move type and immediate board events. They are educational descriptions, not engine evaluations.

## IMPERION engine status

The engine now includes:
- Iterative deepening with negamax and alpha-beta pruning.
- A Zobrist-hashed transposition table with exact/lower/upper bounds.
- Quiescence search that resolves checks and tactical captures beyond the nominal depth.
- Move ordering using transposition-table moves, MVV-LVA-style capture scores, promotions, killer moves, and history heuristics.
- Material, bishop-pair, pawn-structure, passed-pawn, rook-file, and piece-square evaluation.
- A principal variation and node counter for search inspection.

This is an early search engine, not a claim of grandmaster strength. Transposition tables, quiescence search, stronger evaluation, time management, UCI, and extensive tactical testing remain future work.

Run a search from the initial position:

    .\\build\\Release\\MyChessEngine.exe --search 4

The output includes the selected move, score in centipawns, completed depth, and searched nodes. This initial CLI searches the standard starting position; position input and GUI integration are not implemented yet.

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
    src/engine/  IMPERION search and engine executable
    src/gui/     Qt desktop interface and board rendering
    tests/       Automated tests

## Roadmap

- [x] C++20 project foundation and bitboard position
- [x] Legal move generation and initial perft validation
- [x] Qt desktop board and custom piece rendering
- [x] IMPERION alpha-beta search foundation
- [ ] FEN parsing and broader perft validation
- [ ] Transposition table, quiescence, and stronger evaluation
- [ ] UCI protocol and GUI engine integration
- [ ] Engine-backed move evaluation and deeper explanations
- [ ] Clocks, undo, and promotion chooser

## License

MIT. See LICENSE.
