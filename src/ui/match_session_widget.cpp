#include "chesslab/ui/match_session_widget.hpp"
#include "chesslab/ui/board_stage_widget.hpp"
#include "chesslab/ui/chess_board_widget.hpp"
#include "chesslab/ui/workspace_layout.hpp"
#include "chesslab/ui/workspace_style.hpp"
#include "chesslab/games/game_record.hpp"
#include "chesslab/games/pgn_codec.hpp"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <QAbstractItemView>
#include <QHeaderView>
#include <QTableWidgetItem>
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
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <iterator>

namespace chesslab::ui {
namespace {

QString scoreText(const uci::EngineInfo& info)
{
    if (!info.score) return QStringLiteral("—");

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
    return score;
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

MatchSessionWidget::MatchSessionWidget(engines::EngineRegistry* registry, QWidget* parent)
    : QWidget(parent), registry_(registry)
{
    setMinimumSize(900, 620);
    setStyleSheet(workspaceStyleSheet() + QStringLiteral(R"(
        QPushButton#startButton { background:#263342; border-color:#465364; color:#e6eaf0; }
        QPushButton#startButton:hover { background:#303d4d; }
        QPushButton#stopButton { background:#202a36; border-color:#394454; color:#c9d1d9; }
        QPushButton#stopButton:hover { background:#2a3645; }
    )"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0,0,0,0);
    root->setSpacing(7);
    auto* workspace = new WorkspaceLayout(this);
    root->addWidget(workspace,1);
    auto* boardColumn = workspace->boardColumn();
    auto* boardColumnLayout = workspace->boardColumnLayout();
    auto* boardHost = new BoardStageWidget(boardColumn);
    auto makePlayerStrip = [boardHost](const QString& side, QLabel*& nameLabel,
                                      QLabel*& clockLabel, QFrame*& frame) {
        frame = new QFrame(boardHost);
        frame->setObjectName(QStringLiteral("playerStrip"));
        frame->setStyleSheet(QStringLiteral("QFrame#playerStrip{background:#161b22;border:1px solid #30363d;border-radius:6px;}"));
        auto* row = new QHBoxLayout(frame);
        row->setContentsMargins(10,2,10,2); row->setSpacing(8);
        auto* dot = new QLabel(side==QStringLiteral("WHITE") ? QStringLiteral("●") : QStringLiteral("○"),frame);
        dot->setStyleSheet(side==QStringLiteral("WHITE")
            ? QStringLiteral("color:#e6edf3;font-size:11pt;")
            : QStringLiteral("color:#c9d1d9;font-size:13pt;"));
        nameLabel = new QLabel(side+QStringLiteral("  ·  Engine not selected"),frame);
        nameLabel->setStyleSheet(QStringLiteral("color:#c9d1d9;font-weight:600;"));
        clockLabel = new QLabel(QStringLiteral("--:--.---"),frame);
        clockLabel->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        clockLabel->setStyleSheet(QStringLiteral("color:#e6edf3;font-size:17pt;font-weight:700;font-family:'Consolas','Cascadia Mono',monospace;"));
        row->addWidget(dot); row->addWidget(nameLabel,1); row->addWidget(clockLabel);
    };
    auto* blackStrip = static_cast<QFrame*>(nullptr);
    auto* whiteStrip = static_cast<QFrame*>(nullptr);
    makePlayerStrip(QStringLiteral("BLACK"),blackPlayerNameLabel_,blackClockLabel_,blackStrip);
    makePlayerStrip(QStringLiteral("WHITE"),whitePlayerNameLabel_,whiteClockLabel_,whiteStrip);
    blackPlayerStrip_=blackStrip; whitePlayerStrip_=whiteStrip;
    boardHost->setTopPanel(blackStrip,36,4);
    boardHost->setBottomPanel(whiteStrip,36,4);
    boardWidget_ = boardHost->board();
    boardColumnLayout->addWidget(boardHost,1);

    auto* sidebar = workspace->sidebar();
    auto* sideLayout = workspace->sidebarLayout();

    auto* setup=new QGroupBox(QStringLiteral("Match setup"),sidebar);
    auto* setupLayout=new QVBoxLayout(setup);
    setupLayout->setContentsMargins(10,13,10,9); setupLayout->setSpacing(7);
    auto addEngineRow=[this,setupLayout,setup](const QString& side,QComboBox*& box) {
        auto* label=new QLabel(side,setup); label->setFixedWidth(48);
        label->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;font-weight:400;"));
        box=new QComboBox(setup); box->setFixedHeight(34);
        auto* row=new QHBoxLayout; row->setSpacing(6);
        row->addWidget(label); row->addWidget(box,1);
        setupLayout->addLayout(row);
    };
    addEngineRow(QStringLiteral("WHITE"),whiteEngineBox_);
    addEngineRow(QStringLiteral("BLACK"),blackEngineBox_);
    refreshEngineChoices();
    connect(whiteEngineBox_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &MatchSessionWidget::refreshPlayerStrips);
    connect(blackEngineBox_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &MatchSessionWidget::refreshPlayerStrips);
    connect(registry_,&engines::EngineRegistry::profilesChanged,this,&MatchSessionWidget::refreshEngineChoices);

    auto* timeRow=new QHBoxLayout;
    timeRow->setSpacing(6);
    auto* timeLabel=new QLabel(QStringLiteral("TIME"),setup); timeLabel->setFixedWidth(48);
    timeLabel->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;font-weight:400;"));
    timeControlBox_=new QComboBox(setup);
    timeControlBox_->addItems({QStringLiteral("Bullet  ·  1+0"),QStringLiteral("Bullet  ·  2+1"),
        QStringLiteral("Blitz   ·  3+0"),QStringLiteral("Blitz   ·  3+2"),QStringLiteral("Blitz   ·  5+0"),
        QStringLiteral("Rapid   ·  10+0"),QStringLiteral("Rapid   ·  15+10"),
        QStringLiteral("Custom clock…"), QStringLiteral("Depth limit…"),
        QStringLiteral("Node limit…")});
    timeControlBox_->setCurrentIndex(3); timeControlBox_->setFixedHeight(34);
    timeRow->addWidget(timeLabel); timeRow->addWidget(timeControlBox_,1);
    setupLayout->addLayout(timeRow);

    auto* variantRow = new QHBoxLayout;
    variantRow->setSpacing(6);
    auto* variantLabel = new QLabel(QStringLiteral("VARIANT"), setup);
    variantLabel->setFixedWidth(48);
    variantLabel->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;font-weight:400;"));
    variantBox_ = new QComboBox(setup);
    variantBox_->addItem(QStringLiteral("Standard Chess"),
                         static_cast<int>(chess::Variant::Standard));
    variantBox_->addItem(QStringLiteral("Chess960"),
                         static_cast<int>(chess::Variant::Chess960));
    variantBox_->setFixedHeight(34);
    variantRow->addWidget(variantLabel);
    variantRow->addWidget(variantBox_, 1);
    auto* variantSpacer = new QWidget(setup);
    variantSpacer->setFixedWidth(72);
    variantSpacer->setStyleSheet(QStringLiteral("background:transparent;border:0;"));
    variantRow->addWidget(variantSpacer);
    setupLayout->addLayout(variantRow);

    auto* chess960Row = new QHBoxLayout;
    chess960Row->setSpacing(6);
    chess960IndexLabel_ = new QLabel(QStringLiteral("960 INDEX"), setup);
    chess960IndexLabel_->setFixedWidth(68);
    chess960IndexLabel_->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;font-weight:400;"));
    chess960IndexBox_ = new QSpinBox(setup);
    chess960IndexBox_->setRange(0, 959);
    chess960IndexBox_->setValue(518);
    chess960IndexBox_->setFixedHeight(34);
    chess960IndexBox_->setEnabled(false);
    chess960IndexLabel_->setEnabled(false);
    chess960Row->addWidget(chess960IndexLabel_);
    chess960Row->addWidget(chess960IndexBox_, 1);
    auto* indexSpacer = new QWidget(setup);
    indexSpacer->setFixedWidth(72);
    indexSpacer->setStyleSheet(QStringLiteral("background:transparent;border:0;"));
    chess960Row->addWidget(indexSpacer);
    setupLayout->addLayout(chess960Row);

    auto* actions=new QHBoxLayout;
    startButton_=new QPushButton(QStringLiteral("Start match"),setup); startButton_->setObjectName(QStringLiteral("startButton"));
    startButton_->setFixedHeight(36);
    stopButton_=new QPushButton(QStringLiteral("Stop"),setup); stopButton_->setObjectName(QStringLiteral("stopButton"));
    stopButton_->setFixedSize(76,36); stopButton_->setEnabled(false);
    actions->addSpacing(54); actions->addWidget(startButton_,1); actions->addWidget(stopButton_); setupLayout->addLayout(actions);
    sideLayout->addWidget(setup);

    auto* telemetry=new QGroupBox(QStringLiteral("Engine telemetry"),sidebar);
    auto* telemetryLayout=new QVBoxLayout(telemetry);
    telemetryLayout->setContentsMargins(10,10,10,8); telemetryLayout->setSpacing(3);
    auto addTelemetry=[telemetry,telemetryLayout](const QString& side,QLabel*& info) {
        auto* row=new QHBoxLayout;
        auto* label=new QLabel(side,telemetry); label->setFixedWidth(48);
        label->setStyleSheet(QStringLiteral("color:#8b949e;font-size:8pt;font-weight:700;"));
        info=new QLabel(QStringLiteral("Waiting for match"),telemetry); info->setWordWrap(true);
        info->setMinimumHeight(24); info->setStyleSheet(QStringLiteral("color:#c9d1d9;font-size:8pt;"));
        row->addWidget(label); row->addWidget(info,1); telemetryLayout->addLayout(row);
    };
    addTelemetry(QStringLiteral("WHITE"),whiteInfoLabel_);
    auto* separator=new QFrame(telemetry); separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet(QStringLiteral("color:#30363d;")); telemetryLayout->addWidget(separator);
    addTelemetry(QStringLiteral("BLACK"),blackInfoLabel_);
    sideLayout->addWidget(telemetry);

    auto* moves=new QGroupBox(QStringLiteral("Move list"),sidebar);
    auto* movesLayout=new QVBoxLayout(moves); movesLayout->setContentsMargins(8,13,8,8);
    moveTable_=new QTableWidget(0,3,moves);
    moveTable_->setHorizontalHeaderLabels({QStringLiteral("#"),QStringLiteral("White"),QStringLiteral("Black")});
    moveTable_->verticalHeader()->setVisible(false);
    moveTable_->horizontalHeader()->setStretchLastSection(false);
    moveTable_->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Fixed);
    moveTable_->setColumnWidth(0,48);
    moveTable_->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);
    moveTable_->horizontalHeader()->setSectionResizeMode(2,QHeaderView::Stretch);
    moveTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    moveTable_->setSelectionMode(QAbstractItemView::NoSelection);
    moveTable_->setAlternatingRowColors(true);
    moveTable_->verticalHeader()->setDefaultSectionSize(28);
    moveTable_->setMinimumHeight(150);
    movesLayout->addWidget(moveTable_);
    auto* matchGameActions = new QHBoxLayout;
    openAnalysisButton_ = new QPushButton(QStringLiteral("Open in Analysis"), moves);
    exportPgnButton_ = new QPushButton(QStringLiteral("Export PGN"), moves);
    saveLibraryButton_ = new QPushButton(QStringLiteral("Save to Library"), moves);
    openAnalysisButton_->setEnabled(false);
    exportPgnButton_->setEnabled(false);
    saveLibraryButton_->setEnabled(false);
    matchGameActions->addWidget(openAnalysisButton_, 1);
    matchGameActions->addWidget(exportPgnButton_, 1);
    matchGameActions->addWidget(saveLibraryButton_, 1);
    movesLayout->addLayout(matchGameActions);
    sideLayout->addWidget(moves,1);
    connect(openAnalysisButton_, &QPushButton::clicked,
            this, &MatchSessionWidget::openFinishedGameInAnalysis);
    connect(exportPgnButton_, &QPushButton::clicked,
            this, &MatchSessionWidget::exportFinishedGame);
    connect(saveLibraryButton_, &QPushButton::clicked,
            this, &MatchSessionWidget::saveFinishedGameToLibrary);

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
    connect(timeControlBox_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                if (index == 7) configureCustomClock();
                else if (index == 8) configureDepthLimit();
                else if (index == 9) configureNodeLimit();
                else {
                    lastTimeControlIndex_ = index;
                    updateClockPreview();
                }
            });
    const auto refreshStartingPosition = [this] {
        if (variantBox_->currentData().toInt()
            == static_cast<int>(chess::Variant::Chess960)) {
            const auto xfen = chess::Position::chess960StartingXfen(
                chess960IndexBox_->value());
            renderBoard(xfen);
            statusLabel_->setText(QStringLiteral("Chess960 starting position · Scharnagl index %1")
                                      .arg(chess960IndexBox_->value()));
        } else {
            renderBoard(chess::Position{}.fen());
            statusLabel_->setText(QStringLiteral("Standard chess starting position."));
        }
    };
    connect(variantBox_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this, refreshStartingPosition](int) {
                const bool chess960 = variantBox_->currentData().toInt()
                    == static_cast<int>(chess::Variant::Chess960);
                chess960IndexBox_->setEnabled(chess960);
                chess960IndexLabel_->setEnabled(chess960);
                refreshStartingPosition();
            });
    connect(chess960IndexBox_, qOverload<int>(&QSpinBox::valueChanged),
            this, [refreshStartingPosition](int) { refreshStartingPosition(); });
    connect(startButton_,&QPushButton::clicked,this,&MatchSessionWidget::startMatch);
    connect(stopButton_,&QPushButton::clicked,this,&MatchSessionWidget::stopMatch);
    displayTimer_=new QTimer(this); displayTimer_->setInterval(10);
    connect(displayTimer_,&QTimer::timeout,this,&MatchSessionWidget::refreshClocks);
}

