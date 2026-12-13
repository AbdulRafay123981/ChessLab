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
    connect(handshakeTimer_, &QTimer::timeout, this, [this] {
        if (uciReady_ || process_->state() == QProcess::NotRunning) {
            return;
        }

        emit engineErrorOccurred(
            QStringLiteral("Timed out waiting for the engine's UCI handshake."));
        process_->terminate();
    });

    connect(process_, &QProcess::started, this, [this] {
        outputBuffer_.clear();
        uciReady_ = false;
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
                uciReady_ = false;
                emit processFinished(exitCode, status);
            });
}

EngineProcess::~EngineProcess()
{
    if (process_->state() == QProcess::NotRunning) {
        return;
    }

    writeCommand(QStringLiteral("quit"));
    if (!process_->waitForFinished(500)) {
        process_->terminate();
        if (!process_->waitForFinished(500)) {
            process_->kill();
            process_->waitForFinished(500);
        }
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
}

} // namespace chesslab::uci
