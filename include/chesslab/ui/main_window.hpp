#pragma once

#include "chesslab/engines/engine_registry.hpp"
#include <QMainWindow>

class QStackedWidget;
class QPushButton;

namespace chesslab::ui {
class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
private:
    void navigate(int page);
    void refreshNavigation();
    engines::EngineRegistry registry_;
    QStackedWidget* pages_ = nullptr;
    QPushButton* navButtons_[5]{};
    int currentPage_ = 0;
};
} // namespace chesslab::ui
