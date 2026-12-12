#pragma once

#include <memory>
#include <optional>
#include <utility>
#include <string>
#include <string_view>
#include <vector>

namespace chesslab::chess {

enum class Variant {
    Standard,
    Chess960
};

enum class GameOutcome {
    Ongoing,
    WhiteWins,
    BlackWins,
    Draw,
    NoResult
};

enum class GameEndReason {
    None,
    Checkmate,
    Stalemate,
    InsufficientMaterial,
    SeventyFiveMoveRule,
    FivefoldRepetition
};

struct GameStatus {
    GameOutcome outcome = GameOutcome::Ongoing;
    GameEndReason reason = GameEndReason::None;
    bool canClaimFiftyMoveRule = false;
    bool canClaimThreefoldRepetition = false;
};

// Application-owned boundary around the third-party chess rules library.
// UI and engine code should depend on this type, not on the library's API.
class Position {
public:
    Position();
    ~Position();

    Position(const Position& other);
    Position& operator=(const Position& other);
    Position(Position&& other) noexcept;
    Position& operator=(Position&& other) noexcept;

    // Load standard FEN or Chess960 X-FEN. On failure, the current position
    // remains unchanged.
    bool loadFen(std::string_view fen, Variant variant = Variant::Standard);

    // Scharnagl numbering: returns the initial Chess960 X-FEN for indices
    // 0..959, or an empty string for an out-of-range index.
    [[nodiscard]] static std::string chess960StartingXfen(int index);

    [[nodiscard]] std::string fen() const;
    [[nodiscard]] Variant variant() const noexcept;

    // UCI coordinate moves. Chess960 castling uses king-to-rook notation.
    [[nodiscard]] std::vector<std::string> legalMovesUci() const;
    [[nodiscard]] bool isLegalUci(std::string_view move) const;
    [[nodiscard]] std::string sanUci(std::string_view move) const;
    bool playUci(std::string_view move);

    [[nodiscard]] bool whiteToMove() const noexcept;
    [[nodiscard]] std::optional<std::pair<int, int>> checkSquare() const noexcept;
    [[nodiscard]] GameStatus gameStatus() const noexcept;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace chesslab::chess
