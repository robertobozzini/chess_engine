# Chess Engine

A chess game and engine written from scratch in **C++** with [raylib](https://www.raylib.com/): bitboard move generation, alpha-beta search, a live evaluation bar and a bot to play against.

![Screenshot of a game against the bot](Assets/images/screenshot.png)

## Features

- Play against a friend, against the bot, or watch the bot play itself
- Play as White or Black
- Adjustable search depth for the bot
- Live evaluation bar
- Legal move hints, check highlight, arrows and square marking
- Take back, rematch, move sounds
- Castling, en passant, promotion with piece choice
- Checkmate, stalemate, threefold repetition and insufficient material

## Under the hood

**Board and move generation**
- Bitboard position representation
- Fully legal move generation, using check and pin masks
- Move counts (perft) match the reference values on four standard test positions

**Search**
- Minimax with alpha-beta pruning
- Transposition table (64 MB) with Zobrist hashing
- Quiescence search on captures and check extensions
- Move ordering: stored best move, captures (most valuable victim first), promotions, castling, positional gain
- Runs on a separate thread, so the interface stays responsive

**Evaluation**
- Material and piece-square tables, blended between middlegame and endgame
- Mobility, doubled pawns, piece development
- Endgame heuristic that drives the losing king to the edge

## Build and run

### Requirements

- [CMake](https://cmake.org/) 3.16 or newer
- A C++20 compiler
- Git, and an internet connection for the first build

[raylib](https://www.raylib.com/) 5.5 is downloaded and built automatically by CMake, so you don't need to install it.

**Windows:** [Visual Studio 2022](https://visualstudio.microsoft.com/) with the "Desktop development with C++" workload, plus [Git](https://git-scm.com/).

**macOS:**
```bash
xcode-select --install
brew install cmake
```

**Ubuntu / Debian:**
```bash
sudo apt install build-essential git cmake libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
```

**Fedora:**
```bash
sudo dnf install gcc-c++ make git cmake alsa-lib-devel mesa-libGL-devel libX11-devel libXrandr-devel libXi-devel libXcursor-devel libXinerama-devel libatomic
```

**Arch:**
```bash
sudo pacman -S base-devel git cmake alsa-lib mesa libx11 libxrandr libxi libxcursor libxinerama
```

### Build

```bash
git clone https://github.com/robertobozzini/chess_engine.git
cd chess_engine
cmake -S . -B build
cmake --build build --config Release
```

The executable is created in the project root: run `./chess` (Linux, macOS) or `.\chess.exe` (Windows). It loads `Assets/` from its own folder, so keep the two together.

## Controls

| Input | Action |
|---|---|
| Left drag | Move a piece |
| Right click | Mark a square |
| Right drag | Draw an arrow |
| `Esc` | Back to the menu |

Audio is off by default. Turn it on in the settings screen.

## Project layout

| Path | Content |
|---|---|
| `src/board.*`, `src/pieces.*` | Position, moves, move generation |
| `src/search.*`, `src/evaluation.*` | Engine |
| `src/*menu*`, `src/buttons*`, `src/board_features.*`, `src/audio.*` | Interface and sound |
| `Assets/` | Images, fonts, sounds |
| `CMakeLists.txt` | Build configuration |

## Status

Work in progress. I am refactoring an earlier, class-based version (branch [`old`](https://github.com/robertobozzini/chess_engine/tree/old)) to improve performance and software architecture.

Next steps:
- Cleaner split between engine and interface
- Passed pawn evaluation
- Null move pruning and late move reductions
- Opening book
- 50-move rule

## Credits and license

Third-party assets are listed in [CREDITS.md](CREDITS.md). The project is released under the [GPL-2.0 license](LICENSE).

Author: **Roberto Bozzini**