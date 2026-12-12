#include "chesslab/ui/board_stage_widget.hpp"
#include "chesslab/ui/chess_board_widget.hpp"

#include <QResizeEvent>
#include <QSizePolicy>

#include <algorithm>

namespace chesslab::ui {

BoardStageWidget::BoardStageWidget(QWidget* parent)
    : QWidget(parent), board_(new ChessBoardWidget(this))
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(0, 0);
}

void BoardStageWidget::setTopPanel(QWidget* panel, int height, int gap)
{
    if (topPanel_ && topPanel_ != panel)
        topPanel_->hide();
    topPanel_ = panel;
    if (topPanel_) {
        topPanel_->setParent(this);
        topPanel_->show();
    }
    topHeight_ = topPanel_ ? std::max(0, height) : 0;
    topGap_ = topPanel_ ? std::max(0, gap) : 0;
    updateGeometry();
    update();
}

void BoardStageWidget::setBottomPanel(QWidget* panel, int height, int gap)
{
    if (bottomPanel_ && bottomPanel_ != panel)
        bottomPanel_->hide();
    bottomPanel_ = panel;
    if (bottomPanel_) {
        bottomPanel_->setParent(this);
        bottomPanel_->show();
    }
    bottomHeight_ = bottomPanel_ ? std::max(0, height) : 0;
    bottomGap_ = bottomPanel_ ? std::max(0, gap) : 0;
    updateGeometry();
    update();
}

void BoardStageWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);

    const QSize area = event->size();
    const int extrasHeight = topHeight_ + topGap_ + bottomHeight_ + bottomGap_;
    const int side = std::max(0, std::min(area.width(), area.height() - extrasHeight));
    const int totalHeight = side + extrasHeight;
    const int x = (area.width() - side) / 2;
    const int y = (area.height() - totalHeight) / 2;

    int cursorY = y;
    if (topPanel_) {
        topPanel_->setGeometry(x, cursorY, side, topHeight_);
        cursorY += topHeight_ + topGap_;
    }

    board_->setGeometry(x, cursorY, side, side);
    cursorY += side;

    if (bottomPanel_)
        bottomPanel_->setGeometry(x, cursorY + bottomGap_, side, bottomHeight_);
}

} // namespace chesslab::ui