void MatchSessionWidget::renderBoard(const std::string& fen)
{
    if (boardWidget_) {
        boardWidget_->setFen(fen);
        if (controller_) {
            const auto checked = controller_->position().checkSquare();
            boardWidget_->setCheckSquare(checked ? checked->first : -1,
                                         checked ? checked->second : -1);
        } else {
            chess::Position position;
            position.loadFen(fen);
            const auto checked = position.checkSquare();
            boardWidget_->setCheckSquare(checked ? checked->first : -1,
                                         checked ? checked->second : -1);
        }
    }
}

void MatchSessionWidget::refreshEngineChoices()
{
    const auto refill=[this](QComboBox* box) {
        const QSignalBlocker blocker(box);
        const QString previous=box->currentData().toString();
        box->clear();
        for(const auto& profile:registry_->profiles()) box->addItem(profile.name,profile.id);
        const int index=box->findData(previous);
        if(index>=0) box->setCurrentIndex(index);
        if(box->count()==0) box->addItem(QStringLiteral("Import an engine first"),QString());
    };
    refill(whiteEngineBox_);
    refill(blackEngineBox_);
    refreshPlayerStrips();
}

void MatchSessionWidget::refreshPlayerStrips()
{
    if (!whiteEngineBox_ || !blackEngineBox_ || !whitePlayerNameLabel_ || !blackPlayerNameLabel_)
        return;
    if (!whiteEngineBox_->isEnabled() || !blackEngineBox_->isEnabled())
        return;
    const auto displayName = [this](QComboBox* box) {
        const auto* profile = registry_->find(box->currentData().toString());
        return profile ? profile->name : QStringLiteral("No engine");
    };
    whitePlayerNameLabel_->setText(QStringLiteral("WHITE  ·  %1").arg(displayName(whiteEngineBox_)));
    blackPlayerNameLabel_->setText(QStringLiteral("BLACK  ·  %1").arg(displayName(blackEngineBox_)));
}

