#include "chesslab/ui/workspace_layout.hpp"

#include <QHBoxLayout>
#include <QSizePolicy>
#include <QSplitter>
#include <QVBoxLayout>

namespace chesslab::ui {

WorkspaceLayout::WorkspaceLayout(QWidget* parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    setMinimumWidth(MinimumWorkspaceWidth);
    setMaximumWidth(1480);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    splitter_ = new QSplitter(Qt::Horizontal, this);
    splitter_->setChildrenCollapsible(false);
    splitter_->setHandleWidth(1);
    root->addWidget(splitter_);

    boardColumn_ = new QWidget(splitter_);
    boardColumn_->setMinimumWidth(MinimumBoardColumnWidth);
    boardColumn_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    boardColumnLayout_ = new QVBoxLayout(boardColumn_);
    boardColumnLayout_->setContentsMargins(0, 2, BoardColumnRightInset, 2);
    boardColumnLayout_->setSpacing(BoardColumnSpacing);

    sidebar_ = new QWidget(splitter_);
    sidebar_->setMinimumWidth(MinimumSidebarWidth);
    sidebar_->setMaximumWidth(MaximumSidebarWidth);
    sidebar_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    sidebarLayout_ = new QVBoxLayout(sidebar_);
    sidebarLayout_->setContentsMargins(0, 2, 0, 2);
    sidebarLayout_->setSpacing(SidebarSpacing);

    splitter_->addWidget(boardColumn_);
    splitter_->addWidget(sidebar_);
    splitter_->setStretchFactor(0, 1);
    splitter_->setStretchFactor(1, 0);
    splitter_->setSizes({880, MaximumSidebarWidth});
}

} // namespace chesslab::ui
