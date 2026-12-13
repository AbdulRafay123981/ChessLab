#include "chesslab/match/engine_match_controller.hpp"

#include <QMetaType>

#include <algorithm>
#include <utility>

namespace chesslab::match {
namespace {

bool hasClock(const TimeControl& control)
{
    return control.whiteInitialMs.has_value()
        || control.blackInitialMs.has_value();
}

} // namespace

EngineMatchController::EngineMatchController(QObject* parent)
    : QObject(parent),
      engines_{{new uci::EngineProcess(this), new uci::EngineProcess(this)}},
      clock_(TimeControl{})
{
    qRegisterMetaType<Side>();
    qRegisterMetaType<MatchState>();
    qRegisterMetaType<MatchResult>();

    clockTimer_ = new QTimer(this);
    clockTimer_->setInterval(5);
    connect(clockTimer_, &QTimer::timeout,
            this, &EngineMatchController::checkClock);

    for (const Side side : {Side::White, Side::Black}) {
        const auto i = index(side);
        connect(engines_[i], &uci::EngineProcess::uciHandshakeCompleted,
                this, [this, side] { handleHandshake(side); });
        connect(engines_[i], &uci::EngineProcess::optionDiscovered,
                this, [this, side](const uci::EngineOption& option) {
                    auto& options = discoveredOptions_[index(side)];
                    if (std::find(options.begin(), options.end(), option.name)
                        == options.end()) {
                        options.push_back(option.name);
                    }
                });
        connect(engines_[i], &uci::EngineProcess::readyForCommand,
                this, [this, side] { handleReady(side); });
        connect(engines_[i], &uci::EngineProcess::infoReceived,
                this, [this, side](const uci::EngineInfo& info) {
                    if (state_ == MatchState::Running && searchingSide_ == side) {
                        emit engineInfoUpdated(side, info);
                    }
                });
        connect(engines_[i], &uci::EngineProcess::bestMoveReceived,
                this, [this, side](const uci::BestMove& move) {
                    handleBestMove(side, move);
                });
        connect(engines_[i], &uci::EngineProcess::engineErrorOccurred,
                this, [this, side](const QString& message) {
                    if (state_ == MatchState::Starting
                        || state_ == MatchState::Running) {
                        fail(message, MatchEndReason::EngineError, side);
                    }
                });
        connect(engines_[i], &uci::EngineProcess::processFinished,
                this, [this, side](int, QProcess::ExitStatus) {
                    if (state_ == MatchState::Starting
                        || state_ == MatchState::Running) {
                        fail(QStringLiteral("The %1 engine process exited unexpectedly.")
                                 .arg(side == Side::White ? QStringLiteral("White")
                                                          : QStringLiteral("Black")),
                             MatchEndReason::EngineError, side);
                    }
                });
    }
}

bool EngineMatchController::start(const MatchConfig& config)
{
    if (state_ != MatchState::Idle) {
        return false;
    }

    QString validationError;
    if (!validateConfig(config, validationError)) {
        errorString_ = validationError;
        emit errorOccurred(errorString_);
        return false;
    }

    config_ = config;
    clock_ = ChessClock(config_.timeControl);
    moves_.clear();
    result_.reset();
    errorString_.clear();
    handshakes_ = {{false, false}};
    ready_ = {{false, false}};
    discoveredOptions_ = {};
    searchingSide_.reset();

    position_ = chess::Position{};
    if (!config_.startingFen.empty()
        && !position_.loadFen(config_.startingFen, config_.variant)) {
        errorString_ = QStringLiteral("The starting FEN/X-FEN is invalid.");
        emit errorOccurred(errorString_);
        return false;
    }

    if (config_.variant == chess::Variant::Chess960
        && config_.startingFen.empty()) {
        errorString_ = QStringLiteral("Chess960 matches require an explicit starting X-FEN.");
        emit errorOccurred(errorString_);
        return false;
    }

    state_ = MatchState::Starting;
    emit stateChanged(state_);

    engines_[index(Side::White)]->start(
        config_.whiteEngine.program, config_.whiteEngine.arguments);
    if (state_ != MatchState::Starting) {
        return false;
    }
    engines_[index(Side::Black)]->start(
        config_.blackEngine.program, config_.blackEngine.arguments);

    return state_ == MatchState::Starting;
}

void EngineMatchController::stop()
{
    if (state_ != MatchState::Starting && state_ != MatchState::Running) {
        return;
    }

    finish(chess::GameOutcome::NoResult, MatchEndReason::Aborted);
}

MatchState EngineMatchController::state() const noexcept
{
    return state_;
}

const chess::Position& EngineMatchController::position() const noexcept
{
    return position_;
}

const std::vector<std::string>& EngineMatchController::moves() const noexcept
{
    return moves_;
}

std::optional<std::int64_t> EngineMatchController::remainingMs(Side side) const noexcept
{
    return clock_.remainingMs(side);
}

std::optional<MatchResult> EngineMatchController::result() const
{
    return result_;
}

QString EngineMatchController::errorString() const
{
    return errorString_;
}

std::size_t EngineMatchController::index(Side side) noexcept
{
    return side == Side::White ? 0U : 1U;
}

Side EngineMatchController::opposite(Side side) noexcept
{
    return side == Side::White ? Side::Black : Side::White;
}

bool EngineMatchController::validateConfig(
    const MatchConfig& config, QString& error) const
{
    if (config.whiteEngine.program.trimmed().isEmpty()
        || config.blackEngine.program.trimmed().isEmpty()) {
        error = QStringLiteral("Both engine executable paths must be provided.");
        return false;
    }

    if (!config.timeControl.isValid()) {
        error = QStringLiteral("The match time control is invalid.");
        return false;
    }

    const bool clockBased = hasClock(config.timeControl);
    const bool hasSearchLimit = config.depthLimit.has_value()
        || config.nodeLimit.has_value();

    if (config.depthLimit && *config.depthLimit <= 0) {
        error = QStringLiteral("The depth limit must be greater than zero.");
        return false;
    }
    if (config.nodeLimit && *config.nodeLimit <= 0) {
        error = QStringLiteral("The node limit must be greater than zero.");
        return false;
    }
    if (config.depthLimit && config.nodeLimit) {
        error = QStringLiteral("Choose either a depth limit or a node limit, not both.");
        return false;
    }
    if (clockBased && hasSearchLimit) {
        error = QStringLiteral("Clock-based and depth/node-limited matches are separate modes.");
        return false;
    }
    if (!clockBased && !hasSearchLimit) {
        error = QStringLiteral("An unlimited-clock match needs a depth or node limit.");
        return false;
    }

    if (config.variant == chess::Variant::Chess960
        && config.startingFen.empty()) {
        error = QStringLiteral("Chess960 matches require an explicit starting X-FEN.");
        return false;
    }

    return true;
}

void EngineMatchController::handleHandshake(Side side)
{
    if (state_ != MatchState::Starting) {
        return;
    }

    handshakes_[index(side)] = true;
    if (handshakes_[0] && handshakes_[1]) {
        prepareEngines();
    }
}

void EngineMatchController::prepareEngines()
{
    const std::string chess960Option = "UCI_Chess960";

    for (const Side side : {Side::White, Side::Black}) {
        const auto i = index(side);
        auto* engine = engines_[i];

        const auto& options = discoveredOptions_[i];
        const bool supportsChess960 = std::find(
            options.begin(), options.end(), chess960Option) != options.end();
        if (config_.variant == chess::Variant::Chess960 && !supportsChess960) {
            fail(QStringLiteral("Both engines must advertise UCI_Chess960 for Chess960 matches."));
            return;
        }

        const auto applyOptions = [engine](const auto& configured) {
            for (const auto& [name, value] : configured) {
                // Variant selection is authoritative; a saved generic option
                // must not silently force the engine into the wrong ruleset.
                if (name != "UCI_Chess960") {
                    engine->setOption(name, value);
                }
            }
        };
        if (side == Side::White) applyOptions(config_.whiteEngine.options);
        else applyOptions(config_.blackEngine.options);

        if (supportsChess960) {
            engine->setOption(chess960Option,
                config_.variant == chess::Variant::Chess960
                    ? std::string("true") : std::string("false"));
        }

        engine->newGame();
        engine->requestReady();
    }
}

void EngineMatchController::handleReady(Side side)
{
    if (state_ != MatchState::Starting) {
        return;
    }

    ready_[index(side)] = true;
    if (ready_[0] && ready_[1]) {
        beginMatch();
    }
}

void EngineMatchController::beginMatch()
{
    const Side firstSide = position_.whiteToMove() ? Side::White : Side::Black;
    if (!clock_.start(firstSide)) {
        fail(QStringLiteral("The match clock could not be started."));
        return;
    }

    state_ = MatchState::Running;
    emit stateChanged(state_);
    clockTimer_->start();

    const auto status = position_.gameStatus();
    if (status.outcome != chess::GameOutcome::Ongoing) {
        switch (status.reason) {
        case chess::GameEndReason::Checkmate:
            finish(status.outcome, MatchEndReason::Checkmate);
            return;
        case chess::GameEndReason::Stalemate:
            finish(status.outcome, MatchEndReason::Stalemate);
            return;
        case chess::GameEndReason::InsufficientMaterial:
            finish(status.outcome, MatchEndReason::InsufficientMaterial);
            return;
        case chess::GameEndReason::SeventyFiveMoveRule:
            finish(status.outcome, MatchEndReason::SeventyFiveMoveRule);
            return;
        case chess::GameEndReason::FivefoldRepetition:
            finish(status.outcome, MatchEndReason::FivefoldRepetition);
            return;
        case chess::GameEndReason::None:
            break;
        }
    }

    startSearch(firstSide);
}

uci::GoLimits EngineMatchController::makeGoLimits() const
{
    uci::GoLimits limits;

    if (hasClock(config_.timeControl)) {
        limits.whiteTimeMs = clock_.remainingMs(Side::White);
        limits.blackTimeMs = clock_.remainingMs(Side::Black);

        if (config_.timeControl.bonusType == BonusType::FischerIncrement) {
            limits.whiteIncrementMs = config_.timeControl.bonusMs;
            limits.blackIncrementMs = config_.timeControl.bonusMs;
        }
        // UCI has no standard Bronstein-delay field. The clock applies the
        // delay locally; do not misrepresent it as a Fischer increment.
    }

    limits.depth = config_.depthLimit;
    limits.nodes = config_.nodeLimit;
    return limits;
}

void EngineMatchController::startSearch(Side side)
{
    if (state_ != MatchState::Running) {
        return;
    }

    searchingSide_ = side;
    auto* engine = engines_[index(side)];

    if (config_.startingFen.empty()) {
        engine->setPositionStart(moves_);
    } else {
        engine->setPositionFen(config_.startingFen, moves_);
    }

    engine->go(makeGoLimits());
}

void EngineMatchController::handleBestMove(
    Side side, const uci::BestMove& bestMove)
{
    if (state_ != MatchState::Running || searchingSide_ != side) {
        return;
    }

    // Settle the clock before judging the move: a flag fall takes
    // precedence even if the engine's returned move is malformed.
    if (!clock_.completeTurn()) {
        const auto flagged = clock_.flaggedSide();
        const Side loser = flagged.value_or(side);
        finish(loser == Side::White
                   ? chess::GameOutcome::BlackWins
                   : chess::GameOutcome::WhiteWins,
               MatchEndReason::Timeout);
        return;
    }

    if (!position_.isLegalUci(bestMove.move)) {
        fail(QStringLiteral("Engine returned an illegal move: ")
                 + QString::fromStdString(bestMove.move),
             MatchEndReason::IllegalMove, side);
        return;
    }

    // Keep UCI internally for engine communication, but expose SAN to the UI.
    // SAN must be calculated before applying the move, against the position
    // from which the move is played.
    const std::string sanMove = position_.sanUci(bestMove.move);
    if (sanMove.empty() || !position_.playUci(bestMove.move)) {
        fail(QStringLiteral("The engine move could not be converted or applied."),
             MatchEndReason::IllegalMove, side);
        return;
    }

    moves_.push_back(bestMove.move);
    emit movePlayed(side, QString::fromStdString(sanMove));
    searchingSide_.reset();

    const auto status = position_.gameStatus();
    if (status.outcome != chess::GameOutcome::Ongoing) {
        switch (status.reason) {
        case chess::GameEndReason::Checkmate:
            finish(status.outcome, MatchEndReason::Checkmate);
            return;
        case chess::GameEndReason::Stalemate:
            finish(status.outcome, MatchEndReason::Stalemate);
            return;
        case chess::GameEndReason::InsufficientMaterial:
            finish(status.outcome, MatchEndReason::InsufficientMaterial);
            return;
        case chess::GameEndReason::SeventyFiveMoveRule:
            finish(status.outcome, MatchEndReason::SeventyFiveMoveRule);
            return;
        case chess::GameEndReason::FivefoldRepetition:
            finish(status.outcome, MatchEndReason::FivefoldRepetition);
            return;
        case chess::GameEndReason::None:
            break;
        }
    }

    startSearch(opposite(side));
}

void EngineMatchController::checkClock()
{
    if (state_ != MatchState::Running) {
        return;
    }

    const auto flagged = clock_.flaggedSide();
    if (!flagged) {
        return;
    }

    finish(*flagged == Side::White
               ? chess::GameOutcome::BlackWins
               : chess::GameOutcome::WhiteWins,
           MatchEndReason::Timeout);
}

void EngineMatchController::finish(
    chess::GameOutcome outcome, MatchEndReason reason)
{
    if (state_ == MatchState::Finished || state_ == MatchState::Error) {
        return;
    }

    // Publish the terminal state before talking to child processes. QProcess
    // may emit errorOccurred synchronously when stop/quit targets a process
    // that has already exited; callbacks must see a terminal state and not
    // recursively enter fail()/finish().
    result_ = MatchResult{outcome, reason, position_.fen(), moves_};
    state_ = MatchState::Finished;
    clockTimer_->stop();
    clock_.stop();

    searchingSide_.reset();
    for (auto* engine : engines_) {
        engine->shutdown();
    }

    emit stateChanged(state_);
    emit matchFinished(*result_);
}

void EngineMatchController::fail(const QString& message,
                                    MatchEndReason reason,
                                    std::optional<Side> offendingSide)
{
    if (state_ == MatchState::Finished || state_ == MatchState::Error) {
        return;
    }

    // A failure during a live game is a forfeit. A startup failure is a
    // setup error because the match has not begun.
    if (state_ == MatchState::Running && offendingSide
        && (reason == MatchEndReason::EngineError
            || reason == MatchEndReason::IllegalMove)) {
        const auto winner = opposite(*offendingSide);
        errorString_ = message;
        finish(winner == Side::White ? chess::GameOutcome::WhiteWins
                                     : chess::GameOutcome::BlackWins,
               reason);
        return;
    }

    // As above, make callbacks harmless before stopping child processes.
    errorString_ = message;
    state_ = MatchState::Error;
    clockTimer_->stop();
    clock_.stop();
    for (auto* engine : engines_) {
        engine->shutdown();
    }

    emit stateChanged(state_);
    emit errorOccurred(errorString_);
}
} // namespace chesslab::match
