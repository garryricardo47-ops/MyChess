# MyChess

**MyChess** is an open-source chess engine and desktop chess application being developed from scratch in C++20.

The project has two deliberately separate parts:

- **Chess core and engine** — board representation, move generation, position evaluation, search, and the Universal Chess Interface (UCI).
- **Desktop GUI** — a custom chessboard, piece graphics, game controls, move history, and engine analysis.

The GUI will communicate with the engine through UCI. This keeps the engine usable independently of the desktop application.

## Project status

**Current milestone: v0.1 — project foundation**

The repository currently contains:
- A C++20 CMake build.
- A small board model with the standard starting position.
- A console executable that prints the board.
- A first automated test.
- Cross-platform CI for Windows and Linux.

Chess rules, legal move generation, search, UCI, and the Qt desktop interface are planned milestones, not yet implemented.

## Requirements

- CMake 3.20 or newer.
- A C++20 compiler: GCC 10+, Clang 12+, or MSVC 19.29+.
- Git.

## Build

From the repository root:

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Run the executable on Windows with a multi-configuration generator:

```powershell
.\build\Release\MyChessEngine.exe
```

With a single-configuration generator:

```powershell
.\build\MyChessEngine.exe
```

On Linux or macOS:

```bash
./build/MyChessEngine
```

## Repository layout

```text
assets/       GUI artwork and asset licensing notes
docs/         Architecture and development documentation
src/
  core/       Shared chess position and board logic
  engine/     Search engine and UCI executable
  gui/        Desktop application (planned)
tests/        Automated tests
```

## Development principles

1. Keep chess rules in the shared core; never duplicate them in the GUI.
2. Test move generation with perft before optimizing it.
3. Prefer clear, measurable correctness over premature optimization.
4. Keep the engine independent of the GUI and communicate through UCI.
5. Record the license and source of every third-party asset.

## Roadmap

- [x] C++20 / CMake project foundation
- [x] Initial board representation and starting position
- [x] Basic automated test and CI
- [ ] Bitboard representation
- [ ] Complete legal move generation
- [ ] Perft validation
- [ ] Position evaluation
- [ ] Search: negamax, alpha-beta, iterative deepening
- [ ] Transposition table and move ordering
- [ ] UCI protocol
- [ ] Qt 6 desktop GUI
- [ ] Licensed chess-piece artwork and board themes

## License

MyChess is distributed under the MIT License. See [LICENSE](LICENSE).
