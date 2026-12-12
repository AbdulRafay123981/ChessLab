#include "chesslab/chess/position.hpp"

#include "chess.hpp"

#include <array>
#include <algorithm>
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

std::string Position::chess960StartingXfen(int index)
{
    if (index < 0 || index >= 960) {
        return {};
    }

    // Scharnagl numbering: opposite-coloured bishops, queen, knight pair,
    // then the remaining three squares are R-K-R.
    std::array<char, 8> backRank{};
    int number = index;

    backRank[static_cast<std::size_t>((number % 4) * 2 + 1)] = 'B';
    number /= 4;
    backRank[static_cast<std::size_t>((number % 4) * 2)] = 'B';
    number /= 4;

    const auto emptyFiles = [&backRank] {
        std::vector<int> files;
        for (int file = 0; file < 8; ++file) {
            if (backRank[static_cast<std::size_t>(file)] == '\0') {
                files.push_back(file);
            }
        }
        return files;
    };

    auto empty = emptyFiles();
    backRank[static_cast<std::size_t>(empty[static_cast<std::size_t>(number % 6)])] = 'Q';
    number /= 6;

    empty = emptyFiles();
    constexpr std::array<std::array<int, 2>, 10> knightPairs{{
        {{0, 1}}, {{0, 2}}, {{0, 3}}, {{0, 4}}, {{1, 2}},
        {{1, 3}}, {{1, 4}}, {{2, 3}}, {{2, 4}}, {{3, 4}}
    }};
    const auto pair = knightPairs[static_cast<std::size_t>(number % 10)];
    backRank[static_cast<std::size_t>(empty[static_cast<std::size_t>(pair[0])])] = 'N';
    backRank[static_cast<std::size_t>(empty[static_cast<std::size_t>(pair[1])])] = 'N';

    empty = emptyFiles();
    backRank[static_cast<std::size_t>(empty[0])] = 'R';
    backRank[static_cast<std::size_t>(empty[1])] = 'K';
    backRank[static_cast<std::size_t>(empty[2])] = 'R';

    std::string whiteRank(backRank.begin(), backRank.end());
    std::string blackRank = whiteRank;
    std::transform(blackRank.begin(), blackRank.end(), blackRank.begin(),
                   [](unsigned char piece) {
                       return static_cast<char>(piece - 'A' + 'a');
                   });

    const int kingFile = empty[1];
    const int queenSideRookFile = empty[0];
    const int kingSideRookFile = empty[2];
    const char whiteKingSide = static_cast<char>('A' + kingSideRookFile);
    const char whiteQueenSide = static_cast<char>('A' + queenSideRookFile);
    const char blackKingSide = static_cast<char>('a' + kingSideRookFile);
    const char blackQueenSide = static_cast<char>('a' + queenSideRookFile);
    (void)kingFile;

    return blackRank + "/pppppppp/8/8/8/8/PPPPPPPP/" + whiteRank
        + " w " + whiteKingSide + whiteQueenSide
        + blackKingSide + blackQueenSide + " - 0 1";
}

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

std::string Position::sanUci(std::string_view move) const
{
    if (move.size() != 4 && move.size() != 5) return {};
    const auto parsed = ::chess::uci::uciToMove(impl_->board, move);
    if (!parsed.from().is_valid() || !parsed.to().is_valid()
        || !impl_->board.isLegal(parsed)) return {};
    return ::chess::uci::moveToSan(impl_->board, parsed);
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

std::optional<std::pair<int, int>> Position::checkSquare() const noexcept
{
    if (!impl_ || !impl_->board.inCheck()) return std::nullopt;
    const auto king = impl_->board.kingSq(impl_->board.sideToMove());
    if (!king.is_valid()) return std::nullopt;
    return std::pair<int, int>{static_cast<int>(king.file()), 7 - static_cast<int>(king.rank())};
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
