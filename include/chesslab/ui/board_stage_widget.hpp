#pragma once

#include <QWidget>

namespace chesslab::ui {

class ChessBoardWidget;

// Shared stage for the board and any session-specific panels surrounding it.
class BoardStageWidget final : public QWidget {
public:
    explicit BoardStageWidget(QWidget* parent = nullptr);

    [[nodiscard]] ChessBoardWidget* board() const { return board_; }
    void setTopPanel(QWidget* panel, int height, int gap = 8);
    void setBottomPanel(QWidget* panel, int height, int gap = 8);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    ChessBoardWidget* board_ = nullptr;
    QWidget* topPanel_ = nullptr;
    QWidget* bottomPanel_ = nullptr;
    int topHeight_ = 0;
    int topGap_ = 0;
    int bottomHeight_ = 0;
    int bottomGap_ = 0;
};

} // namespace chesslab::ui
