# MyChess

**MyChess** is an open-source chess engine and desktop chess application being developed from scratch in C++20.

The project has two deliberately separate parts:

- **Chess core and engine** — board representation, move generation, position evaluation, search, and the Universal Chess Interface (UCI).
- **Desktop GUI** — a custom chessboard, vector-drawn piece artwork, game controls, move history, and engine analysis.

The GUI currently uses Qt 6 Widgets and the shared chess core. The first desktop milestone is a local two-player board; engine-process/UCI integration and computer play are later milestones.

## Current status

Implemented:
- C++20 chess core using bitboards.
- Legal move generation, check detection, castling, en passant, and promotion.
- Starting-position perft tests through depth 3.
- Qt 6 desktop GUI (optional at configure time).
- Custom-drawn vector-style chess pieces; no external artwork or font dependency.
- Click-to-select, legal-move highlights, click-to-move, move history, check/checkmate/stalemate status, and new game.

Not yet implemented:
- Engine opponent and UCI process communication.
- Drag-and-drop, move animations, undo, clocks, and configurable themes.
- Promotion selection dialog (the initial GUI promotes to a queen automatically).

## Requirements

- CMake 3.20 or newer.
- A C++20 compiler: GCC 10+, Clang 12+, or MSVC 19.29+.
- Git.
- **Qt 6 Widgets** to build the desktop GUI. Without Qt 6, CMake still builds the engine and tests.

## Build on Windows (PowerShell)

Install Qt 6 with the Qt Online Installer, including Qt 6 Widgets and a kit matching your compiler (for example, MSVC 2022 64-bit). Then configure CMake with the Qt installation's CMake package path:

    cmake -S . -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\msvc2022_64"
    cmake --build build --config Release --parallel
    ctest --test-dir build -C Release --output-on-failure

Run the desktop application:

    .\build\Release\MyChess.exe

If Qt is not installed, omit CMAKE_PREFIX_PATH; CMake reports that the GUI is skipped and still builds MyChessEngine and the tests.

## Build on Linux

Install the Qt 6 development package for your distribution, then:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

Run ./build/MyChess when Qt 6 Widgets is available.

## Engine-only commands

    .\build\Release\MyChessEngine.exe --perft 3

The expected starting-position result at depth 3 is Nodes: 8902.

## Repository layout

    assets/       Asset notes
    docs/         Architecture and development documentation
    src/
      core/       Shared chess position and board logic
      engine/     Search engine and UCI executable
      gui/        Qt desktop application and custom board rendering
    tests/        Automated tests

## Development principles

1. Keep chess rules in the shared core; never duplicate them in the GUI.
2. Test move generation with perft before optimizing it.
3. Prefer clear, measurable correctness over premature optimization.
4. Keep the engine independent of the GUI and communicate through UCI.
5. Record the license and source of every third-party asset.

## Roadmap

- [x] C++20 / CMake project foundation
- [x] Bitboard position representation
- [x] Legal move generation and initial perft validation
- [x] First Qt 6 desktop board and custom vector piece artwork
- [ ] FEN parsing and broader perft validation
- [ ] Make/unmake move support
- [ ] Position evaluation and search
- [ ] UCI protocol and engine opponent
- [ ] Drag-and-drop, animations, undo, clocks, and promotion dialog

## License

MyChess is distributed under the MIT License. See LICENSE.
