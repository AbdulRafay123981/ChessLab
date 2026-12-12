#include "chesslab/ui/main_window.hpp"

#include "chesslab/ui/match_session_widget.hpp"
#include "chesslab/ui/analysis_session_widget.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>

namespace chesslab::ui {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("ChessLab"));
    setStyleSheet(QStringLiteral("QMainWindow,QWidget#centralwidget { background:#0f141b; color:#e6eaf0; }"));
    resize(1380, 900);
    // Leave room for the shared board/sidebar minimum widths and window margins.
    setMinimumSize(1120, 760);

    tabs_ = new QTabWidget(this);
    tabs_->setTabsClosable(true);
    tabs_->setMovable(true);
    tabs_->setDocumentMode(true);
    tabs_->tabBar()->setExpanding(false);
    tabs_->setStyleSheet(QStringLiteral(R"(
        QTabWidget { background:#0f141b; }
        QTabWidget::pane { border:0; border-top:1px solid #303946; background:#0f141b; }
        QTabBar { border:0; }
        QTabBar::tab {
            background:#161d27; color:#9aa4b2;
            border:1px solid #303946; border-bottom:0;
            padding:6px 12px; margin:0 3px 0 0; min-height:28px; min-width:84px;
        }
        QTabBar::tab:selected { background:#1a212c; color:#e6eaf0; border-bottom:2px solid #3da35d; }
        QTabBar::tab:hover:!selected { background: #28313d; }
        QWidget#tabActions { background:#0d1117; }
        QWidget#tabActions QPushButton {
            background:#161b22; color:#c9d1d9; border:1px solid #30363d;
            border-radius:5px; padding:5px 10px; min-height:22px; font-weight:600;
        }
        QWidget#tabActions QPushButton:hover { background:#212b36; border-color:#485563; }
        QTabBar::close-button { background:transparent; border-radius:4px; }
        QTabBar::close-button:hover { background:#6e3038; }
    )"));

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    central->setObjectName(QStringLiteral("centralwidget"));
    central->setStyleSheet(QStringLiteral("background:#0f141b;"));
    layout->setContentsMargins(24, 8, 24, 16);
    layout->addWidget(tabs_);
    setCentralWidget(central);

    auto* actions = new QWidget(tabs_);
    actions->setObjectName(QStringLiteral("tabActions"));
    auto* actionLayout = new QHBoxLayout(actions);
    actionLayout->setContentsMargins(0, 0, 0, 0);
    actionLayout->setSpacing(8);
    actions->setFixedHeight(36);
    auto* newAnalysis = new QPushButton(QStringLiteral("+ Analysis"), actions);
    auto* newMatch = new QPushButton(QStringLiteral("+ Match"), actions);
    newAnalysis->setFixedHeight(30);
    newMatch->setFixedHeight(30);
    actionLayout->addWidget(newAnalysis);
    actionLayout->addWidget(newMatch);
    tabs_->setCornerWidget(actions, Qt::TopRightCorner);

    connect(newAnalysis, &QPushButton::clicked, this, &MainWindow::addAnalysisTab);
    connect(newMatch, &QPushButton::clicked, this, &MainWindow::addMatchTab);
    connect(tabs_, &QTabWidget::tabCloseRequested, this, [this](int index) {
        auto* page = tabs_->widget(index);
        tabs_->removeTab(index);
        page->deleteLater();
        if (tabs_->count() == 0) addMatchTab();
    });

    addMatchTab();
}

void MainWindow::addMatchTab()
{
    auto* session = new MatchSessionWidget(tabs_);
    ++matchNumber_;
    const int index = tabs_->addTab(session,
        QStringLiteral("Match %1").arg(matchNumber_));
    tabs_->setCurrentIndex(index);
}

void MainWindow::addAnalysisTab()
{
    auto* page = new AnalysisSessionWidget(tabs_);

    ++analysisNumber_;
    const int index = tabs_->addTab(page,
        QStringLiteral("Analysis %1").arg(analysisNumber_));
    tabs_->setCurrentIndex(index);
}

} // namespace chesslab::ui
