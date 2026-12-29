# Desktop GUI

## First playable milestone

The Qt 6 Widgets application currently provides:
- A resizable 8×8 board with file/rank coordinates.
- Six original vector-style piece silhouettes, rendered in both colors with QPainter.
- Click-to-select and legal destination highlighting.
- Click-to-move using the shared Position::legalMoves() and Position::makeMove() APIs.
- Automatic queen promotion in this initial milestone.
- Move history, side-to-move/check status, checkmate/stalemate detection, and New Game.

No third-party piece images, fonts, or runtime assets are required.

## Build behavior

MYCHESS_BUILD_GUI defaults to ON. CMake searches quietly for Qt 6 Widgets:
- If Qt 6 is found, it builds the MyChess desktop executable.
- If Qt 6 is absent, it skips only the GUI target; engine and tests remain buildable.

On Windows, pass the Qt kit directory through CMAKE_PREFIX_PATH. The Qt kit compiler must match the compiler used by CMake.

## Current boundaries

This is a local two-player GUI. It does not yet launch MyChessEngine; UCI communication, computer play, drag-and-drop, undo, clocks, animations, and a promotion chooser are future milestones. The chess core remains the source of truth for move legality.
