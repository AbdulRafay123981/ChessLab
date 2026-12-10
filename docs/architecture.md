# ChessLab Architecture

## Project direction

ChessLab is a C++ desktop application for chess analysis and engine matches. It
will support Standard Chess and Chess960, with UCI-compatible engines supplied
by the user.

The architecture should keep chess rules, engine communication, match timing,
persistence and the graphical interface separate. This is especially important
because millisecond-level engine matches must not depend on UI refresh timing.

## Proposed subsystem boundaries

### 1. Application and user interface

The Qt application owns windows, views, user input and presentation. It sends
commands to application-level controllers and displays state received from
them. It should not implement chess rules or manage engine processes directly.

### 2. Chess domain

The chess domain represents positions, moves, game state and variants. It is
responsible for legal move handling, check and game-ending conditions, FEN
handling, and variant-specific rules.

Chess960 castling and position serialization are correctness-critical. The
choice between a mature chess rules library and an in-house implementation is
intentionally open until candidate libraries, licenses, APIs and Chess960
coverage have been evaluated.

### 3. UCI engine integration

The engine subsystem manages external UCI-compatible processes. Its boundary
will cover process startup and shutdown, stdin/stdout communication, UCI
handshakes, option configuration, readiness, search commands, information
updates and error handling.

Engine-specific settings must remain configurable rather than being hardcoded
for one engine.

### 4. Match controller and clocks

The match controller coordinates two engine participants, the current position,
move validation, match state and game termination.

Clock rules must be independent of engine search limits and UI rendering.
Clock measurements should use a monotonic high-resolution clock. The time
control model should be capable of representing millisecond precision,
increments, delays, asymmetric starting times and unlimited time.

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