match::TimeControl MatchSessionWidget::selectedTimeControl() const
{
    const int selected = timeControlBox_->currentIndex();
    if (selected == 7) return customTimeControl_;
    if (selected == 8 || selected == 9) return match::TimeControl::unlimited();

    static const int baseSeconds[] = {60, 120, 180, 180, 300, 600, 900};
    static const int incrementSeconds[] = {0, 1, 0, 2, 0, 0, 10};
    const int index = std::clamp(selected, 0, 6);

    match::TimeControl control;
    control.whiteInitialMs = static_cast<std::int64_t>(baseSeconds[index]) * 1000;
    control.blackInitialMs = control.whiteInitialMs;
    control.bonusMs = static_cast<std::int64_t>(incrementSeconds[index]) * 1000;
    control.bonusType = incrementSeconds[index] == 0
        ? match::BonusType::None : match::BonusType::FischerIncrement;
    return control;
}

void MatchSessionWidget::configureCustomClock()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Custom clock"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;

    auto* initial = new QSpinBox(&dialog);
    initial->setRange(1, 86'400'000);
    initial->setSuffix(QStringLiteral(" ms"));
    initial->setValue(static_cast<int>(customTimeControl_.whiteInitialMs.value_or(300'000)));

    auto* bonusType = new QComboBox(&dialog);
    bonusType->addItem(QStringLiteral("No bonus"), static_cast<int>(match::BonusType::None));
    bonusType->addItem(QStringLiteral("Fischer increment"), static_cast<int>(match::BonusType::FischerIncrement));
    bonusType->addItem(QStringLiteral("Bronstein delay"), static_cast<int>(match::BonusType::BronsteinDelay));
    bonusType->setCurrentIndex(bonusType->findData(static_cast<int>(customTimeControl_.bonusType)));

    auto* bonus = new QSpinBox(&dialog);
    bonus->setRange(0, 3'600'000);
    bonus->setSuffix(QStringLiteral(" ms"));
    bonus->setValue(static_cast<int>(customTimeControl_.bonusMs));
    bonus->setEnabled(customTimeControl_.bonusType != match::BonusType::None);
    connect(bonusType, qOverload<int>(&QComboBox::currentIndexChanged),
            bonus, [bonusType, bonus](int) {
                bonus->setEnabled(bonusType->currentData().toInt()
                    != static_cast<int>(match::BonusType::None));
            });

    form->addRow(QStringLiteral("Starting time per side"), initial);
    form->addRow(QStringLiteral("Bonus type"), bonusType);
    form->addRow(QStringLiteral("Increment / delay"), bonus);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel,
                                          &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted) {
        QSignalBlocker blocker(timeControlBox_);
        timeControlBox_->setCurrentIndex(lastTimeControlIndex_);
        return;
    }

    customTimeControl_.whiteInitialMs = initial->value();
    customTimeControl_.blackInitialMs = initial->value();
    customTimeControl_.bonusType = static_cast<match::BonusType>(bonusType->currentData().toInt());
    customTimeControl_.bonusMs = customTimeControl_.bonusType == match::BonusType::None
        ? 0 : bonus->value();
    lastTimeControlIndex_ = 7;
    updateClockPreview();
}

void MatchSessionWidget::configureDepthLimit()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Depth-limited match"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    auto* depth = new QSpinBox(&dialog);
    depth->setRange(1, 10'000);
    depth->setValue(depthLimit_.value_or(20));
    form->addRow(QStringLiteral("Search depth (plies)"), depth);
    layout->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel,
                                          &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted) {
        QSignalBlocker blocker(timeControlBox_);
        timeControlBox_->setCurrentIndex(lastTimeControlIndex_);
        return;
    }
    depthLimit_ = depth->value();
    lastTimeControlIndex_ = 8;
    updateClockPreview();
}

