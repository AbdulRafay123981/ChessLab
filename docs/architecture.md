# ChessLab Architecture

## Project direction

ChessLab is a C++ desktop application for chess analysis and engine matches. It
will support Standard Chess and Chess960, with UCI-compatible engines supplied
by the user.

The architecture keeps chess rules, engine communication, match timing,
persistence and the graphical interface separate. This is especially important
because millisecond-level engine matches must not depend on UI refresh timing.

## Chess rules dependency

ChessLab uses the MIT-licensed
[Disservin/chess-library](https://github.com/Disservin/chess-library), pinned at
upstream commit `e6ef6b7a54a38534864f4cdafe8354162cd3e23e` (version 0.9.12).
The upstream single header is vendored under `third_party/chess-library` so
normal builds do not need to download dependencies.

The library provides legal move generation, Standard Chess and Chess960 board
handling, FEN/X-FEN, UCI coordinate conversion, SAN conversion and PGN parsing.
ChessLab exposes an application-owned `chesslab::chess::Position` boundary;
other subsystems should not include the upstream header directly.

Chess960 positions are loaded through X-FEN/file-based castling rights. The
library does not choose a Chess960 starting array for us, so Chess960 start
position generation remains an application responsibility. Its PGN reader is
streaming and intentionally not lossless/full-PGN-compliance; import workflows
must validate moves and preserve any metadata ChessLab needs separately.

## Proposed subsystem boundaries

### 1. Application and user interface

The Qt application owns windows, views, user input and presentation. It sends
commands to application-level controllers and displays state received from
them. It should not implement chess rules or manage engine processes directly.

### 2. Chess domain

The chess domain represents positions, moves, game state and variants. It is
responsible for legal move handling, check and game-ending conditions, FEN
handling, and variant-specific rules. The third-party library is isolated behind
the application-owned Position API.

### 3. UCI engine integration

The engine subsystem manages external UCI-compatible processes. Its boundary
will cover process startup and shutdown, stdin/stdout communication, UCI
handshakes, option configuration, readiness, search commands, information
updates and error handling.

Engine-specific settings must remain configurable rather than being hardcoded
for one engine. Chess960 UCI castling notation must be selected according to the
engine's advertised `UCI_Chess960` option and the active variant.

### 4. Match controller and clocks

The match controller coordinates two engine participants, the current position,
move validation, match state and game termination.

Clock rules must be independent of engine search limits and UI rendering.
Clock measurements should use a monotonic high-resolution clock. The time
control model must represent millisecond precision, increments, delays,
asymmetric starting times and unlimited time.

Depth-limited and node-limited engine searches are separate experimental
conditions, not substitutes for clock-based time controls.

### 5. Analysis

Analysis should be usable independently of engine matches. It will eventually
accept positions and games from FEN and PGN, run a selected engine, and present
its evaluation and principal variations.

A completed engine game should be saved and made available for manual analysis.
Automatic blunder reports and game-review classifications are not part of the
initial scope.

### 6. Game storage

PGN is the natural interchange format for games. A local database may later
index games and preserve match metadata such as engine configurations, time
controls, variants and starting positions. The exact persistence design will be
decided before implementation.

## Engineering principles

- Keep the chess domain independent of Qt.
- Keep UCI process management independent of the graphical interface.
- Never use UI timer ticks as the authoritative chess clock.
- Treat Standard Chess and Chess960 as explicit variants.
- Test rules, clocks, UCI parsing and match transitions independently.
- Prefer small, reviewable changes over large rewrites.
- Evaluate third-party dependencies and their licenses before adopting them.

## Initial implementation sequence

1. Establish the Qt/CMake application shell.
2. Select and validate the chess rules representation and library strategy.
3. Implement and test position, move and variant handling.
4. Build the UCI process and protocol layer.
5. Implement the match controller and precise time controls.
6. Build the dedicated engine-match interface.
7. Add PGN/FEN workflows, persistence and manual analysis.
