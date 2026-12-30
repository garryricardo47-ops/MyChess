# Engine Development Plan

MyChess is an independent C++20 chess engine. Stockfish is a study reference and competitive benchmark, not a runtime dependency.

## Implemented core
- Twelve piece bitboards and cached occupancy per side.
- Compile-time knight, king, and pawn attack tables.
- IMPERION iterative-deepening negamax search with alpha-beta pruning.
- Zobrist hashing and a transposition table.
- Quiescence search, tactical move ordering, killer/history heuristics, and a first positional evaluation.
- Bit operations for population count and least-significant-bit iteration.
- Pseudo-legal move generation for pawns, leapers, sliders, promotions, en passant, and castling.
- Legal filtering by applying each candidate to a copied position and checking king safety.
- Recursive perft and start-position regression checks at depths 1–3.
- Release optimization and optional link-time optimization.

## Performance principles
- Keep hot-path state compact and use fixed-capacity move lists.
- Benchmark only Release builds and compare identical positions/depths.
- Require perft and regression tests before accepting move-generation optimizations.
- Keep portable baseline builds; architecture-specific tuning must be optional and measured.

## Next milestones
1. Add FEN parsing and a broad standard perft suite, including castling, en passant, pins, and promotions.
2. Replace copy-per-candidate legality filtering with efficient make/unmake and compact undo state.
3. Optimize sliding attacks with verified occupancy-indexed lookup tables.
4. Add FEN and UCI support so the engine can communicate with external chess interfaces.
5. Improve evaluation and search with measured benchmarks and tactical test suites.
6. Implement make/unmake, repetition handling, and fifty-move draw rules.
7. Assess NNUE only after the search is reliable, then benchmark against pinned Stockfish versions using reproducible time controls.
