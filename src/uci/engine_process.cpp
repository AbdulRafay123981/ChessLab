#include "chesslab/uci/engine_process.hpp"

#include <QProcess>
#include <QString>
#include <QByteArray>
#include <algorithm>

#include <utility>

namespace chesslab::uci {
namespace {

bool hasLineBreak(const std::string& value)
{
    return value.find_first_of("\r\n") != std::string::npos;
}

QString joinMoves(const std::vector<std::string>& moves)
{
    QStringList values;
    values.reserve(static_cast<qsizetype>(moves.size()));
    for (const auto& move : moves) {
        values.push_back(QString::fromStdString(move));
    }
    return values.join(QLatin1Char(' '));
}

} // namespace

EngineProcess::EngineProcess(QObject* parent)
    : QObject(parent),
      process_(new QProcess(this))
{
    qRegisterMetaType<EngineOption>();
    qRegisterMetaType<EngineInfo>();
    qRegisterMetaType<BestMove>();

    handshakeTimer_ = new QTimer(this);
    handshakeTimer_->setSingleShot(true);
    shutdownTimer_ = new QTimer(this);
    shutdownTimer_->setSingleShot(true);
    killTimer_ = new QTimer(this);
    killTimer_->setSingleShot(true);

    connect(shutdownTimer_, &QTimer::timeout, this, [this] {
        if (!shuttingDown_ || process_->state() == QProcess::NotRunning) {
            return;
        }
        process_->terminate();
        killTimer_->start(terminateTimeoutMs_);
    });
    connect(killTimer_, &QTimer::timeout, this, [this] {
        if (shuttingDown_ && process_->state() != QProcess::NotRunning) {
            process_->kill();
        }
    });
    connect(handshakeTimer_, &QTimer::timeout, this, [this] {
        if (uciReady_ || process_->state() == QProcess::NotRunning) {
            return;
        }

        shutdown(0, 250);
        emit engineErrorOccurred(
            QStringLiteral("Timed out waiting for the engine's UCI handshake."));
    });

    connect(process_, &QProcess::started, this, [this] {
        outputBuffer_.clear();
        uciReady_ = false;

        // shutdown() may be requested while QProcess is still Starting.
        // In that case, do not begin a handshake or send stop before UCI is
        // available; send quit once the child is actually running.
        if (shuttingDown_) {
            writeCommand(QStringLiteral("quit"));
            return;
        }

        writeCommand(QStringLiteral("uci"));
        if (handshakeTimeoutMs_ > 0) {
            handshakeTimer_->start(handshakeTimeoutMs_);
        }
    });
    connect(process_, &QProcess::readyReadStandardOutput,
            this, &EngineProcess::readStandardOutput);
    connect(process_, &QProcess::readyReadStandardError, this, [this] {
        const auto data = process_->readAllStandardError();
        if (!data.isEmpty()) {
            emit diagnosticReceived(QString::fromLocal8Bit(data).trimmed());
        }
    });
    connect(process_, &QProcess::errorOccurred,
            this, &EngineProcess::handleProcessError);
    connect(process_, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus status) {
                handshakeTimer_->stop();
                shutdownTimer_->stop();
                killTimer_->stop();
                uciReady_ = false;
                emit processFinished(exitCode, status);
                if (shuttingDown_) {
                    shuttingDown_ = false;
                    emit shutdownCompleted();
                }
            });
}

EngineProcess::~EngineProcess()
{
    // Normal shutdown is asynchronous through shutdown(). Destruction is the
    // emergency fallback: request immediate termination rather than blocking
    // the GUI thread through several waitForFinished() intervals.
    handshakeTimer_->stop();
    shutdownTimer_->stop();
    killTimer_->stop();
    if (process_->state() != QProcess::NotRunning) {
        process_->kill();
    }
}

void EngineProcess::start(const QString& program, const QStringList& arguments)
{
    if (process_->state() != QProcess::NotRunning) {
        emit engineErrorOccurred(QStringLiteral("Cannot start an engine that is already running."));
        return;
    }

    outputBuffer_.clear();
    handshakeTimer_->stop();
    shutdownTimer_->stop();
    killTimer_->stop();
    shuttingDown_ = false;
    uciReady_ = false;
    process_->setProgram(program);
    process_->setArguments(arguments);
    process_->start();
}

void EngineProcess::setHandshakeTimeout(int timeoutMs)
{
    handshakeTimeoutMs_ = std::max(0, timeoutMs);
    if (process_->state() == QProcess::Running && !uciReady_) {
        if (handshakeTimeoutMs_ == 0) {
            handshakeTimer_->stop();
        } else {
            handshakeTimer_->start(handshakeTimeoutMs_);
        }
    }
}

void EngineProcess::requestReady()
{
    writeCommand(QStringLiteral("isready"));
}

void EngineProcess::setOption(const std::string& name,
                              const std::optional<std::string>& value)
{
    if (name.empty() || hasLineBreak(name) || (value && hasLineBreak(*value))) {
        emit engineErrorOccurred(QStringLiteral("Invalid UCI option name or value."));
        return;
    }

    QString command = QStringLiteral("setoption name ") + QString::fromStdString(name);
    if (value) {
        command += QStringLiteral(" value ") + QString::fromStdString(*value);
    }
    writeCommand(command);
}

void EngineProcess::newGame()
{
    writeCommand(QStringLiteral("ucinewgame"));
}

