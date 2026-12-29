# MyChess Architecture

## Design goals

- Keep chess rules and position state independent of presentation.
- Keep the search engine independent of the desktop GUI.
- Make correctness testable before performance optimization.
- Use portable C++20 and CMake.

## Planned runtime components

```text
MyChess desktop application (Qt 6)
        |
        | UCI process communication
        v
MyChessEngine executable
        |
        v
Shared chess core
  - Position and board state
  - Move representation
  - Legal move generation
  - FEN parsing and serialization
```

The GUI is a client of the engine, not the owner of chess rules. It may handle selection, dragging, animation, and display, but the core must validate every move and remain the source of truth for game state.

## Current implementation

The v0.1 foundation intentionally uses a simple 64-square character array. It is easy to inspect and test. This is a stepping stone, not a commitment to use this representation in the final optimized engine.

The next core milestone will introduce bitboards and a well-defined position type. Existing behavior will be covered by tests during that transition.

## Planned engine pipeline

1. Parse a position (initial position or FEN).
2. Generate legal moves.
3. Search candidate moves.
4. Evaluate leaf positions.
5. Return the best move and search information through UCI.

## GUI plan

The desktop interface is planned with Qt 6 Widgets. The GUI will launch the engine as a separate process and communicate using UCI over standard input/output. Search must not block the GUI event loop.
