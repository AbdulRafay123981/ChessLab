#include "chesslab/ui/analysis_session_widget.hpp"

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

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);
        const QSize area = event->size();
        const int side = std::min(area.width(), area.height());
        surface_->setGeometry((area.width() - side) / 2,
                              (area.height() - side) / 2, side, side);
    }

private:
    QWidget* surface_;
};

QPixmap analysisPiecePixmap(QChar piece)
{
    QString key;
    key += piece.isUpper() ? QLatin1Char('w') : QLatin1Char('b');
    key += piece.toUpper();

    static QHash<QString, QPixmap> cache;
    const auto found = cache.constFind(key);
    if (found != cache.cend()) return found.value();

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

QString analysisScore(const uci::EngineInfo& info)
{
    if (!info.score) return QStringLiteral("Evaluation  —");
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
    return QStringLiteral("Evaluation (engine POV):  ") + value;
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
        QLineEdit,QSpinBox { background:#0f141b; color:#e6eaf0; border:1px solid #394454;
            border-radius:6px; padding:5px 10px; min-height:24px; }
        QLineEdit:focus,QSpinBox:focus { border:1px solid #3da35d; }
        QSpinBox { padding-left:10px; padding-right:4px; }
        QSpinBox::up-button,QSpinBox::down-button {
            subcontrol-origin:border; subcontrol-position:top right;
            width:20px; background:#1a212c; border-left:1px solid #394454;
        }
        QSpinBox::up-button { subcontrol-position:top right; }
        QSpinBox::down-button { subcontrol-position:bottom right; }
        QComboBox { background:#0f141b; color:#e6eaf0; border:1px solid #394454; border-radius:6px; padding:5px 10px; min-height:24px; }
        QComboBox::drop-down { subcontrol-origin:border; subcontrol-position:top right; width:22px; border-left:1px solid #394454; }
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
    root->setContentsMargins(16, 10, 16, 10);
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
    auto* boardFrame = boardHost->surface();
    boardFrame->setStyleSheet(QStringLiteral("background:#0f141b;border:1px solid #2a3340;border-radius:5px;"));
    auto* boardGrid = new QGridLayout(boardFrame);
    boardGrid->setContentsMargins(1,1,1,1);
    boardGrid->setSpacing(0);
    boardGrid->setColumnMinimumWidth(0,20);
    boardGrid->setRowMinimumHeight(8,20);
    for(int row=0;row<8;++row) {
        boardGrid->setRowStretch(row,1);
        boardGrid->setColumnStretch(row+1,1);
        auto* rank=new QLabel(QString::number(8-row),boardFrame);
        rank->setAlignment(Qt::AlignCenter);
        rank->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;"));
        boardGrid->addWidget(rank,row,0);
        for(int col=0;col<8;++col) {
            auto* square=new QLabel(boardFrame);
            square->setAlignment(Qt::AlignCenter);
            square->setMinimumSize(0,0);
            // A pixmap's size hint must never control a rank's height.
            // Ignored policies let the grid's equal stretch factors define
            // all 64 square geometries, whether a square is occupied or not.
            square->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
            square->setScaledContents(true);
            square->setMargin(2);
            boardSquares_[row][col]=square;
            boardGrid->addWidget(square,row,col+1);
        }
    }
    for(int col=0;col<8;++col) {
        auto* file=new QLabel(QString(QChar(static_cast<ushort>('a'+col))),boardFrame);
        file->setAlignment(Qt::AlignCenter);
        file->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;"));
        boardGrid->addWidget(file,8,col+1);
    }
    boardGrid->setColumnStretch(0,0);
    boardGrid->setRowStretch(8,0);
    boardLayoutColumn->addWidget(boardHost,1);

    auto* fenCard=new QFrame(boardColumn);
    fenCard->setObjectName(QStringLiteral("analysisCard"));
    auto* fenRow=new QHBoxLayout(fenCard);
    fenRow->setContentsMargins(12,8,12,8);
    fenRow->setSpacing(8);
    auto* fenLabel=new QLabel(QStringLiteral("FEN"),fenCard);
    fenLabel->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;font-weight:700;"));
    fenLabel->setFixedWidth(34);
    fenInput_=new QLineEdit(fenCard);
    fenInput_->setText(QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    fenInput_->setFixedHeight(36);
    loadPositionButton_=new QPushButton(QStringLiteral("Load position"),fenCard);
    loadPositionButton_->setFixedSize(132,36);
    fenRow->addWidget(fenLabel); fenRow->addWidget(fenInput_,1); fenRow->addWidget(loadPositionButton_);
    boardLayoutColumn->addWidget(fenCard);
    content->addWidget(boardColumn,3);

    auto* side=new QWidget(this);
    side->setMinimumWidth(420);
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
    depthLabel->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;font-weight:700;"));
    auto* pvLabel=new QLabel(QStringLiteral("MULTIPV"),engineCard);
    pvLabel->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;font-weight:700;"));
    auto* depthColumn=new QVBoxLayout; depthColumn->setSpacing(4);
    depthInput_=new QSpinBox(engineCard); depthInput_->setRange(1,100); depthInput_->setValue(20); depthInput_->setFixedHeight(36);
    depthColumn->addWidget(depthLabel); depthColumn->addWidget(depthInput_);
    auto* pvColumn=new QVBoxLayout; pvColumn->setSpacing(4);
    multiPvInput_=new QSpinBox(engineCard); multiPvInput_->setRange(1,10); multiPvInput_->setValue(1); multiPvInput_->setFixedHeight(36);
    pvColumn->addWidget(pvLabel); pvColumn->addWidget(multiPvInput_);
    limits->addLayout(depthColumn,1); limits->addLayout(pvColumn,1);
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
    engineName_=new QLabel(QStringLiteral("No engine selected"),outputCard);
    engineName_->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;"));
    evaluationLabel_=new QLabel(QStringLiteral("Evaluation  —"),outputCard);
    evaluationLabel_->setStyleSheet(QStringLiteral("font-size:21pt;font-weight:700;font-family:'Consolas','Cascadia Mono',monospace;"));
    scoreRow->addWidget(evaluationLabel_,1); scoreRow->addWidget(engineName_);
    outputLayout->addLayout(scoreRow);

    auto* metrics=new QHBoxLayout;
    auto makeMetric=[outputCard,metrics](const QString& title,QLabel*& value) {
        auto* cell=new QFrame(outputCard);
        cell->setObjectName(QStringLiteral("statTile"));
        cell->setStyleSheet(QStringLiteral("QFrame#statTile { background:#141b24; border:1px solid #2a3340; border-radius:6px; }"));
        auto* box=new QVBoxLayout(cell); box->setContentsMargins(9,7,9,7); box->setSpacing(2);
        auto* label=new QLabel(title,cell); label->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:8pt;"));
        value=new QLabel(QStringLiteral("—"),cell); value->setStyleSheet(QStringLiteral("font-size:12pt;font-weight:650;font-family:'Consolas','Cascadia Mono',monospace;"));
        box->addWidget(label); box->addWidget(value); metrics->addWidget(cell,1);
    };
    makeMetric(QStringLiteral("DEPTH"),depthLabel_);
    makeMetric(QStringLiteral("NODES"),nodesValueLabel_);
    makeMetric(QStringLiteral("N/s"),npsValueLabel_);
    outputLayout->addLayout(metrics);
    pvLabel_=new QLabel(QStringLiteral("Principal variation will appear here."),outputCard);
    pvLabel_->setWordWrap(true);
    pvLabel_->setAlignment(Qt::AlignTop|Qt::AlignLeft);
    pvLabel_->setStyleSheet(QStringLiteral("background:#141b24;border:1px solid #2a3340;border-radius:6px;padding:10px;color:#c9d1d9;font-family:'Consolas','Cascadia Mono',monospace;"));
    outputLayout->addWidget(pvLabel_,1);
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
    evaluationLabel_->setText(QStringLiteral("Evaluation  —"));
    depthLabel_->setText(QStringLiteral("—"));
    nodesValueLabel_->setText(QStringLiteral("—"));
    npsValueLabel_->setText(QStringLiteral("—"));
    pvLabel_->setText(QStringLiteral("Principal variation will appear here."));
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
    evaluationLabel_->setText(QStringLiteral("Evaluation  —"));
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
    const auto separator = fen.find(' ');
    const QString placement = QString::fromStdString(fen.substr(0, separator));
    const QStringList ranks = placement.split(QLatin1Char('/'));
    if (ranks.size() != 8) return;

    QChar pieces[8][8];
    for (auto& rank : pieces) std::fill(std::begin(rank), std::end(rank), QChar());
    for (int row = 0; row < 8; ++row) {
        int column = 0;
        for (const QChar token : ranks[row]) {
            if (token.isDigit()) column += token.digitValue();
            else if (column < 8) pieces[row][column++] = token;
        }
        if (column != 8) return;
    }

    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            auto* square = boardSquares_[row][column];
            square->setStyleSheet(((row + column) % 2) == 0
                ? QStringLiteral("background:#d9dfd1; border:0;")
                : QStringLiteral("background:#718b73; border:0;"));
            if (pieces[row][column].isNull()) square->clear();
            else square->setPixmap(analysisPiecePixmap(pieces[row][column]));
        }
    }
}

} // namespace chesslab::ui
