# ChessApp (Modern C++20 & SFML)

A complete object-oriented chess application built from scratch in C++20 with an SFML 2.6 graphical user interface, full official chess rules, local two-player mode, and a Minimax + Alpha-Beta pruning AI opponent.

## Features

- **Full Official Chess Rules**: Legal move generation, check, checkmate, stalemate, castling (kingside & queenside), en passant, pawn promotion dialog (`Q`/`R`/`B`/`N`), 50-move rule, and insufficient material detection.
- **Game Modes**:
  - **Single-Player vs AI**: Three difficulty levels (**Easy**, **Medium**, **Hard**) powered by Minimax with Alpha-Beta pruning, MVV-LVA move ordering, and piece-square positional tables. Also supports playing as White or Black.
  - **Local Multiplayer**: Two-player pass-and-play mode.
- **Interactive SFML GUI**:
  - Click-to-move and smooth drag-and-drop piece interaction.
  - Legal move highlights (dots for quiet moves, rings for captures), last-move highlights, selected square, and red check indicator.
  - Per-player countdown timers (`1`, `3`, `5`, `10`, `15`, `30` minutes, or untimed).
  - Algebraic move history panel.
  - Main menu, settings screen, and game-over screen.
  - Sidebar buttons and keyboard shortcuts for **Undo** (`Ctrl+Z`), **Restart** (`R`), **Save** (`Ctrl+S`), **Load** (`Ctrl+L`), and **Main Menu** (`Esc`).

## Project Architecture

```text
ChessApp/
├── CMakeLists.txt              # Root CMake build configuration (core lib, GUI app, DLL copying, tests)
├── README.md                   # Project documentation
├── include/                    # Public headers
│   ├── Piece.h                 # PieceType, Color, Piece value & FEN-char helpers
│   ├── Move.h                  # Position, MoveType, Move algebraic notation & serialization
│   ├── Board.h                 # 8x8 board state, makeMove/unmakeMove, en passant & clock state
│   ├── GameLogic.h             # Move generation, attack detection, check/checkmate/stalemate/draw rules
│   ├── Player.h                # Player metadata (name, color, human/AI flag)
│   ├── AIPlayer.h              # Minimax + Alpha-Beta AI with 3 difficulty levels
│   ├── ChessTimer.h            # Per-player countdown clock
│   ├── GameState.h             # Move history, undo stack, and save/load file persistence
│   ├── Renderer.h              # SFML board, piece, highlight, timer, and move-history rendering
│   ├── Menu.h                  # Main menu, settings, and game-over screens
│   ├── GUI.h                   # In-game controller (input, drag-and-drop, promotion, AI turn)
│   └── App.h                   # Top-level SFML window and main loop
├── src/                        # Implementation files (.cpp)
└── tests/                      # Automated unit tests (CTest + lightweight test framework)
    ├── CMakeLists.txt
    ├── test_framework.h
    ├── test_main.cpp
    ├── test_board.cpp
    ├── test_moves.cpp
    ├── test_gamelogic.cpp
    └── test_ai.cpp
```

### Separation of Responsibilities

- **`chess_core` static library** (`Board`, `GameLogic`, `Player`, `AIPlayer`, `ChessTimer`, `GameState`): Pure C++20 chess engine with zero dependency on SFML, allowing fast headless unit testing.
- **`ChessApp` executable** (`App`, `Menu`, `GUI`, `Renderer`, `main`): SFML 2.6 presentation and input layer built on top of `chess_core`.

## Prerequisites (Windows / CLion)

- **Compiler**: MinGW-w64 / MSYS2 UCRT64 GCC 13+ (or MSVC with C++20 support).
- **Build System**: CMake 3.20+ and Ninja (or MinGW Makefiles).
- **Graphics Library**: SFML 2.6 (installed in `C:/msys64/ucrt64`, automatically detected by `CMakeLists.txt`).
- **Font**: Uses Windows system fonts (`C:/Windows/Fonts/arial.ttf`, `segoeui.ttf`, or `tahoma.ttf`) or `assets/fonts/arial.ttf`.

## Building & Running

### From CLion on Windows

1. Open the `ChessApp` folder as a CMake project in CLion (**File -> Open -> `ChessApp/CMakeLists.txt`**).
2. In **Settings -> Build, Execution, Deployment -> Toolchains**, select your **MinGW (MSYS2 UCRT64)** toolchain (`C:\msys64\ucrt64`).
3. Select the `ChessApp` run configuration and click **Run** (or select `chess_tests` / All CTest to run the test suite).

### From PowerShell

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
cd ChessApp
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Run the game (required SFML and MinGW runtime DLLs are automatically copied into `build/`):

```powershell
.\build\ChessApp.exe
```

Run the automated test suite:

```powershell
ctest --test-dir build --output-on-failure
# or directly:
.\build\tests\chess_tests.exe
```

## Controls & Shortcuts

| Action | Mouse / Shortcut |
| --- | --- |
| Move piece | Drag & drop or click source square then destination square |
| Undo move | **Undo** button or `Ctrl + Z` |
| Restart game | **Restart** button or `R` |
| Save game (`savegame.chess`) | **Save** button or `Ctrl + S` |
| Load game (`savegame.chess`) | **Load** button or `Ctrl + L` |
| Return to Main Menu | **Main Menu** button or `Esc` |
