#include "chesslab/ui/analysis_session_widget.hpp"
#include "chesslab/ui/chess_board_widget.hpp"

#include <QFileDialog>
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
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSizePolicy>
#include <QSpinBox>
#include <QSvgRenderer>
#include <QHash>
#include <QVBoxLayout>

#include <algorithm>
#include <iterator>

namespace chesslab::ui {
namespace {

class AnalysisBoardHost final : public QWidget
{
public:
    explicit AnalysisBoardHost(QWidget* parent = nullptr)
        : QWidget(parent), surface_(new QWidget(this))
    {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setMinimumSize(0, 0);
    }

    QWidget* surface() const { return surface_; }
    void setFenCard(QWidget* card) { fenCard_ = card; }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);
        const QSize area = event->size();
        constexpr int fenHeight = 52;
        constexpr int gap = 8;
        const int side = std::min(area.width(), std::max(0, area.height() - fenHeight - gap));
        const int x = (area.width() - side) / 2;
        surface_->setGeometry(x, 0, side, side);
        if (fenCard_) fenCard_->setGeometry(x, side + gap, side, fenHeight);
    }

private:
    QWidget* surface_;
    QWidget* fenCard_ = nullptr;
};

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

AnalysisSessionWidget::AnalysisSessionWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(900, 620);
    setAutoFillBackground(true);
    setStyleSheet(QStringLiteral(R"(
        QWidget { background:#0f141b; color:#e6eaf0; font-family:"Segoe UI"; font-size:9pt; }
        QLabel { background:transparent; border:0; }
        QFrame#analysisCard { background:#1a212c; border:1px solid #2a3340; border-radius:8px; }
        QLabel { color:#e6eaf0; }
        QLineEdit:disabled { color:#9aa4b2; }
        QSpinBox::up-button,QSpinBox::down-button { width:0; height:0; border:0; }
        QLineEdit,QSpinBox { background:#0f141b; color:#e6eaf0; border:1px solid #394454;
            border-radius:6px; padding:5px 12px; min-height:24px; }
        QLineEdit:focus,QSpinBox:focus { border:1px solid #3da35d; }
        QLineEdit::placeholder { color:#7d8590; }
        QSpinBox { padding-left:10px; padding-right:4px; }
        QSpinBox::up-button,QSpinBox::down-button { width:0; height:0; border:0; }

        QComboBox { background:#0f141b; color:#e6eaf0; border:1px solid #394454; border-radius:6px; padding:5px 12px; min-height:24px; }
        QComboBox::drop-down { width:0; border:0; }
        QComboBox QAbstractItemView { background:#1a212c; color:#e6eaf0; selection-background-color:#315b42; }
        QPushButton { background:#202a36; color:#e6eaf0; border:1px solid #394454;
            border-radius:6px; padding:5px 12px; min-height:24px; font-weight:600; }
        QPushButton:hover { background:#2a3645; }
        QPushButton#analyseButton { background:#238636; border-color:#2ea043; color:white; }
        QPushButton#analyseButton:hover { background:#2ea043; }
        QPushButton#stopButton { background:#241a1d; color:#ffb4b4; border:1px solid #a33b46; }
        QPushButton:disabled { color:#697586; background:#171d26; border-color:#2a3340; }
        QScrollBar:vertical { background:transparent; width:8px; margin:2px 0; }
        QScrollBar::handle:vertical { background:#465364; border-radius:4px; min-height:24px; }
        QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical { height:0; }
    )"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);
    auto* content = new QHBoxLayout;
    content->setSpacing(16);
    root->addLayout(content,1);

    auto* boardColumn = new QWidget(this);
    boardColumn->setMinimumWidth(480);
    auto* boardLayoutColumn = new QVBoxLayout(boardColumn);
    boardLayoutColumn->setContentsMargins(0,0,0,0);
    boardLayoutColumn->setSpacing(8);

    auto* boardHost = new AnalysisBoardHost(boardColumn);
    boardWidget_ = new ChessBoardWidget(boardHost->surface());
    auto* boardSurfaceLayout = new QVBoxLayout(boardHost->surface());
    boardSurfaceLayout->setContentsMargins(0,0,0,0);
    boardSurfaceLayout->addWidget(boardWidget_);
    boardLayoutColumn->addWidget(boardHost,1);

    auto* fenCard=new QFrame(boardHost);
    boardHost->setFenCard(fenCard);
    fenCard->setFixedHeight(52);
    fenCard->setObjectName(QStringLiteral("analysisCard"));
    auto* fenRow=new QHBoxLayout(fenCard);
    fenRow->setContentsMargins(12,8,12,8);
    fenRow->setSpacing(8);
    auto* fenLabel=new QLabel(QStringLiteral("FEN"),fenCard);
    fenLabel->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;font-weight:400;"));
    fenLabel->setFixedWidth(34);
    fenInput_=new QLineEdit(fenCard);
    fenInput_->setText(QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    fenInput_->setFixedHeight(36);
    loadPositionButton_=new QPushButton(QStringLiteral("Load position"),fenCard);
    loadPositionButton_->setFixedSize(132,36);
    fenRow->addWidget(fenLabel); fenRow->addWidget(fenInput_,1); fenRow->addWidget(loadPositionButton_);
    content->addWidget(boardColumn,3);

    auto* side=new QWidget(this);
    side->setMinimumWidth(560);
    side->setMaximumWidth(600);
    auto* sideLayout=new QVBoxLayout(side);
    sideLayout->setContentsMargins(0,0,0,0);
    sideLayout->setSpacing(12);

    auto* engineCard=new QFrame(side);
    engineCard->setObjectName(QStringLiteral("analysisCard"));
    auto* engineLayout=new QVBoxLayout(engineCard);
    engineLayout->setContentsMargins(14,12,14,12);
    engineLayout->setSpacing(9);
    auto* engineTitle=new QLabel(QStringLiteral("Analysis engine"),engineCard);
    engineTitle->setStyleSheet(QStringLiteral("font-size:10pt;font-weight:650;color:#e6eaf0;"));
    engineLayout->addWidget(engineTitle);
    auto* pathRow=new QHBoxLayout;
    enginePath_=new QLineEdit(engineCard);
    enginePath_->setPlaceholderText(QStringLiteral("Choose a UCI engine executable…"));
    enginePath_->setFixedHeight(36);
    auto* browse=new QPushButton(QStringLiteral("Browse"),engineCard);
    browse->setFixedSize(84,36);
    pathRow->addWidget(enginePath_,1); pathRow->addWidget(browse);
    engineLayout->addLayout(pathRow);
    connect(browse,&QPushButton::clicked,this,&AnalysisSessionWidget::chooseEngine);

    auto* limits=new QHBoxLayout;
    limits->setSpacing(12);
    auto* depthLabel=new QLabel(QStringLiteral("DEPTH"),engineCard);
    depthLabel->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;font-weight:600;"));
    auto* pvLabel=new QLabel(QStringLiteral("MULTIPV"),engineCard);
    pvLabel->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;font-weight:700;"));
    auto* depthColumn=new QVBoxLayout; depthColumn->setSpacing(4);
    depthInput_=new QSpinBox(engineCard); depthInput_->setRange(1,100); depthInput_->setValue(20); depthInput_->setFixedSize(170,36);
    depthColumn->addWidget(depthLabel); depthColumn->addWidget(depthInput_);
    auto* pvColumn=new QVBoxLayout; pvColumn->setSpacing(4);
    multiPvInput_=new QSpinBox(engineCard); multiPvInput_->setRange(1,10); multiPvInput_->setValue(1); multiPvInput_->setFixedSize(170,36);
    pvColumn->addWidget(pvLabel); pvColumn->addWidget(multiPvInput_);
    limits->addLayout(depthColumn); limits->addLayout(pvColumn); limits->addStretch(1);
    engineLayout->addLayout(limits);

    auto* buttons=new QHBoxLayout;
    analyseButton_=new QPushButton(QStringLiteral("Analyse"),engineCard);
    analyseButton_->setObjectName(QStringLiteral("analyseButton")); analyseButton_->setFixedHeight(38);
    stopButton_=new QPushButton(QStringLiteral("Stop"),engineCard);
    stopButton_->setObjectName(QStringLiteral("stopButton")); stopButton_->setFixedSize(84,38); stopButton_->setEnabled(false);
    buttons->addWidget(analyseButton_,1); buttons->addWidget(stopButton_);
    engineLayout->addLayout(buttons);
    sideLayout->addWidget(engineCard);
    connect(analyseButton_,&QPushButton::clicked,this,&AnalysisSessionWidget::startAnalysis);
    connect(stopButton_,&QPushButton::clicked,this,&AnalysisSessionWidget::stopAnalysis);

    auto* outputCard=new QFrame(side);
    outputCard->setObjectName(QStringLiteral("analysisCard"));
    auto* outputLayout=new QVBoxLayout(outputCard);
    outputLayout->setContentsMargins(14,12,14,12);
    outputLayout->setSpacing(9);
    auto* outputTitle=new QLabel(QStringLiteral("Engine output"),outputCard);
    outputTitle->setStyleSheet(QStringLiteral("font-size:10pt;font-weight:650;color:#e6eaf0;"));
    outputLayout->addWidget(outputTitle);
    auto* scoreRow=new QHBoxLayout;
    auto* evaluationTitle=new QLabel(QStringLiteral("EVALUATION  ·  ENGINE POV"),outputCard);
    evaluationTitle->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;font-weight:650;"));
    engineName_=new QLabel(QStringLiteral("No engine selected"),outputCard);
    engineName_->setStyleSheet(QStringLiteral("color:#c9d1d9;background:#263342;border:1px solid #465364;border-radius:10px;padding:3px 8px;font-size:8pt;"));
    engineName_->setMaximumWidth(190);
    scoreRow->addWidget(evaluationTitle);
    scoreRow->addSpacing(12);
    scoreRow->addWidget(engineName_);
    scoreRow->addStretch(1);
    outputLayout->addLayout(scoreRow);
    evaluationLabel_=new QLabel(QStringLiteral("—"),outputCard);
    evaluationLabel_->setStyleSheet(QStringLiteral("color:#7d8590;font-size:28pt;font-weight:700;font-family:'Consolas','Cascadia Mono',monospace;"));
    evaluationLabel_->setMinimumHeight(52);
    outputLayout->addWidget(evaluationLabel_);

    auto* metrics=new QHBoxLayout;
    auto makeMetric=[outputCard,metrics](const QString& title,QLabel*& value) {
        auto* cell=new QFrame(outputCard);
        cell->setObjectName(QStringLiteral("statTile"));
        cell->setStyleSheet(QStringLiteral("QFrame#statTile { background:#141b24; border:1px solid #2a3340; border-radius:6px; }"));
        auto* box=new QVBoxLayout(cell); box->setContentsMargins(9,6,9,6); box->setSpacing(2);
        auto* label=new QLabel(title,cell); label->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;font-weight:600;"));
        value=new QLabel(QStringLiteral("—"),cell); value->setMinimumHeight(28); value->setAlignment(Qt::AlignVCenter|Qt::AlignLeft); value->setStyleSheet(QStringLiteral("font-size:18pt;font-weight:650;font-family:'Consolas','Cascadia Mono',monospace;"));
        box->addWidget(label); box->addWidget(value); metrics->addWidget(cell,1);
    };
    makeMetric(QStringLiteral("SEARCH DEPTH"),depthLabel_);
    makeMetric(QStringLiteral("NODES"),nodesValueLabel_);
    makeMetric(QStringLiteral("N/S"),npsValueLabel_);
    outputLayout->addLayout(metrics);
    auto* pvPanel=new QFrame(outputCard);
    pvPanel->setObjectName(QStringLiteral("pvPanel"));
    pvPanel->setStyleSheet(QStringLiteral("QFrame#pvPanel{background:#141b24;border:1px solid #465364;border-radius:6px;}"));
    auto* pvLayout=new QVBoxLayout(pvPanel);
    pvLayout->setContentsMargins(10,9,10,9);
    pvLayout->setSpacing(4);
    auto* pvHeading=new QLabel(QStringLiteral("PRINCIPAL VARIATION"),pvPanel);
    pvHeading->setStyleSheet(QStringLiteral("color:#7d8590;font-size:8pt;font-weight:400;"));
    pvLayout->addWidget(pvHeading);
    pvLabel_=new QLabel(QStringLiteral("PV lines will appear here."),pvPanel);
    pvLabel_->setWordWrap(true);
    pvLabel_->setAlignment(Qt::AlignTop|Qt::AlignLeft);
    pvLabel_->setStyleSheet(QStringLiteral("background:transparent;border:0;color:#d8dee8;font-size:9pt;font-family:'Consolas','Cascadia Mono',monospace;"));
    pvLayout->addWidget(pvLabel_,1);
    outputLayout->addWidget(pvPanel,1);
    sideLayout->addWidget(outputCard,1);
    content->addWidget(side,2);

    statusLabel_=new QLabel(QStringLiteral("Load a position and choose an engine to begin."),this);
    statusLabel_->setWordWrap(false);
    statusLabel_->setFixedHeight(32);
    statusLabel_->setStyleSheet(QStringLiteral("color:#c9d1d9;background:#1a212c;border:1px solid #2a3340;border-radius:5px;padding:4px 10px;"));
    root->addWidget(statusLabel_);
    connect(loadPositionButton_,&QPushButton::clicked,this,&AnalysisSessionWidget::loadPosition);
    loadPosition();
}

AnalysisSessionWidget::~AnalysisSessionWidget()
{
    if (engine_) {
        engine_->quit();
    }
}

void AnalysisSessionWidget::chooseEngine()
{
    const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("Choose analysis engine"));
    if (!path.isEmpty()) enginePath_->setText(path);
}

void AnalysisSessionWidget::loadPosition()
{
    chess::Position candidate;
    const auto fen = fenInput_->text().trimmed().toStdString();
    if (!candidate.loadFen(fen)) {
        QMessageBox::warning(this, QStringLiteral("Invalid FEN"),
                             QStringLiteral("The FEN could not be loaded. The current board was left unchanged."));
        return;
    }
    position_ = candidate;
    renderBoard(position_.fen());
    statusLabel_->setText(QStringLiteral("Position loaded. Start an analysis when ready."));
    evaluationLabel_->setText(QStringLiteral("—"));
    depthLabel_->setText(QStringLiteral("—"));
    nodesValueLabel_->setText(QStringLiteral("—"));
    npsValueLabel_->setText(QStringLiteral("—"));
    pvLabel_->setText(QStringLiteral("PV lines will appear here."));
}

void AnalysisSessionWidget::startAnalysis()
{
    const QString path = enginePath_->text().trimmed();
    if (!QFileInfo(path).isFile()) {
        QMessageBox::warning(this, QStringLiteral("Engine required"),
                             QStringLiteral("Choose a valid UCI engine executable first."));
        return;
    }
    chess::Position candidate;
    if (!candidate.loadFen(fenInput_->text().trimmed().toStdString())) {
        QMessageBox::warning(this, QStringLiteral("Invalid FEN"),
                             QStringLiteral("Fix the FEN before starting analysis."));
        return;
    }
    position_ = candidate;
    renderBoard(position_.fen());

    if (engine_) {
        delete engine_;
        engine_ = nullptr;
    }
    engine_ = new uci::EngineProcess(this);
    waitingForReady_ = true;
    connect(engine_, &uci::EngineProcess::engineNameReceived, this,
            [this](const QString& name) { engineName_->setText(name); });
    connect(engine_, &uci::EngineProcess::uciHandshakeCompleted, this, [this] {
        engine_->setOption("MultiPV", std::to_string(multiPvInput_->value()));
        engine_->requestReady();
    });
    connect(engine_, &uci::EngineProcess::readyForCommand, this, [this] {
        if (!waitingForReady_ || !engine_) return;
        waitingForReady_ = false;
        engine_->setPositionFen(position_.fen());
        uci::GoLimits limits;
        limits.depth = depthInput_->value();
        engine_->go(limits);
        statusLabel_->setText(QStringLiteral("Analysis running…"));
    });
    connect(engine_, &uci::EngineProcess::infoReceived,
            this, &AnalysisSessionWidget::showInfo);
    connect(engine_, &uci::EngineProcess::bestMoveReceived, this,
            [this](const uci::BestMove& best) {
                statusLabel_->setText(QStringLiteral("Search finished. Best move: %1")
                                      .arg(QString::fromStdString(best.move)));
                setBusy(false);
            });
    connect(engine_, &uci::EngineProcess::engineErrorOccurred,
            this, &AnalysisSessionWidget::showError);
    connect(engine_, &uci::EngineProcess::processFinished, this,
            [this](int, QProcess::ExitStatus) {
                if (engine_) setBusy(false);
            });

    engineName_->setText(QStringLiteral("Starting engine…"));
    evaluationLabel_->setText(QStringLiteral("—"));
    depthLabel_->setText(QStringLiteral("—"));
    nodesValueLabel_->setText(QStringLiteral("—"));
    npsValueLabel_->setText(QStringLiteral("—"));
    pvLabel_->setText(QStringLiteral("Waiting for engine…"));
    statusLabel_->setText(QStringLiteral("Launching engine and negotiating UCI…"));
    setBusy(true);
    engine_->start(path);
}

void AnalysisSessionWidget::stopAnalysis()
{
    if (engine_ && engine_->isRunning()) {
        engine_->stopSearch();
        statusLabel_->setText(QStringLiteral("Stopping analysis…"));
    }
}

void AnalysisSessionWidget::setBusy(bool busy)
{
    analyseButton_->setEnabled(!busy);
    stopButton_->setEnabled(busy);
    enginePath_->setEnabled(!busy);
    fenInput_->setEnabled(!busy);
    loadPositionButton_->setEnabled(!busy);
    depthInput_->setEnabled(!busy);
    multiPvInput_->setEnabled(!busy);
}

void AnalysisSessionWidget::showInfo(const uci::EngineInfo& info)
{
    if (info.score) evaluationLabel_->setText(analysisScore(info));
    QString metrics;
    if (info.depth) metrics += QStringLiteral("Depth  %1").arg(*info.depth);
    if (info.depth) depthLabel_->setText(QString::number(*info.depth));
    if (info.nodes) nodesValueLabel_->setText(QString::number(*info.nodes));
    if (info.nodesPerSecond) npsValueLabel_->setText(QString::number(*info.nodesPerSecond));
    if (info.multiPv) engineName_->setText(QStringLiteral("Line %1").arg(*info.multiPv));

    QStringList moves;
    for (const auto& move : info.principalVariation)
        moves.push_back(QString::fromStdString(move));
    if (!moves.isEmpty()) {
        pvLabel_->setText(QStringLiteral("PV  ") + moves.mid(0, 24).join(QLatin1Char(' ')));
    }
}

void AnalysisSessionWidget::showError(const QString& message)
{
    statusLabel_->setText(QStringLiteral("Engine error: ") + message);
    setBusy(false);
}

void AnalysisSessionWidget::renderBoard(const std::string& fen)
{
    if (boardWidget_) boardWidget_->setFen(fen);
}

} // namespace chesslab::ui
