#include "chesslab/match/engine_match_controller.hpp"

#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int runFakeEngine(const QString& side)
{
    std::string line;
    int moveCount = 0;

    while (std::getline(std::cin, line)) {
        if (line == "uci") {
            std::cout << "id name ChessLab Fake " << side.toStdString() << "\n"
                      << "id author ChessLab tests\n"
                      << "uciok\n" << std::flush;
        } else if (line == "isready") {
            std::cout << "readyok\n" << std::flush;
        } else if (line.rfind("position ", 0) == 0) {
            moveCount = 0;
            const auto movesMarker = line.find(" moves ");
            if (movesMarker != std::string::npos) {
                const std::string moves = line.substr(movesMarker + 7);
                for (const char ch : moves) {
                    if (ch == ' ') {
                        ++moveCount;
                    }
                }
                if (!moves.empty()) {
                    ++moveCount;
                }
            }
        } else if (line == "go" || line.rfind("go ", 0) == 0) {
            std::string move = "0000";
            if (side == QStringLiteral("white")) {
                if (moveCount == 0) move = "f2f3";
                if (moveCount == 2) move = "g2g4";
            } else {
                if (moveCount == 1) move = "e7e5";
                if (moveCount == 3) move = "d8h4";
            }
            std::cout << "bestmove " << move << "\n" << std::flush;
        } else if (line == "quit") {
            break;
        }
    }

    return EXIT_SUCCESS;
}

void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testTwoFakeEnginesPlayToCheckmate()
{
    using namespace chesslab::match;

    EngineMatchController controller;
    MatchConfig config;
    config.whiteEngine.program = QCoreApplication::applicationFilePath();
    config.whiteEngine.arguments = {QStringLiteral("--fake-engine"),
                                    QStringLiteral("white")};
    config.blackEngine.program = QCoreApplication::applicationFilePath();
    config.blackEngine.arguments = {QStringLiteral("--fake-engine"),
                                    QStringLiteral("black")};
    config.timeControl.whiteInitialMs = 10'000;
    config.timeControl.blackInitialMs = 10'000;

    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(&controller, &EngineMatchController::matchFinished,
                     &loop, &QEventLoop::quit);
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);

    require(controller.start(config), "controller accepts a valid two-engine match");
    timeout.start(5'000);
    if (controller.state() != MatchState::Finished) {
        loop.exec();
    }

    require(controller.state() == MatchState::Finished,
            "both fake engines complete a match before the timeout");
    const auto result = controller.result();
    require(result.has_value(), "completed match exposes a result");
    require(result->outcome == chesslab::chess::GameOutcome::BlackWins,
            "black wins the forced checkmate sequence");
    require(result->reason == MatchEndReason::Checkmate,
            "match ends specifically by checkmate");
    require(result->moves.size() == 4,
            "controller records all four engine moves");
    require(result->moves[0] == "f2f3"
            && result->moves[1] == "e7e5"
            && result->moves[2] == "g2g4"
            && result->moves[3] == "d8h4",
            "moves are received and applied in alternating order");
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    const auto arguments = app.arguments();

    if (arguments.size() >= 3
        && arguments[1] == QStringLiteral("--fake-engine")) {
        return runFakeEngine(arguments[2]);
    }

    testTwoFakeEnginesPlayToCheckmate();
    std::cout << "All ChessLab engine match controller tests passed.\n";
    return EXIT_SUCCESS;
}
