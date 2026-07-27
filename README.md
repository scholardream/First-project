# Just a Chess Game

A cross-platform chess game with a Lichess-inspired UI, built with C++ and SFML. Play against an AI powered by Stockfish (or a random-move fallback).

## Features

- Graphical chess board with Lichess-style colors
- Full legal move generation (including castling, en passant, promotion)
- Play as White against the computer
- Stockfish UCI engine integration (falls back to random moves if unavailable)
- Checkmate / stalemate detection
- Press **R** to restart

## Requirements

- C++17 compiler (MSVC, GCC, Clang)
- [CMake](https://cmake.org/) 3.16+
- [SFML](https://www.sfml-dev.org/) 2.5+
- [Stockfish](https://stockfishchess.org/) (optional, for strong AI)

## Build

### Windows (with vcpkg)

```bash
vcpkg install sfml:x64-windows
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="C:/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

### Linux

```bash
sudo apt-get install libsfml-dev cmake g++
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### macOS

```bash
brew install sfml cmake
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Run

```bash
./build/bin/JustAChessGame
```

Make sure `stockfish` is in your PATH if you want strong AI. Otherwise the engine will fall back to random legal moves.

## Project Structure

```
src/
  main.cpp          -- Entry point
  Game.hpp/cpp      -- Main game loop, event handling
  Board.hpp/cpp     -- Board state, FEN, attack detection
  MoveValidator.hpp/cpp -- Legal move generation
  UCIEngine.hpp/cpp -- Stockfish communication
  BoardRenderer.hpp/cpp -- SFML rendering (Lichess style)
```

## License

MIT
