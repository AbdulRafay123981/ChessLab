#pragma once

#include "chesslab/chess/position.hpp"
#include "chesslab/uci/engine_process.hpp"

#include <QWidget>
#include <string>

class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

namespace chesslab::ui {

class ChessBoardWidget;

class AnalysisSessionWidget final : public QWidget {
    Q_OBJECT

public:
    explicit AnalysisSessionWidget(QWidget* parent = nullptr);
    ~AnalysisSessionWidget() override;

private:
    void chooseEngine();
    void loadPosition();
    void startAnalysis();
    void stopAnalysis();
    void renderBoard(const std::string& fen);
    void handleBoardSquareClicked(int file, int rank);
    void handleBoardMoveRequested(int fromFile, int fromRank, int toFile, int toRank);
    void refreshLegalMoveHints();
    void setBusy(bool busy);
    void showInfo(const uci::EngineInfo& info);
    void showError(const QString& message);

    QLineEdit* enginePath_ = nullptr;
    QLineEdit* fenInput_ = nullptr;
    QSpinBox* depthInput_ = nullptr;
    QSpinBox* multiPvInput_ = nullptr;
    QPushButton* engineBrowseButton_ = nullptr;
    QPushButton* loadPositionButton_ = nullptr;
    QPushButton* analyseButton_ = nullptr;
    QPushButton* stopButton_ = nullptr;
    QLabel* engineName_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* evaluationLabel_ = nullptr;
    QLabel* depthLabel_ = nullptr;
    QLabel* nodesValueLabel_ = nullptr;
    QLabel* npsValueLabel_ = nullptr;
    QLabel* pvLabel_ = nullptr;
    ChessBoardWidget* boardWidget_ = nullptr;
    chess::Position position_;
    uci::EngineProcess* engine_ = nullptr;
    bool waitingForReady_ = false;
    int selectedSquare_ = -1;
    std::string lastMoveUci_;
};

} // namespace chesslab::ui
