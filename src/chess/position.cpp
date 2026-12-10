#include "chesslab/chess/position.hpp"

#include "chess.hpp"

#include <utility>

namespace chesslab::chess {

class Position::Impl {
public:
    ::chess::Board board;
    Variant variant = Variant::Standard;
};

Position::Position()
    : impl_(std::make_unique<Impl>())
{
}

Position::~Position() = default;

Position::Position(const Position& other)
    : impl_(std::make_unique<Impl>(*other.impl_))
{
}

Position& Position::operator=(const Position& other)
{
    if (this != &other) {
        impl_ = std::make_unique<Impl>(*other.impl_);
    }
    return *this;
}

Position::Position(Position&& other) noexcept = default;
Position& Position::operator=(Position&& other) noexcept = default;

bool Position::loadFen(std::string_view fen, Variant variant)
{
    // Parse into a temporary board: the upstream parser documents that a
    // failed setter may leave its target partially changed.
    ::chess::Board candidate;
    const bool loaded = variant == Variant::Chess960
        ? candidate.setXfen(fen)
        : candidate.setFen(fen);

    if (!loaded) {
        return false;
    }

    impl_->board = std::move(candidate);
    impl_->variant = variant;
    return true;
}

std::string Position::fen() const
{
    return impl_->variant == Variant::Chess960
        ? impl_->board.getXfen()
        : impl_->board.getFen();
}

Variant Position::variant() const noexcept
{
    return impl_->variant;
}

std::vector<std::string> Position::legalMovesUci() const
{
    ::chess::Movelist moves;
    ::chess::movegen::legalmoves(moves, impl_->board);

    std::vector<std::string> result;
    result.reserve(static_cast<std::size_t>(moves.size()));

    for (const auto& move : moves) {
        result.push_back(::chess::uci::moveToUci(
            move, impl_->variant == Variant::Chess960));
    }

    return result;
}

bool Position::isLegalUci(std::string_view move) const
{
    if (move.size() != 4 && move.size() != 5) {
        return false;
    }

    const auto parsed = ::chess::uci::uciToMove(impl_->board, move);
    if (!parsed.from().is_valid() || !parsed.to().is_valid()) {
        return false;
    }

    return impl_->board.isLegal(parsed);
}

bool Position::playUci(std::string_view move)
{
    if (move.size() != 4 && move.size() != 5) {
        return false;
    }

    const auto parsed = ::chess::uci::uciToMove(impl_->board, move);
    if (!parsed.from().is_valid() || !parsed.to().is_valid()
        || !impl_->board.isLegal(parsed)) {
        return false;
    }

    impl_->board.makeMove(parsed);
    return true;
}

bool Position::whiteToMove() const noexcept
{
    return impl_->board.sideToMove() == ::chess::Color::WHITE;
}

GameStatus Position::gameStatus() const noexcept
{
    // Checkmate and stalemate take precedence over move-count draws.
    if (!::chess::movegen::anylegalmoves(impl_->board)) {
        if (impl_->board.inCheck()) {
            return {
                whiteToMove() ? GameOutcome::BlackWins : GameOutcome::WhiteWins,
                GameEndReason::Checkmate
            };
        }
        return {GameOutcome::Draw, GameEndReason::Stalemate};
    }

    if (impl_->board.isInsufficientMaterial()) {
        return {GameOutcome::Draw, GameEndReason::InsufficientMaterial};
    }

    // The library's count is the number of earlier matching positions;
    // the current position is not included in that count.
    // FIDE automatic draws: fivefold repetition or the 75-move rule.
    if (impl_->board.isRepetition(4)) {
        return {GameOutcome::Draw, GameEndReason::FivefoldRepetition};
    }
    if (impl_->board.halfMoveClock() >= 150) {
        return {GameOutcome::Draw, GameEndReason::SeventyFiveMoveRule};
    }

    // Threefold repetition and the 50-move rule are claimable, not automatic.
    return {
        GameOutcome::Ongoing,
        GameEndReason::None,
        impl_->board.halfMoveClock() >= 100,
        impl_->board.isRepetition(2)
    };
}

} // namespace chesslab::chess
