#include "chesslab/uci/engine_process.hpp"

#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <QThread>

#include <cstdlib>
#include <iostream>

int main(int argc, char* argv[])
{
    QCoreApplication application(argc, argv);
    const auto arguments = application.arguments();

    // Child mode: deliberately behave like a broken engine that never answers "uci".
    if (arguments.size() == 2 && arguments[1] == QStringLiteral("--silent-engine")) {
        QThread::sleep(5);
        return EXIT_SUCCESS;
    }

    chesslab::uci::EngineProcess engine;
    engine.setHandshakeTimeout(100);

    QEventLoop loop;
    QTimer safetyTimeout;
    safetyTimeout.setSingleShot(true);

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
    QObject::connect(&safetyTimeout, &QTimer::timeout,
                     &loop, &QEventLoop::quit);

    engine.start(QCoreApplication::applicationFilePath(),
                 {QStringLiteral("--silent-engine")});
    safetyTimeout.start(3'000);
    loop.exec();

    if (!handshakeTimedOut) {
        std::cerr << "FAILED: silent engine did not trigger the handshake timeout.\n";
        return EXIT_FAILURE;
    }
    if (engine.isRunning()) {
        std::cerr << "FAILED: timed-out engine process was not terminated.\n";
        return EXIT_FAILURE;
    }

    std::cout << "UCI handshake timeout test passed.\n";

    // Start another silent child and verify shutdown escalates asynchronously.
    bool shutdownCompleted = false;
    QObject::connect(&engine, &chesslab::uci::EngineProcess::shutdownCompleted,
                     &loop, [&] {
                         shutdownCompleted = true;
                         loop.quit();
                     });
    engine.setHandshakeTimeout(0);
    engine.start(QCoreApplication::applicationFilePath(),
                 {QStringLiteral("--silent-engine")});
    QTimer::singleShot(100, &engine, [&engine] {
        engine.shutdown(50, 100);
    });
    safetyTimeout.start(3'000);
    loop.exec();
    safetyTimeout.stop();

    if (!shutdownCompleted || engine.isRunning()) {
        std::cerr << "FAILED: asynchronous shutdown did not complete cleanly.\n";
        return EXIT_FAILURE;
    }

    std::cout << "Asynchronous UCI shutdown test passed.\n";
    return EXIT_SUCCESS;
}
