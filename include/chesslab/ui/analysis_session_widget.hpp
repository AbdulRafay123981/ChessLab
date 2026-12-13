#pragma once

#include "chesslab/chess/position.hpp"
#include "chesslab/games/game_record.hpp"
#include "chesslab/engines/engine_registry.hpp"
#include "chesslab/uci/engine_process.hpp"

#include <QWidget>
#include <QShowEvent>
#include <QUrl>
#include <map>
#include <memory>
#include <string>
#include <vector>

class QLabel;
class QLineEdit;
class QPushButton;
class QTextBrowser;
class QSpinBox;
class QComboBox;
class QTableWidget;
class QString;

namespace chesslab::ui {

class ChessBoardWidget;

class AnalysisSessionWidget final : public QWidget {
    Q_OBJECT

public:
    explicit AnalysisSessionWidget(engines::EngineRegistry* registry, QWidget* parent = nullptr);
    ~AnalysisSessionWidget() override;
    [[nodiscard]] bool loadPgnFile(const QString& path);
    [[nodiscard]] bool loadPgnText(const QString& pgnText);

private:
    void showEvent(QShowEvent* event) override;
    void loadPosition();
    void importPgn();
    void exportPgn();
    void toggleAnalysis();
    void resumeAnalysis();
    void startAnalysis();
    void requestSearch();
    void beginSearch();
    void handleSearchStopped();
    void renderBoard(const std::string& fen);
    void handleBoardSquareClicked(int file, int rank);
    void handleBoardMoveRequested(int fromFile, int fromRank, int toFile, int toRank);
    void refreshLegalMoveHints();
    void navigateHistory(int index);
    void refreshHistoryControls();
    void refreshContinuationChoices();
    void selectContinuation(int childIndex);
    void setBusy(bool busy);
    void showInfo(const uci::EngineInfo& info);
    void showError(const QString& message);
    void updateEngineIndicator();

    QComboBox* engineBox_ = nullptr;
    QComboBox* variantBox_ = nullptr;
    QSpinBox* chess960IndexInput_ = nullptr;
    bool engineSupportsChess960_ = false;
    bool replacingEngine_ = false;
    engines::EngineRegistry* registry_ = nullptr;
    QLineEdit* fenInput_ = nullptr;
    QSpinBox* multiPvInput_ = nullptr;
    QPushButton* engineBrowseButton_ = nullptr;
    QPushButton* loadPositionButton_ = nullptr;
    QPushButton* importPgnButton_ = nullptr;
    QPushButton* exportPgnButton_ = nullptr;
    QPushButton* pauseResumeButton_ = nullptr;
    QLabel* engineName_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* evaluationLabel_ = nullptr;
    QLabel* depthLabel_ = nullptr;
    QLabel* nodesValueLabel_ = nullptr;
    QLabel* npsValueLabel_ = nullptr;
    QTableWidget* linesTable_ = nullptr;
    ChessBoardWidget* boardWidget_ = nullptr;
    QTextBrowser* moveList_ = nullptr;
    QComboBox* continuationBox_ = nullptr;
    QPushButton* previousMoveButton_ = nullptr;
    QPushButton* nextMoveButton_ = nullptr;
    QLabel* historyLabel_ = nullptr;
    chess::Position position_;
    uci::EngineProcess* engine_ = nullptr;
    enum class SearchState { Idle, Starting, Searching, Stopping, Paused };
    SearchState searchState_ = SearchState::Idle;
    std::string engineError_;
    bool waitingForReady_ = false;
    bool desiredSearching_ = false;
    bool restartAfterStop_ = false;
    bool paused_ = false;
    std::map<int, uci::EngineInfo> analysisLines_;
    int selectedSquare_ = -1;
    std::string lastMoveUci_;
    std::vector<chess::Position> positionHistory_;
    std::vector<std::string> moveHistory_;
    std::vector<std::string> sanHistory_;
    std::unique_ptr<games::GameRecord> gameRecord_;
    std::vector<games::GameNode*> historyNodes_;
    int historyIndex_ = 0;
};

} // namespace chesslab::ui
