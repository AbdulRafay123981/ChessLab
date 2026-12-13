#include "chesslab/ui/analysis_session_widget.hpp"
#include "chesslab/ui/board_stage_widget.hpp"
#include "chesslab/ui/chess_board_widget.hpp"
#include "chesslab/ui/workspace_layout.hpp"
#include "chesslab/ui/workspace_style.hpp"
#include "chesslab/games/pgn_codec.hpp"

#include <QComboBox>
#include <QApplication>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QGridLayout>
#include <QPainter>
#include <QPixmap>
#include <QProcess>
#include <QResizeEvent>
#include <QStringList>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QLineEdit>
#include <QTextBrowser>
#include <QShortcut>
#include <QKeySequence>
#include <QAbstractSpinBox>
#include <QTableWidget>
#include <QTabWidget>
#include <QStackedWidget>
#include <QAbstractItemView>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QShowEvent>
#include <QMessageBox>
#include <QInputDialog>
#include <QSignalBlocker>
#include <QUrl>
#include <QVector>
#include <QPushButton>
#include <QSizePolicy>
#include <QSpinBox>
#include <QSvgRenderer>
#include <QHash>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <iterator>
#include <utility>

namespace chesslab::ui {
namespace {

QString analysisScore(const uci::EngineInfo& info)
{
    if (!info.score) return QStringLiteral("—");
    QString value;
    if (info.score->type == uci::ScoreType::Mate) {
        value = QStringLiteral("#%1").arg(info.score->value);
    } else {
        const double pawns = static_cast<double>(info.score->value) / 100.0;
        value = QStringLiteral("%1%2")
            .arg(pawns >= 0.0 ? QStringLiteral("+") : QString())
            .arg(pawns, 0, 'f', 2);
    }
    if (info.score->lowerBound) value += QStringLiteral("  lowerbound");
    if (info.score->upperBound) value += QStringLiteral("  upperbound");
    return value;
}

} // namespace

AnalysisSessionWidget::AnalysisSessionWidget(engines::EngineRegistry* registry, QWidget* parent)
    : QWidget(parent), registry_(registry)
{
    setMinimumSize(900, 620);
    setAutoFillBackground(true);
    setStyleSheet(workspaceStyleSheet());

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);
    auto* workspace = new WorkspaceLayout(this);
    root->addWidget(workspace,1);
    auto* boardColumn = workspace->boardColumn();
    auto* boardLayoutColumn = workspace->boardColumnLayout();

    auto* boardHost = new BoardStageWidget(boardColumn);
    boardWidget_ = boardHost->board();
    boardWidget_->setInteractive(true);
    connect(boardWidget_, &ChessBoardWidget::squareClicked, this,
            &AnalysisSessionWidget::handleBoardSquareClicked);
    connect(boardWidget_, &ChessBoardWidget::moveRequested, this,
            &AnalysisSessionWidget::handleBoardMoveRequested);
    boardLayoutColumn->addWidget(boardHost,1);

    auto* fenCard=new QFrame(boardHost);
    fenCard->setFixedHeight(52);
    fenCard->setObjectName(QStringLiteral("analysisCard"));
    auto* fenRow=new QHBoxLayout(fenCard);
    fenRow->setContentsMargins(12,8,12,8);
    fenRow->setSpacing(8);
    auto* fenLabel=new QLabel(QStringLiteral("FEN"),fenCard);
    fenLabel->setObjectName(QStringLiteral("analysisEyebrow"));
    fenLabel->setStyleSheet(QStringLiteral("color:#A6A29A;font-size:8pt;font-weight:400;"));
    fenLabel->setFixedWidth(34);
    fenInput_=new QLineEdit(fenCard);
    fenInput_->setText(QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    fenInput_->setFixedHeight(36);
    loadPositionButton_=new QPushButton(QStringLiteral("Load position"),fenCard);
    loadPositionButton_->setFixedSize(112,36);
    importPgnButton_ = new QPushButton(QStringLiteral("Import PGN"), fenCard);
    exportPgnButton_ = new QPushButton(QStringLiteral("Export PGN"), fenCard);
    importPgnButton_->setFixedSize(94,36);
    exportPgnButton_->setFixedSize(94,36);
    fenRow->addWidget(fenLabel);
    fenRow->addWidget(fenInput_,1);
    fenRow->addWidget(loadPositionButton_);
    fenRow->addWidget(importPgnButton_);
    fenRow->addWidget(exportPgnButton_);
    auto* side = workspace->sidebar();
    auto* sideLayout = workspace->sidebarLayout();

    auto* engineCard=new QFrame(side);
    engineCard->setObjectName(QStringLiteral("analysisCard"));
    auto* engineLayout=new QVBoxLayout(engineCard);
    engineLayout->setContentsMargins(14,12,14,12);
    engineLayout->setSpacing(9);
    auto* engineTitle=new QLabel(QStringLiteral("Analysis engine"),engineCard);
    engineTitle->setObjectName(QStringLiteral("analysisSectionTitle"));
    engineTitle->setStyleSheet(QStringLiteral("font-size:10pt;font-weight:650;color:#E8E6E1;"));
    engineLayout->addWidget(engineTitle);

    auto* variantRow = new QHBoxLayout;
    auto* variantColumn = new QVBoxLayout;
    variantColumn->setSpacing(4);
    auto* variantLabel = new QLabel(QStringLiteral("VARIANT"), engineCard);
    variantLabel->setObjectName(QStringLiteral("analysisEyebrow"));
    variantLabel->setStyleSheet(QStringLiteral("color:#A6A29A;font-size:8pt;font-weight:600;"));
    variantBox_ = new QComboBox(engineCard);
    variantBox_->addItem(QStringLiteral("Standard"), static_cast<int>(chess::Variant::Standard));
    variantBox_->addItem(QStringLiteral("Chess960"), static_cast<int>(chess::Variant::Chess960));
    variantBox_->setFixedHeight(36);
    variantColumn->addWidget(variantLabel);
    variantColumn->addWidget(variantBox_);
    auto* indexColumn = new QVBoxLayout;
    indexColumn->setSpacing(4);
    auto* indexLabel = new QLabel(QStringLiteral("960 INDEX"), engineCard);
    indexLabel->setObjectName(QStringLiteral("analysisEyebrow"));
    indexLabel->setStyleSheet(QStringLiteral("color:#A6A29A;font-size:8pt;font-weight:600;"));
    chess960IndexInput_ = new QSpinBox(engineCard);
    chess960IndexInput_->setRange(0, 959);
    chess960IndexInput_->setValue(518);
    chess960IndexInput_->setFixedHeight(36);
    indexColumn->addWidget(indexLabel);
    indexColumn->addWidget(chess960IndexInput_);
    variantRow->addLayout(variantColumn, 2);
    variantRow->addLayout(indexColumn, 1);
    engineLayout->addLayout(variantRow);
    chess960IndexInput_->setEnabled(false);
    connect(variantBox_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) {
        const bool chess960 = variantBox_->currentData().toInt()
            == static_cast<int>(chess::Variant::Chess960);
        chess960IndexInput_->setEnabled(chess960);
        if (chess960) {
            const auto xfen = chess::Position::chess960StartingXfen(chess960IndexInput_->value());
            fenInput_->setText(QString::fromStdString(xfen));
        } else {
            fenInput_->setText(QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
        }
        loadPosition();
    });
    connect(chess960IndexInput_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int index) {
        if (variantBox_->currentData().toInt() != static_cast<int>(chess::Variant::Chess960)) return;
        fenInput_->setText(QString::fromStdString(chess::Position::chess960StartingXfen(index)));
        loadPosition();
    });

    engineBox_=new QComboBox(engineCard);
    engineBox_->setFixedHeight(36);
    engineLayout->addWidget(engineBox_);
    const auto refreshEngines=[this] {
        const QSignalBlocker blocker(engineBox_);
        const QString previous=engineBox_->currentData().toString();
        engineBox_->clear();
        for(const auto& profile:registry_->profiles()) engineBox_->addItem(profile.name,profile.id);
        const int index=engineBox_->findData(previous);
        if(index>=0) engineBox_->setCurrentIndex(index);
        if(engineBox_->count()==0) engineBox_->addItem(QStringLiteral("Import an engine in Engines"),QString());
        updateEngineIndicator();
    };
    refreshEngines();
    connect(registry_,&engines::EngineRegistry::profilesChanged,this,refreshEngines);