void MatchSessionWidget::configureNodeLimit()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Node-limited match"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    auto* nodes = new QLineEdit(QString::number(nodeLimit_.value_or(1'000'000)), &dialog);
    nodes->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[1-9][0-9]{0,18}")), nodes));
    form->addRow(QStringLiteral("Node limit"), nodes);
    layout->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel,
                                          &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted) {
        QSignalBlocker blocker(timeControlBox_);
        timeControlBox_->setCurrentIndex(lastTimeControlIndex_);
        return;
    }
    bool valid = false;
    const auto value = nodes->text().toLongLong(&valid);
    if (!valid || value <= 0) {
        QMessageBox::warning(this, QStringLiteral("Invalid node limit"),
            QStringLiteral("Enter a positive 64-bit node limit."));
        QSignalBlocker blocker(timeControlBox_);
        timeControlBox_->setCurrentIndex(lastTimeControlIndex_);
        return;
    }
    nodeLimit_ = value;
    lastTimeControlIndex_ = 9;
    updateClockPreview();
}

void MatchSessionWidget::updateClockPreview()
{
    const auto control = selectedTimeControl();
    const auto preview = control.whiteInitialMs
        ? formatClock(control.whiteInitialMs) : QStringLiteral("∞");
    whiteClockLabel_->setText(preview);
    blackClockLabel_->setText(preview);

    if (timeControlBox_->currentIndex() == 8) {
        statusLabel_->setText(QStringLiteral("Depth-limited match · depth %1 plies")
            .arg(depthLimit_.value_or(20)));
    } else if (timeControlBox_->currentIndex() == 9) {
        statusLabel_->setText(QStringLiteral("Node-limited match · %1 nodes")
            .arg(nodeLimit_.value_or(1'000'000)));
    } else if (timeControlBox_->currentIndex() == 7) {
        statusLabel_->setText(QStringLiteral("Custom clock · %1 ms per side · %2 ms bonus")
            .arg(customTimeControl_.whiteInitialMs.value_or(0))
            .arg(customTimeControl_.bonusMs));
    } else {
        statusLabel_->setText(QStringLiteral("Selected time control: %1")
            .arg(timeControlBox_->currentText()));
    }
}

