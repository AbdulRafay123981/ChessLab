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

## UCI engine integration

The UCI layer is split into two parts:

- `protocol` contains standard-library-only parsers and data structures for
  engine options, search information, scores, principal variations and best
  moves. It can be tested without starting an engine process.
- `EngineProcess` owns a Qt `QProcess`, handles asynchronous standard
  input/output, starts the UCI handshake, exposes discovered engine options,
  sends readiness/new-game/position/search/stop/quit commands and reports
  engine output through Qt signals.

Search limits are represented independently from clock policy. The current
`GoLimits` structure can express clock values and increments in milliseconds,
moves-to-go, depth, nodes, move time, ponder and infinite search. The future
match controller remains responsible for deciding which limits to send.

The process wrapper does not assume a particular engine, does not parse chess
moves itself, and does not own a chess clock. The application must validate
returned best moves against its current position before applying them. The
engine's advertised `UCI_Chess960` option must be configured by the future
engine/match controller before Chess960 play.

## Match clocks

The match clock is a Qt-independent domain component. `TimeControl` models
separate white and black starting times, Fischer increments, Bronstein delays
and unlimited clocks. Invalid negative durations and inconsistent bonus
settings are rejected.

`ChessClock` uses `std::chrono::steady_clock` and accepts explicit time
points for deterministic tests. Its authoritative timing is independent of
GUI refresh frequency. It supports start, pause, resume, stop, turn completion,
remaining-time queries and flag fall. A Bronstein delay is applied once per
move; pausing and resuming does not reset the delay budget for that move.

Clock rules remain independent of UCI search limits. The match controller
translates clock snapshots into UCI `wtime`, `btime`, `winc` and `binc`
values. Depth-limited and node-limited matches are separate experimental
conditions, not substitutes for clock-based time controls. UCI has no standard
Bronstein-delay field, so that delay is enforced by ChessLab's own clock and is
not falsely sent as a Fischer increment.

## Engine match controller

`EngineMatchController` coordinates two independently configured UCI
processes. It waits for both UCI handshakes, configures supported variant and
engine options, and uses an `isready` barrier before starting the clock.
Each returned move is checked against the current position before it is
accepted. The controller then advances the clock, updates the position and
starts the opponent's search.

The controller supports clock-based games and separate depth- or node-limited
games. It monitors flag fall using a short Qt timer only as a notification
mechanism; the authoritative elapsed time still comes from
`std::chrono::steady_clock`. Chess960 matches require both engines to advertise
`UCI_Chess960` and require an explicit starting X-FEN.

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

### 3. Match controller

The match controller coordinates two engine participants, the current position,
move validation, match state and game termination. It consumes the independent
clock component and UCI process layer.

### 4. Analysis

Analysis should be usable independently of engine matches. It will eventually
accept positions and games from FEN and PGN, run a selected engine, and present
its evaluation and principal variations.

A completed engine game should be saved and made available for manual analysis.
Automatic blunder reports and game-review classifications are not part of the
initial scope.

### 5. Game storage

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
5. Implement precise clocks and engine match coordination.
6. Build the dedicated engine-match interface.
7. Add PGN/FEN workflows, persistence and manual analysis.
