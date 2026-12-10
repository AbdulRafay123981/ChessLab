#include "chesslab/ui/main_window.hpp"

#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSizePolicy>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <iterator>

namespace chesslab::ui {
namespace {

QString pieceGlyph(QChar piece)
{
    switch (piece.unicode()) {
    case 'K': return QString::fromUtf8("♔");
    case 'Q': return QString::fromUtf8("♕");
    case 'R': return QString::fromUtf8("♖");
    case 'B': return QString::fromUtf8("♗");
    case 'N': return QString::fromUtf8("♘");
    case 'P': return QString::fromUtf8("♙");
    case 'k': return QString::fromUtf8("♚");
    case 'q': return QString::fromUtf8("♛");
    case 'r': return QString::fromUtf8("♜");
    case 'b': return QString::fromUtf8("♝");
    case 'n': return QString::fromUtf8("♞");
    case 'p': return QString::fromUtf8("♟︎");
    default: return {};
    }
}

QString scoreText(const uci::EngineInfo& info)
{
    if (!info.score) {
        return QStringLiteral("Evaluation: —");
    }

    QString score;
    if (info.score->type == uci::ScoreType::Mate) {
        score = QStringLiteral("#%1").arg(info.score->value);
    } else {
        const double pawns = static_cast<double>(info.score->value) / 100.0;
        score = QStringLiteral("%1%2")
                    .arg(pawns >= 0.0 ? QStringLiteral("+") : QString())
                    .arg(pawns, 0, 'f', 2);
    }

    if (info.score->lowerBound) score += QStringLiteral(" lowerbound");
    if (info.score->upperBound) score += QStringLiteral(" upperbound");
    return QStringLiteral("Evaluation: ") + score;
}

QString pvText(const uci::EngineInfo& info)
{
    if (info.principalVariation.empty()) {
        return QStringLiteral("PV: —");
    }

    QStringList moves;
    for (const auto& move : info.principalVariation) {
        moves.push_back(QString::fromStdString(move));
    }
    return QStringLiteral("PV: ") + moves.mid(0, 12).join(QLatin1Char(' '));
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("ChessLab"));
    resize(1180, 820);
    setMinimumSize(980, 700);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    auto* heading = new QLabel(QStringLiteral("ChessLab  ·  Engine Match"), central);
    QFont headingFont = heading->font();
    headingFont.setPointSize(18);
    headingFont.setBold(true);
    heading->setFont(headingFont);
    root->addWidget(heading);

    auto* content = new QHBoxLayout;
    content->setSpacing(18);
    root->addLayout(content, 1);

