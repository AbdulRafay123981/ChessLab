#include "chesslab/ui/match_session_widget.hpp"

#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSplitter>
#include <QFrame>
#include <QResizeEvent>
#include <QSvgRenderer>
#include <QHash>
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
    QString key;
    key += piece.isUpper() ? QLatin1Char('w') : QLatin1Char('b');
    key += piece.toUpper();

    static QHash<QString, QPixmap> cache;
    const auto cached = cache.constFind(key);
    if (cached != cache.cend()) return cached.value();

    QSvgRenderer renderer(QStringLiteral(":/pieces/cburnett/%1.svg").arg(key));
    if (!renderer.isValid()) return {};

    QPixmap pixmap(256, 256);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    renderer.render(&painter, QRectF(8, 8, 240, 240));
    cache.insert(key, pixmap);
    return pixmap;
}

class BoardWorkspace final : public QWidget
{
public:
    explicit BoardWorkspace(QWidget* parent = nullptr)
        : QWidget(parent), surface_(new QWidget(this))
    {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setMinimumSize(0, 0);
    }

    QWidget* boardSurface() const { return surface_; }

    void setPlayerStrips(QWidget* top, QWidget* bottom)
    {
        topStrip_ = top;
        bottomStrip_ = bottom;
    }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);
        constexpr int stripHeight = 36;
        constexpr int stripGap = 4;
        const QSize area = event->size();
        const int side = std::max(0, std::min(area.width(),
            area.height() - 2 * (stripHeight + stripGap)));
        const int totalHeight = side + 2 * stripHeight + 2 * stripGap;
        const int x = (area.width() - side) / 2;
        const int y = (area.height() - totalHeight) / 2;
        if (topStrip_) topStrip_->setGeometry(x, y, side, stripHeight);
        surface_->setGeometry(x, y + stripHeight + stripGap, side, side);
        if (bottomStrip_) {
            bottomStrip_->setGeometry(x, y + stripHeight + stripGap
                + side + stripGap, side, stripHeight);
        }
    }

private:
    QWidget* surface_;
    QWidget* topStrip_ = nullptr;
    QWidget* bottomStrip_ = nullptr;
};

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

