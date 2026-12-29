# MyChess Architecture

## Design goals
- Keep chess rules and position state independent of presentation.
- Keep the search engine independent of the desktop GUI.
- Make correctness testable before performance optimization.
- Use portable C++20 and CMake.
- Keep hot-path data compact and avoid dynamic allocation during search.

## Planned runtime components
```text
MyChess desktop application (Qt 6)
        |
        | UCI process communication
        v
MyChessEngine executable
        |
        v
Chess core
  - Bitboard position state
  - Compact move representation
  - Attack generation and legal move generation
  - FEN parsing and serialization
  - Search and evaluation
```

The GUI is a client of the engine, not the owner of chess rules. It may handle selection, dragging, animation, and display, but the core must validate every move and remain the source of truth for game state.

## Current implementation
The original v0.1 character-array board remains temporarily for the console demonstration and compatibility test. The engine-oriented Position now stores twelve piece bitboards and cached occupancy bitboards. bitboard.h provides compile-time leaper attack tables and low-level bit operations.

## Performance policy
Correctness gates every optimization. Use perft for move-generation validation, fixed-position benchmarks for search comparisons, and Release builds for all performance measurements. Avoid non-portable CPU flags by default.

## GUI plan
The desktop interface is planned with Qt 6 Widgets. The GUI will launch the engine as a separate process and communicate using UCI over standard input/output. Search must not block the GUI event loop.
