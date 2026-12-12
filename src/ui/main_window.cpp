#include "chesslab/ui/main_window.hpp"
#include "chesslab/ui/analysis_session_widget.hpp"
#include "chesslab/ui/engine_library_widget.hpp"
#include "chesslab/ui/match_session_widget.hpp"

#include <QCoreApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>

namespace chesslab::ui {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), registry_()
{
    setWindowTitle(QStringLiteral("ChessLab"));
    resize(1440, 920);
    setMinimumSize(1120, 720);
    setStyleSheet(QStringLiteral("QMainWindow,QWidget#centralwidget{background:#0f141b;color:#e6eaf0;}"));

    auto* central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralwidget"));
    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(0,0,0,0);
    root->setSpacing(0);

    auto* navigation = new QFrame(central);
    navigation->setFixedWidth(208);
    navigation->setStyleSheet(QStringLiteral("QFrame{background:#111821;border-right:1px solid #303946;}"));
    auto* nav = new QVBoxLayout(navigation);
    nav->setContentsMargins(14,18,14,16);
    nav->setSpacing(7);
    auto* brand = new QLabel(QStringLiteral("♞  ChessLab"),navigation);
    brand->setStyleSheet(QStringLiteral("font-size:17pt;font-weight:750;color:#f0f3f6;padding:4px 2px 18px;"));
    nav->addWidget(brand);

    const QStringList labels = {QStringLiteral("Analysis"),QStringLiteral("Engine Match"),
        QStringLiteral("Engines"),QStringLiteral("Databases"),QStringLiteral("Settings")};
    const QStringList icons = {QStringLiteral("◫"),QStringLiteral("⚔"),QStringLiteral("⚙"),
        QStringLiteral("▤"),QStringLiteral("☷")};
    for(int i=0;i<5;++i) {
        auto* button=new QPushButton(icons[i]+QStringLiteral("    ")+labels[i],navigation);
        button->setCheckable(true);
        button->setFixedHeight(42);
        button->setStyleSheet(QStringLiteral(
            "QPushButton{text-align:left;padding:0 12px;background:transparent;border:0;border-radius:6px;color:#aeb8c5;font-size:10pt;}"
            "QPushButton:hover{background:#202a36;color:#fff;}"
            "QPushButton:checked{background:#24352b;color:#eaffef;border-left:3px solid #55a36a;font-weight:650;}"));
        navButtons_[i]=button;
        nav->addWidget(button);
        connect(button,&QPushButton::clicked,this,[this,i]{navigate(i);});
    }
    nav->addStretch(1);
    auto* footer=new QLabel(QStringLiteral("CHESSLAB  ·  0.1.0"),navigation);
    footer->setStyleSheet(QStringLiteral("color:#657181;font-size:8pt;padding:4px;"));
    nav->addWidget(footer);

    pages_=new QStackedWidget(central);
    pages_->addWidget(new AnalysisSessionWidget(&registry_,pages_));
    pages_->addWidget(new MatchSessionWidget(&registry_,pages_));
    pages_->addWidget(new EngineLibraryWidget(&registry_,pages_));

    const auto makePlaceholder=[this](const QString& headingText,const QString& detail) {
        auto* page=new QWidget(pages_);
        auto* layout=new QVBoxLayout(page);
        layout->setContentsMargins(32,28,32,28);
        auto* heading=new QLabel(headingText,page);
        heading->setStyleSheet(QStringLiteral("font-size:22pt;font-weight:700;"));
        auto* description=new QLabel(detail,page);
        description->setWordWrap(true);
        description->setStyleSheet(QStringLiteral("color:#9aa4b2;font-size:10pt;"));
        layout->addWidget(heading);
        layout->addWidget(description);
        layout->addStretch(1);
        return page;
    };
    pages_->addWidget(makePlaceholder(QStringLiteral("Databases"),
        QStringLiteral("PGN database management will live here. Import, browse, search and organize chess games.")));
    pages_->addWidget(makePlaceholder(QStringLiteral("Settings"),
        QStringLiteral("Application-wide preferences will live here, including board appearance and default engine behaviour.")));

    root->addWidget(navigation);
    root->addWidget(pages_,1);
    setCentralWidget(central);
    navigate(0);
}

void MainWindow::navigate(int page)
{
    currentPage_=page;
    pages_->setCurrentIndex(page);
    refreshNavigation();
}

void MainWindow::refreshNavigation()
{
    for(int i=0;i<5;++i) navButtons_[i]->setChecked(i==currentPage_);
}

} // namespace chesslab::ui