MatchSessionWidget::MatchSessionWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(900, 620);
    setStyleSheet(QStringLiteral(R"(
        QWidget { background:#0d1117; color:#e6edf3; font-family:"Segoe UI"; font-size:9pt; }
        QLabel { background:transparent; }
        QGroupBox { background:#161b22; border:1px solid #30363d; border-radius:8px;
                    margin-top:12px; padding:10px; font-weight:650; color:#c9d1d9; }
        QGroupBox::title { subcontrol-origin:margin; left:10px; padding:0 5px; color:#c9d1d9; }
        QLineEdit,QComboBox,QListWidget { background:#0d1117; color:#e6edf3; border:1px solid #30363d;
                    border-radius:6px; padding:5px 8px; selection-background-color:#315b42; }
        QLineEdit:focus,QComboBox:focus { border:1px solid #6eaa7a; }
        QComboBox::drop-down { subcontrol-origin:border; subcontrol-position:top right; width:22px; border-left:1px solid #30363d; }
        QComboBox::down-arrow { width:9px; height:9px; }
        QPushButton { background:#21262d; color:#e6edf3; border:1px solid #484f58;
                    border-radius:6px; padding:5px 10px; min-height:24px; font-weight:600; }
        QPushButton:hover { background:#30363d; }
        QPushButton:disabled { color:#6e7681; background:#161b22; border-color:#30363d; }
        QPushButton#startButton { background:#238636; border-color:#2ea043; color:white; }
        QPushButton#startButton:hover { background:#2ea043; }
        QPushButton#stopButton { background:#3b1f24; border-color:#a33b46; color:#ffb4b4; }
        QPushButton#stopButton:hover { background:#57262d; }
        QListWidget { padding:3px; }
        QListWidget::item { min-height:25px; padding:3px 6px; }
        QListWidget::item:alternate { background:#1b222c; }
        QScrollBar:vertical { background:transparent; width:8px; margin:2px 0; }
        QScrollBar::handle:vertical { background:#484f58; border-radius:4px; min-height:24px; }
        QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical { height:0; }
        QSplitter::handle { background:#30363d; width:5px; }
        QSplitter::handle:hover { background:#6eaa7a; }
    )"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(14,10,14,10);
    root->setSpacing(7);
    auto* splitter = new QSplitter(Qt::Horizontal,this);
    splitter->setChildrenCollapsible(false);
    splitter->setHandleWidth(5);
    root->addWidget(splitter,1);

    auto* boardColumn = new QWidget(splitter);
    auto* boardColumnLayout = new QVBoxLayout(boardColumn);
    boardColumnLayout->setContentsMargins(0,2,8,2);
    boardColumnLayout->setSpacing(4);
    auto* heading = new QHBoxLayout;
    auto* boardTitle = new QLabel(QStringLiteral("MATCH BOARD"),boardColumn);
    boardTitle->setStyleSheet(QStringLiteral("color:#c9d1d9;font-size:10pt;font-weight:650;"));
    auto* variant = new QLabel(QStringLiteral("STANDARD CHESS"),boardColumn);
    variant->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;"));
    heading->addWidget(boardTitle); heading->addStretch(); heading->addWidget(variant);
    boardColumnLayout->addLayout(heading);

    createBoard();
    auto* boardHost = new BoardWorkspace(boardColumn);
    auto makePlayerStrip = [boardHost](const QString& side, QLabel*& nameLabel,
                                      QLabel*& clockLabel, QFrame*& frame) {
        frame = new QFrame(boardHost);
        frame->setObjectName(QStringLiteral("playerStrip"));
        frame->setStyleSheet(QStringLiteral("QFrame#playerStrip{background:#161b22;border:1px solid #30363d;border-radius:6px;}"));
        auto* row = new QHBoxLayout(frame);
        row->setContentsMargins(10,2,10,2); row->setSpacing(8);
        auto* dot = new QLabel(QStringLiteral("●"),frame);
        dot->setStyleSheet(side==QStringLiteral("WHITE")
            ? QStringLiteral("color:#e6edf3;font-size:11pt;")
            : QStringLiteral("color:#8b949e;font-size:11pt;"));
        nameLabel = new QLabel(side+QStringLiteral("  ·  Engine not selected"),frame);
        nameLabel->setStyleSheet(QStringLiteral("color:#c9d1d9;font-weight:600;"));
        clockLabel = new QLabel(QStringLiteral("--:--.-"),frame);
        clockLabel->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        clockLabel->setStyleSheet(QStringLiteral("color:#e6edf3;font-size:17pt;font-weight:700;font-family:'Consolas','Cascadia Mono',monospace;"));
        row->addWidget(dot); row->addWidget(nameLabel,1); row->addWidget(clockLabel);
    };
    auto* blackStrip = static_cast<QFrame*>(nullptr);
    auto* whiteStrip = static_cast<QFrame*>(nullptr);
    makePlayerStrip(QStringLiteral("BLACK"),blackPlayerNameLabel_,blackClockLabel_,blackStrip);
    makePlayerStrip(QStringLiteral("WHITE"),whitePlayerNameLabel_,whiteClockLabel_,whiteStrip);
    blackPlayerStrip_=blackStrip; whitePlayerStrip_=whiteStrip;
    boardHost->setPlayerStrips(blackStrip,whiteStrip);

    auto* boardSurface = boardHost->boardSurface();
    boardSurface->setObjectName(QStringLiteral("boardFrame"));
    boardSurface->setStyleSheet(QStringLiteral("QWidget#boardFrame{background:#0d1117;border:1px solid #30363d;border-radius:5px;}"));
    auto* grid = new QGridLayout(boardSurface);
    grid->setSpacing(0); grid->setContentsMargins(1,1,1,1);
    grid->setColumnMinimumWidth(0,18); grid->setRowMinimumHeight(8,18);
    for(int row=0;row<8;++row) {
        grid->setRowStretch(row,1); grid->setColumnStretch(row+1,1);
        auto* rank=new QLabel(QString::number(8-row),boardSurface);
        rank->setAlignment(Qt::AlignCenter);
        rank->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;border:0;"));
        grid->addWidget(rank,row,0);
        for(int col=0;col<8;++col) grid->addWidget(boardSquares_[row][col],row,col+1);
    }
    for(int col=0;col<8;++col) {
        auto* file=new QLabel(QString(QChar(static_cast<ushort>('a'+col))),boardSurface);
        file->setAlignment(Qt::AlignCenter);
        file->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;border:0;"));
        grid->addWidget(file,8,col+1);
    }
    boardColumnLayout->addWidget(boardHost,1);

    auto* sidebar=new QWidget(splitter);
    sidebar->setMinimumWidth(330); sidebar->setMaximumWidth(520);
    auto* sideLayout=new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(5,2,2,2); sideLayout->setSpacing(7);

    auto* setup=new QGroupBox(QStringLiteral("Match setup"),sidebar);
    auto* setupLayout=new QVBoxLayout(setup);
    setupLayout->setContentsMargins(10,13,10,9); setupLayout->setSpacing(7);
    auto addEngineRow=[this,setupLayout,setup](const QString& side,QLineEdit*& field,
                                               QPushButton*& browse,auto callback) {
        auto* label=new QLabel(side,setup); label->setFixedWidth(48);
        label->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;font-weight:650;"));
        field=new QLineEdit(setup); field->setFixedHeight(34);
        field->setPlaceholderText(QStringLiteral("Choose UCI engine…"));
        browse=new QPushButton(QStringLiteral("Browse"),setup); browse->setFixedSize(72,34);
        auto* row=new QHBoxLayout; row->setSpacing(6);
        row->addWidget(label); row->addWidget(field,1); row->addWidget(browse);
        setupLayout->addLayout(row);
        connect(browse,&QPushButton::clicked,this,callback);
    };
    QPushButton* whiteBrowse=nullptr; QPushButton* blackBrowse=nullptr;
    addEngineRow(QStringLiteral("WHITE"),whiteEnginePath_,whiteBrowse,[this]{chooseWhiteEngine();});
    addEngineRow(QStringLiteral("BLACK"),blackEnginePath_,blackBrowse,[this]{chooseBlackEngine();});
    auto* timeRow=new QHBoxLayout;
    auto* timeLabel=new QLabel(QStringLiteral("TIME"),setup); timeLabel->setFixedWidth(48);
    timeLabel->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;font-weight:650;"));
    timeControlBox_=new QComboBox(setup);
    timeControlBox_->addItems({QStringLiteral("Bullet  ·  1+0"),QStringLiteral("Bullet  ·  2+1"),
        QStringLiteral("Blitz   ·  3+0"),QStringLiteral("Blitz   ·  3+2"),QStringLiteral("Blitz   ·  5+0"),
        QStringLiteral("Rapid   ·  10+0"),QStringLiteral("Rapid   ·  15+10")});
    timeControlBox_->setCurrentIndex(3); timeControlBox_->setFixedHeight(34);
    timeRow->addWidget(timeLabel); timeRow->addWidget(timeControlBox_,1); setupLayout->addLayout(timeRow);
    auto* actions=new QHBoxLayout;
    startButton_=new QPushButton(QStringLiteral("Start match"),setup); startButton_->setObjectName(QStringLiteral("startButton"));
    startButton_->setFixedHeight(36);
    stopButton_=new QPushButton(QStringLiteral("Stop"),setup); stopButton_->setObjectName(QStringLiteral("stopButton"));
    stopButton_->setFixedSize(76,36); stopButton_->setEnabled(false);
    actions->addWidget(startButton_,1); actions->addWidget(stopButton_); setupLayout->addLayout(actions);
    sideLayout->addWidget(setup);

    auto* telemetry=new QGroupBox(QStringLiteral("Engine telemetry"),sidebar);
    auto* telemetryLayout=new QVBoxLayout(telemetry);
    telemetryLayout->setContentsMargins(10,13,10,8); telemetryLayout->setSpacing(5);
    auto addTelemetry=[telemetry,telemetryLayout](const QString& side,QLabel*& info) {
        auto* row=new QHBoxLayout;
        auto* label=new QLabel(side,telemetry); label->setFixedWidth(48);
        label->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;font-weight:700;"));
        info=new QLabel(QStringLiteral("Waiting for match"),telemetry); info->setWordWrap(true);
        info->setMinimumHeight(32); info->setStyleSheet(QStringLiteral("color:#c9d1d9;font-size:8pt;"));
        row->addWidget(label); row->addWidget(info,1); telemetryLayout->addLayout(row);
    };
    addTelemetry(QStringLiteral("WHITE"),whiteInfoLabel_);
    auto* separator=new QFrame(telemetry); separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet(QStringLiteral("color:#30363d;")); telemetryLayout->addWidget(separator);
    addTelemetry(QStringLiteral("BLACK"),blackInfoLabel_);
    sideLayout->addWidget(telemetry);

    auto* moves=new QGroupBox(QStringLiteral("Move list  ·  UCI"),sidebar);
    auto* movesLayout=new QVBoxLayout(moves); movesLayout->setContentsMargins(8,13,8,8);
    moveList_=new QListWidget(moves); moveList_->setAlternatingRowColors(true);
    moveList_->setMinimumHeight(150); movesLayout->addWidget(moveList_);
    sideLayout->addWidget(moves,1);

    splitter->addWidget(boardColumn); splitter->addWidget(sidebar);
    splitter->setStretchFactor(0,1); splitter->setStretchFactor(1,0);
    splitter->setSizes({900,420});

    statusLabel_=new QLabel(QStringLiteral("Choose an engine for each side, then start a match."),this);
    statusLabel_->setWordWrap(false); statusLabel_->setFixedHeight(32);
    statusLabel_->setStyleSheet(QStringLiteral("color:#c9d1d9;background:#161b22;border:1px solid #30363d;border-radius:5px;padding:4px 10px;"));
    root->addWidget(statusLabel_);

    renderBoard("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    updatePlayerStrips(match::Side::White);
    const auto initial=selectedTimeControl();
    if(initial.whiteInitialMs) {
        const auto preview=formatClock(initial.whiteInitialMs);
        whiteClockLabel_->setText(preview); blackClockLabel_->setText(preview);
    }
    connect(timeControlBox_,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int) {
        if(controller_ && controller_->state()==match::MatchState::Running) return;
        const auto control=selectedTimeControl();
        if(control.whiteInitialMs) {
            const auto preview=formatClock(control.whiteInitialMs);
            whiteClockLabel_->setText(preview); blackClockLabel_->setText(preview);
        }
    });
    connect(startButton_,&QPushButton::clicked,this,&MatchSessionWidget::startMatch);
    connect(stopButton_,&QPushButton::clicked,this,&MatchSessionWidget::stopMatch);
    displayTimer_=new QTimer(this); displayTimer_->setInterval(50);
    connect(displayTimer_,&QTimer::timeout,this,&MatchSessionWidget::refreshClocks);
}

void MatchSessionWidget::createBoard()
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

void MatchSessionWidget::renderBoard(const std::string& fen)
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

void MatchSessionWidget::chooseWhiteEngine()
{
    const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("Choose White engine"));
    if (!path.isEmpty()) whiteEnginePath_->setText(path);
}

void MatchSessionWidget::chooseBlackEngine()
{
    const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("Choose Black engine"));
    if (!path.isEmpty()) blackEnginePath_->setText(path);
}

match::TimeControl MatchSessionWidget::selectedTimeControl() const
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

void MatchSessionWidget::startMatch()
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
    whitePlayerNameLabel_->setText(QStringLiteral("WHITE  ·  %1").arg(QFileInfo(whitePath).completeBaseName()));
    blackPlayerNameLabel_->setText(QStringLiteral("BLACK  ·  %1").arg(QFileInfo(blackPath).completeBaseName()));
    updatePlayerStrips(match::Side::White);

    connect(controller_, &match::EngineMatchController::stateChanged,
            this, &MatchSessionWidget::handleStateChanged);
    connect(controller_, &match::EngineMatchController::movePlayed,
            this, [this](match::Side movedSide, const QString& move) {
                updatePlayerStrips(movedSide == match::Side::White
                    ? match::Side::Black : match::Side::White);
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
            this, &MatchSessionWidget::refreshEngineInfo);
    connect(controller_, &match::EngineMatchController::matchFinished,
            this, &MatchSessionWidget::handleMatchFinished);
    connect(controller_, &match::EngineMatchController::errorOccurred,
            this, &MatchSessionWidget::handleError);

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

void MatchSessionWidget::stopMatch()
{
    if (controller_) controller_->stop();
}

void MatchSessionWidget::refreshClocks()
{
    if (!controller_) return;
    whiteClockLabel_->setText(formatClock(controller_->remainingMs(match::Side::White)));
    blackClockLabel_->setText(formatClock(controller_->remainingMs(match::Side::Black)));
}

QString MatchSessionWidget::formatClock(const std::optional<std::int64_t>& milliseconds)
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

void MatchSessionWidget::updatePlayerStrips(match::Side activeSide)
{
    const auto activeStyle = QStringLiteral(
        "QFrame#playerStrip { background:#1c2b22; border:1px solid #4b8f5c; border-radius:6px; }");
    const auto idleStyle = QStringLiteral(
        "QFrame#playerStrip { background:#161b22; border:1px solid #30363d; border-radius:6px; }");
    whitePlayerStrip_->setStyleSheet(activeSide == match::Side::White ? activeStyle : idleStyle);
    blackPlayerStrip_->setStyleSheet(activeSide == match::Side::Black ? activeStyle : idleStyle);
    whiteClockLabel_->setStyleSheet(QStringLiteral(
        "color:%1; font-size:17pt; font-weight:700; font-family:'Consolas','Cascadia Mono',monospace;")
        .arg(activeSide == match::Side::White ? QStringLiteral("#f0fff4") : QStringLiteral("#8b949e")));
    blackClockLabel_->setStyleSheet(QStringLiteral(
        "color:%1; font-size:17pt; font-weight:700; font-family:'Consolas','Cascadia Mono',monospace;")
        .arg(activeSide == match::Side::Black ? QStringLiteral("#f0fff4") : QStringLiteral("#8b949e")));
}

void MatchSessionWidget::refreshEngineInfo(match::Side side, const uci::EngineInfo& info)
{
    QString details = scoreText(info);
    if (info.depth) details += QStringLiteral("\nDepth  %1").arg(*info.depth);
    if (info.nodes) details += QStringLiteral("    Nodes  %1").arg(*info.nodes);
    if (info.nodesPerSecond) details += QStringLiteral("    N/s  %1").arg(*info.nodesPerSecond);
    details += QStringLiteral("\n") + pvText(info);
    (side == match::Side::White ? whiteInfoLabel_ : blackInfoLabel_)->setText(details);
}

void MatchSessionWidget::setMatchControlsEnabled(bool enabled)
{
    whiteEnginePath_->setEnabled(enabled);
    blackEnginePath_->setEnabled(enabled);
    timeControlBox_->setEnabled(enabled);
    startButton_->setEnabled(enabled);
    stopButton_->setEnabled(!enabled);
}

void MatchSessionWidget::handleStateChanged(match::MatchState state)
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

void MatchSessionWidget::handleMatchFinished(const match::MatchResult& result)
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

void MatchSessionWidget::handleError(const QString& message)
{
    statusLabel_->setText(QStringLiteral("Error: ") + message);
    displayTimer_->stop();
    setMatchControlsEnabled(true);
}

} // namespace chesslab::ui