void MatchSessionWidget::startMatch()
{
    const auto* whiteProfile=registry_->find(whiteEngineBox_->currentData().toString());
    const auto* blackProfile=registry_->find(blackEngineBox_->currentData().toString());
    if(!whiteProfile || !blackProfile || !QFileInfo(whiteProfile->program).isFile()
        || !QFileInfo(blackProfile->program).isFile()) {
        QMessageBox::warning(this,QStringLiteral("Engines required"),
            QStringLiteral("Import valid UCI engines in the Engines section, then select one for each side."));
        return;
    }
    const auto whiteProfileCopy=*whiteProfile;
    const auto blackProfileCopy=*blackProfile;
    finishedPgn_.clear();
    openAnalysisButton_->setEnabled(false);
    exportPgnButton_->setEnabled(false);
    saveLibraryButton_->setEnabled(false);
    whiteEngineName_ = whiteProfileCopy.name;
    blackEngineName_ = blackProfileCopy.name;

    if (controller_) {
        delete controller_;
        controller_ = nullptr;
    }

    controller_ = new match::EngineMatchController(this);
    match::MatchConfig config;
    config.whiteEngine.program = whiteProfileCopy.program;
    config.whiteEngine.arguments = whiteProfileCopy.arguments;
    for (auto it = whiteProfileCopy.configuredOptions.cbegin();
         it != whiteProfileCopy.configuredOptions.cend(); ++it) {
        config.whiteEngine.options.emplace(it.key().toStdString(), it.value().toStdString());
    }
    config.blackEngine.program = blackProfileCopy.program;
    config.blackEngine.arguments = blackProfileCopy.arguments;
    for (auto it = blackProfileCopy.configuredOptions.cbegin();
         it != blackProfileCopy.configuredOptions.cend(); ++it) {
        config.blackEngine.options.emplace(it.key().toStdString(), it.value().toStdString());
    }
    config.timeControl = selectedTimeControl();
    if (timeControlBox_->currentIndex() == 8) config.depthLimit = depthLimit_;
    if (timeControlBox_->currentIndex() == 9) config.nodeLimit = nodeLimit_;
    config.variant = static_cast<chess::Variant>(variantBox_->currentData().toInt());
    matchVariant_ = config.variant;
    if (config.variant == chess::Variant::Chess960) {
        config.startingFen = chess::Position::chess960StartingXfen(
            chess960IndexBox_->value());
    }
    matchStartingFen_ = config.startingFen;
    whitePlayerNameLabel_->setText(QStringLiteral("WHITE  ·  %1").arg(whiteProfileCopy.name));
    blackPlayerNameLabel_->setText(QStringLiteral("BLACK  ·  %1").arg(blackProfileCopy.name));
    updatePlayerStrips(match::Side::White);

    connect(controller_, &match::EngineMatchController::stateChanged,
            this, &MatchSessionWidget::handleStateChanged);
    connect(controller_, &match::EngineMatchController::movePlayed,
            this, [this](match::Side movedSide, const QString& move) {
                updatePlayerStrips(movedSide == match::Side::White
                    ? match::Side::Black : match::Side::White);
                renderBoard(controller_->position().fen());
                if (controller_ && !controller_->moves().empty()) {
                    const auto& lastMove = controller_->moves().back();
                    if (lastMove.size() >= 4) {
                        const auto fileOf = [](char value) { return static_cast<int>(value - 'a'); };
                        const auto rankOf = [](char value) { return 8 - static_cast<int>(value - '0'); };
                        boardWidget_->setLastMoveSquares(
                            QPoint(fileOf(lastMove[0]), rankOf(lastMove[1])),
                            QPoint(fileOf(lastMove[2]), rankOf(lastMove[3])));
                    }
                }
                const auto count = controller_->moves().size();
                const auto moveNumber = (count + 1) / 2;
                if ((count % 2) == 1) {
                    moveTable_->insertRow(moveTable_->rowCount());
                    moveTable_->setItem(moveTable_->rowCount()-1,0,new QTableWidgetItem(QString::number(moveNumber)));
                    moveTable_->setItem(moveTable_->rowCount()-1,1,new QTableWidgetItem(move));
                } else if (moveTable_->rowCount() > 0) {
                    moveTable_->setItem(moveTable_->rowCount()-1,2,new QTableWidgetItem(move));
                }
                moveTable_->scrollToBottom();
            });
    connect(controller_, &match::EngineMatchController::engineInfoUpdated,
            this, &MatchSessionWidget::refreshEngineInfo);
    connect(controller_, &match::EngineMatchController::matchFinished,
            this, &MatchSessionWidget::handleMatchFinished);
    connect(controller_, &match::EngineMatchController::errorOccurred,
            this, &MatchSessionWidget::handleError);

    moveTable_->setRowCount(0);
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
    const auto totalMs = std::max<std::int64_t>(0, *milliseconds);
    const auto millis = totalMs % 1000;
    const auto totalSeconds = totalMs / 1000;
    const auto seconds = totalSeconds % 60;
    const auto minutes = totalSeconds / 60;
    return QStringLiteral("%1:%2.%3")
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(seconds, 2, 10, QLatin1Char('0'))
        .arg(millis, 3, 10, QLatin1Char('0'));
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
        "color:%1; font-size:%2pt; font-weight:700; font-family:'Consolas','Cascadia Mono',monospace;")
        .arg(activeSide == match::Side::White ? QStringLiteral("#f0fff4") : QStringLiteral("#8b949e"))
        .arg(activeSide == match::Side::White ? 18 : 15));
    blackClockLabel_->setStyleSheet(QStringLiteral(
        "color:%1; font-size:%2pt; font-weight:700; font-family:'Consolas','Cascadia Mono',monospace;")
        .arg(activeSide == match::Side::Black ? QStringLiteral("#f0fff4") : QStringLiteral("#8b949e"))
        .arg(activeSide == match::Side::Black ? 18 : 15));
}

