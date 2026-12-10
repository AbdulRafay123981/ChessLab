#pragma once

#include <QMainWindow>

class QTabWidget;

namespace chesslab::ui {

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void addMatchTab();
    void addAnalysisTab();

    QTabWidget* tabs_ = nullptr;
    int matchNumber_ = 0;
    int analysisNumber_ = 0;
};

} // namespace chesslab::ui
