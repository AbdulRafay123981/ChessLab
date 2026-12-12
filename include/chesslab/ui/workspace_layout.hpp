#pragma once

#include <QWidget>

class QSplitter;
class QVBoxLayout;

namespace chesslab::ui {

// Shared two-column shell for Match and Analysis workspaces.
// Session-specific board decorations and sidebar content live in the hosts.
class WorkspaceLayout final : public QWidget {
public:
    static constexpr int MinimumBoardColumnWidth = 480;
    static constexpr int MinimumSidebarWidth = 560;
    static constexpr int MaximumSidebarWidth = 600;
    static constexpr int BoardColumnRightInset = 16;
    static constexpr int BoardColumnSpacing = 8;
    static constexpr int SidebarSpacing = 12;

    // Both columns, the board inset, and the splitter handle.
    static constexpr int MinimumWorkspaceWidth =
        MinimumBoardColumnWidth + MinimumSidebarWidth
        + BoardColumnRightInset + 1;

    explicit WorkspaceLayout(QWidget* parent = nullptr);

    [[nodiscard]] QWidget* boardColumn() const { return boardColumn_; }
    [[nodiscard]] QVBoxLayout* boardColumnLayout() const { return boardColumnLayout_; }
    [[nodiscard]] QWidget* sidebar() const { return sidebar_; }
    [[nodiscard]] QVBoxLayout* sidebarLayout() const { return sidebarLayout_; }
    [[nodiscard]] QSplitter* splitter() const { return splitter_; }

private:
    QSplitter* splitter_ = nullptr;
    QWidget* boardColumn_ = nullptr;
    QVBoxLayout* boardColumnLayout_ = nullptr;
    QWidget* sidebar_ = nullptr;
    QVBoxLayout* sidebarLayout_ = nullptr;
};

} // namespace chesslab::ui
