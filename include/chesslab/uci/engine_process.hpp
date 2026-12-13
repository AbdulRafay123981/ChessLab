#pragma once

#include "chesslab/uci/protocol.hpp"

#include <QMetaType>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace chesslab::uci {

struct GoLimits {
    std::optional<std::int64_t> whiteTimeMs;
    std::optional<std::int64_t> blackTimeMs;
    std::optional<std::int64_t> whiteIncrementMs;
    std::optional<std::int64_t> blackIncrementMs;
    std::optional<int> movesToGo;
    std::optional<int> depth;
    std::optional<std::int64_t> nodes;
    std::optional<std::int64_t> moveTimeMs;
    bool ponder = false;
    bool infinite = false;
};

class EngineProcess final : public QObject {
    Q_OBJECT

public:
    explicit EngineProcess(QObject* parent = nullptr);
    ~EngineProcess() override;

    EngineProcess(const EngineProcess&) = delete;
    EngineProcess& operator=(const EngineProcess&) = delete;

    void start(const QString& program, const QStringList& arguments = {});
    void setHandshakeTimeout(int timeoutMs);
    void requestReady();
    void setOption(const std::string& name,
                   const std::optional<std::string>& value = std::nullopt);
    void newGame();
    void setPositionStart(const std::vector<std::string>& moves = {});
    void setPositionFen(const std::string& fen,
                        const std::vector<std::string>& moves = {});
    void go(const GoLimits& limits = {});
    void stopSearch();
    void quit();
    void shutdown(int gracefulTimeoutMs = 1000, int terminateTimeoutMs = 500);

    [[nodiscard]] bool isRunning() const;
    [[nodiscard]] bool isUciReady() const noexcept;

signals:
    void engineNameReceived(const QString& name);
    void authorReceived(const QString& author);
    void optionDiscovered(const chesslab::uci::EngineOption& option);
    void uciHandshakeCompleted();
    void readyForCommand();
    void infoReceived(const chesslab::uci::EngineInfo& info);
    void bestMoveReceived(const chesslab::uci::BestMove& bestMove);
    void protocolLineReceived(const QString& line);
    void diagnosticReceived(const QString& line);
    void engineErrorOccurred(const QString& message);
    void processFinished(int exitCode, QProcess::ExitStatus status);
    void shutdownCompleted();

private slots:
    void readStandardOutput();
    void handleProcessError();

private:
    void writeCommand(const QString& command);
    void processLine(const QByteArray& line);

    QProcess* process_;
    QTimer* handshakeTimer_;
    QTimer* shutdownTimer_;
    QTimer* killTimer_;
    QByteArray outputBuffer_;
    int handshakeTimeoutMs_ = 10'000;
    bool uciReady_ = false;
    bool shuttingDown_ = false;
    int terminateTimeoutMs_ = 500;
};

} // namespace chesslab::uci

Q_DECLARE_METATYPE(chesslab::uci::EngineOption)
Q_DECLARE_METATYPE(chesslab::uci::EngineInfo)
Q_DECLARE_METATYPE(chesslab::uci::BestMove)
