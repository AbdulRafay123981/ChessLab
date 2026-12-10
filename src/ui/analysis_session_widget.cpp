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
        setMinimumSize(420, 420);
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
    setMinimumSize(720, 560);
    setStyleSheet(QStringLiteral(R"(
        QWidget { background:#171b22; color:#e7eaf0; font-family:"Segoe UI"; font-size:10pt; }
        QLabel { background:transparent; }
        QGroupBox { background:#202630; border:1px solid #303946; border-radius:9px;
                    margin-top:12px; padding:12px; font-weight:650; }
        QGroupBox::title { subcontrol-origin:margin; left:12px; padding:0 5px; color:#aeb8c6; }
        QLineEdit, QSpinBox { background:#171d25; border:1px solid #374252;
                              border-radius:6px; padding:8px; color:#e7eaf0; min-height:24px; }
        QPushButton { background:#303a47; border:1px solid #465365; border-radius:7px;
                      padding:9px 13px; font-weight:600; }
        QPushButton#analyseButton { background:#527d5c; border-color:#628e6c; }
        QPushButton:disabled { color:#697382; background:#252c36; }
    )"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    auto* heading = new QLabel(QStringLiteral("Position analysis"), this);
    heading->setStyleSheet(QStringLiteral("font-size:18pt; font-weight:700; color:#f1f3f6;"));
    root->addWidget(heading);

    auto* content = new QHBoxLayout;
    content->setSpacing(18);
    root->addLayout(content, 1);

    auto* boardColumn = new QVBoxLayout;
    content->addLayout(boardColumn, 11);
    auto* boardHost = new AnalysisBoardHost(this);
    auto* boardFrame = boardHost->surface();
    boardFrame->setStyleSheet(QStringLiteral("background:#11161d; border:1px solid #303946; border-radius:8px;"));
    auto* boardLayout = new QGridLayout(boardFrame);
    boardLayout->setContentsMargins(8, 8, 8, 8);
    boardLayout->setSpacing(0);
    boardLayout->setColumnMinimumWidth(8, 20);
    boardLayout->setRowMinimumHeight(8, 20);
    for (int row = 0; row < 8; ++row) {
        boardLayout->setRowStretch(row, 1);
        boardLayout->setColumnStretch(row, 1);
        for (int column = 0; column < 8; ++column) {
            auto* square = new QLabel(boardFrame);
            square->setAlignment(Qt::AlignCenter);
            square->setMinimumSize(36, 36);
            square->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            square->setScaledContents(true);
            square->setMargin(2);
            boardSquares_[row][column] = square;
            boardLayout->addWidget(square, row, column);
        }
        auto* rank = new QLabel(QString::number(8 - row), boardFrame);
        rank->setAlignment(Qt::AlignCenter);
        rank->setStyleSheet(QStringLiteral("color:#8793a2; border:0;"));
        boardLayout->addWidget(rank, row, 8);
    }
    for (int column = 0; column < 8; ++column) {
        auto* file = new QLabel(QString(QChar(static_cast<ushort>('a' + column))), boardFrame);
        file->setAlignment(Qt::AlignCenter);
        file->setStyleSheet(QStringLiteral("color:#8793a2; border:0;"));
        boardLayout->addWidget(file, 8, column);
    }
    boardLayout->setColumnStretch(8, 0);
    boardLayout->setRowStretch(8, 0);
    boardColumn->addWidget(boardHost, 1);

    auto* fenGroup = new QGroupBox(QStringLiteral("Position (FEN)"), this);
    auto* fenLayout = new QVBoxLayout(fenGroup);
    fenInput_ = new QLineEdit(fenGroup);
    fenInput_->setText(QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    loadPositionButton_ = new QPushButton(QStringLiteral("Load position"), fenGroup);
    fenLayout->addWidget(fenInput_);
    fenLayout->addWidget(loadPositionButton_);
    boardColumn->addWidget(fenGroup);
    connect(loadPositionButton_, &QPushButton::clicked, this, &AnalysisSessionWidget::loadPosition);

    auto* side = new QVBoxLayout;
    side->setSpacing(10);
    content->addLayout(side, 9);

    auto* engineGroup = new QGroupBox(QStringLiteral("Analysis engine"), this);
    auto* engineLayout = new QVBoxLayout(engineGroup);
    enginePath_ = new QLineEdit(engineGroup);
    enginePath_->setPlaceholderText(QStringLiteral("Choose a UCI engine executable…"));
    auto* browse = new QPushButton(QStringLiteral("Browse"), engineGroup);
    auto* pathRow = new QHBoxLayout;
    pathRow->addWidget(enginePath_, 1);
    pathRow->addWidget(browse);
    engineLayout->addLayout(pathRow);
    connect(browse, &QPushButton::clicked, this, &AnalysisSessionWidget::chooseEngine);

    auto* limits = new QHBoxLayout;
    auto* depthColumn = new QVBoxLayout;
    depthColumn->addWidget(new QLabel(QStringLiteral("Depth"), engineGroup));
    depthInput_ = new QSpinBox(engineGroup);
    depthInput_->setRange(1, 100);
    depthInput_->setValue(20);
    depthColumn->addWidget(depthInput_);
    auto* pvColumn = new QVBoxLayout;
    pvColumn->addWidget(new QLabel(QStringLiteral("MultiPV"), engineGroup));
    multiPvInput_ = new QSpinBox(engineGroup);
    multiPvInput_->setRange(1, 10);
    multiPvInput_->setValue(1);
    pvColumn->addWidget(multiPvInput_);
    limits->addLayout(depthColumn);
    limits->addLayout(pvColumn);
    engineLayout->addLayout(limits);

    auto* buttons = new QHBoxLayout;
    analyseButton_ = new QPushButton(QStringLiteral("Analyse"), engineGroup);
    analyseButton_->setObjectName(QStringLiteral("analyseButton"));
    stopButton_ = new QPushButton(QStringLiteral("Stop"), engineGroup);
    stopButton_->setEnabled(false);
    buttons->addWidget(analyseButton_, 1);
    buttons->addWidget(stopButton_);
    engineLayout->addLayout(buttons);
    side->addWidget(engineGroup);
    connect(analyseButton_, &QPushButton::clicked, this, &AnalysisSessionWidget::startAnalysis);
    connect(stopButton_, &QPushButton::clicked, this, &AnalysisSessionWidget::stopAnalysis);

    auto* infoGroup = new QGroupBox(QStringLiteral("Engine output"), this);
    auto* infoLayout = new QVBoxLayout(infoGroup);
    engineName_ = new QLabel(QStringLiteral("No engine selected"), infoGroup);
    engineName_->setStyleSheet(QStringLiteral("color:#aeb8c6;"));
    evaluationLabel_ = new QLabel(QStringLiteral("Evaluation  —"), infoGroup);
    evaluationLabel_->setStyleSheet(QStringLiteral("font-size:16pt; font-weight:700;"));
    depthLabel_ = new QLabel(QStringLiteral("Depth  —   Nodes  —   N/s  —"), infoGroup);
    pvLabel_ = new QLabel(QStringLiteral("Principal variation will appear here."), infoGroup);
    pvLabel_->setWordWrap(true);
    pvLabel_->setMinimumHeight(100);
    infoLayout->addWidget(engineName_);
    infoLayout->addWidget(evaluationLabel_);
    infoLayout->addWidget(depthLabel_);
    infoLayout->addWidget(pvLabel_);
    side->addWidget(infoGroup, 1);

    statusLabel_ = new QLabel(QStringLiteral("Load a position and choose an engine to begin."), this);
    statusLabel_->setWordWrap(true);
    statusLabel_->setStyleSheet(QStringLiteral("color:#aeb8c6; background:#202630; border:1px solid #303946; border-radius:7px; padding:9px;"));
    root->addWidget(statusLabel_);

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
    depthLabel_->setText(QStringLiteral("Depth  —   Nodes  —   N/s  —"));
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
    depthLabel_->setText(QStringLiteral("Depth  —   Nodes  —   N/s  —"));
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
    if (info.nodes) metrics += QStringLiteral("   Nodes  %1").arg(*info.nodes);
    if (info.nodesPerSecond) metrics += QStringLiteral("   N/s  %1").arg(*info.nodesPerSecond);
    if (info.multiPv) metrics += QStringLiteral("   Line  %1").arg(*info.multiPv);
    if (!metrics.isEmpty()) depthLabel_->setText(metrics);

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
