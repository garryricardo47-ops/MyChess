# Windows downloads: MyChess + Stockfish 19

The Windows build is intentionally split into two downloads so users who only
want to play chess do not have to download the separate analysis engine.

## 1. Main application

Download the GitHub Actions artifact named **MyChess-Windows-x64** and extract
it into a folder, for example MyChess/. Run MyChess.exe from that folder.

## 2. Optional Game Review engine

For Stockfish-powered Game Review, also download the artifact named
**MyChess-Stockfish19-Windows-x64**. Extract it into the same MyChess/ folder.
The final layout should look like this:

```
MyChess/
  MyChess.exe
  Qt6Core.dll
  Qt6Gui.dll
  Qt6Widgets.dll
  ...
  stockfish/
    stockfish.exe
    COPYING.txt
    NOTICE.txt
```

The first time you choose Review game, MyChess checks this location and starts
Stockfish 19 automatically. If you put the executable somewhere else, the app
offers a file picker and remembers your selection.

## Engine responsibilities

- **Stockfish 19** analyzes completed games and supplies the best-move search
  and position evaluations used by Game Review.
- **IMPERION** remains MyChess's own playing engine. The Play against IMPERION
  option continues to use IMPERION, not Stockfish.

## Licensing and provenance

Stockfish is distributed under GPL-3.0. The separate engine artifact includes
the corresponding license and a notice linking to the exact upstream source
release. The Stockfish executable is downloaded from the official
official-stockfish/Stockfish sf_19 release and its SHA-256 is verified in CI.
