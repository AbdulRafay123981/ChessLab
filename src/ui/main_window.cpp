#include "chesslab/ui/main_window.hpp"
#include "chesslab/ui/analysis_session_widget.hpp"
#include "chesslab/ui/engine_library_widget.hpp"
#include "chesslab/ui/match_session_widget.hpp"
#include "chesslab/ui/database_widget.hpp"

#include <QAction>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QVBoxLayout>
#include <QWidget>

namespace chesslab::ui {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), registry_()
{
    setWindowTitle(QStringLiteral("ChessLab"));
    setMinimumSize(1120, 720);
    setStyleSheet(QStringLiteral(R"(
        QMainWindow, QWidget#centralwidget { background: #0f141b; color: #e6eaf0; }
        QMenuBar { background: #141b24; color: #cbd5e1; border-bottom: 1px solid #303946; padding: 3px 6px; }
        QMenuBar::item { padding: 6px 10px; background: transparent; border-radius: 4px; }
        QMenuBar::item:selected { background: #263342; color: #ffffff; }
        QMenu { background: #1a222d; color: #e6eaf0; border: 1px solid #394454; padding: 5px; }
        QMenu::item { padding: 7px 28px 7px 24px; border-radius: 4px; }
        QMenu::item:selected { background: #2b3b4c; }
        QMenu::separator { height: 1px; background: #394454; margin: 5px 8px; }
        QStatusBar { background: #111821; color: #9aa7b7; border-top: 1px solid #303946; }
        QStatusBar::item { border: 0; }
    )"));

    auto* central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralwidget"));
    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* navigation = new QFrame(central);
    navigation->setObjectName(QStringLiteral("navigationRail"));
    navigation->setFixedWidth(208);
    navigation->setStyleSheet(QStringLiteral(
        "QFrame#navigationRail{background:#111821;border-right:1px solid #303946;}"));
    auto* nav = new QVBoxLayout(navigation);
    nav->setContentsMargins(14, 18, 14, 16);
    nav->setSpacing(7);

    auto* brand = new QLabel(QStringLiteral("♞  ChessLab"), navigation);
    brand->setStyleSheet(QStringLiteral(
        "font-size:17pt;font-weight:750;color:#f0f3f6;padding:4px 2px 18px;"));
    nav->addWidget(brand);

    const QStringList labels = {
        QStringLiteral("Analysis"), QStringLiteral("Engine Match"),
        QStringLiteral("Engines"), QStringLiteral("Saved Games"),
        QStringLiteral("Settings")
    };
    const QList<QStyle::StandardPixmap> icons = {
        QStyle::SP_FileDialogContentsView, QStyle::SP_MediaPlay,
        QStyle::SP_ComputerIcon, QStyle::SP_DirOpenIcon,
        QStyle::SP_FileDialogDetailedView
    };

    for (int i = 0; i < 5; ++i) {
        auto* button = new QPushButton(style()->standardIcon(icons[i]), labels[i], navigation);
        button->setCheckable(true);
        button->setFixedHeight(42);
        button->setIconSize(QSize(18, 18));
        button->setStyleSheet(QStringLiteral(
            "QPushButton{text-align:left;padding:0 12px;background:transparent;border:0;"
            "border-radius:6px;color:#aeb8c5;font-size:10pt;}"
            "QPushButton:hover{background:#202a36;color:#fff;}"
            "QPushButton:checked{background:#24352b;color:#eaffef;"
            "border-left:3px solid #55a36a;font-weight:650;}"));
        navButtons_[i] = button;
        nav->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, i] { navigate(i); });
    }

    nav->addStretch(1);
    auto* footer = new QLabel(QStringLiteral("CHESSLAB  ·  0.1.0"), navigation);
    footer->setStyleSheet(QStringLiteral("color:#657181;font-size:8pt;padding:4px;"));
    nav->addWidget(footer);

    pages_ = new QStackedWidget(central);
    analysis_ = new AnalysisSessionWidget(&registry_, pages_);
    pages_->addWidget(analysis_);
    auto* matchWorkspace = new MatchSessionWidget(&registry_, pages_);
    pages_->addWidget(matchWorkspace);
    connect(matchWorkspace, &MatchSessionWidget::openGameRequested, this,
            [this](const QString& pgnText) {
                if (analysis_->loadPgnText(pgnText))
                    navigate(0);
            });
    pages_->addWidget(new EngineLibraryWidget(&registry_, pages_));

    const auto makePlaceholder = [this](const QString& headingText, const QString& detail) {
        auto* page = new QWidget(pages_);
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(32, 28, 32, 28);
        auto* heading = new QLabel(headingText, page);
        heading->setStyleSheet(QStringLiteral("font-size:22pt;font-weight:700;"));
        auto* description = new QLabel(detail, page);
        description->setWordWrap(true);
        description->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:10pt;"));
        layout->addWidget(heading);
        layout->addWidget(description);
        layout->addStretch(1);
        return page;
    };
    databases_ = new DatabaseWidget(pages_);
    pages_->addWidget(databases_);
    connect(databases_, &DatabaseWidget::openGameRequested, this,
            [this](const QString& pgnText) {
                if (analysis_->loadPgnText(pgnText))
                    navigate(0);
            });
    connect(matchWorkspace, &MatchSessionWidget::saveGameRequested, this,
            [this](const QString& pgnText) {
                if (databases_->savePgnText(pgnText))
                    statusBar()->showMessage(QStringLiteral("Match saved to the Saved Games library."), 5000);
                else
                    QMessageBox::warning(this, QStringLiteral("Saved Games"),
                        QStringLiteral("The completed match could not be saved to the library."));
            });
    pages_->addWidget(makePlaceholder(QStringLiteral("Settings"),
        QStringLiteral("Application-wide preferences will live here, including board appearance and default engine behaviour.")));

    root->addWidget(navigation);
    root->addWidget(pages_, 1);
    setCentralWidget(central);

    createMenus();
    statusBar()->showMessage(QStringLiteral("Ready"));
    restoreWindowState();
    navigate(currentPage_);
}

void MainWindow::createMenus()
{
    auto* fileMenu = menuBar()->addMenu(QStringLiteral("&File"));

    auto* newAnalysis = fileMenu->addAction(QStringLiteral("New analysis"));
    newAnalysis->setShortcut(QKeySequence::New);
    newAnalysis->setStatusTip(QStringLiteral("Open the analysis workspace"));
    connect(newAnalysis, &QAction::triggered, this, [this] { navigate(0); });

    auto* newMatch = fileMenu->addAction(QStringLiteral("New engine match"));
    newMatch->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+N")));
    newMatch->setStatusTip(QStringLiteral("Open the engine match workspace"));
    connect(newMatch, &QAction::triggered, this, [this] { navigate(1); });

    fileMenu->addSeparator();
    auto* quit = fileMenu->addAction(QStringLiteral("Exit"));
    quit->setShortcut(QKeySequence::Quit);
    quit->setStatusTip(QStringLiteral("Close ChessLab"));
    connect(quit, &QAction::triggered, this, &QWidget::close);

    auto* viewMenu = menuBar()->addMenu(QStringLiteral("&View"));
    const QStringList pageNames = {
        QStringLiteral("Analysis"), QStringLiteral("Engine Match"),
        QStringLiteral("Engines"), QStringLiteral("Saved Games"),
        QStringLiteral("Settings")
    };
    for (int i = 0; i < pageNames.size(); ++i) {
        auto* action = viewMenu->addAction(pageNames[i]);
        action->setShortcut(QKeySequence(QStringLiteral("Ctrl+%1").arg(i + 1)));
        connect(action, &QAction::triggered, this, [this, i] { navigate(i); });
    }

    auto* helpMenu = menuBar()->addMenu(QStringLiteral("&Help"));
    auto* about = helpMenu->addAction(QStringLiteral("About ChessLab"));
    connect(about, &QAction::triggered, this, [this] {
        statusBar()->showMessage(
            QStringLiteral("ChessLab — native chess analysis and engine match workbench"),
            5000);
    });
}

void MainWindow::restoreWindowState()
{
    QSettings settings;
    const QByteArray geometry = settings.value(QStringLiteral("window/geometry")).toByteArray();
    if (!geometry.isEmpty() && !restoreGeometry(geometry))
        resize(1440, 920);
    else if (geometry.isEmpty())
        resize(1440, 920);

    currentPage_ = settings.value(QStringLiteral("window/currentPage"), 0).toInt();
    if (currentPage_ < 0 || currentPage_ >= 5)
        currentPage_ = 0;
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    QSettings settings;
    settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
    settings.setValue(QStringLiteral("window/currentPage"), currentPage_);
    QMainWindow::closeEvent(event);
}

void MainWindow::navigate(int page)
{
    if (page < 0 || page >= pages_->count())
        return;
    currentPage_ = page;
    pages_->setCurrentIndex(page);
    refreshNavigation();
    statusBar()->showMessage(
        QStringLiteral("%1 workspace").arg(navButtons_[page]->text()), 2500);
}

void MainWindow::refreshNavigation()
{
    for (int i = 0; i < 5; ++i)
        navButtons_[i]->setChecked(i == currentPage_);
}

} // namespace chesslab::ui