    auto* limits=new QHBoxLayout;
    limits->setSpacing(12);
    auto* pvLabel=new QLabel(QStringLiteral("MULTIPV"),engineCard);
    pvLabel->setObjectName(QStringLiteral("analysisEyebrow"));
    pvLabel->setStyleSheet(QStringLiteral("color:#A6A29A;font-size:8pt;font-weight:700;"));
    auto* depthColumn=new QVBoxLayout; depthColumn->setSpacing(4);
    auto* searchModeLabel=new QLabel(QStringLiteral("SEARCH"),engineCard);
    searchModeLabel->setObjectName(QStringLiteral("analysisEyebrow"));
    searchModeLabel->setStyleSheet(QStringLiteral("color:#A6A29A;font-size:8pt;font-weight:600;"));
    auto* searchModeValue=new QLabel(QStringLiteral("Continuous"),engineCard);
    searchModeValue->setFixedHeight(36);
    searchModeValue->setAlignment(Qt::AlignVCenter|Qt::AlignLeft);
    depthColumn->addWidget(searchModeLabel); depthColumn->addWidget(searchModeValue);
    auto* pvColumn=new QVBoxLayout; pvColumn->setSpacing(4);
    multiPvInput_=new QSpinBox(engineCard); multiPvInput_->setRange(1,10); multiPvInput_->setValue(1); multiPvInput_->setFixedSize(170,36);
    pvColumn->addWidget(pvLabel); pvColumn->addWidget(multiPvInput_);
    connect(multiPvInput_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int count) {
        if (linesTable_->rowCount() > count) linesTable_->setRowCount(count);
    });
    limits->addLayout(depthColumn); limits->addLayout(pvColumn); limits->addStretch(1);
    engineLayout->addLayout(limits);

    auto* buttons=new QHBoxLayout;
    pauseResumeButton_=new QPushButton(QStringLiteral("Start analysis"),engineCard);
    pauseResumeButton_->setObjectName(QStringLiteral("pauseResumeButton")); pauseResumeButton_->setFixedHeight(38);
    buttons->addWidget(pauseResumeButton_,1);
    engineLayout->addLayout(buttons);
    connect(pauseResumeButton_,&QPushButton::clicked,this,&AnalysisSessionWidget::toggleAnalysis);
    connect(engineBox_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) {
        engineError_.clear();
        updateEngineIndicator();
    });
    connect(engineBox_,&QComboBox::activated,this,[this](int){
        // Selecting an engine while idle should only change the selection.
        // Replace a live process only when the user was already analysing.
        const bool shouldResume = desiredSearching_ || searchState_ == SearchState::Searching;
        const bool hasActiveSession = searchState_ != SearchState::Idle || desiredSearching_;
        if (hasActiveSession && engine_ && engine_->isRunning()) {
            startAnalysis();
            desiredSearching_ = shouldResume;
        } else {
            updateEngineIndicator();
        }
    });

    auto* historyCard = new QFrame(side);
    historyCard->setObjectName(QStringLiteral("analysisCard"));
    auto* historyLayout = new QVBoxLayout(historyCard);
    historyLayout->setContentsMargins(14, 12, 14, 12);
    historyLayout->setSpacing(7);
    auto* historyTitle = new QLabel(QStringLiteral("Move history"), historyCard);
    historyTitle->setObjectName(QStringLiteral("analysisSectionTitle"));
    historyTitle->setStyleSheet(QStringLiteral("font-size:10pt;font-weight:650;color:#E8E6E1;"));
    historyLayout->addWidget(historyTitle);
    moveList_ = new QTextBrowser(historyCard);
    moveList_->setMinimumHeight(96);
    moveList_->setMaximumHeight(164);
    moveList_->setObjectName(QStringLiteral("analysisMoveList"));
    moveList_->setOpenLinks(false);
    moveList_->setOpenExternalLinks(false);
    moveList_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    moveList_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    moveList_->setFrameShape(QFrame::NoFrame);
    moveList_->setStyleSheet(QStringLiteral(
        "QTextBrowser#analysisMoveList { background:transparent; border:0; "
        "color:#E8E6E1; padding:4px; selection-background-color:#6A5433; }"));
    historyLayout->addWidget(moveList_);
    historyLayout->addSpacing(3);
    auto* continuationLabel = new QLabel(QStringLiteral("CONTINUATIONS"), historyCard);
    continuationLabel->setObjectName(QStringLiteral("analysisEyebrow"));
    continuationLabel->setStyleSheet(QStringLiteral("color:#A6A29A;font-size:8pt;font-weight:600;"));
    historyLayout->addWidget(continuationLabel);
    historyLayout->addSpacing(2);
    continuationBox_ = new QComboBox(historyCard);
    continuationBox_->setFixedHeight(34);
    continuationBox_->setToolTip(QStringLiteral("Choose the main move or an alternative continuation from the current position."));
    historyLayout->addWidget(continuationBox_);
    connect(continuationBox_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &AnalysisSessionWidget::selectContinuation);
    auto* historyControls = new QHBoxLayout;
    historyControls->setContentsMargins(0, 4, 0, 0);
    historyControls->setSpacing(8);
    auto* firstMoveButton = new QPushButton(QStringLiteral("⏮"), boardColumn);
    previousMoveButton_ = new QPushButton(QStringLiteral("‹"), boardColumn);
    nextMoveButton_ = new QPushButton(QStringLiteral("›"), boardColumn);
    auto* lastMoveButton = new QPushButton(QStringLiteral("⏭"), boardColumn);
    historyLabel_ = new QLabel(QStringLiteral("Start"), boardColumn);
    historyLabel_->setObjectName(QStringLiteral("analysisEyebrow"));
    for (auto* button : {firstMoveButton, previousMoveButton_, nextMoveButton_, lastMoveButton}) {
        button->setFixedHeight(38);
        button->setMinimumWidth(48);
    }
    historyControls->addWidget(firstMoveButton);
    historyControls->addWidget(previousMoveButton_);
    historyControls->addWidget(historyLabel_, 1, Qt::AlignCenter);
    historyControls->addWidget(nextMoveButton_);
    historyControls->addWidget(lastMoveButton);
    auto* moveNavigation = new QFrame(boardColumn);
    moveNavigation->setObjectName(QStringLiteral("analysisMoveNavigation"));
    moveNavigation->setLayout(historyControls);
    boardLayoutColumn->addWidget(moveNavigation);
    connect(firstMoveButton, &QPushButton::clicked, this, [this] { navigateHistory(0); });
    connect(previousMoveButton_, &QPushButton::clicked, this, [this] { navigateHistory(historyIndex_ - 1); });
    connect(nextMoveButton_, &QPushButton::clicked, this, [this] { navigateHistory(historyIndex_ + 1); });
    connect(lastMoveButton, &QPushButton::clicked, this, [this] { navigateHistory(static_cast<int>(positionHistory_.size()) - 1); });
    connect(moveList_, &QTextBrowser::anchorClicked, this, [this](const QUrl& url) {
        if (url.scheme() != QStringLiteral("ply")) return;
        bool validPly = false;
        const int ply = url.path().toInt(&validPly);
        if (validPly) navigateHistory(ply);
    });

    // Navigation shortcuts are scoped to this workspace and ignored while
    // the user is editing a text field or changing a numeric/combo value.
    QVector<QShortcut*> historyShortcuts;
    const auto addHistoryShortcut = [this, &historyShortcuts](
        const QKeySequence& sequence, const std::function<void()>& action) {
        auto* shortcut = new QShortcut(sequence, this);
        shortcut->setContext(Qt::WidgetWithChildrenShortcut);
        connect(shortcut, &QShortcut::activated, this, action);
        historyShortcuts.push_back(shortcut);
    };
    addHistoryShortcut(QKeySequence(Qt::Key_Left), [this] { navigateHistory(historyIndex_ - 1); });
    addHistoryShortcut(QKeySequence(Qt::Key_Right), [this] { navigateHistory(historyIndex_ + 1); });
    addHistoryShortcut(QKeySequence(Qt::Key_Up), [this] { navigateHistory(0); });
    addHistoryShortcut(QKeySequence(Qt::Key_Down), [this] {
        navigateHistory(static_cast<int>(positionHistory_.size()) - 1);
    });
    addHistoryShortcut(QKeySequence(Qt::Key_F), [this] {
        if (boardWidget_) boardWidget_->flipBoard();
    });

    // Disable the shortcuts while a text/numeric/combo editor owns focus so
    // arrows and letters keep their normal editing behaviour.
    const auto updateHistoryShortcutAvailability =
        [historyShortcuts](QWidget* focused) {
            const bool editing = qobject_cast<QLineEdit*>(focused)
                || qobject_cast<QAbstractSpinBox*>(focused)
                || qobject_cast<QComboBox*>(focused);
            for (auto* shortcut : historyShortcuts)
                shortcut->setEnabled(!editing);
        };
    connect(qApp, &QApplication::focusChanged, this,
            [updateHistoryShortcutAvailability](QWidget*, QWidget* focused) {
                updateHistoryShortcutAvailability(focused);
            });
    updateHistoryShortcutAvailability(QApplication::focusWidget());

    auto* outputCard=new QFrame(side);
    outputCard->setObjectName(QStringLiteral("analysisCard"));
    auto* outputLayout=new QVBoxLayout(outputCard);
    outputLayout->setContentsMargins(14,12,14,12);
    outputLayout->setSpacing(9);
    auto* outputTitle=new QLabel(QStringLiteral("Engine output"),outputCard);
    outputTitle->setObjectName(QStringLiteral("analysisSectionTitle"));
    outputTitle->setStyleSheet(QStringLiteral("font-size:10pt;font-weight:650;color:#E8E6E1;"));
    outputLayout->addWidget(outputTitle);
    auto* scoreRow=new QHBoxLayout;
    auto* evaluationTitle=new QLabel(QStringLiteral("EVALUATION  ·  WHITE POV"),outputCard);
    evaluationTitle->setObjectName(QStringLiteral("analysisEyebrow"));
    evaluationTitle->setStyleSheet(QStringLiteral("color:#A6A29A;font-size:8pt;font-weight:650;"));
    engineName_=new QLabel(QStringLiteral("No engine selected"),outputCard);
    engineName_->setObjectName(QStringLiteral("analysisEngineBadge"));
    engineName_->setMaximumWidth(190);
    scoreRow->addWidget(evaluationTitle);
    scoreRow->addSpacing(12);
    scoreRow->addWidget(engineName_);
    scoreRow->addStretch(1);
    outputLayout->addLayout(scoreRow);
    evaluationLabel_=new QLabel(QStringLiteral("—"),outputCard);
    evaluationLabel_->setObjectName(QStringLiteral("analysisEvaluation"));
    evaluationLabel_->setMinimumHeight(52);
    outputLayout->addWidget(evaluationLabel_);

    auto* metrics=new QHBoxLayout;
    auto makeMetric=[outputCard,metrics](const QString& title,QLabel*& value) {
        auto* cell=new QFrame(outputCard);
        cell->setObjectName(QStringLiteral("statTile"));
        cell->setObjectName(QStringLiteral("analysisStatTile"));
        auto* box=new QVBoxLayout(cell); box->setContentsMargins(9,6,9,6); box->setSpacing(2);
        auto* label=new QLabel(title,cell); label->setObjectName(QStringLiteral("analysisEyebrow"));
        value=new QLabel(QStringLiteral("—"),cell); value->setObjectName(QStringLiteral("analysisMetricValue")); value->setMinimumHeight(28); value->setAlignment(Qt::AlignVCenter|Qt::AlignLeft);
        box->addWidget(label); box->addWidget(value); metrics->addWidget(cell,1);
    };
    makeMetric(QStringLiteral("SEARCH DEPTH"),depthLabel_);
    makeMetric(QStringLiteral("NODES"),nodesValueLabel_);
    makeMetric(QStringLiteral("N/S"),npsValueLabel_);
    outputLayout->addLayout(metrics);
    auto* pvPanel=new QFrame(outputCard);
    pvPanel->setObjectName(QStringLiteral("pvPanel"));
    pvPanel->setObjectName(QStringLiteral("analysisPvPanel"));
    auto* pvLayout=new QVBoxLayout(pvPanel);
    pvLayout->setContentsMargins(10,9,10,9);
    pvLayout->setSpacing(4);
    auto* pvHeading=new QLabel(QStringLiteral("PRINCIPAL VARIATION"),pvPanel);
    pvHeading->setObjectName(QStringLiteral("analysisPvHeading"));
    pvHeading->setStyleSheet(QStringLiteral("color:#7C7972;font-size:8pt;font-weight:400;"));
    pvLayout->addWidget(pvHeading);
    pvPanel->setMinimumHeight(190);
    linesTable_=new QTableWidget(0,4,pvPanel);
    linesTable_->setMinimumHeight(132);
    linesTable_->setHorizontalHeaderLabels({QStringLiteral("#"),QStringLiteral("Eval"),QStringLiteral("Depth"),QStringLiteral("Principal variation")});
    linesTable_->verticalHeader()->hide();
    linesTable_->horizontalHeader()->setSectionResizeMode(0,QHeaderView::ResizeToContents);
    linesTable_->horizontalHeader()->setSectionResizeMode(1,QHeaderView::ResizeToContents);
    linesTable_->horizontalHeader()->setSectionResizeMode(2,QHeaderView::ResizeToContents);
    linesTable_->horizontalHeader()->setSectionResizeMode(3,QHeaderView::Stretch);
    linesTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    linesTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    linesTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    linesTable_->setAlternatingRowColors(true);
    linesTable_->setObjectName(QStringLiteral("analysisPvTable"));
    pvLayout->addWidget(linesTable_,1);
    outputLayout->addWidget(pvPanel,1);
    statusLabel_=new QLabel(QStringLiteral("Load a position and choose an engine to begin."),this);
    statusLabel_->setWordWrap(true);
    statusLabel_->setObjectName(QStringLiteral("analysisStatus"));

    // Primary workspace tabs mirror the reference's broad navigation structure.
    auto* workspaceTabs = new QTabWidget(side);
    workspaceTabs->setObjectName(QStringLiteral("analysisWorkspaceTabs"));

    // Analysis is the main working view: live engine output above the move list.
    auto* analysisPage = new QWidget(workspaceTabs);
    auto* analysisPageLayout = new QVBoxLayout(analysisPage);
    analysisPageLayout->setContentsMargins(6, 6, 6, 6);
    analysisPageLayout->setSpacing(8);

    auto* analysisPanel = new QWidget(analysisPage);
    auto* analysisPanelLayout = new QHBoxLayout(analysisPanel);
    analysisPanelLayout->setContentsMargins(0, 0, 0, 0);
    analysisPanelLayout->setSpacing(8);

    auto* analysisSections = new QStackedWidget(analysisPanel);
    analysisSections->setObjectName(QStringLiteral("analysisSectionStack"));
    analysisSections->addWidget(engineCard); // Engines
    analysisSections->addWidget(outputCard); // Report

    auto* logsPage = new QWidget(analysisSections);
    auto* logsLayout = new QVBoxLayout(logsPage);
    logsLayout->setContentsMargins(12, 12, 12, 12);
    auto* logsHeading = new QLabel(QStringLiteral("Session log"), logsPage);
    logsHeading->setObjectName(QStringLiteral("analysisSectionTitle"));
    logsLayout->addWidget(logsHeading);
    logsLayout->addWidget(statusLabel_);
    logsLayout->addStretch(1);
    analysisSections->addWidget(logsPage);

    auto* analysisSideRail = new QWidget(analysisPanel);
    analysisSideRail->setObjectName(QStringLiteral("analysisSideRail"));
    analysisSideRail->setFixedWidth(88);
    auto* analysisSideRailLayout = new QVBoxLayout(analysisSideRail);
    analysisSideRailLayout->setContentsMargins(0, 4, 0, 0);
    analysisSideRailLayout->setSpacing(5);
    auto* enginesTabButton = new QPushButton(QStringLiteral("Engines"), analysisSideRail);
    auto* reportTabButton = new QPushButton(QStringLiteral("Report"), analysisSideRail);
    auto* logsTabButton = new QPushButton(QStringLiteral("Logs"), analysisSideRail);
    const QList<QPushButton*> analysisTabButtons{enginesTabButton, reportTabButton, logsTabButton};
    for (auto* button : analysisTabButtons) {
        button->setObjectName(QStringLiteral("analysisSideTab"));
        button->setCheckable(true);
        button->setFixedHeight(40);
        analysisSideRailLayout->addWidget(button);
    }
    analysisSideRailLayout->addStretch(1);
    const auto selectAnalysisPanel = [analysisSections, analysisTabButtons](int index) {
        analysisSections->setCurrentIndex(index);
        for (int i = 0; i < analysisTabButtons.size(); ++i)
            analysisTabButtons[i]->setChecked(i == index);
    };
    connect(enginesTabButton, &QPushButton::clicked, this, [selectAnalysisPanel] { selectAnalysisPanel(0); });
    connect(reportTabButton, &QPushButton::clicked, this, [selectAnalysisPanel] { selectAnalysisPanel(1); });
    connect(logsTabButton, &QPushButton::clicked, this, [selectAnalysisPanel] { selectAnalysisPanel(2); });
    selectAnalysisPanel(1);

    analysisPanelLayout->addWidget(analysisSections, 1);
    analysisPanelLayout->addWidget(analysisSideRail);
    analysisPageLayout->addWidget(analysisPanel, 3);
    analysisPageLayout->addWidget(historyCard, 2);
    workspaceTabs->addTab(analysisPage, QStringLiteral("Analysis"));

    auto* databasePage = new QWidget(workspaceTabs);
    auto* databaseLayout = new QVBoxLayout(databasePage);
    databaseLayout->setContentsMargins(16, 16, 16, 16);
    auto* databaseHeading = new QLabel(QStringLiteral("Game database"), databasePage);
    databaseHeading->setObjectName(QStringLiteral("analysisSectionTitle"));
    auto* databaseNote = new QLabel(
        QStringLiteral("Browse and manage imported and saved PGN games in ChessLab's Saved Games workspace."),
        databasePage);
    databaseNote->setObjectName(QStringLiteral("analysisInfoText"));
    databaseNote->setWordWrap(true);
    databaseLayout->addWidget(databaseHeading);
    databaseLayout->addWidget(databaseNote);
    databaseLayout->addStretch(1);
    workspaceTabs->addTab(databasePage, QStringLiteral("Database"));

    auto* annotatePage = new QWidget(workspaceTabs);
    auto* annotateLayout = new QVBoxLayout(annotatePage);
    annotateLayout->setContentsMargins(8, 8, 8, 8);
    fenCard->setParent(annotatePage);
    annotateLayout->addWidget(fenCard);
    annotateLayout->addStretch(1);
    workspaceTabs->addTab(annotatePage, QStringLiteral("Annotate"));

    auto* infoPage = new QWidget(workspaceTabs);
    auto* infoLayout = new QVBoxLayout(infoPage);
    infoLayout->setContentsMargins(16, 16, 16, 16);
    auto* infoHeading = new QLabel(QStringLiteral("About Analysis"), infoPage);
    infoHeading->setObjectName(QStringLiteral("analysisSectionTitle"));
    auto* infoText = new QLabel(
        QStringLiteral("Analyse positions with UCI engines, compare principal variations, "
                       "review move history, and work with PGN/FEN data. "
                       "ChessLab keeps the board central while the analysis tools stay close at hand."),
        infoPage);
    infoText->setObjectName(QStringLiteral("analysisInfoText"));
    infoText->setWordWrap(true);
    infoLayout->addWidget(infoHeading);
    infoLayout->addWidget(infoText);
    infoLayout->addStretch(1);
    workspaceTabs->addTab(infoPage, QStringLiteral("Info"));

    sideLayout->addWidget(workspaceTabs, 1);
    connect(loadPositionButton_,&QPushButton::clicked,this,&AnalysisSessionWidget::loadPosition);
    connect(importPgnButton_, &QPushButton::clicked,
            this, &AnalysisSessionWidget::importPgn);
    connect(exportPgnButton_, &QPushButton::clicked,
            this, &AnalysisSessionWidget::exportPgn);
    loadPosition();
    updateEngineIndicator();
}

void AnalysisSessionWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    updateEngineIndicator();
}

void AnalysisSessionWidget::updateEngineIndicator()
{
    if (!engineName_ || !statusLabel_ || !pauseResumeButton_ || !engineBox_)
        return;
    const auto* selected = registry_ ? registry_->find(engineBox_->currentData().toString()) : nullptr;
    if (!selected) {
        engineName_->setText(QStringLiteral("No engines imported"));
        statusLabel_->setText(QStringLiteral("Import an engine in Engines to begin analysis."));
        pauseResumeButton_->setText(QStringLiteral("Start analysis"));
        pauseResumeButton_->setEnabled(false);
        return;
    }
    pauseResumeButton_->setEnabled(true);
    if (!engineError_.empty()) {
        engineName_->setText(QStringLiteral("Engine error"));
        statusLabel_->setText(QStringLiteral("Engine error: ") + QString::fromStdString(engineError_));
        pauseResumeButton_->setText(QStringLiteral("Start analysis"));
        return;
    }
    if (!engine_ || !engine_->isRunning()) {
        engineName_->setText(selected->name);
        statusLabel_->setText(QStringLiteral("Press Start analysis to analyse with %1.").arg(selected->name));
        pauseResumeButton_->setText(QStringLiteral("Start analysis"));
        return;
    }
    if (searchState_ == SearchState::Starting) {
        engineName_->setText(QStringLiteral("Starting %1…").arg(selected->name));
        statusLabel_->setText(QStringLiteral("Launching %1 and negotiating UCI…").arg(selected->name));
        pauseResumeButton_->setText(QStringLiteral("Starting…"));
    } else if (searchState_ == SearchState::Searching) {
        statusLabel_->setText(QStringLiteral("Analysis running…"));
        pauseResumeButton_->setText(QStringLiteral("Pause"));
    } else if (searchState_ == SearchState::Stopping || searchState_ == SearchState::Paused) {
        statusLabel_->setText(QStringLiteral("Analysis paused."));
        pauseResumeButton_->setText(QStringLiteral("Resume"));
    } else {
        engineName_->setText(selected->name);
        statusLabel_->setText(QStringLiteral("Press Start analysis to analyse with %1.").arg(selected->name));
        pauseResumeButton_->setText(QStringLiteral("Start analysis"));
    }
}

