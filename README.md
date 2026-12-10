# ChessLab

A C++ desktop chess analysis and engine match application supporting Standard
Chess and Chess960.

## Project status

**Early foundation stage.** The repository currently contains the initial Qt
application shell and architecture notes. Chess rules, UCI engine integration,
engine matches and analysis workflows are not implemented yet.

## Planned direction

- C++20
- Qt 6 Widgets
- CMake
- Ninja (recommended generator)
- UCI-compatible external chess engines
- Standard Chess and Chess960 support

See [docs/architecture.md](docs/architecture.md) for the proposed subsystem
boundaries and implementation sequence.

## Build requirements

- A C++20-capable compiler
- CMake 3.21 or newer
- Qt 6.2 or newer, including the Qt Widgets module
- A build tool such as Ninja

Use a compiler toolchain compatible with the Qt build installed on your system.

## Configure and build

From the repository root, configure the project with CMake. Set
`CMAKE_PREFIX_PATH` to the Qt installation prefix if Qt is not discoverable
automatically.

Example with Ninja:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="<path-to-Qt-installation>"
cmake --build build
```

Run the resulting `chesslab` executable from the build directory.

## Current limitations

This is a project skeleton, not a playable chess application. The welcome
window is only a placeholder while the core architecture is developed.
