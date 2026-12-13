#include "chesslab/match/engine_match_controller.hpp"

#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int runFakeEngine(const QString& mode)
{
    std::string line;
    int moveCount = 0;
    bool testOptionApplied = false;
    bool chess960Disabled = false;
    while (std::getline(std::cin, line)) {
        if (line == "uci") {
            std::cout << "id name ChessLab Fake " << mode.toStdString()
                      << "\nid author ChessLab tests\n"
                      << "option name TestOption type spin default 1 min 0 max 100\n"
                      << "option name UCI_Chess960 type check default false\n"
                      << "uciok\n" << std::flush;
        } else if (line == "setoption name TestOption value 42") {
            testOptionApplied = true;
        } else if (line == "setoption name UCI_Chess960 value false") {
            chess960Disabled = true;
        } else if (line == "isready") {
            std::cout << "readyok\n" << std::flush;
        } else if (line.rfind("position ", 0) == 0) {
            moveCount = 0;
            const auto marker = line.find(" moves ");
            if (marker != std::string::npos) {
                const std::string moves = line.substr(marker + 7);
                for (const char ch : moves) if (ch == ' ') ++moveCount;
                if (!moves.empty()) ++moveCount;
            }
        } else if (line == "go" || line.rfind("go ", 0) == 0) {
            if (mode == QStringLiteral("crash")) return EXIT_FAILURE;
            if (mode == QStringLiteral("option-check")) {
                std::cout << "bestmove "
                          << (testOptionApplied && chess960Disabled ? "e2e4" : "e2e5")
                          << "\n" << std::flush;
            } else if (mode == QStringLiteral("depth-check")) {
                std::cout << "bestmove " << (line == "go depth 14" ? "e2e4" : "e2e5")
                          << "\n" << std::flush;
            } else if (mode == QStringLiteral("nodes-check")) {
                std::cout << "bestmove " << (line == "go nodes 123456" ? "e2e4" : "e2e5")
                          << "\n" << std::flush;
            } else if (mode == QStringLiteral("illegal")) {
                std::cout << "bestmove e2e5\n" << std::flush;
            } else if (mode == QStringLiteral("wait")) {
                // Stay alive until the controller sends quit after Stop.
            } else {
                std::string move = "0000";
                if (mode == QStringLiteral("white")) {
                    if (moveCount == 0) move = "f2f3";
                    if (moveCount == 2) move = "g2g4";
                } else if (mode == QStringLiteral("black")) {
                    if (moveCount == 1) move = "e7e5";
                    if (moveCount == 3) move = "d8h4";
                }
                std::cout << "bestmove " << move << "\n" << std::flush;
            }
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

chesslab::match::MatchConfig configFor(const QString& whiteMode,
                                       const QString& blackMode)
{
    chesslab::match::MatchConfig config;
    config.whiteEngine.program = QCoreApplication::applicationFilePath();
    config.whiteEngine.arguments = {QStringLiteral("--fake-engine"), whiteMode};
    config.blackEngine.program = QCoreApplication::applicationFilePath();
    config.blackEngine.arguments = {QStringLiteral("--fake-engine"), blackMode};
    config.timeControl.whiteInitialMs = 10'000;
    config.timeControl.blackInitialMs = 10'000;
    return config;
}

bool waitForState(chesslab::match::EngineMatchController& controller,
                  chesslab::match::MatchState expected, int timeoutMs = 3000)
{
    if (controller.state() == expected) return true;
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(&controller, &chesslab::match::EngineMatchController::stateChanged,
                     &loop, [&loop](chesslab::match::MatchState) { loop.quit(); });
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    timeout.start(timeoutMs);
    while (controller.state() != expected && timeout.isActive()) loop.exec();
    return controller.state() == expected;
}

void waitForFinish(chesslab::match::EngineMatchController& controller)
{
    require(waitForState(controller, chesslab::match::MatchState::Finished),
            "match reaches Finished before timeout");
}

void testCheckmate()
{
    using namespace chesslab::match;
    EngineMatchController controller;
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(&controller, &EngineMatchController::matchFinished, &loop, &QEventLoop::quit);
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    require(controller.start(configFor(QStringLiteral("white"), QStringLiteral("black"))), "valid match starts");
    timeout.start(5000);
    if (controller.state() != MatchState::Finished) loop.exec();
    const auto result = controller.result();
    require(controller.state() == MatchState::Finished && result.has_value(),
            "checkmate match finishes with a result");
    require(result->outcome == chesslab::chess::GameOutcome::BlackWins,
            "black wins the forced mate");
    require(result->reason == MatchEndReason::Checkmate && result->moves.size() == 4,
            "checkmate reason and four moves are recorded");
}

void testStopIsNoResult()
{
    using namespace chesslab::match;
    EngineMatchController controller;
    require(controller.start(configFor(QStringLiteral("wait"), QStringLiteral("wait"))), "stoppable match starts");
    require(waitForState(controller, MatchState::Running), "stoppable match reaches Running");
    controller.stop();
    const auto result = controller.result();
    require(controller.state() == MatchState::Finished && result.has_value(),
            "stopped match is finalized");
    require(result->outcome == chesslab::chess::GameOutcome::NoResult,
            "stopping is not recorded as a draw");
    require(result->reason == MatchEndReason::Aborted,
            "stopping records Aborted reason");
}

void testIllegalMoveForfeits()
{
    using namespace chesslab::match;
    EngineMatchController controller;
    require(controller.start(configFor(QStringLiteral("illegal"), QStringLiteral("wait"))), "illegal-move match starts");
    waitForFinish(controller);
    const auto result = controller.result();
    require(result && result->outcome == chesslab::chess::GameOutcome::BlackWins,
            "the opponent wins when White returns an illegal move");
    require(result->reason == MatchEndReason::IllegalMove,
            "illegal move is retained as the termination reason");
}

void testEngineCrashForfeits()
{
    using namespace chesslab::match;
    EngineMatchController controller;
    require(controller.start(configFor(QStringLiteral("crash"), QStringLiteral("wait"))), "crash-test match starts");
    waitForFinish(controller);
    const auto result = controller.result();
    require(result && result->outcome == chesslab::chess::GameOutcome::BlackWins,
            "the opponent wins when White's engine crashes");
    require(result->reason == MatchEndReason::EngineError,
            "engine crash is retained as the termination reason");
}

void testConfiguredOptionsAreApplied()
{
    using namespace chesslab::match;
    EngineMatchController controller;
    auto config = configFor(QStringLiteral("option-check"), QStringLiteral("wait"));
    config.whiteEngine.options.emplace("TestOption", std::string("42"));
    // A saved profile value must not override the selected standard variant.
    config.whiteEngine.options.emplace("UCI_Chess960", std::string("true"));

    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    bool firstMoveObserved = false;
    QObject::connect(&controller, &EngineMatchController::movePlayed,
                     &loop, [&](Side, const QString& move) {
                         firstMoveObserved = move == QStringLiteral("e2e4");
                         loop.quit();
                     });
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);

    require(controller.start(config), "configured-option match starts");
    timeout.start(5000);
    if (!firstMoveObserved) loop.exec();
    require(firstMoveObserved,
            "saved engine options are applied and standard chess disables UCI_Chess960");
    controller.stop();
}

void testDepthAndNodeLimitedSearches()
{
    using namespace chesslab::match;
    const auto verifyFirstMove = [](MatchConfig config, const QString& label) {
        EngineMatchController controller;
        QEventLoop loop;
        QTimer timeout;
        timeout.setSingleShot(true);
        bool expectedMove = false;
        QObject::connect(&controller, &EngineMatchController::movePlayed,
                         &loop, [&](Side, const QString& move) {
                             expectedMove = move == QStringLiteral("e2e4");
                             loop.quit();
                         });
        QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
        require(controller.start(config), "search-limited match starts");
        timeout.start(5000);
        if (!expectedMove) loop.exec();
        require(expectedMove, label.toStdString().c_str());
        controller.stop();
    };

    auto depthConfig = configFor(QStringLiteral("depth-check"), QStringLiteral("wait"));
    depthConfig.timeControl = TimeControl::unlimited();
    depthConfig.depthLimit = 14;
    verifyFirstMove(depthConfig, QStringLiteral("depth limit is sent to the engine"));

    auto nodeConfig = configFor(QStringLiteral("nodes-check"), QStringLiteral("wait"));
    nodeConfig.timeControl = TimeControl::unlimited();
    nodeConfig.nodeLimit = 123456;
    verifyFirstMove(nodeConfig, QStringLiteral("node limit is sent to the engine"));
}

void testInvalidConfigRejected()
{
    using namespace chesslab::match;
    EngineMatchController controller;
    auto config = configFor("white", "black");
    config.depthLimit = 0;
    config.timeControl = TimeControl::unlimited();
    require(!controller.start(config), "zero depth is rejected");
    require(controller.state() == MatchState::Idle && !controller.result(),
            "invalid configuration does not create a match result");
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    const auto arguments = app.arguments();
    if (arguments.size() >= 3 && arguments[1] == QStringLiteral("--fake-engine"))
        return runFakeEngine(arguments[2]);

    testCheckmate();
    testStopIsNoResult();
    testIllegalMoveForfeits();
    testEngineCrashForfeits();
    testConfiguredOptionsAreApplied();
    testDepthAndNodeLimitedSearches();
    testInvalidConfigRejected();
    std::cout << "All ChessLab engine match controller tests passed.\n";
    return EXIT_SUCCESS;
}
