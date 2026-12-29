# Engine Development Plan

This document describes intended milestones. It does not claim that planned features already exist.

## Board and position

- Move from the initial simple board model to 64-bit bitboards.
- Represent side to move, castling rights, en-passant square, and move counters.
- Support FEN input and output.
- Use compact, explicit move encoding.

## Move generation

Implement pseudo-legal generation followed by legality filtering, or a proven direct legal-generation approach. Cover pawn pushes and captures, knight/bishop/rook/queen/king moves, check and pins, castling, en passant, and promotions.

Use perft and targeted regression positions to validate the implementation.

## Search

Planned progression:
1. Negamax / minimax baseline
2. Alpha-beta pruning
3. Iterative deepening
4. Move ordering
5. Quiescence search
6. Transposition table with Zobrist hashing
7. Time and node limits

## Evaluation

Start with transparent handcrafted evaluation: material, piece-square terms, mobility, pawn structure, and king safety. Consider NNUE only after a reliable search engine exists.

## UCI

Implement the UCI protocol as a separate engine interface. The GUI will send commands such as `uci`, `isready`, `position`, and `go`, and the engine will return `bestmove` and search information.