void EngineProcess::setPositionStart(const std::vector<std::string>& moves)
{
    QString command = QStringLiteral("position startpos");
    if (!moves.empty()) {
        command += QStringLiteral(" moves ") + joinMoves(moves);
    }
    writeCommand(command);
}

void EngineProcess::setPositionFen(const std::string& fen,
                                   const std::vector<std::string>& moves)
{
    if (fen.empty() || hasLineBreak(fen)) {
        emit engineErrorOccurred(QStringLiteral("Invalid FEN supplied to UCI position command."));
        return;
    }

    QString command = QStringLiteral("position fen ") + QString::fromStdString(fen);
    if (!moves.empty()) {
        command += QStringLiteral(" moves ") + joinMoves(moves);
    }
    writeCommand(command);
}

void EngineProcess::go(const GoLimits& limits)
{
    QStringList parts{QStringLiteral("go")};
    const auto add = [&parts](const char* key, const auto& value) {
        if (value) {
            parts.push_back(QString::fromLatin1(key));
            parts.push_back(QString::number(*value));
        }
    };

    add("wtime", limits.whiteTimeMs);
    add("btime", limits.blackTimeMs);
    add("winc", limits.whiteIncrementMs);
    add("binc", limits.blackIncrementMs);
    add("movestogo", limits.movesToGo);
    add("depth", limits.depth);
    add("nodes", limits.nodes);
    add("movetime", limits.moveTimeMs);

    if (limits.ponder) parts.push_back(QStringLiteral("ponder"));
    if (limits.infinite) parts.push_back(QStringLiteral("infinite"));
    writeCommand(parts.join(QLatin1Char(' ')));
}

void EngineProcess::stopSearch()
{
    writeCommand(QStringLiteral("stop"));
}

void EngineProcess::quit()
{
    writeCommand(QStringLiteral("quit"));
}

void EngineProcess::shutdown(int gracefulTimeoutMs, int terminateTimeoutMs)
{
    if (process_->state() == QProcess::NotRunning) {
        if (shuttingDown_) {
            shuttingDown_ = false;
        }
        emit shutdownCompleted();
        return;
    }

    if (shuttingDown_) {
        return;
    }

    shuttingDown_ = true;
    handshakeTimer_->stop();
    terminateTimeoutMs_ = std::max(0, terminateTimeoutMs);

    // A process in Starting state cannot receive commands yet. The started
    // handler will send quit; the grace timer remains the bounded fallback.
    // For a running engine, stop an active search before requesting exit.
    if (process_->state() == QProcess::Running) {
        writeCommand(QStringLiteral("stop"));
        writeCommand(QStringLiteral("quit"));
    }

    if (gracefulTimeoutMs <= 0) {
        process_->terminate();
        killTimer_->start(terminateTimeoutMs_);
    } else {
        shutdownTimer_->start(gracefulTimeoutMs);
    }
}

bool EngineProcess::isRunning() const
{
    return process_->state() != QProcess::NotRunning;
}

bool EngineProcess::isUciReady() const noexcept
{
    return uciReady_;
}

void EngineProcess::readStandardOutput()
{
    outputBuffer_.append(process_->readAllStandardOutput());

    qsizetype newline = -1;
    while ((newline = outputBuffer_.indexOf('\n')) >= 0) {
        const QByteArray line = outputBuffer_.left(newline).trimmed();
        outputBuffer_.remove(0, newline + 1);
        if (!line.isEmpty()) {
            processLine(line);
        }
    }
}

void EngineProcess::processLine(const QByteArray& bytes)
{
    const QString line = QString::fromUtf8(bytes);
    emit protocolLineReceived(line);

    if (line == QStringLiteral("uciok")) {
        handshakeTimer_->stop();
        uciReady_ = true;
        emit uciHandshakeCompleted();
        return;
    }
    if (line == QStringLiteral("readyok")) {
        emit readyForCommand();
        return;
    }

    if (line.startsWith(QStringLiteral("id name "))) {
        emit engineNameReceived(line.mid(8).trimmed());
        return;
    }
    if (line.startsWith(QStringLiteral("id author "))) {
        emit authorReceived(line.mid(10).trimmed());
        return;
    }

    const auto encoded = bytes.toStdString();
    if (const auto option = parseOption(encoded)) {
        emit optionDiscovered(*option);
        return;
    }
    if (const auto info = parseInfo(encoded)) {
        emit infoReceived(*info);
        return;
    }
    if (const auto bestMove = parseBestMove(encoded)) {
        emit bestMoveReceived(*bestMove);
    }
}

void EngineProcess::writeCommand(const QString& command)
{
    if (process_->state() != QProcess::Running) {
        emit engineErrorOccurred(QStringLiteral("Cannot send a UCI command: engine is not running."));
        return;
    }

    const QByteArray data = command.toUtf8() + '\n';
    if (process_->write(data) == -1) {
        emit engineErrorOccurred(QStringLiteral("Failed to write a command to the engine process."));
    }
}

void EngineProcess::handleProcessError()
{
    emit engineErrorOccurred(process_->errorString());

    // FailedToStart does not produce QProcess::finished(). If shutdown was
    // requested during Starting, complete that lifecycle explicitly.
    if (shuttingDown_ && process_->state() == QProcess::NotRunning) {
        handshakeTimer_->stop();
        shutdownTimer_->stop();
        killTimer_->stop();
        shuttingDown_ = false;
        emit shutdownCompleted();
    }
}

} // namespace chesslab::uci