void MatchSessionWidget::refreshEngineInfo(match::Side side, const uci::EngineInfo& info)
{
    QString details = scoreText(info);
    if (info.depth) details += QStringLiteral("\nDepth  %1").arg(*info.depth);
    if (info.nodes) details += QStringLiteral("    Nodes  %1").arg(*info.nodes);
    if (info.nodesPerSecond) details += QStringLiteral("    N/S  %1").arg(*info.nodesPerSecond);
    details += QStringLiteral("\n") + pvText(info);
    (side == match::Side::White ? whiteInfoLabel_ : blackInfoLabel_)->setText(details);
}

void MatchSessionWidget::setMatchControlsEnabled(bool enabled)
{
    whiteEngineBox_->setEnabled(enabled);
    blackEngineBox_->setEnabled(enabled);
    timeControlBox_->setEnabled(enabled);
    variantBox_->setEnabled(enabled);
    chess960IndexBox_->setEnabled(enabled
        && variantBox_->currentData().toInt()
            == static_cast<int>(chess::Variant::Chess960));
    chess960IndexLabel_->setEnabled(enabled
        && variantBox_->currentData().toInt()
            == static_cast<int>(chess::Variant::Chess960));
    startButton_->setEnabled(enabled);
    stopButton_->setEnabled(!enabled);
    if (enabled)
        refreshPlayerStrips();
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
    QString pgnResult = QStringLiteral("*");
    switch (result.outcome) {
    case chess::GameOutcome::WhiteWins:
        outcome = QStringLiteral("White wins");
        pgnResult = QStringLiteral("1-0");
        break;
    case chess::GameOutcome::BlackWins:
        outcome = QStringLiteral("Black wins");
        pgnResult = QStringLiteral("0-1");
        break;
    case chess::GameOutcome::Draw:
        outcome = QStringLiteral("Draw");
        pgnResult = QStringLiteral("1/2-1/2");
        break;
    case chess::GameOutcome::Ongoing: outcome = QStringLiteral("Match ended"); break;
    case chess::GameOutcome::NoResult: outcome = QStringLiteral("No result"); break;
    }
    QString ending;
    switch (result.reason) {
    case match::MatchEndReason::Aborted: ending = QStringLiteral("Stopped"); break;
    case match::MatchEndReason::EngineError: ending = QStringLiteral("Engine failure"); break;
    case match::MatchEndReason::IllegalMove: ending = QStringLiteral("Illegal engine move"); break;
    case match::MatchEndReason::Checkmate: ending = QStringLiteral("Checkmate"); break;
    case match::MatchEndReason::Stalemate: ending = QStringLiteral("Stalemate"); break;
    case match::MatchEndReason::InsufficientMaterial: ending = QStringLiteral("Insufficient material"); break;
    case match::MatchEndReason::SeventyFiveMoveRule: ending = QStringLiteral("75-move rule"); break;
    case match::MatchEndReason::FivefoldRepetition: ending = QStringLiteral("Fivefold repetition"); break;
    case match::MatchEndReason::Timeout: ending = QStringLiteral("Time expired"); break;
    }

    finishedPgn_.clear();
    QString recordWarning;
    games::GameRecord record(matchVariant_, matchStartingFen_);
    record.setTag("Event", "ChessLab Engine Match");
    record.setTag("White", whiteEngineName_.toStdString());
    record.setTag("Black", blackEngineName_.toStdString());
    record.setTag("Result", pgnResult.toStdString());
    record.setTag("Termination", ending.toStdString());

    chess::Position replay;
    const bool validStart = matchStartingFen_.empty()
        ? true : replay.loadFen(matchStartingFen_, matchVariant_);
    bool validRecord = validStart;
    for (const auto& move : result.moves) {
        if (!validRecord)
            break;
        const auto san = replay.sanUci(move);
        if (san.empty() || !replay.playUci(move)
            || !record.addMove(move, san, replay.fen())) {
            validRecord = false;
            break;
        }
    }
    if (validRecord && record.setResult(pgnResult.toStdString())) {
        finishedPgn_ = QString::fromStdString(games::PgnCodec::write(record));
        openAnalysisButton_->setEnabled(true);
        exportPgnButton_->setEnabled(true);
        saveLibraryButton_->setEnabled(true);
    } else {
        recordWarning = QStringLiteral("  ·  PGN record unavailable");
    }

    statusLabel_->setText(QStringLiteral("%1  ·  %2  ·  %3 moves%4")
        .arg(outcome, ending).arg(result.moves.size()).arg(recordWarning));
    renderBoard(result.finalFen);
    refreshClocks();
}

void MatchSessionWidget::openFinishedGameInAnalysis()
{
    if (!finishedPgn_.isEmpty())
        emit openGameRequested(finishedPgn_);
}

void MatchSessionWidget::exportFinishedGame()
{
    if (finishedPgn_.isEmpty())
        return;
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Export match PGN"), QStringLiteral("engine-match.pgn"),
        QStringLiteral("PGN files (*.pgn);;All files (*)"));
    if (path.isEmpty())
        return;
    QFile file(path);
    const QByteArray bytes = finishedPgn_.toUtf8();
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)
        || file.write(bytes) != bytes.size()) {
        QMessageBox::warning(this, QStringLiteral("Export PGN"),
                             QStringLiteral("The match PGN could not be written."));
        return;
    }
    statusLabel_->setText(QStringLiteral("Match PGN exported."));
}

void MatchSessionWidget::saveFinishedGameToLibrary()
{
    if (!finishedPgn_.isEmpty())
        emit saveGameRequested(finishedPgn_);
}

void MatchSessionWidget::handleError(const QString& message)
{
    statusLabel_->setText(QStringLiteral("Error: ") + message);
    displayTimer_->stop();
    setMatchControlsEnabled(true);
}

} // namespace chesslab::ui
