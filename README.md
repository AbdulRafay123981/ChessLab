# ChessLab

A C++ desktop chess analysis and engine match application supporting Standard
Chess and Chess960.

## Project status

**Early development.** The chess rules, UCI process layer, match clock,
engine-match controller, initial match interface and automated tests are in
place. The current interface includes a dark theme, the classic Cburnett chess pieces,
board coordinates, match clocks, engine telemetry and a move list.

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
- Qt 6.2 or newer, including Widgets, Core and Svg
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

The first engine-match interface is in place, but it is still an early
iteration. Chess960 selection, configurable engine options, pause/resume,
interactive board moves, PGN import/export and the separate manual-analysis
workspace remain future work. The visual layout and piece artwork will be
refined based on testing on Windows.


### Third-party artwork

ChessLab includes the Cburnett chess piece set by Colin M. L. Burnett, used under the BSD 3-Clause license. The artwork source and full notice are included in `assets/pieces/cburnett/LICENSE.txt`.
