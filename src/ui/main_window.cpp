#include "chesslab/ui/main_window.hpp"
#include "chesslab/ui/analysis_session_widget.hpp"
#include "chesslab/ui/engine_library_widget.hpp"
#include "chesslab/ui/match_session_widget.hpp"
#include "chesslab/ui/database_widget.hpp"
#include "chesslab/ui/workspace_style.hpp"

#include <QAction>
#include <QCloseEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QIcon>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

namespace chesslab::ui {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), registry_()
{
    setWindowTitle(QStringLiteral("ChessLab"));
    setMinimumSize(1120, 720);
    setStyleSheet(applicationChromeStyleSheet());

    auto* central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralwidget"));
    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* navigation = new QFrame(central);
    navigation->setObjectName(QStringLiteral("navigationRail"));
    navigation->setFixedWidth(72);
    navigation->setStyleSheet(navigationRailStyleSheet());
    auto* nav = new QVBoxLayout(navigation);
    nav->setContentsMargins(10, 18, 10, 16);
    nav->setSpacing(8);

    auto* brand = new QLabel(QStringLiteral("♞"), navigation);
    brand->setObjectName(QStringLiteral("navigationBrand"));
    brand->setAlignment(Qt::AlignCenter);
    brand->setFixedHeight(48);
    brand->setToolTip(QStringLiteral("ChessLab"));
    nav->addWidget(brand);

    const QStringList labels = {
        QStringLiteral("Analysis"), QStringLiteral("Engine Match"),
        QStringLiteral("Engines"), QStringLiteral("Saved Games"),
        QStringLiteral("Settings")
    };
    const QStringList iconPaths = {
        QStringLiteral(":/icons/analysis.svg"),
        QStringLiteral(":/icons/match.svg"),
        QStringLiteral(":/icons/engines.svg"),
        QStringLiteral(":/icons/saved-games.svg"),
        QStringLiteral(":/icons/settings.svg")
    };
    for (int i = 0; i < 5; ++i) {
        auto* button = new QPushButton(navigation);
        button->setObjectName(QStringLiteral("navigationButton"));
        button->setCheckable(true);
        button->setFixedSize(44, 44);
        button->setIcon(QIcon(iconPaths[i]));
        button->setIconSize(QSize(21, 21));
        button->setToolTip(labels[i]);
        button->setAccessibleName(labels[i]);
        navButtons_[i] = button;
        nav->addWidget(button, 0, Qt::AlignHCenter);
        connect(button, &QPushButton::clicked, this, [this, i] { navigate(i); });
    }

    nav->addStretch(1);
    auto* footer = new QLabel(QStringLiteral("0.1.0"), navigation);
    footer->setObjectName(QStringLiteral("navigationFooter"));
    footer->setAlignment(Qt::AlignCenter);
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
        heading->setStyleSheet(QStringLiteral("font-size:22pt;font-weight:700;color:#E8E6E1;"));
        auto* description = new QLabel(detail, page);
        description->setWordWrap(true);
        description->setStyleSheet(QStringLiteral("color:#A6A29A;font-size:10pt;"));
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
            [this, matchWorkspace](const QString& pgnText) {
                if (databases_->savePgnText(pgnText))
                    matchWorkspace->showStatusMessage(QStringLiteral("Match saved to the Saved Games library."));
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
    statusBar()->setVisible(page >= 2);
    refreshNavigation();
    statusBar()->showMessage(
        QStringLiteral("%1 workspace").arg(navButtons_[page]->toolTip()), 2500);
}

void MainWindow::refreshNavigation()
{
    for (int i = 0; i < 5; ++i)
        navButtons_[i]->setChecked(i == currentPage_);
}

} // namespace chesslab::ui
