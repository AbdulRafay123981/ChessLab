# ChessLab

A C++ desktop chess analysis and engine match application supporting Standard
Chess and Chess960.

## Project status

**Early development.** The Qt application shell and chess rules layer are in
place. The UCI foundation can launch external engines, negotiate the UCI
handshake, discover engine options, send position/search commands and parse
search information and best moves.

## Planned direction

- C++20
- Qt 6 Widgets and Core
- CMake
- Ninja (recommended generator)
- UCI-compatible external chess engines
- Standard Chess and Chess960 support

See [docs/architecture.md](docs/architecture.md) for subsystem boundaries and
dependency decisions.

## Build requirements

- A C++20-capable compiler
- CMake 3.21 or newer
- Qt 6.2 or newer, including Widgets and Core
- A build tool such as Ninja

Use a compiler toolchain compatible with the Qt build installed on your system.

## Configure, build and test

From the repository root, configure the project with CMake. Set
`CMAKE_PREFIX_PATH` to the Qt installation prefix if Qt is not discoverable
automatically.

Example with Ninja:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="<path-to-Qt-installation>"
cmake --build build
ctest --test-dir build --output-on-failure
```

Run the resulting `chesslab.exe` from the build directory on Windows.

## Chess rules dependency

ChessLab vendors [Disservin/chess-library](https://github.com/Disservin/chess-library)
version 0.9.12 under its MIT license. The exact upstream commit and license are
recorded in [third_party/chess-library](third_party/chess-library/README.md).

## Current limitations

The application window is still a placeholder. The UCI process and protocol
foundation is implemented, but engine selection UI, clock management,
engine-vs-engine match orchestration, interactive board UI, PGN workflows and
manual analysis are not implemented yet.
