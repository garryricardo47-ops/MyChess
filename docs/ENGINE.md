# Engine Development Plan

MyChess is an independent C++20 engine. Stockfish is a study reference and competitive benchmark, not a runtime dependency.

## Performance principles
- Keep hot-path state compact and allocation-free.
- Prefer bitboards and precomputed attacks for move generation.
- Use make/unmake with compact undo state instead of copying whole positions in search.
- Benchmark nodes per second and fixed-position search results in Release builds.
- Require perft and regression tests before accepting move-generation optimizations.
- Keep portable baseline builds; architecture-specific tuning must be optional and measured.

## Implemented foundation
- 64-bit bitboard type with compile-time knight, king, and pawn attack tables.
- Bit operations for directional shifts, population count, and least-significant-bit iteration.
- Position storage with twelve piece bitboards and cached per-color occupancy.
- Release optimization flags and optional link-time optimization.

## Roadmap
### Position and rules
- FEN parsing and serialization.
- Compact move encoding and reversible make/unmake state.
- Sliding-piece attacks, initially with a clear reference implementation and then optimized lookup tables.
- Complete legal move generation, including checks, pins, castling, en passant, and promotions.
- Perft suite and known-position regression tests.

### Search and evaluation
1. Negamax with alpha-beta pruning.
2. Iterative deepening and principal-variation search.
3. Move ordering, quiescence search, and aspiration windows.
4. Zobrist hashing and a cache-friendly transposition table.
5. Time management, node limits, and reproducible benchmarks.
6. Evaluation improvements, then assess NNUE after a reliable search engine exists.

### Protocol and application
- UCI protocol with robust command handling.
- Qt 6 desktop GUI communicating with the engine over UCI.
- Automated matches against fixed engine versions and time controls.
