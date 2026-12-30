# MyChess — IMPERION

**IMPERION** is the name of the original chess engine being developed inside the MyChess application. It is an independent C++20 engine; it does not use Stockfish to select its moves.

MyChess is an open-source chess engine and desktop chess application developed in C++20.

## Current desktop experience

The Qt 6 desktop app includes a custom 8×8 board, original Staunton-inspired vector piece artwork, legal-move highlights, click-to-move, move history, game status, and a move-explanation panel.

The visual direction takes inspiration from the clean, readable presentation of popular online chess interfaces. MyChess uses its own original piece drawings and styling rather than copying proprietary artwork.

Move explanations are currently generated from move type and immediate board events (development, pawn advance, capture, castling, promotion, and check). They are educational descriptions, not engine evaluations. Tactical and positional analysis will be added when the search engine is connected.

## Build

Requirements: CMake 3.20+, a C++20 compiler, and Qt 6 Widgets for the desktop GUI.

Windows PowerShell (replace the Qt path with the installed kit):

    cmake -S . -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\msvc2022_64"
    cmake --build build --config Release --parallel
    ctest --test-dir build -C Release --output-on-failure
    .\build\Release\MyChess.exe

Without Qt 6, CMake skips only the GUI target and still builds the engine and tests.

## Engine-only command

    .\build\Release\MyChessEngine.exe --perft 3

Expected starting-position perft depth 3: 8902 nodes.

## Project layout

    src/core/    Chess rules and position representation
    src/engine/  Engine executable and future search/UCI implementation
    src/gui/     Qt desktop interface and board rendering
    tests/       Automated tests
    docs/        Architecture and development notes

## Roadmap

- [x] C++20 project foundation and bitboard position
- [x] Legal move generation and initial perft validation
- [x] Qt desktop board and custom piece rendering
- [x] Move explanation panel with basic rule-aware descriptions
- [ ] FEN parsing and broader perft validation
- [ ] Search engine and UCI
- [ ] Engine-backed move evaluation and deeper explanations
- [ ] Drag-and-drop, animations, undo, clocks, and promotion chooser

## License

MIT. See LICENSE.
