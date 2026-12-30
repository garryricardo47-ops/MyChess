# Game Review research and attribution

MyChess's Game Review categories are based on public references, while Stockfish 19 supplies
the following public references:

1. Chess.com Help Center — "How are moves classified? What is a 'blunder' or
   'brilliant,' etc.?"
   https://support.chess.com/en/articles/8572705-how-are-moves-classified-what-is-a-blunder-or-brilliant-etc

   The published Expected Points loss bands are: Best 0.00; Excellent
   0.00–0.02; Good 0.02–0.05; Inaccuracy 0.05–0.10; Mistake 0.10–0.20;
   Blunder 0.20–1.00. The page also describes the special criteria for
   Brilliant, Great, Tricky, and Miss.

2. Chess.com Help Center — "How does Game Review work?"
   https://support.chess.com/en/articles/8584089-how-does-game-review-work

   Reference for Game Review concepts such as per-move classifications,
   accuracy, key moments, best-move alternatives, and review navigation.

3. Chess.com Help Center — "How is accuracy in Analysis determined?"
   https://support.chess.com/en/articles/8708970-how-is-accuracy-in-analysis-determined

   Reference for CAPS2 and the distinction between the current accuracy
   system and the original CAPS scoring.

4. Lichess — chess-openings
   https://github.com/lichess-org/chess-openings

   CC0 dataset of ECO codes, opening names, and PGN move sequences. IMPERION
   uses this source only for recognizing book-line prefixes and naming
   openings. It is not used to choose engine moves.

## Deliberate differences from Chess.com

Chess.com's Expected Points mapping depends on player rating and its
implementation is not fully specified publicly. Chess.com's current CAPS2
accuracy mathematics is also not fully published. MyChess therefore converts Stockfish 19 centipawn scores with a transparent
logistic approximation and calculates a per-side precision score from the
estimated expected-points losses. The published classification thresholds are retained, but the numerical
labels and precision values should not be expected to match Chess.com exactly.

The special-move rules in this first version are intentionally conservative
heuristics. For example, Brilliant requires a near-best move and a principal
variation in which the opponent captures the moved non-pawn piece. Tricky
looks for a new check or a newly created attack on multiple valuable pieces.
These are useful first-pass detectors, not a reproduction of Chess.com's
private classifier.


5. Stockfish 19 — official source and release
   https://github.com/official-stockfish/Stockfish/tree/sf_19

   Stockfish 19 is the UCI engine used by the Windows desktop Game Review
   feature. The binary is downloaded from the official sf_19 release and
   distributed as a separate optional artifact. It is not used to choose moves
   for the IMPERION playing opponent. Stockfish is GPL-3.0; its corresponding
   license is included with the optional engine package, and the exact upstream
   source tag is linked in the package notice.


5. Mite — compact UCI review engine
   https://github.com/v3ravani/mite-chess-engine
   https://www.virajravani.in/mite

   Mite is the default Lite Review engine. Its upstream project describes a
   compact C99 UCI engine and publishes a Windows executable of approximately
   115 KB under the MIT License. The project's estimated playing strength is
   experimental rather than a certified rating-list result. The UCI client
   sends only commands supported by Mite and does not attempt Stockfish-only
   configuration options.