AnalysisSessionWidget::~AnalysisSessionWidget()
{
    if (engine_) {
        engine_->quit();
    }
}

void AnalysisSessionWidget::loadPosition()
{
    chess::Position candidate;
    const auto fen = fenInput_->text().trimmed().toStdString();
    const auto variant = static_cast<chess::Variant>(variantBox_->currentData().toInt());
    if (!candidate.loadFen(fen, variant)) {
        QMessageBox::warning(this, QStringLiteral("Invalid FEN"),
                             QStringLiteral("The FEN could not be loaded. The current board was left unchanged."));
        return;
    }
    position_ = candidate;
    positionHistory_.clear();
    moveHistory_.clear();
    sanHistory_.clear();
    gameRecord_ = std::make_unique<games::GameRecord>(variant, position_.fen());
    historyNodes_.clear();
    historyNodes_.push_back(gameRecord_->current());
    positionHistory_.push_back(position_);
    historyIndex_ = 0;
    refreshHistoryControls();
    renderBoard(position_.fen());
    boardWidget_->setSelectedSquare(-1, -1);
    boardWidget_->setLegalMoveSquares({});
    lastMoveUci_.clear();
    boardWidget_->setLastMoveSquares(QPoint(-1, -1), QPoint(-1, -1));
    selectedSquare_ = -1;
    fenInput_->setText(QString::fromStdString(position_.fen()));
    statusLabel_->setText(QStringLiteral("Position ready. Move pieces freely, or choose an engine to analyse."));
    evaluationLabel_->setText(QStringLiteral("—"));
    depthLabel_->setText(QStringLiteral("—"));
    nodesValueLabel_->setText(QStringLiteral("—"));
    npsValueLabel_->setText(QStringLiteral("—"));
    linesTable_->setRowCount(0);
    analysisLines_.clear();
}

void AnalysisSessionWidget::importPgn()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Import PGN"), QString(),
        QStringLiteral("PGN files (*.pgn);;All files (*)"));
    if (!path.isEmpty())
        loadPgnFile(path);
}

bool AnalysisSessionWidget::loadPgnFile(const QString& path)
{
    if (path.isEmpty())
        return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("Import PGN"),
                             QStringLiteral("Could not open the selected file."));
        return false;
    }
    return loadPgnText(QString::fromUtf8(file.readAll()));
}

