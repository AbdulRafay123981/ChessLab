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
    setMaximumWidth(1480);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    splitter_ = new QSplitter(Qt::Horizontal, this);
    splitter_->setChildrenCollapsible(false);
    splitter_->setHandleWidth(1);
    root->addWidget(splitter_);

    boardColumn_ = new QWidget(splitter_);
    boardColumn_->setMinimumWidth(480);
    boardColumn_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    boardColumnLayout_ = new QVBoxLayout(boardColumn_);
    boardColumnLayout_->setContentsMargins(0, 2, 16, 2);
    boardColumnLayout_->setSpacing(8);

    sidebar_ = new QWidget(splitter_);
    sidebar_->setMinimumWidth(560);
    sidebar_->setMaximumWidth(600);
    sidebar_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    sidebarLayout_ = new QVBoxLayout(sidebar_);
    sidebarLayout_->setContentsMargins(0, 2, 0, 2);
    sidebarLayout_->setSpacing(12);

    splitter_->addWidget(boardColumn_);
    splitter_->addWidget(sidebar_);
    splitter_->setStretchFactor(0, 1);
    splitter_->setStretchFactor(1, 0);
    splitter_->setSizes({880, 600});
}

} // namespace chesslab::ui
