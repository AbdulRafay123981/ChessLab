# chess-library

ChessLab vendors the single-header C++ chess library
[Disservin/chess-library](https://github.com/Disservin/chess-library).

- Upstream version: **0.9.12**
- Upstream commit: [e6ef6b7a54a38534864f4cdafe8354162cd3e23e](https://github.com/Disservin/chess-library/commit/e6ef6b7a54a38534864f4cdafe8354162cd3e23e)
- Header: `include/chess.hpp`
- License: MIT; see [LICENSE](LICENSE).

The upstream header is kept unmodified. Update it deliberately, with review and
regression tests, rather than tracking the upstream default branch automatically.

ChessLab wraps the upstream API in `chesslab::chess::Position` so application
code does not become coupled to third-party types.
