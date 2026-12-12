#pragma once

#include "chesslab/chess/position.hpp"
#include "chesslab/match/chess_clock.hpp"
#include "chesslab/uci/engine_process.hpp"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace chesslab::match {

struct EngineConfig {
    QString program;
    QStringList arguments;
    std::map<std::string, std::optional<std::string>> options;
};

struct MatchConfig {
    EngineConfig whiteEngine;
    EngineConfig blackEngine;
    chess::Variant variant = chess::Variant::Standard;
    // Empty means the standard initial position. Chess960 requires an X-FEN.
    std::string startingFen;
    TimeControl timeControl;
    // Clock-based matches and search-limited matches are deliberately separate.
    std::optional<int> depthLimit;
    std::optional<std::int64_t> nodeLimit;
};

enum class MatchState {
    Idle,
    Starting,
    Running,
    Finished,
    Error
};

enum class MatchEndReason {
    Checkmate,
    Stalemate,
    InsufficientMaterial,
    SeventyFiveMoveRule,
    FivefoldRepetition,
    Timeout,
    Aborted,
    EngineError,
    IllegalMove
};

struct MatchResult {
    chess::GameOutcome outcome = chess::GameOutcome::Ongoing;
    MatchEndReason reason = MatchEndReason::Aborted;
    std::string finalFen;
    std::vector<std::string> moves;
};

class EngineMatchController final : public QObject {
    Q_OBJECT

public:
    explicit EngineMatchController(QObject* parent = nullptr);
    ~EngineMatchController() override = default;

    EngineMatchController(const EngineMatchController&) = delete;
    EngineMatchController& operator=(const EngineMatchController&) = delete;

    // Starts both UCI engines. The match clock starts only after both engines
    // complete their UCI handshake and readiness barrier.
    bool start(const MatchConfig& config);
    void stop();

    [[nodiscard]] MatchState state() const noexcept;
    [[nodiscard]] const chess::Position& position() const noexcept;
    [[nodiscard]] const std::vector<std::string>& moves() const noexcept;
    [[nodiscard]] std::optional<std::int64_t> remainingMs(
        Side side) const noexcept;
    [[nodiscard]] std::optional<MatchResult> result() const;
    [[nodiscard]] QString errorString() const;

signals:
    void stateChanged(chesslab::match::MatchState state);
    void engineInfoUpdated(chesslab::match::Side side,
                           const chesslab::uci::EngineInfo& info);
    void movePlayed(chesslab::match::Side side, const QString& uciMove);
    void matchFinished(const chesslab::match::MatchResult& result);
    void errorOccurred(const QString& message);

private:
    static std::size_t index(Side side) noexcept;
    static Side opposite(Side side) noexcept;

    bool validateConfig(const MatchConfig& config, QString& error) const;
    void handleHandshake(Side side);
    void prepareEngines();
    void handleReady(Side side);
    void beginMatch();
    void startSearch(Side side);
    void handleBestMove(Side side, const uci::BestMove& bestMove);
    void checkClock();
    void finish(chess::GameOutcome outcome, MatchEndReason reason);
    void fail(const QString& message, MatchEndReason reason = MatchEndReason::EngineError,
              std::optional<Side> offendingSide = std::nullopt);
    [[nodiscard]] uci::GoLimits makeGoLimits() const;

    std::array<uci::EngineProcess*, 2> engines_{};
    std::array<bool, 2> handshakes_{{false, false}};
    std::array<bool, 2> ready_{{false, false}};
    std::array<std::vector<std::string>, 2> discoveredOptions_;

    MatchConfig config_;
    chess::Position position_;
    ChessClock clock_;
    std::vector<std::string> moves_;
    MatchState state_ = MatchState::Idle;
    std::optional<Side> searchingSide_;
    std::optional<MatchResult> result_;
    QString errorString_;
    QTimer* clockTimer_ = nullptr;
};

} // namespace chesslab::match

Q_DECLARE_METATYPE(chesslab::match::Side)
Q_DECLARE_METATYPE(chesslab::match::MatchState)
Q_DECLARE_METATYPE(chesslab::match::MatchResult)