    auto* boardColumn = new QVBoxLayout;
    content->addLayout(boardColumn, 3);
    createBoard();
    auto* boardContainer = new QWidget(central);
    auto* boardLayout = new QGridLayout(boardContainer);
    boardLayout->setSpacing(0);
    boardLayout->setContentsMargins(0, 0, 0, 0);
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            boardLayout->addWidget(boardSquares_[row][column], row, column);
        }
    }
    boardColumn->addWidget(boardContainer, 1);
    renderBoard("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

    auto* rightColumn = new QVBoxLayout;
    content->addLayout(rightColumn, 2);

    auto* setupGroup = new QGroupBox(QStringLiteral("Match setup"), central);
    auto* setupLayout = new QVBoxLayout(setupGroup);
    auto addEngineRow = [setupLayout, central](const QString& labelText,
                                                QLineEdit*& field,
                                                QPushButton*& browse,
                                                auto callback) {
        auto* label = new QLabel(labelText, central);
        field = new QLineEdit(central);
        field->setPlaceholderText(QStringLiteral("Select a UCI engine executable"));
        browse = new QPushButton(QStringLiteral("Browse…"), central);
        auto* row = new QHBoxLayout;
        row->addWidget(field, 1);
        row->addWidget(browse);
        setupLayout->addWidget(label);
        setupLayout->addLayout(row);
        QObject::connect(browse, &QPushButton::clicked, central, callback);
    };

    QPushButton* whiteBrowse = nullptr;
    QPushButton* blackBrowse = nullptr;
    addEngineRow(QStringLiteral("White engine"), whiteEnginePath_, whiteBrowse,
                 [this] { chooseWhiteEngine(); });
    addEngineRow(QStringLiteral("Black engine"), blackEnginePath_, blackBrowse,
                 [this] { chooseBlackEngine(); });

    setupLayout->addWidget(new QLabel(QStringLiteral("Time control"), setupGroup));
    timeControlBox_ = new QComboBox(setupGroup);
    timeControlBox_->addItems({
        QStringLiteral("Bullet · 1+0"),
        QStringLiteral("Bullet · 2+1"),
        QStringLiteral("Blitz · 3+0"),
        QStringLiteral("Blitz · 3+2"),
        QStringLiteral("Blitz · 5+0"),
        QStringLiteral("Rapid · 10+0"),
        QStringLiteral("Rapid · 15+10")
    });
    timeControlBox_->setCurrentIndex(3);
    setupLayout->addWidget(timeControlBox_);

    auto* actions = new QHBoxLayout;
    startButton_ = new QPushButton(QStringLiteral("Start match"), setupGroup);
    stopButton_ = new QPushButton(QStringLiteral("Stop match"), setupGroup);
    stopButton_->setEnabled(false);
    actions->addWidget(startButton_);
    actions->addWidget(stopButton_);
    setupLayout->addLayout(actions);
    rightColumn->addWidget(setupGroup);

    auto* clocksGroup = new QGroupBox(QStringLiteral("Clocks"), central);
    auto* clocksLayout = new QVBoxLayout(clocksGroup);
    whiteClockLabel_ = new QLabel(QStringLiteral("White   05:00.0"), clocksGroup);
    blackClockLabel_ = new QLabel(QStringLiteral("Black   05:00.0"), clocksGroup);
    for (auto* label : {whiteClockLabel_, blackClockLabel_}) {
        QFont font = label->font();
        font.setPointSize(18);
        font.setBold(true);
        label->setFont(font);
        clocksLayout->addWidget(label);
    }
    rightColumn->addWidget(clocksGroup);

    auto* enginesGroup = new QGroupBox(QStringLiteral("Live engine information"), central);
    auto* enginesLayout = new QVBoxLayout(enginesGroup);
    whiteInfoLabel_ = new QLabel(QStringLiteral("White: waiting for match"), enginesGroup);
    blackInfoLabel_ = new QLabel(QStringLiteral("Black: waiting for match"), enginesGroup);
    whiteInfoLabel_->setWordWrap(true);
    blackInfoLabel_->setWordWrap(true);
    enginesLayout->addWidget(whiteInfoLabel_);
    enginesLayout->addWidget(blackInfoLabel_);
    rightColumn->addWidget(enginesGroup);

    auto* movesGroup = new QGroupBox(QStringLiteral("Moves (UCI)"), central);
    auto* movesLayout = new QVBoxLayout(movesGroup);
    moveList_ = new QListWidget(movesGroup);
    movesLayout->addWidget(moveList_);
    rightColumn->addWidget(movesGroup, 1);

    statusLabel_ = new QLabel(QStringLiteral("Choose two UCI engines to begin."), central);
    statusLabel_->setWordWrap(true);
    root->addWidget(statusLabel_);

    setCentralWidget(central);

    connect(startButton_, &QPushButton::clicked,
            this, &MainWindow::startMatch);
    connect(stopButton_, &QPushButton::clicked,
            this, &MainWindow::stopMatch);

    displayTimer_ = new QTimer(this);
    displayTimer_->setInterval(50);
    connect(displayTimer_, &QTimer::timeout,
            this, &MainWindow::refreshClocks);
}

void MainWindow::createBoard()
{
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            auto* square = new QLabel;
            square->setAlignment(Qt::AlignCenter);
            square->setMinimumSize(58, 58);
            square->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            QFont font(QStringLiteral("Segoe UI Symbol"));
            font.setPointSize(34);
            square->setFont(font);
            boardSquares_[row][column] = square;
        }
    }
}

