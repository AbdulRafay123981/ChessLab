#include "chesslab/uci/engine_process.hpp"

#include <QCoreApplication>
#include <QEventLoop>
#include <QString>
#include <QTimer>

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

namespace {

int runSmokeTest(const QString& executable)
{
    using namespace chesslab::uci;

    EngineProcess engine;
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);

    QString engineName;
    QString failure;
    std::vector<std::string> optionNames;
    std::optional<BestMove> bestMove;
    int deepestSearch = 0;
    bool searchStarted = false;

    QObject::connect(&engine, &EngineProcess::engineNameReceived,
                     &loop, [&](const QString& name) {
                         engineName = name;
                     });

    QObject::connect(&engine, &EngineProcess::optionDiscovered,
                     &loop, [&](const EngineOption& option) {
                         optionNames.push_back(option.name);
                     });

    QObject::connect(&engine, &EngineProcess::uciHandshakeCompleted,
                     &loop, [&] {
                         engine.setOption("Threads", std::string("2"));
                         engine.setOption("Hash", std::string("64"));
                         engine.requestReady();
                     });

    QObject::connect(&engine, &EngineProcess::readyForCommand,
                     &loop, [&] {
                         if (searchStarted) {
                             return;
                         }
                         searchStarted = true;
                         engine.setPositionStart();
                         GoLimits limits;
                         limits.depth = 10;
                         engine.go(limits);
                     });

    QObject::connect(&engine, &EngineProcess::infoReceived,
                     &loop, [&](const EngineInfo& info) {
                         if (info.depth) {
                             deepestSearch = std::max(deepestSearch, *info.depth);
                         }
                     });

    QObject::connect(&engine, &EngineProcess::bestMoveReceived,
                     &loop, [&](const BestMove& move) {
                         bestMove = move;
                         engine.quit();
                         loop.quit();
                     });

    QObject::connect(&engine, &EngineProcess::engineErrorOccurred,
                     &loop, [&](const QString& message) {
                         failure = message;
                         loop.quit();
                     });

    QObject::connect(&timeout, &QTimer::timeout, &loop, [&] {
        failure = QStringLiteral("Timed out waiting for the engine's UCI response.");
        loop.quit();
    });

    engine.start(executable);
    timeout.start(20'000);
    loop.exec();
    timeout.stop();

    if (!failure.isEmpty()) {
        std::cerr << "FAILED: " << failure.toStdString() << '\n';
        return 1;
    }
    if (!bestMove || bestMove->move.empty() || bestMove->move == "0000") {
        std::cerr << "FAILED: engine did not return a usable bestmove.\n";
        return 1;
    }

    const auto hasOption = [&](const std::string& name) {
        return std::find(optionNames.begin(), optionNames.end(), name)
            != optionNames.end();
    };
    if (!hasOption("Threads") || !hasOption("Hash")
        || !hasOption("UCI_Chess960")) {
        std::cerr << "FAILED: expected Stockfish UCI options were not discovered.\n";
        return 1;
    }
    if (deepestSearch < 10) {
        std::cerr << "FAILED: engine did not report completing depth 10.\n";
        return 1;
    }

    std::cout << "Engine: " << engineName.toStdString() << '\n'
              << "Discovered UCI options: " << optionNames.size() << '\n'
              << "Completed depth: " << deepestSearch << '\n'
              << "Best move: " << bestMove->move;
    if (bestMove->ponder) {
        std::cout << " (ponder " << *bestMove->ponder << ')';
    }
    std::cout << '\n'
              << "Real-engine UCI smoke test passed.\n";
    return 0;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication application(argc, argv);
    const auto arguments = application.arguments();

    if (arguments.size() != 2) {
        std::cerr << "Usage: chesslab_uci_smoke <engine-executable>\n";
        return 2;
    }

    return runSmokeTest(arguments[1]);
}
