# Windows downloads: MyChess, Mite Lite Review, and Stockfish 19 Deep Review

The main MyChess application includes Mite, a compact UCI engine of roughly
115 KiB, for default Lite Review. Stockfish 19 remains optional for Deep Review.

## 1. Main application (Mite included)

Download the GitHub Actions artifact named **MyChess-Windows-x64** and extract
it into a folder, for example MyChess/. Run MyChess.exe from that folder.

The main download contains this engine layout:

```
MyChess/
  MyChess.exe
  Qt6Core.dll
  Qt6Gui.dll
  Qt6Widgets.dll
  ...
  mite/
    Mite.exe
    LICENSE.txt
    NOTICE.txt
```

Choose **Lite Review — Mite (~115 KB)** in the app. Mite is found automatically
in the mite/ folder. No second download is needed.

## 2. Optional Deep Review engine

For Stockfish-powered Deep Review, also download the artifact named
**MyChess-Stockfish19-Windows-x64**. Extract it into the same MyChess/ folder.
The final layout should include:

```
MyChess/
  MyChess.exe
  mite/
    Mite.exe
  stockfish/
    stockfish.exe
    COPYING.txt
    NOTICE.txt
```

Choose **Deep Review — Stockfish 19** in the app. If Stockfish is somewhere
else, the app lets you locate the executable and remembers its path.

## Engine responsibilities

- **Mite** is the default compact engine for Lite Review.
- **Stockfish 19** is an optional, stronger engine for Deep Review.
- **IMPERION** remains MyChess's own playing engine. The Play against IMPERION
  option continues to use IMPERION, not either review engine.

## Licensing and provenance

Mite is distributed under the MIT License. Its original license and author
notice are included beside the executable. Stockfish is distributed under
GPL-3.0; its optional artifact includes the corresponding license and source
reference.
