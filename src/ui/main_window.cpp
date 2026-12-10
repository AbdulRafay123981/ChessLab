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
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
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

QPixmap drawPiece(QChar piece)
{
    QPixmap pixmap(128, 128);
    pixmap.fill(Qt::transparent);

    const bool white = piece.isUpper();
    const QChar type = piece.toLower();
    const QColor fill = white ? QColor(QStringLiteral("#f4f0e6"))
                              : QColor(QStringLiteral("#303944"));
    const QColor edge = white ? QColor(QStringLiteral("#777b80"))
                              : QColor(QStringLiteral("#111820"));
    const QColor highlight = white ? QColor(QStringLiteral("#ffffff"))
                                   : QColor(QStringLiteral("#596572"));

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);

    QPen outline(edge, 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(outline);
    painter.setBrush(fill);

    auto base = [&] {
        QPainterPath path;
        path.moveTo(28, 103);
        path.quadTo(23, 101, 25, 96);
        path.lineTo(31, 91);
        path.lineTo(97, 91);
        path.lineTo(103, 96);
        path.quadTo(105, 101, 100, 103);
        path.closeSubpath();
        painter.drawPath(path);
        painter.drawLine(34, 108, 94, 108);
        painter.setPen(QPen(highlight, 2));
        painter.drawLine(35, 96, 92, 96);
        painter.setPen(outline);
    };

    base();

    if (type == QLatin1Char('p')) {
        painter.drawEllipse(QRectF(44, 16, 40, 40));
        QPainterPath body;
        body.moveTo(48, 54);
        body.cubicTo(49, 67, 39, 78, 35, 91);
        body.lineTo(93, 91);
        body.cubicTo(89, 78, 79, 67, 80, 54);
        body.closeSubpath();
        painter.drawPath(body);
        painter.setPen(QPen(highlight, 2.2));
        painter.drawArc(QRectF(49, 20, 28, 28), 35 * 16, 115 * 16);
    } else if (type == QLatin1Char('r')) {
        QPainterPath body;
        body.moveTo(34, 90);
        body.lineTo(39, 39);
        body.lineTo(34, 39);
        body.lineTo(34, 20);
        body.lineTo(47, 20);
        body.lineTo(47, 30);
        body.lineTo(57, 30);
        body.lineTo(57, 20);
        body.lineTo(71, 20);
        body.lineTo(71, 30);
        body.lineTo(81, 30);
        body.lineTo(81, 20);
        body.lineTo(94, 20);
        body.lineTo(94, 39);
        body.lineTo(89, 39);
        body.lineTo(94, 90);
        body.closeSubpath();
        painter.drawPath(body);
        painter.setPen(QPen(highlight, 2));
        painter.drawLine(42, 46, 86, 46);
        painter.drawLine(40, 83, 88, 83);
    } else if (type == QLatin1Char('n')) {
        QPainterPath horse;
        horse.moveTo(34, 91);
        horse.lineTo(40, 72);
        horse.cubicTo(34, 59, 39, 44, 50, 35);
        horse.lineTo(45, 21);
        horse.lineTo(63, 29);
        horse.cubicTo(78, 27, 91, 39, 91, 55);
        horse.lineTo(84, 66);
        horse.lineTo(91, 91);
        horse.closeSubpath();
        painter.drawPath(horse);
        painter.setBrush(edge);
        painter.drawEllipse(QRectF(68, 39, 5, 5));
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(highlight, 2));
        painter.drawLine(49, 52, 62, 57);
        painter.drawLine(42, 82, 83, 82);
    } else if (type == QLatin1Char('b')) {
        QPainterPath body;
        body.moveTo(35, 91);
        body.cubicTo(42, 76, 48, 68, 47, 56);
        body.cubicTo(33, 42, 44, 25, 64, 18);
        body.cubicTo(84, 25, 95, 42, 81, 56);
        body.cubicTo(80, 68, 86, 76, 93, 91);
        body.closeSubpath();
        painter.drawPath(body);
        painter.setPen(QPen(edge, 4));
        painter.drawLine(53, 31, 75, 52);
        painter.setPen(QPen(highlight, 2));
        painter.drawArc(QRectF(47, 59, 34, 24), 15 * 16, 150 * 16);
    } else if (type == QLatin1Char('q')) {
        QPainterPath body;
        body.moveTo(34, 91);
        body.cubicTo(43, 74, 45, 62, 47, 48);
        body.lineTo(81, 48);
        body.cubicTo(83, 62, 85, 74, 94, 91);
        body.closeSubpath();
        painter.drawPath(body);
        painter.setBrush(fill);
        painter.drawEllipse(QRectF(25, 24, 15, 15));
        painter.drawEllipse(QRectF(48, 12, 15, 15));
        painter.drawEllipse(QRectF(72, 24, 15, 15));
        painter.drawEllipse(QRectF(92, 19, 13, 13));
        QPainterPath crown;
        crown.moveTo(31, 31);
        crown.lineTo(49, 48);
        crown.lineTo(57, 25);
        crown.lineTo(65, 48);
        crown.lineTo(97, 27);
        crown.lineTo(83, 57);
        crown.lineTo(43, 57);
        crown.closeSubpath();
        painter.drawPath(crown);
        painter.setPen(QPen(highlight, 2));
        painter.drawLine(43, 68, 85, 68);
    } else if (type == QLatin1Char('k')) {
        QPainterPath body;
        body.moveTo(35, 91);
        body.cubicTo(42, 75, 47, 65, 48, 51);
        body.lineTo(80, 51);
        body.cubicTo(81, 65, 86, 75, 93, 91);
        body.closeSubpath();
        painter.drawPath(body);
        painter.setPen(QPen(edge, 5, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(64, 8, 64, 39);
        painter.drawLine(49, 20, 79, 20);
        painter.setPen(QPen(highlight, 2));
        painter.drawLine(45, 73, 83, 73);
    }

    return pixmap;
}

QString scoreText(const uci::EngineInfo& info)
{
    if (!info.score) return QStringLiteral("Evaluation  —");

    QString score;
    if (info.score->type == uci::ScoreType::Mate) {
        score = QStringLiteral("#%1").arg(info.score->value);
    } else {
        const double pawns = static_cast<double>(info.score->value) / 100.0;
        score = QStringLiteral("%1%2")
                    .arg(pawns >= 0.0 ? QStringLiteral("+") : QString())
                    .arg(pawns, 0, 'f', 2);
    }
    if (info.score->lowerBound) score += QStringLiteral("  lowerbound");
    if (info.score->upperBound) score += QStringLiteral("  upperbound");
    return QStringLiteral("Evaluation  ") + score;
}

QString pvText(const uci::EngineInfo& info)
{
    if (info.principalVariation.empty()) return QStringLiteral("PV  —");
    QStringList moves;
    for (const auto& move : info.principalVariation)
        moves.push_back(QString::fromStdString(move));
    return QStringLiteral("PV  ") + moves.mid(0, 12).join(QLatin1Char(' '));
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("ChessLab"));
    resize(1380, 900);
    setMinimumSize(1080, 760);

    setStyleSheet(QStringLiteral(R"(
        QMainWindow, QWidget {
            background: #171b22;
            color: #e7eaf0;
            font-family: "Segoe UI";
            font-size: 10pt;
        }
        QLabel#appTitle { color: #f4f5f7; font-size: 21pt; font-weight: 700; }
        QLabel#subtitle { color: #929baa; font-size: 9pt; }
        QLabel#sectionTitle { color: #e8ebf1; font-size: 10pt; font-weight: 650; }
        QGroupBox {
            background: #202630;
            border: 1px solid #303946;
            border-radius: 10px;
            margin-top: 13px;
            padding: 14px 12px 12px 12px;
            font-weight: 650;
            color: #dfe4ec;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 13px;
            padding: 0 6px;
            color: #aeb8c6;
        }
        QLineEdit, QComboBox, QListWidget {
            background: #171d25;
            color: #e7eaf0;
            border: 1px solid #374252;
            border-radius: 6px;
            padding: 8px;
            selection-background-color: #496b58;
        }
        QLineEdit:focus, QComboBox:focus { border: 1px solid #83a98b; }
        QComboBox::drop-down { border: 0; width: 24px; }
        QComboBox QAbstractItemView {
            background: #202630;
            color: #e7eaf0;
            selection-background-color: #354b3d;
            border: 1px solid #374252;
        }
        QPushButton {
            background: #303a47;
            color: #edf0f5;
            border: 1px solid #465365;
            border-radius: 7px;
            padding: 9px 13px;
            font-weight: 600;
        }
        QPushButton:hover { background: #3b4858; }
        QPushButton:pressed { background: #29323e; }
        QPushButton:disabled { color: #697382; background: #252c36; border-color: #303946; }
        QPushButton#startButton {
            background: #527d5c;
            border-color: #628e6c;
            color: #ffffff;
        }
        QPushButton#startButton:hover { background: #608e6a; }
        QPushButton#stopButton { background: #663d43; border-color: #805057; }
        QPushButton#stopButton:hover { background: #79484f; }
        QListWidget { padding: 5px; }
        QScrollBar:vertical { background: #171d25; width: 10px; margin: 2px; }
        QScrollBar::handle:vertical { background: #465365; border-radius: 4px; min-height: 24px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
    )"));

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(24, 18, 24, 18);
    root->setSpacing(14);

    auto* header = new QHBoxLayout;
    auto* titleColumn = new QVBoxLayout;
    auto* heading = new QLabel(QStringLiteral("ChessLab"), central);
    heading->setObjectName(QStringLiteral("appTitle"));
    auto* subtitle = new QLabel(QStringLiteral("ENGINE ARENA  /  ANALYSIS WORKSPACE"), central);
    subtitle->setObjectName(QStringLiteral("subtitle"));
    titleColumn->addWidget(heading);
    titleColumn->addWidget(subtitle);
    header->addLayout(titleColumn);
    header->addStretch();
    auto* mode = new QLabel(QStringLiteral("ENGINE MATCH"), central);
    mode->setStyleSheet(QStringLiteral(
        "QLabel { color:#a9c9ae; background:#26372c; border:1px solid #3b5742;"
        " border-radius:6px; padding:7px 11px; font-size:9pt; font-weight:700; }"));
    header->addWidget(mode, 0, Qt::AlignVCenter);
    root->addLayout(header);

    auto* content = new QHBoxLayout;
    content->setSpacing(18);
    root->addLayout(content, 1);

    auto* boardColumn = new QVBoxLayout;
    boardColumn->setSpacing(8);
    content->addLayout(boardColumn, 6);

    auto* boardTop = new QHBoxLayout;
    auto* boardLabel = new QLabel(QStringLiteral("BOARD"), central);
    boardLabel->setObjectName(QStringLiteral("sectionTitle"));
    auto* boardHint = new QLabel(QStringLiteral("STANDARD CHESS"), central);
    boardHint->setStyleSheet(QStringLiteral("color:#7f8b9b; font-size:8pt;"));
    boardTop->addWidget(boardLabel);
    boardTop->addStretch();
    boardTop->addWidget(boardHint);
    boardColumn->addLayout(boardTop);

    createBoard();
    auto* boardContainer = new QWidget(central);
    boardContainer->setObjectName(QStringLiteral("boardFrame"));
    boardContainer->setStyleSheet(QStringLiteral(
        "QWidget#boardFrame { background:#11161d; border:1px solid #303946;"
        " border-radius:8px; padding:7px; }"));
    auto* boardLayout = new QGridLayout(boardContainer);
    boardLayout->setSpacing(0);
    boardLayout->setContentsMargins(7, 7, 7, 7);
    for (int row = 0; row < 8; ++row) {
        boardLayout->setRowStretch(row, 1);
        boardLayout->setColumnStretch(row, 1);
        for (int column = 0; column < 8; ++column)
            boardLayout->addWidget(boardSquares_[row][column], row, column);
        auto* rank = new QLabel(QString::number(8 - row), boardContainer);
        rank->setAlignment(Qt::AlignCenter);
        rank->setStyleSheet(QStringLiteral("color:#8793a2; font-size:8pt; border:0;"));
        boardLayout->addWidget(rank, row, 8);
    }
    for (int column = 0; column < 8; ++column) {
        auto* file = new QLabel(QString(QChar(static_cast<ushort>(QLatin1Char('a').unicode() + column))), boardContainer);
        file->setAlignment(Qt::AlignCenter);
        file->setStyleSheet(QStringLiteral("color:#8793a2; font-size:8pt; border:0;"));
        boardLayout->addWidget(file, 8, column);
    }
    boardLayout->setColumnStretch(8, 0);
    boardLayout->setRowStretch(8, 0);
    boardColumn->addWidget(boardContainer, 1);

    auto* boardFooter = new QLabel(QStringLiteral("White at bottom  ·  Coordinates shown from White's perspective"), central);
    boardFooter->setStyleSheet(QStringLiteral("color:#7f8b9b; font-size:8pt;"));
    boardColumn->addWidget(boardFooter);

    auto* rightColumn = new QVBoxLayout;
    rightColumn->setSpacing(7);
    content->addLayout(rightColumn, 4);

    auto* setupGroup = new QGroupBox(QStringLiteral("Match setup"), central);
    auto* setupLayout = new QVBoxLayout(setupGroup);
    setupLayout->setSpacing(8);

    auto addEngineRow = [setupLayout, central](const QString& labelText,
                                                QLineEdit*& field,
                                                QPushButton*& browse,
                                                auto callback) {
        auto* label = new QLabel(labelText, central);
        label->setStyleSheet(QStringLiteral("color:#aeb8c6; font-size:9pt;"));
        field = new QLineEdit(central);
        field->setPlaceholderText(QStringLiteral("Choose UCI engine executable…"));
        browse = new QPushButton(QStringLiteral("Browse"), central);
        browse->setMinimumWidth(82);
        auto* row = new QHBoxLayout;
        row->setSpacing(7);
        row->addWidget(field, 1);
        row->addWidget(browse);
        setupLayout->addWidget(label);
        setupLayout->addLayout(row);
        QObject::connect(browse, &QPushButton::clicked, central, callback);
    };

    QPushButton* whiteBrowse = nullptr;
    QPushButton* blackBrowse = nullptr;
    addEngineRow(QStringLiteral("WHITE ENGINE"), whiteEnginePath_, whiteBrowse,
                 [this] { chooseWhiteEngine(); });
    addEngineRow(QStringLiteral("BLACK ENGINE"), blackEnginePath_, blackBrowse,
                 [this] { chooseBlackEngine(); });

    auto* timeLabel = new QLabel(QStringLiteral("TIME CONTROL"), setupGroup);
    timeLabel->setStyleSheet(QStringLiteral("color:#aeb8c6; font-size:9pt;"));
    setupLayout->addWidget(timeLabel);
    timeControlBox_ = new QComboBox(setupGroup);
    timeControlBox_->addItems({
        QStringLiteral("Bullet  ·  1+0"),
        QStringLiteral("Bullet  ·  2+1"),
        QStringLiteral("Blitz   ·  3+0"),
        QStringLiteral("Blitz   ·  3+2"),
        QStringLiteral("Blitz   ·  5+0"),
        QStringLiteral("Rapid   ·  10+0"),
        QStringLiteral("Rapid   ·  15+10")
    });
    timeControlBox_->setCurrentIndex(3);
    setupLayout->addWidget(timeControlBox_);

    auto* actions = new QHBoxLayout;
    startButton_ = new QPushButton(QStringLiteral("Start match"), setupGroup);
    startButton_->setObjectName(QStringLiteral("startButton"));
    stopButton_ = new QPushButton(QStringLiteral("Stop"), setupGroup);
    stopButton_->setObjectName(QStringLiteral("stopButton"));
    stopButton_->setEnabled(false);
    actions->addWidget(startButton_, 1);
    actions->addWidget(stopButton_);
    setupLayout->addLayout(actions);
    rightColumn->addWidget(setupGroup);

    auto* clocksGroup = new QGroupBox(QStringLiteral("Match clocks"), central);
    auto* clocksLayout = new QVBoxLayout(clocksGroup);
    clocksLayout->setSpacing(8);
    auto makeClockRow = [clocksGroup, clocksLayout](const QString& side,
                                                    QLabel*& clock,
                                                    const QString& dotColor) {
        auto* row = new QHBoxLayout;
        auto* dot = new QLabel(QStringLiteral("●"), clocksGroup);
        dot->setStyleSheet(QStringLiteral("color:%1; font-size:12pt;").arg(dotColor));
        auto* name = new QLabel(side, clocksGroup);
        name->setStyleSheet(QStringLiteral("color:#aeb8c6; font-size:9pt;"));
        clock = new QLabel(QStringLiteral("05:00.0"), clocksGroup);
        clock->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        clock->setStyleSheet(QStringLiteral(
            "color:#f1f3f6; font-size:19pt; font-weight:650;"
            " font-family:'Consolas','Cascadia Mono',monospace;"));
        row->addWidget(dot);
        row->addWidget(name);
        row->addStretch();
        row->addWidget(clock);
        clocksLayout->addLayout(row);
    };
    makeClockRow(QStringLiteral("WHITE"), whiteClockLabel_, QStringLiteral("#e9e5da"));
    makeClockRow(QStringLiteral("BLACK"), blackClockLabel_, QStringLiteral("#8995a4"));
    rightColumn->addWidget(clocksGroup);

    auto* enginesGroup = new QGroupBox(QStringLiteral("Engine telemetry"), central);
    auto* enginesLayout = new QVBoxLayout(enginesGroup);
    enginesLayout->setSpacing(10);
    auto* whiteEngineTitle = new QLabel(QStringLiteral("WHITE  ·  ENGINE"), enginesGroup);
    whiteEngineTitle->setStyleSheet(QStringLiteral("color:#aeb8c6; font-size:8pt; font-weight:700;"));
    whiteInfoLabel_ = new QLabel(QStringLiteral("Waiting for match"), enginesGroup);
    whiteInfoLabel_->setWordWrap(true);
    whiteInfoLabel_->setStyleSheet(QStringLiteral("color:#dce2e9; font-size:9pt;"));
    auto* separator = new QWidget(enginesGroup);
    separator->setFixedHeight(1);
    separator->setStyleSheet(QStringLiteral("background:#35404d;"));
    auto* blackEngineTitle = new QLabel(QStringLiteral("BLACK  ·  ENGINE"), enginesGroup);
    blackEngineTitle->setStyleSheet(QStringLiteral("color:#aeb8c6; font-size:8pt; font-weight:700;"));
    blackInfoLabel_ = new QLabel(QStringLiteral("Waiting for match"), enginesGroup);
    blackInfoLabel_->setWordWrap(true);
    blackInfoLabel_->setStyleSheet(QStringLiteral("color:#dce2e9; font-size:9pt;"));
    enginesLayout->addWidget(whiteEngineTitle);
    enginesLayout->addWidget(whiteInfoLabel_);
    enginesLayout->addWidget(separator);
    enginesLayout->addWidget(blackEngineTitle);
    enginesLayout->addWidget(blackInfoLabel_);
    rightColumn->addWidget(enginesGroup);

    auto* movesGroup = new QGroupBox(QStringLiteral("Move list  ·  UCI"), central);
    auto* movesLayout = new QVBoxLayout(movesGroup);
    moveList_ = new QListWidget(movesGroup);
    moveList_->setAlternatingRowColors(true);
    movesLayout->addWidget(moveList_);
    rightColumn->addWidget(movesGroup, 1);

    statusLabel_ = new QLabel(QStringLiteral("Select an engine for each side, then start a match."), central);
    statusLabel_->setWordWrap(true);
    statusLabel_->setStyleSheet(QStringLiteral(
        "QLabel { color:#aeb8c6; background:#202630; border:1px solid #303946;"
        " border-radius:7px; padding:9px 12px; }"));
    root->addWidget(statusLabel_);

    setCentralWidget(central);
    renderBoard("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

    connect(startButton_, &QPushButton::clicked, this, &MainWindow::startMatch);
    connect(stopButton_, &QPushButton::clicked, this, &MainWindow::stopMatch);

    displayTimer_ = new QTimer(this);
    displayTimer_->setInterval(50);
    connect(displayTimer_, &QTimer::timeout, this, &MainWindow::refreshClocks);
}

void MainWindow::createBoard()
{
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            auto* square = new QLabel;
            square->setAlignment(Qt::AlignCenter);
            square->setMinimumSize(48, 48);
            square->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            square->setScaledContents(true);
            square->setMargin(3);
            boardSquares_[row][column] = square;
        }
    }
}

void MainWindow::renderBoard(const std::string& fen)
{
    const auto separator = fen.find(' ');
    const QString placement = QString::fromStdString(fen.substr(0, separator));
    const QStringList ranks = placement.split(QLatin1Char('/'));
    if (ranks.size() != 8) return;

    QChar pieces[8][8];
    for (auto& rank : pieces)
        std::fill(std::begin(rank), std::end(rank), QChar());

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
        if (column != 8) return;
    }

    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            auto* square = boardSquares_[row][column];
            const bool light = ((row + column) % 2) == 0;
            square->setStyleSheet(light
                ? QStringLiteral("background:#d9dfd1; border:0;")
                : QStringLiteral("background:#718b73; border:0;"));
            if (pieces[row][column].isNull()) {
                square->clear();
            } else {
                square->setPixmap(drawPiece(pieces[row][column]));
            }
        }
    }
}

void MainWindow::chooseWhiteEngine()
{
    const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("Choose White engine"));
    if (!path.isEmpty()) whiteEnginePath_->setText(path);
}

void MainWindow::chooseBlackEngine()
{
    const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("Choose Black engine"));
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
                    moveList_->addItem(QStringLiteral("%1. %2").arg(moveNumber).arg(move));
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
    whiteInfoLabel_->setText(QStringLiteral("Starting…"));
    blackInfoLabel_->setText(QStringLiteral("Starting…"));
    statusLabel_->setText(QStringLiteral("Launching both engines and waiting for UCI readiness…"));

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
    whiteClockLabel_->setText(formatClock(controller_->remainingMs(match::Side::White)));
    blackClockLabel_->setText(formatClock(controller_->remainingMs(match::Side::Black)));
}

QString MainWindow::formatClock(const std::optional<std::int64_t>& milliseconds)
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
    if (info.depth) details += QStringLiteral("\nDepth  %1").arg(*info.depth);
    if (info.nodes) details += QStringLiteral("    Nodes  %1").arg(*info.nodes);
    if (info.nodesPerSecond) details += QStringLiteral("    N/s  %1").arg(*info.nodesPerSecond);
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
    } else if (state == match::MatchState::Finished || state == match::MatchState::Error) {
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
    statusLabel_->setText(QStringLiteral("%1  ·  %2 moves").arg(outcome).arg(result.moves.size()));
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