bool AnalysisSessionWidget::loadPgnText(const QString& pgnText)
{
    const QByteArray bytes = pgnText.toUtf8();
    auto parsed = games::PgnCodec::parse(
        std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    if (!parsed) {
        QMessageBox::warning(this, QStringLiteral("Invalid PGN"),
            QStringLiteral("%1\nAt character %2.")
                .arg(QString::fromStdString(parsed.error))
                .arg(parsed.errorOffset));
        return false;
    }

    gameRecord_ = std::move(parsed.record);
    const int variantIndex = variantBox_->findData(
        static_cast<int>(gameRecord_->variant()));
    if (variantIndex >= 0) {
        const QSignalBlocker blocker(variantBox_);
        variantBox_->setCurrentIndex(variantIndex);
    }
    chess960IndexInput_->setEnabled(
        gameRecord_->variant() == chess::Variant::Chess960);

    chess::Position start;
    if (!start.loadFen(gameRecord_->root().fen, gameRecord_->variant())) {
        QMessageBox::warning(this, QStringLiteral("Invalid PGN"),
                             QStringLiteral("The imported starting position is invalid."));
        return false;
    }
    positionHistory_.clear();
    moveHistory_.clear();
    sanHistory_.clear();
    historyNodes_.clear();
    positionHistory_.push_back(start);
    historyNodes_.push_back(const_cast<games::GameNode*>(&gameRecord_->root()));

    chess::Position cursor = start;
    for (const auto* node : gameRecord_->mainline()) {
        if (!cursor.playUci(node->uciMove)) {
            QMessageBox::warning(this, QStringLiteral("Invalid PGN"),
                QStringLiteral("A stored mainline move could not be replayed."));
            return false;
        }
        moveHistory_.push_back(node->uciMove);
        sanHistory_.push_back(node->sanMove);
        positionHistory_.push_back(cursor);
        historyNodes_.push_back(const_cast<games::GameNode*>(node));
    }

    historyIndex_ = static_cast<int>(positionHistory_.size()) - 1;
    gameRecord_->setCurrent(historyNodes_.back());
    position_ = positionHistory_.back();
    lastMoveUci_ = moveHistory_.empty() ? std::string() : moveHistory_.back();
    selectedSquare_ = -1;
    boardWidget_->setSelectedSquare(-1, -1);
    boardWidget_->setLegalMoveSquares({});
    renderBoard(position_.fen());
    boardWidget_->setLastMoveSquares(QPoint(-1, -1), QPoint(-1, -1));
    if (lastMoveUci_.size() >= 4) {
        const auto fileOf = [](char value) { return static_cast<int>(value - 'a'); };
        const auto rankOf = [](char value) { return 8 - static_cast<int>(value - '0'); };
        boardWidget_->setLastMoveSquares(
            QPoint(fileOf(lastMoveUci_[0]), rankOf(lastMoveUci_[1])),
            QPoint(fileOf(lastMoveUci_[2]), rankOf(lastMoveUci_[3])));
    }
    fenInput_->setText(QString::fromStdString(position_.fen()));
    refreshHistoryControls();
    evaluationLabel_->setText(QStringLiteral("—"));
    depthLabel_->setText(QStringLiteral("—"));
    nodesValueLabel_->setText(QStringLiteral("—"));
    npsValueLabel_->setText(QStringLiteral("—"));
    linesTable_->setRowCount(0);
    analysisLines_.clear();
    statusLabel_->setText(QStringLiteral("PGN imported. Variations and annotations are retained in the game record."));
    if (engine_ && engine_->isRunning())
        requestSearch();
    return true;
}

void AnalysisSessionWidget::exportPgn()
{
    if (!gameRecord_) {
        QMessageBox::information(this, QStringLiteral("Export PGN"),
                                 QStringLiteral("There is no game record to export."));
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Export PGN"), QStringLiteral("game.pgn"),
        QStringLiteral("PGN files (*.pgn);;All files (*)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("Export PGN"),
                             QStringLiteral("Could not write to the selected file."));
        return;
    }
    const auto pgn = games::PgnCodec::write(*gameRecord_);
    if (file.write(pgn.data(), static_cast<qint64>(pgn.size()))
        != static_cast<qint64>(pgn.size())) {
        QMessageBox::warning(this, QStringLiteral("Export PGN"),
                             QStringLiteral("The PGN file could not be written completely."));
        return;
    }
    statusLabel_->setText(QStringLiteral("PGN exported."));
}

void AnalysisSessionWidget::toggleAnalysis()
{
    if (searchState_ == SearchState::Searching || searchState_ == SearchState::Starting) {
        desiredSearching_ = false;
        paused_ = true;
        if (searchState_ == SearchState::Searching) {
            searchState_ = SearchState::Stopping;
            engine_->stopSearch();
        }
        pauseResumeButton_->setText(QStringLiteral("Resume"));
        statusLabel_->setText(QStringLiteral("Pausing analysis…"));
        return;
    }
    resumeAnalysis();
}

void AnalysisSessionWidget::resumeAnalysis()
{
    desiredSearching_ = true;
    paused_ = false;
    if (!engine_ || !engine_->isRunning()) {
        startAnalysis();
        return;
    }
    if (searchState_ == SearchState::Stopping) {
        restartAfterStop_ = true;
        statusLabel_->setText(QStringLiteral("Waiting for the previous search to stop…"));
        return;
    }
    if (searchState_ == SearchState::Starting) return;
    requestSearch();
}

void AnalysisSessionWidget::requestSearch()
{
    if (!engine_ || !engine_->isRunning() || !engine_->isUciReady()) return;
    if (searchState_ == SearchState::Searching) {
        searchState_ = SearchState::Stopping;
        restartAfterStop_ = true;
        engine_->stopSearch();
        statusLabel_->setText(QStringLiteral("Updating analysis position…"));
        return;
    }
    if (searchState_ == SearchState::Stopping) {
        restartAfterStop_ = true;
        return;
    }
    beginSearch();
}

void AnalysisSessionWidget::beginSearch()
{
    if (!engine_ || !engine_->isRunning() || !engine_->isUciReady() || !desiredSearching_) {
        searchState_ = desiredSearching_ ? SearchState::Starting : SearchState::Paused;
        return;
    }
    engine_->setOption("MultiPV", std::to_string(multiPvInput_->value()));
    if (position_.variant() == chess::Variant::Chess960 && !engineSupportsChess960_) {
        statusLabel_->setText(QStringLiteral("This engine does not support Chess960 (UCI_Chess960)."));
        desiredSearching_ = false;
        searchState_ = SearchState::Paused;
        pauseResumeButton_->setText(QStringLiteral("▶  Resume"));
        setBusy(false);
        return;
    }
    if (engineSupportsChess960_)
        engine_->setOption("UCI_Chess960",
            position_.variant() == chess::Variant::Chess960 ? "true" : "false");
    engine_->setPositionFen(position_.fen());
    uci::GoLimits limits;
    limits.infinite = true;
    searchState_ = SearchState::Searching;
    restartAfterStop_ = false;
    engine_->go(limits);
    setBusy(true);
    pauseResumeButton_->setText(QStringLiteral("Pause"));
    statusLabel_->setText(QStringLiteral("Analysis running…"));
}

void AnalysisSessionWidget::handleSearchStopped()
{
    if (restartAfterStop_ && desiredSearching_) {
        restartAfterStop_ = false;
        beginSearch();
        return;
    }
    searchState_ = desiredSearching_ ? SearchState::Idle : SearchState::Paused;
    if (desiredSearching_) beginSearch();
    else {
        statusLabel_->setText(QStringLiteral("Analysis paused."));
        pauseResumeButton_->setText(QStringLiteral("▶  Resume"));
        setBusy(false);
    }
}

void AnalysisSessionWidget::startAnalysis()
{
    const auto* selected=registry_ ? registry_->find(engineBox_->currentData().toString()) : nullptr;
    if(!selected || !QFileInfo(selected->program).isFile()) {
        QMessageBox::warning(this,QStringLiteral("Engine required"),
            QStringLiteral("Import a valid UCI engine in the Engines section and select it here."));
        return;
    }
    const auto profile=*selected;
    engineError_.clear();

    if (replacingEngine_) {
        return;
    }
    if (engine_ && engine_->isRunning()) {
        auto* previousEngine = engine_;
        replacingEngine_ = true;
        engine_ = nullptr;
        disconnect(previousEngine, nullptr, this, nullptr);
        connect(previousEngine, &uci::EngineProcess::shutdownCompleted, this,
                [this, previousEngine] {
                    previousEngine->deleteLater();
                    replacingEngine_ = false;
                    startAnalysis();
                });
        statusLabel_->setText(QStringLiteral("Closing the previous engine…"));
        previousEngine->shutdown();
        return;
    }

    // The board position is authoritative. FEN edits must be committed with
    // Load position so move history and the displayed position cannot diverge.
    paused_ = false;
    desiredSearching_ = true;
    searchState_ = SearchState::Starting;
    restartAfterStop_ = false;
    analysisLines_.clear();
    linesTable_->setRowCount(0);
    if (engine_) {
        // Detach the old process before scheduling deletion so its eventual
        // finished signal cannot mutate the newly selected engine's state.
        disconnect(engine_, nullptr, this, nullptr);
        engine_->quit();
        engine_->deleteLater();
        engine_ = nullptr;
    }
    engine_ = new uci::EngineProcess(this);
    engineSupportsChess960_ = false;
    waitingForReady_ = true;
    connect(engine_, &uci::EngineProcess::engineNameReceived, this,
            [this](const QString& name) { engineName_->setText(name); });
    connect(engine_, &uci::EngineProcess::uciHandshakeCompleted, this, [this, profile] {
        for (auto it = profile.configuredOptions.cbegin();
             it != profile.configuredOptions.cend(); ++it) {
            engine_->setOption(it.key().toStdString(), it.value().toStdString());
        }
        engine_->setOption("MultiPV", std::to_string(multiPvInput_->value()));
        if (engineSupportsChess960_)
            engine_->setOption("UCI_Chess960",
                position_.variant() == chess::Variant::Chess960 ? "true" : "false");
        engine_->requestReady();
    });
    connect(engine_, &uci::EngineProcess::readyForCommand, this, [this] {
        if (!waitingForReady_ || !engine_) return;
        waitingForReady_ = false;
        searchState_ = SearchState::Idle;
        if (desiredSearching_) beginSearch();
        else {
            searchState_ = SearchState::Paused;
            pauseResumeButton_->setText(QStringLiteral("▶  Resume"));
            statusLabel_->setText(QStringLiteral("Analysis paused."));
        }
    });
    connect(engine_, &uci::EngineProcess::optionDiscovered, this,
            [this](const uci::EngineOption& option) {
                if (QString::fromStdString(option.name).compare(
                        QStringLiteral("UCI_Chess960"), Qt::CaseInsensitive) == 0)
                    engineSupportsChess960_ = true;
            });
    connect(engine_, &uci::EngineProcess::infoReceived,
            this, &AnalysisSessionWidget::showInfo);
    connect(engine_, &uci::EngineProcess::bestMoveReceived, this,
            [this](const uci::BestMove& best) {
                if (searchState_ == SearchState::Stopping || restartAfterStop_) {
                    handleSearchStopped();
                    return;
                }
                searchState_ = SearchState::Idle;
                desiredSearching_ = false;
                statusLabel_->setText(QStringLiteral("Search finished. Best move: %1")
                                      .arg(QString::fromStdString(best.move)));
                pauseResumeButton_->setText(QStringLiteral("Start analysis"));
                setBusy(false);
            });
    connect(engine_, &uci::EngineProcess::engineErrorOccurred,
            this, &AnalysisSessionWidget::showError);
    connect(engine_, &uci::EngineProcess::processFinished, this,
            [this](int, QProcess::ExitStatus) {
                if (engine_) {
                    searchState_ = SearchState::Idle;
                    desiredSearching_ = false;
                    setBusy(false);
                    engineError_ = "Engine process exited.";
                    engineName_->setText(QStringLiteral("Engine error"));
                    statusLabel_->setText(QStringLiteral("Engine error: ") + QString::fromStdString(engineError_));
                    pauseResumeButton_->setText(QStringLiteral("Start analysis"));
                }
            });

    boardWidget_->setInteractive(true);
    engineName_->setText(QStringLiteral("Starting %1…").arg(profile.name));
    pauseResumeButton_->setText(QStringLiteral("Starting…"));
    evaluationLabel_->setText(QStringLiteral("—"));
    depthLabel_->setText(QStringLiteral("—"));
    nodesValueLabel_->setText(QStringLiteral("—"));
    npsValueLabel_->setText(QStringLiteral("—"));
    linesTable_->setRowCount(0);
    statusLabel_->setText(QStringLiteral("Launching engine and negotiating UCI…"));
    setBusy(true);
    engine_->start(profile.program,profile.arguments);
}

void AnalysisSessionWidget::setBusy(bool busy)
{
    // Searching does not lock the analysis workspace. Users can change the
    // position or navigate history while the engine is running.
    boardWidget_->setInteractive(true);
    moveList_->setEnabled(true);
    previousMoveButton_->setEnabled(historyIndex_ > 0);
    nextMoveButton_->setEnabled(historyIndex_ + 1 < static_cast<int>(positionHistory_.size()));
    pauseResumeButton_->setEnabled(true);
    if (busy && !paused_) pauseResumeButton_->setText(QStringLiteral("Ⅱ  Pause"));
    engineBox_->setEnabled(true);
    fenInput_->setEnabled(true);
    loadPositionButton_->setEnabled(true);
    multiPvInput_->setEnabled(true);
}

void AnalysisSessionWidget::showInfo(const uci::EngineInfo& info)
{
    const int lineNumber = info.multiPv.value_or(1);
    analysisLines_[lineNumber] = info;
    if (lineNumber == 1) {
        if (info.score) {
            auto scoreInfo = info;
            if (!position_.whiteToMove()) scoreInfo.score->value = -scoreInfo.score->value;
            evaluationLabel_->setText(analysisScore(scoreInfo));
        }
        if (info.depth) depthLabel_->setText(QString::number(*info.depth));
        if (info.nodes) nodesValueLabel_->setText(QString::number(*info.nodes));
        if (info.nodesPerSecond) npsValueLabel_->setText(QString::number(*info.nodesPerSecond));
    }

    // UCI engines report PV moves in coordinate notation (e2e4). Convert
    // each move against a copy of the root position so SAN disambiguation,
    // captures, checks, castling and promotions are all handled correctly.
    chess::Position pvPosition = position_;
    const auto fenFields = QString::fromStdString(pvPosition.fen()).split(QLatin1Char(' '));
    int moveNumber = fenFields.size() > 5 ? fenFields[5].toInt() : 1;
    bool firstPvMove = true;
    QStringList moves;
    for (const auto& uciMove : info.principalVariation) {
        const bool whiteToMove = pvPosition.whiteToMove();
        const std::string san = pvPosition.sanUci(uciMove);
        if (san.empty() || !pvPosition.playUci(uciMove)) break;

        QString token;
        if (whiteToMove) {
            token = QStringLiteral("%1. %2").arg(moveNumber).arg(QString::fromStdString(san));
        } else if (firstPvMove) {
            token = QStringLiteral("%1... %2").arg(moveNumber).arg(QString::fromStdString(san));
        } else {
            token = QString::fromStdString(san);
        }
        moves.push_back(token);
        if (!whiteToMove) ++moveNumber;
        firstPvMove = false;
    }
    if (!moves.isEmpty()) {
        const int row = lineNumber - 1;
        while (linesTable_->rowCount() <= row) linesTable_->insertRow(linesTable_->rowCount());
        auto setCell = [this,row](int column,const QString& value) {
            auto* item = linesTable_->item(row,column);
            if (!item) { item = new QTableWidgetItem; linesTable_->setItem(row,column,item); }
            item->setText(value);
        };
        QString lineScore = QStringLiteral("—");
        if (info.score) {
            auto scoreInfo = info;
            if (!position_.whiteToMove()) scoreInfo.score->value = -scoreInfo.score->value;
            lineScore = analysisScore(scoreInfo);
        }
        setCell(0,QString::number(lineNumber));
        setCell(1,lineScore);
        setCell(2,info.depth ? QString::number(*info.depth) : QStringLiteral("—"));
        setCell(3,moves.mid(0,24).join(QLatin1Char(' ')));
        linesTable_->setRowHeight(row,34);
    }
}

void AnalysisSessionWidget::showError(const QString& message)
{
    desiredSearching_ = false;
    restartAfterStop_ = false;
    searchState_ = SearchState::Idle;
    engineError_ = message.toStdString();
    statusLabel_->setText(QStringLiteral("Engine error: ") + message);
    pauseResumeButton_->setText(QStringLiteral("Start analysis"));
    setBusy(false);
}

void AnalysisSessionWidget::renderBoard(const std::string& fen)
{
    if (boardWidget_) {
        boardWidget_->setFen(fen);
        const auto checked = position_.checkSquare();
        boardWidget_->setCheckSquare(checked ? checked->first : -1,
                                     checked ? checked->second : -1);
    }
}

void AnalysisSessionWidget::handleBoardSquareClicked(int file, int rank)
{
    const int square = rank * 8 + file;
    if (selectedSquare_ < 0) {
        selectedSquare_ = square;
        boardWidget_->setSelectedSquare(file, rank);
        refreshLegalMoveHints();
        return;
    }
    const auto legalMoves = position_.legalMovesUci();
    const QString targetPrefix = QStringLiteral("%1%2")
        .arg(QStringLiteral("abcdefgh").at(file)).arg(8 - rank);
    const bool targetOwnPiece = std::any_of(legalMoves.begin(), legalMoves.end(),
        [&targetPrefix](const std::string& move) {
            return QString::fromStdString(move).startsWith(targetPrefix);
        });
    if (targetOwnPiece) {
        selectedSquare_ = square;
        boardWidget_->setSelectedSquare(file, rank);
        refreshLegalMoveHints();
        return;
    }
    const int fromFile = selectedSquare_ % 8;
    const int fromRank = selectedSquare_ / 8;
    selectedSquare_ = -1;
    boardWidget_->setSelectedSquare(-1, -1);
    boardWidget_->setLegalMoveSquares({});
    handleBoardMoveRequested(fromFile, fromRank, file, rank);

}

void AnalysisSessionWidget::handleBoardMoveRequested(int fromFile, int fromRank, int toFile, int toRank)
{
    const QString files = QStringLiteral("abcdefgh");
    const QString prefix = QStringLiteral("%1%2%3%4")
        .arg(files.at(fromFile)).arg(8 - fromRank).arg(files.at(toFile)).arg(8 - toRank);
    std::vector<std::string> candidates;
    for (const auto& move : position_.legalMovesUci())
        if (QString::fromStdString(move).startsWith(prefix)) candidates.push_back(move);
    if (candidates.empty()) {
        const QString targetPrefix = QStringLiteral("%1%2")
            .arg(files.at(toFile)).arg(8 - toRank);
        const auto availableMoves = position_.legalMovesUci();
        const bool targetOwnPiece = std::any_of(availableMoves.begin(),
            availableMoves.end(), [&targetPrefix](const std::string& move) {
                return QString::fromStdString(move).startsWith(targetPrefix);
            });
        if (targetOwnPiece) {
            selectedSquare_ = toRank * 8 + toFile;
            boardWidget_->setSelectedSquare(toFile, toRank);
            refreshLegalMoveHints();
            return;
        }
        selectedSquare_ = -1;
        boardWidget_->setSelectedSquare(-1, -1);
        boardWidget_->setLegalMoveSquares({});
        return;
    }
    std::string chosen = candidates.front();
    if (candidates.size() > 1 && candidates.front().size() == 5) {
        QStringList choices{QStringLiteral("Queen"), QStringLiteral("Rook"),
                            QStringLiteral("Bishop"), QStringLiteral("Knight")};
        bool accepted = false;
        const QString choice = QInputDialog::getItem(this, QStringLiteral("Promote pawn"),
            QStringLiteral("Choose a promotion piece:"), choices, 0, false, &accepted);
        if (!accepted) return;
        const QChar suffix = choice == QStringLiteral("Rook") ? QLatin1Char('r')
            : choice == QStringLiteral("Bishop") ? QLatin1Char('b')
            : choice == QStringLiteral("Knight") ? QLatin1Char('n') : QLatin1Char('q');
        for (const auto& move : candidates)
            if (move.back() == suffix.toLatin1()) chosen = move;
    }
    const std::string san = position_.sanUci(chosen);
    if (san.empty()) return;
    chess::Position nextPosition = position_;
    if (!nextPosition.playUci(chosen)) return;
    if (historyIndex_ + 1 < static_cast<int>(positionHistory_.size())) {
        positionHistory_.resize(static_cast<std::size_t>(historyIndex_ + 1));
        moveHistory_.resize(static_cast<std::size_t>(historyIndex_));
        sanHistory_.resize(static_cast<std::size_t>(historyIndex_));
        historyNodes_.resize(static_cast<std::size_t>(historyIndex_ + 1));
    }
    if (!gameRecord_)
        gameRecord_ = std::make_unique<games::GameRecord>(
            position_.variant(), positionHistory_.front().fen());
    if (historyNodes_.empty())
        historyNodes_.push_back(gameRecord_->current());
    auto* parentNode = historyNodes_[static_cast<std::size_t>(historyIndex_)];
    auto* addedNode = gameRecord_->addMove(
        chosen, san, nextPosition.fen(), parentNode, true);
    if (!addedNode) {
        for (const auto& child : parentNode->children) {
            if (child->uciMove == chosen) {
                addedNode = child.get();
                gameRecord_->setMainlineChild(parentNode, addedNode);
                gameRecord_->setCurrent(addedNode);
                break;
            }
        }
    }
    if (!addedNode) {
        QMessageBox::warning(this, QStringLiteral("Game record"),
                             QStringLiteral("The move could not be stored in the game record."));
        return;
    }
    historyNodes_.push_back(addedNode);
    gameRecord_->setCurrent(addedNode);
    gameRecord_->setResult("*");
    position_ = std::move(nextPosition);
    moveHistory_.push_back(chosen);
    sanHistory_.push_back(san);
    positionHistory_.push_back(position_);
    historyIndex_ = static_cast<int>(positionHistory_.size()) - 1;
    refreshHistoryControls();
    lastMoveUci_ = chosen;
    const auto fen = position_.fen();
    selectedSquare_ = -1;
    boardWidget_->setSelectedSquare(-1, -1);
    boardWidget_->setLegalMoveSquares({});
    renderBoard(fen);
    if (lastMoveUci_.size() >= 4) {
        const auto fileOf = [](char value) { return static_cast<int>(value - 'a'); };
        const auto rankOf = [](char value) { return 8 - static_cast<int>(value - '0'); };
        boardWidget_->setLastMoveSquares(
            QPoint(fileOf(lastMoveUci_[0]), rankOf(lastMoveUci_[1])),
            QPoint(fileOf(lastMoveUci_[2]), rankOf(lastMoveUci_[3])));
    }
    fenInput_->setText(QString::fromStdString(fen));
    evaluationLabel_->setText(QStringLiteral("—"));
    depthLabel_->setText(QStringLiteral("—"));
    nodesValueLabel_->setText(QStringLiteral("—"));
    npsValueLabel_->setText(QStringLiteral("—"));
    linesTable_->setRowCount(0);
    analysisLines_.clear();
    statusLabel_->setText(QStringLiteral("Position updated. Refreshing analysis…"));
    if (engine_ && engine_->isRunning()) requestSearch();
}

void AnalysisSessionWidget::navigateHistory(int index)
{
    if (index < 0 || index >= static_cast<int>(positionHistory_.size())) return;
    historyIndex_ = index;
    position_ = positionHistory_[static_cast<std::size_t>(index)];
    if (gameRecord_ && static_cast<std::size_t>(index) < historyNodes_.size())
        gameRecord_->setCurrent(historyNodes_[static_cast<std::size_t>(index)]);
    lastMoveUci_ = index > 0 ? moveHistory_[static_cast<std::size_t>(index - 1)] : std::string();
    selectedSquare_ = -1;
    boardWidget_->setSelectedSquare(-1, -1);
    boardWidget_->setLegalMoveSquares({});
    renderBoard(position_.fen());
    if (lastMoveUci_.size() >= 4) {
        const auto fileOf = [](char value) { return static_cast<int>(value - 'a'); };
        const auto rankOf = [](char value) { return 8 - static_cast<int>(value - '0'); };
        boardWidget_->setLastMoveSquares(QPoint(fileOf(lastMoveUci_[0]), rankOf(lastMoveUci_[1])),
                                         QPoint(fileOf(lastMoveUci_[2]), rankOf(lastMoveUci_[3])));
    } else boardWidget_->setLastMoveSquares(QPoint(-1, -1), QPoint(-1, -1));
    fenInput_->setText(QString::fromStdString(position_.fen()));
    evaluationLabel_->setText(QStringLiteral("—"));
    depthLabel_->setText(QStringLiteral("—"));
    nodesValueLabel_->setText(QStringLiteral("—"));
    npsValueLabel_->setText(QStringLiteral("—"));
    linesTable_->setRowCount(0);
    analysisLines_.clear();
    statusLabel_->setText(QStringLiteral("Viewing history position %1 of %2.").arg(index).arg(positionHistory_.size() - 1));
    if (engine_ && engine_->isRunning()) requestSearch();
    refreshHistoryControls();
}

void AnalysisSessionWidget::refreshHistoryControls()
{
    if (!moveList_) return;
    QString scoreSheet = QStringLiteral(
        "<html><head><style>"
        "body{font-family:'Segoe UI';font-size:10pt;color:#E8E6E1;margin:0;}"
        "table{border-collapse:collapse;width:100%;}"
        "td{padding:5px 7px;border-bottom:1px solid #2E3238;}"
        "td.number{width:34px;color:#7C7972;font-size:9pt;}"
        "td.move{width:50%;}"
        "a{color:#D8D5CE;text-decoration:none;font-weight:600;}"
        "a:hover{color:#E5BD79;text-decoration:underline;}"
        "a.current{color:#F3D69F;background:#493A25;padding:3px 6px;border-radius:4px;font-weight:700;}"
        "</style></head><body><table>");
    for (std::size_t i = 0; i < moveHistory_.size(); i += 2) {
        const int moveNumber = static_cast<int>(i / 2) + 1;
        const int whitePly = static_cast<int>(i) + 1;
        const QString whiteSan = QString::fromStdString(sanHistory_[i]).toHtmlEscaped();
        const QString whiteClass = historyIndex_ == whitePly
            ? QStringLiteral("current") : QString();
        scoreSheet += QStringLiteral(
            "<tr><td class='number'>%1.</td><td class='move'>"
            "<a name='ply_%2'></a><a class='%3' href='ply:%2'>%4</a></td>")
            .arg(moveNumber).arg(whitePly).arg(whiteClass, whiteSan);

        if (i + 1 < moveHistory_.size()) {
            const int blackPly = static_cast<int>(i) + 2;
            const QString blackSan = QString::fromStdString(sanHistory_[i + 1]).toHtmlEscaped();
            const QString blackClass = historyIndex_ == blackPly
                ? QStringLiteral("current") : QString();
            scoreSheet += QStringLiteral(
                "<td class='move'><a name='ply_%1'></a>"
                "<a class='%2' href='ply:%1'>%3</a></td>")
                .arg(blackPly).arg(blackClass, blackSan);
        } else {
            scoreSheet += QStringLiteral("<td class='move'></td>");
        }
        scoreSheet += QStringLiteral("</tr>");
    }
    scoreSheet += QStringLiteral("</table></body></html>");
    moveList_->setHtml(scoreSheet);
    if (historyIndex_ > 0)
        moveList_->scrollToAnchor(QStringLiteral("ply_%1").arg(historyIndex_));
    previousMoveButton_->setEnabled(historyIndex_ > 0);
    nextMoveButton_->setEnabled(historyIndex_ + 1 < static_cast<int>(positionHistory_.size()));
    historyLabel_->setText(historyIndex_ == 0 ? QStringLiteral("Start")
        : QStringLiteral("%1 / %2").arg(historyIndex_).arg(moveHistory_.size()));
    refreshContinuationChoices();
}

void AnalysisSessionWidget::refreshContinuationChoices()
{
    if (!continuationBox_)
        return;

    const QSignalBlocker blocker(continuationBox_);
    continuationBox_->clear();
    if (!gameRecord_ || historyIndex_ < 0
        || static_cast<std::size_t>(historyIndex_) >= historyNodes_.size()) {
        continuationBox_->addItem(QStringLiteral("No game record"));
        continuationBox_->setEnabled(false);
        return;
    }

    const auto* node = historyNodes_[static_cast<std::size_t>(historyIndex_)];
    if (!node || node->children.empty()) {
        continuationBox_->addItem(QStringLiteral("No alternatives here"));
        continuationBox_->setEnabled(false);
        return;
    }

    continuationBox_->setEnabled(true);
    int selectedIndex = 0;
    for (std::size_t i = 0; i < node->children.size(); ++i) {
        const auto* child = node->children[i].get();
        const bool isMainline = child == node->mainlineChild;
        const QString prefix = isMainline
            ? QStringLiteral("Main line · ")
            : QStringLiteral("Variation · ");
        continuationBox_->addItem(
            prefix + QString::fromStdString(child->sanMove),
            static_cast<int>(i));
        if (isMainline)
            selectedIndex = static_cast<int>(i);
    }
    continuationBox_->setCurrentIndex(selectedIndex);
}

void AnalysisSessionWidget::selectContinuation(int childIndex)
{
    if (!gameRecord_ || childIndex < 0 || historyIndex_ < 0
        || static_cast<std::size_t>(historyIndex_) >= historyNodes_.size())
        return;

    auto* branchPoint = historyNodes_[static_cast<std::size_t>(historyIndex_)];
    if (!branchPoint || static_cast<std::size_t>(childIndex) >= branchPoint->children.size())
        return;

    auto* selected = branchPoint->children[static_cast<std::size_t>(childIndex)].get();
    if (!gameRecord_->setMainlineChild(branchPoint, selected))
        return;

    chess::Position rebuilt;
    if (!rebuilt.loadFen(gameRecord_->root().fen, gameRecord_->variant()))
        return;

    positionHistory_.clear();
    moveHistory_.clear();
    sanHistory_.clear();
    historyNodes_.clear();
    positionHistory_.push_back(rebuilt);
    historyNodes_.push_back(const_cast<games::GameNode*>(&gameRecord_->root()));

    int selectedPly = 0;
    for (const auto* move : gameRecord_->mainline()) {
        if (!rebuilt.playUci(move->uciMove)) {
            statusLabel_->setText(QStringLiteral("Could not replay the selected variation."));
            return;
        }
        moveHistory_.push_back(move->uciMove);
        sanHistory_.push_back(move->sanMove);
        positionHistory_.push_back(rebuilt);
        historyNodes_.push_back(const_cast<games::GameNode*>(move));
        ++selectedPly;
        if (move == selected)
            selectedPly = static_cast<int>(moveHistory_.size());
    }

    historyIndex_ = selectedPly;
    if (historyIndex_ >= static_cast<int>(positionHistory_.size()))
        historyIndex_ = static_cast<int>(positionHistory_.size()) - 1;
    gameRecord_->setCurrent(historyNodes_[static_cast<std::size_t>(historyIndex_)]);
    position_ = positionHistory_[static_cast<std::size_t>(historyIndex_)];
    lastMoveUci_ = historyIndex_ > 0
        ? moveHistory_[static_cast<std::size_t>(historyIndex_ - 1)]
        : std::string();

    selectedSquare_ = -1;
    boardWidget_->setSelectedSquare(-1, -1);
    boardWidget_->setLegalMoveSquares({});
    renderBoard(position_.fen());
    boardWidget_->setLastMoveSquares(QPoint(-1, -1), QPoint(-1, -1));
    if (lastMoveUci_.size() >= 4) {
        const auto fileOf = [](char value) { return static_cast<int>(value - 'a'); };
        const auto rankOf = [](char value) { return 8 - static_cast<int>(value - '0'); };
        boardWidget_->setLastMoveSquares(
            QPoint(fileOf(lastMoveUci_[0]), rankOf(lastMoveUci_[1])),
            QPoint(fileOf(lastMoveUci_[2]), rankOf(lastMoveUci_[3])));
    }
    fenInput_->setText(QString::fromStdString(position_.fen()));
    evaluationLabel_->setText(QStringLiteral("—"));
    depthLabel_->setText(QStringLiteral("—"));
    nodesValueLabel_->setText(QStringLiteral("—"));
    npsValueLabel_->setText(QStringLiteral("—"));
    linesTable_->setRowCount(0);
    analysisLines_.clear();
    statusLabel_->setText(QStringLiteral("Variation selected. Exploring this continuation."));
    refreshHistoryControls();
    if (engine_ && engine_->isRunning())
        requestSearch();
}

void AnalysisSessionWidget::refreshLegalMoveHints()
{
    QVector<QPoint> destinations;
    if (selectedSquare_ >= 0) {
        const int fromFile = selectedSquare_ % 8;
        const int fromRank = selectedSquare_ / 8;
        const QString files = QStringLiteral("abcdefgh");
        const QString prefix = QStringLiteral("%1%2")
            .arg(files.at(fromFile)).arg(8 - fromRank);
        for (const auto& move : position_.legalMovesUci()) {
            const QString uciMove = QString::fromStdString(move);
            if (uciMove.size() < 4 || uciMove.left(2) != prefix) continue;
            const int file = files.indexOf(uciMove.at(2));
            const int rank = 8 - uciMove.at(3).digitValue();
            const QPoint destination(file, rank);
            if (!destinations.contains(destination)) destinations.push_back(destination);
        }
    }
    if (destinations.isEmpty()) {
        selectedSquare_ = -1;
        boardWidget_->setSelectedSquare(-1, -1);
    }
    boardWidget_->setLegalMoveSquares(destinations);
}

} // namespace chesslab::ui