void MainWindow::renderBoard(const std::string& fen)
{
    const auto separator = fen.find(' ');
    const QString placement = QString::fromStdString(fen.substr(0, separator));
    const QStringList ranks = placement.split(QLatin1Char('/'));
    if (ranks.size() != 8) {
        return;
    }

    QChar pieces[8][8];
    for (auto& rank : pieces) {
        std::fill(std::begin(rank), std::end(rank), QChar());
    }

    for (int row = 0; row < 8; ++row) {
        int column = 0;
        for (const QChar token : ranks[row]) {
            if (token.isDigit()) {
                column += token.digitValue();
                continue;
            }
            if (column >= 8) break;
            pieces[row][column++] = token;
        }
        if (column != 8) {
            return;
        }
    }

    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            auto* square = boardSquares_[row][column];
            square->setText(pieceGlyph(pieces[row][column]));
            const bool light = ((row + column) % 2) == 0;
            square->setStyleSheet(light
                ? QStringLiteral("background:#F0D9B5;color:#202020;border:0;")
                : QStringLiteral("background:#B58863;color:#202020;border:0;"));
        }
    }
}

void MainWindow::chooseWhiteEngine()
{
    const auto path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Choose White engine"));
    if (!path.isEmpty()) whiteEnginePath_->setText(path);
}

void MainWindow::chooseBlackEngine()
{
    const auto path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Choose Black engine"));
    if (!path.isEmpty()) blackEnginePath_->setText(path);
}

match::TimeControl MainWindow::selectedTimeControl() const
{
    static const int baseSeconds[] = {60, 120, 180, 180, 300, 600, 900};
    static const int incrementSeconds[] = {0, 1, 0, 2, 0, 0, 10};
    const int index = std::clamp(timeControlBox_->currentIndex(), 0, 6);

    match::TimeControl control;
    control.whiteInitialMs = static_cast<std::int64_t>(baseSeconds[index]) * 1000;
    control.blackInitialMs = control.whiteInitialMs;
    control.bonusMs = static_cast<std::int64_t>(incrementSeconds[index]) * 1000;
    control.bonusType = incrementSeconds[index] == 0
        ? match::BonusType::None : match::BonusType::FischerIncrement;
    return control;
}

void MainWindow::startMatch()
{
    const QString whitePath = whiteEnginePath_->text().trimmed();
    const QString blackPath = blackEnginePath_->text().trimmed();
    if (!QFileInfo::exists(whitePath) || !QFileInfo(whitePath).isFile()
        || !QFileInfo::exists(blackPath) || !QFileInfo(blackPath).isFile()) {
        QMessageBox::warning(this, QStringLiteral("Engine paths required"),
            QStringLiteral("Select a valid executable for both White and Black."));
        return;
    }

    if (controller_) {
        delete controller_;
        controller_ = nullptr;
    }

    controller_ = new match::EngineMatchController(this);
    match::MatchConfig config;
    config.whiteEngine.program = whitePath;
    config.blackEngine.program = blackPath;
    config.timeControl = selectedTimeControl();

    connect(controller_, &match::EngineMatchController::stateChanged,
            this, &MainWindow::handleStateChanged);
    connect(controller_, &match::EngineMatchController::movePlayed,
            this, [this](match::Side, const QString& move) {
                renderBoard(controller_->position().fen());
                const auto count = controller_->moves().size();
                const auto moveNumber = (count + 1) / 2;
                if ((count % 2) == 1) {
                    moveList_->addItem(QStringLiteral("%1. %2")
                        .arg(moveNumber).arg(move));
                } else if (moveList_->count() > 0) {
                    auto* item = moveList_->item(moveList_->count() - 1);
                    item->setText(item->text() + QStringLiteral("    %1").arg(move));
                }
                moveList_->scrollToBottom();
            });
    connect(controller_, &match::EngineMatchController::engineInfoUpdated,
            this, &MainWindow::refreshEngineInfo);
    connect(controller_, &match::EngineMatchController::matchFinished,
            this, &MainWindow::handleMatchFinished);
    connect(controller_, &match::EngineMatchController::errorOccurred,
            this, &MainWindow::handleError);

    moveList_->clear();
    whiteInfoLabel_->setText(QStringLiteral("White: starting…"));
    blackInfoLabel_->setText(QStringLiteral("Black: starting…"));
    statusLabel_->setText(QStringLiteral("Starting both engines and waiting for UCI readiness…"));

    if (!controller_->start(config)) {
        handleError(controller_->errorString().isEmpty()
            ? QStringLiteral("The match could not be started.")
            : controller_->errorString());
        return;
    }

    setMatchControlsEnabled(false);
    stopButton_->setEnabled(true);
    displayTimer_->start();
    refreshClocks();
}

