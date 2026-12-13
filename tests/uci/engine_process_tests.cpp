#include "chesslab/uci/engine_process.hpp"

#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <QThread>

#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    QCoreApplication application(argc, argv);
    const auto arguments = application.arguments();

    // Child modes let this test executable act as deterministic fake engines.
    if (arguments.size() == 2 && arguments[1] == QStringLiteral("--silent-engine")) {
        QThread::sleep(5);
        return EXIT_SUCCESS;
    }
    if (arguments.size() == 2 && arguments[1] == QStringLiteral("--crash-engine")) {
        return 7;
    }
    if (arguments.size() == 2 && arguments[1] == QStringLiteral("--fake-uci-engine")) {
        std::string line;
        while (std::getline(std::cin, line)) {
            if (line == "uci") {
                std::cout << "id name ChessLab Test Engine\nuciok\n" << std::flush;
            } else if (line == "go infinite") {
                // Remain in search until the parent sends stop.
            } else if (line == "stop") {
                std::cout << "bestmove e2e4\n" << std::flush;
            } else if (line == "quit") {
                return EXIT_SUCCESS;
            }
        }
        return EXIT_SUCCESS;
    }

    chesslab::uci::EngineProcess engine;
    engine.setHandshakeTimeout(100);

    QEventLoop loop;
    QTimer safetyTimeout;
    safetyTimeout.setSingleShot(true);
    QObject::connect(&safetyTimeout, &QTimer::timeout,
                     &loop, &QEventLoop::quit);

    bool handshakeTimedOut = false;
    QObject::connect(&engine, &chesslab::uci::EngineProcess::engineErrorOccurred,
                     &loop, [&](const QString& message) {
                         if (message.contains(QStringLiteral("UCI handshake"))) {
                             handshakeTimedOut = true;
                         } else {
                             std::cerr << "Unexpected engine error: "
                                       << message.toStdString() << '\n';
                         }
                     });
    QObject::connect(&engine, &chesslab::uci::EngineProcess::processFinished,
                     &loop, &QEventLoop::quit);

    engine.start(QCoreApplication::applicationFilePath(),
                 {QStringLiteral("--silent-engine")});
    safetyTimeout.start(3000);
    loop.exec();
    safetyTimeout.stop();

    if (!handshakeTimedOut || engine.isRunning()) {
        std::cerr << "FAILED: silent engine handshake timeout/termination.\n";
        return EXIT_FAILURE;
    }
    std::cout << "UCI handshake timeout test passed.\n";

    // Verify that an unsolicited child-process exit is surfaced.
    bool unexpectedExitObserved = false;
    QObject::connect(&engine, &chesslab::uci::EngineProcess::processFinished,
                     &loop, [&](int exitCode, QProcess::ExitStatus status) {
                         unexpectedExitObserved = exitCode == 7
                             && status == QProcess::NormalExit;
                         loop.quit();
                     });
    engine.setHandshakeTimeout(0);
    engine.start(QCoreApplication::applicationFilePath(),
                 {QStringLiteral("--crash-engine")});
    safetyTimeout.start(3000);
    loop.exec();
    safetyTimeout.stop();

    if (!unexpectedExitObserved) {
        std::cerr << "FAILED: unexpected engine exit was not reported.\n";
        return EXIT_FAILURE;
    }
    std::cout << "Unexpected engine exit test passed.\n";

    // Start a responsive fake UCI engine, begin an infinite search, and shut
    // it down. The fake engine only exits after it receives stop and quit.
    bool handshakeCompleted = false;
    bool bestMoveReceived = false;
    bool shutdownCompleted = false;
    QObject::connect(&engine, &chesslab::uci::EngineProcess::uciHandshakeCompleted,
                     &loop, [&] {
                         handshakeCompleted = true;
                         chesslab::uci::GoLimits limits;
                         limits.infinite = true;
                         engine.go(limits);
                         QTimer::singleShot(50, &engine, [&engine] {
                             engine.shutdown(500, 100);
                         });
                     });
    QObject::connect(&engine, &chesslab::uci::EngineProcess::bestMoveReceived,
                     &loop, [&](const chesslab::uci::BestMove&) {
                         bestMoveReceived = true;
                     });
    QObject::connect(&engine, &chesslab::uci::EngineProcess::shutdownCompleted,
                     &loop, [&] {
                         shutdownCompleted = true;
                         loop.quit();
                     });

    engine.start(QCoreApplication::applicationFilePath(),
                 {QStringLiteral("--fake-uci-engine")});
    safetyTimeout.start(3000);
    loop.exec();
    safetyTimeout.stop();

    if (!handshakeCompleted || !bestMoveReceived
        || !shutdownCompleted || engine.isRunning()) {
        std::cerr << "FAILED: shutdown during active search did not complete cleanly.\n";
        return EXIT_FAILURE;
    }
    std::cout << "Active-search shutdown test passed.\n";

    // Exercise the Starting-state race: shutdown is requested immediately
    // after start(), before the QProcess::started callback is guaranteed.
    bool startupShutdownCompleted = false;
    QObject::connect(&engine, &chesslab::uci::EngineProcess::shutdownCompleted,
                     &loop, [&] {
                         startupShutdownCompleted = true;
                         loop.quit();
                     });
    engine.start(QCoreApplication::applicationFilePath(),
                 {QStringLiteral("--fake-uci-engine")});
    engine.shutdown(500, 100);
    safetyTimeout.start(3000);
    loop.exec();
    safetyTimeout.stop();

    if (!startupShutdownCompleted || engine.isRunning()) {
        std::cerr << "FAILED: shutdown during process startup did not complete.\n";
        return EXIT_FAILURE;
    }
    std::cout << "Startup-race shutdown test passed.\\n";

    return EXIT_SUCCESS;
}
