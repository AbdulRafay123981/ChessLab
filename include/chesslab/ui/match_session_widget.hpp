#pragma once

#include "chesslab/match/engine_match_controller.hpp"
#include "chesslab/engines/engine_registry.hpp"

#include <QWidget>

class QTableWidget;
#include <string>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTimer;
class QFrame;
class QSpinBox;

namespace chesslab::ui {

class ChessBoardWidget;

class MatchSessionWidget final : public QWidget {
    Q_OBJECT

public:
    explicit MatchSessionWidget(engines::EngineRegistry* registry, QWidget* parent = nullptr);
    void showStatusMessage(const QString& message);

signals:
    void openGameRequested(const QString& pgnText);
    void saveGameRequested(const QString& pgnText);

private slots:
    void refreshEngineChoices();
    void startMatch();
    void stopMatch();
    void refreshClocks();
    void updatePlayerStrips(match::Side activeSide);
    void refreshEngineInfo(match::Side side, const uci::EngineInfo& info);

private:
    void renderBoard(const std::string& fen);
    void refreshPlayerStrips();
    void setMatchControlsEnabled(bool enabled);
    void handleStateChanged(match::MatchState state);
    void handleMatchFinished(const match::MatchResult& result);
    void handleError(const QString& message);
    [[nodiscard]] match::TimeControl selectedTimeControl() const;
    void configureCustomClock();
    void configureDepthLimit();
    void configureNodeLimit();
    void updateClockPreview();
    void openFinishedGameInAnalysis();
    void exportFinishedGame();
    void saveFinishedGameToLibrary();
    [[nodiscard]] static QString formatClock(
        const std::optional<std::int64_t>& milliseconds);

    QComboBox* whiteEngineBox_ = nullptr;
    QComboBox* blackEngineBox_ = nullptr;
    engines::EngineRegistry* registry_ = nullptr;
    QComboBox* timeControlBox_ = nullptr;
    QComboBox* variantBox_ = nullptr;
    match::TimeControl customTimeControl_;
    std::optional<int> depthLimit_;
    std::optional<std::int64_t> nodeLimit_;
    int lastTimeControlIndex_ = 3;
    QSpinBox* chess960IndexBox_ = nullptr;
    QLabel* chess960IndexLabel_ = nullptr;
    QPushButton* whiteBrowseButton_ = nullptr;
    QPushButton* blackBrowseButton_ = nullptr;
    QPushButton* startButton_ = nullptr;
    QPushButton* stopButton_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* whiteClockLabel_ = nullptr;
    QLabel* blackClockLabel_ = nullptr;
    QLabel* whitePlayerNameLabel_ = nullptr;
    QLabel* blackPlayerNameLabel_ = nullptr;
    QFrame* whitePlayerStrip_ = nullptr;
    QFrame* blackPlayerStrip_ = nullptr;
    QLabel* whiteInfoLabel_ = nullptr;
    QLabel* blackInfoLabel_ = nullptr;
    QTableWidget* moveTable_ = nullptr;
    QPushButton* openAnalysisButton_ = nullptr;
    QPushButton* exportPgnButton_ = nullptr;
    QPushButton* saveLibraryButton_ = nullptr;
    QString finishedPgn_;
    QString whiteEngineName_;
    QString blackEngineName_;
    chess::Variant matchVariant_ = chess::Variant::Standard;
    std::string matchStartingFen_;
    ChessBoardWidget* boardWidget_ = nullptr;
    QTimer* displayTimer_ = nullptr;
    match::EngineMatchController* controller_ = nullptr;
};

} // namespace chesslab::ui