void MainWindow::stopMatch()
{
    if (controller_) controller_->stop();
}

void MainWindow::refreshClocks()
{
    if (!controller_) return;
    whiteClockLabel_->setText(QStringLiteral("White   %1")
        .arg(formatClock(controller_->remainingMs(match::Side::White))));
    blackClockLabel_->setText(QStringLiteral("Black   %1")
        .arg(formatClock(controller_->remainingMs(match::Side::Black))));
}

QString MainWindow::formatClock(
    const std::optional<std::int64_t>& milliseconds)
{
    if (!milliseconds) return QStringLiteral("∞");
    const auto totalTenths = std::max<std::int64_t>(0, *milliseconds) / 100;
    const auto tenths = totalTenths % 10;
    const auto totalSeconds = totalTenths / 10;
    const auto seconds = totalSeconds % 60;
    const auto minutes = totalSeconds / 60;
    return QStringLiteral("%1:%2.%3")
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(seconds, 2, 10, QLatin1Char('0'))
        .arg(tenths);
}

void MainWindow::refreshEngineInfo(match::Side side, const uci::EngineInfo& info)
{
    QString details = scoreText(info);
    if (info.depth) details += QStringLiteral("\nDepth: %1").arg(*info.depth);
    if (info.nodes) details += QStringLiteral("   Nodes: %1").arg(*info.nodes);
    if (info.nodesPerSecond) details += QStringLiteral("   N/s: %1").arg(*info.nodesPerSecond);
    details += QStringLiteral("\n") + pvText(info);

    (side == match::Side::White ? whiteInfoLabel_ : blackInfoLabel_)->setText(details);
}

void MainWindow::setMatchControlsEnabled(bool enabled)
{
    whiteEnginePath_->setEnabled(enabled);
    blackEnginePath_->setEnabled(enabled);
    timeControlBox_->setEnabled(enabled);
    startButton_->setEnabled(enabled);
    stopButton_->setEnabled(!enabled);
}

void MainWindow::handleStateChanged(match::MatchState state)
{
    if (state == match::MatchState::Starting) {
        statusLabel_->setText(QStringLiteral("Engines are starting…"));
    } else if (state == match::MatchState::Running) {
        statusLabel_->setText(QStringLiteral("Match in progress."));
    } else if (state == match::MatchState::Finished
               || state == match::MatchState::Error) {
        displayTimer_->stop();
        setMatchControlsEnabled(true);
    }
}

void MainWindow::handleMatchFinished(const match::MatchResult& result)
{
    QString outcome;
    switch (result.outcome) {
    case chess::GameOutcome::WhiteWins: outcome = QStringLiteral("White wins"); break;
    case chess::GameOutcome::BlackWins: outcome = QStringLiteral("Black wins"); break;
    case chess::GameOutcome::Draw: outcome = QStringLiteral("Draw"); break;
    case chess::GameOutcome::Ongoing: outcome = QStringLiteral("Match ended"); break;
    }
    statusLabel_->setText(QStringLiteral("%1  ·  %2 moves")
        .arg(outcome).arg(result.moves.size()));
    renderBoard(result.finalFen);
    refreshClocks();
}

void MainWindow::handleError(const QString& message)
{
    statusLabel_->setText(QStringLiteral("Error: ") + message);
    displayTimer_->stop();
    setMatchControlsEnabled(true);
}

} // namespace chesslab::ui
