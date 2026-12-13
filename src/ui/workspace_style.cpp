#include "chesslab/ui/workspace_style.hpp"

namespace chesslab::ui {

QString applicationChromeStyleSheet()
{
    return QStringLiteral(R"(
        QMainWindow, QWidget#centralwidget {
            background: #17181B;
            color: #E8E6E1;
        }
        QMenuBar {
            background: #1E2024;
            color: #E8E6E1;
            border-bottom: 1px solid #2E3238;
            padding: 3px 6px;
        }
        QMenuBar::item {
            padding: 6px 10px;
            background: transparent;
            border-radius: 4px;
        }
        QMenuBar::item:selected { background: #25282D; color: #ffffff; }
        QMenu {
            background: #1E2024;
            color: #E8E6E1;
            border: 1px solid #3A3F47;
            padding: 5px;
        }
        QMenu::item { padding: 7px 28px 7px 24px; border-radius: 4px; }
        QMenu::item:selected { background: #30291f; }
        QMenu::separator {
            height: 1px;
            background: #3A3F47;
            margin: 5px 8px;
        }
        QStatusBar {
            background: #131416;
            color: #A6A29A;
            border-top: 1px solid #2E3238;
        }
        QStatusBar::item { border: 0; }
    )");
}

QString navigationRailStyleSheet()
{
    return QStringLiteral(R"(
        QFrame#navigationRail {
            background: #131416;
            border-right: 1px solid #2E3238;
        }
        QLabel#navigationBrand {
            font-size: 26pt;
            font-weight: 700;
            color: #E8E6E1;
            padding: 0;
        }
        QPushButton#navigationButton {
            text-align: center;
            padding: 0;
            background: transparent;
            border: 0;
            border-radius: 8px;
            color: #A6A29A;
        }
        QPushButton#navigationButton:hover {
            background: #25282D;
            border: 1px solid #3A3F47;
        }
        QPushButton#navigationButton:checked {
            background: #29251e;
            border: 1px solid #5A4930;
            border-left: 3px solid #C9A25E;
        }
        QPushButton#navigationButton:focus { border: 1px solid #C9A25E; }
        QLabel#navigationFooter {
            color: #7C7972;
            font-size: 7pt;
            padding: 4px;
        }
    )");
}

QString workspaceStyleSheet()
{
    return QStringLiteral(R"(
        QWidget {
            background: #17181B;
            color: #E8E6E1;
            font-family: "Segoe UI";
            font-size: 9pt;
        }
        QLabel { background: transparent; border: 0; color: #E8E6E1; }

        QLineEdit, QComboBox, QSpinBox, QDateEdit {
            background: #17181B;
            color: #E8E6E1;
            border: 1px solid #3A3F47;
            border-radius: 6px;
            padding: 5px 10px;
            min-height: 24px;
            selection-background-color: #39495d;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDateEdit:focus { border: 1px solid #C9A25E; }
        QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled, QDateEdit:disabled {
            color: #A6A29A; background: #25282D;
        }
        QLineEdit::placeholder { color: #7C7972; }
        QComboBox::drop-down { width: 28px; border: 0; }
        QComboBox::down-arrow {
            image: none; width: 0; height: 0;
            border-left: 4px solid transparent;
            border-right: 4px solid transparent;
            border-top: 5px solid #a6a29a;
        }
        QComboBox:disabled::down-arrow { border-top-color: #697078; }
        QComboBox QAbstractItemView {
            background: #1E2024; color: #E8E6E1; selection-background-color: #3A3021;
        }
        QSpinBox::up-button, QSpinBox::down-button {
            width: 20px; border: 0; background: transparent;
        }
        QSpinBox::up-arrow {
            image: none; width: 0; height: 0;
            border-left: 4px solid transparent;
            border-right: 4px solid transparent;
            border-bottom: 5px solid #a6a29a;
        }
        QSpinBox::down-arrow {
            image: none; width: 0; height: 0;
            border-left: 4px solid transparent;
            border-right: 4px solid transparent;
            border-top: 5px solid #a6a29a;
        }

        QPushButton {
            background: #25282D; color: #E8E6E1; border: 1px solid #3A3F47;
            border-radius: 6px; padding: 5px 12px; min-height: 24px; font-weight: 600;
        }
        QPushButton:hover { background: #30291f; border-color: #5A4930; }
        QPushButton:pressed { background: #211d18; }
        QPushButton:disabled { color: #a6a29a; background: #25282D; border-color: #3a3f47; }
        QPushButton:focus { border: 1px solid #c9a25e; }

        QGroupBox, QFrame#analysisCard {
            background: #1E2024; border: 1px solid #2E3238; border-radius: 8px;
        }
        QGroupBox {
            margin-top: 0; padding: 24px 10px 10px; color: #E8E6E1; font-weight: 650;
        }
        QGroupBox::title {
            subcontrol-origin: padding; subcontrol-position: top left;
            left: 10px; top: 6px; padding: 0; color: #E8E6E1;
        }


        QLabel#analysisSectionTitle { color:#E8E6E1; font-size:10pt; font-weight:650; }
        QLabel#analysisEyebrow { color:#A6A29A; font-size:8pt; font-weight:650; letter-spacing:0.5px; }
        QLabel#analysisEngineBadge {
            color:#E8E6E1; background:#25282D; border:1px solid #3A3F47;
            border-radius:10px; padding:3px 8px; font-size:8pt;
        }
        QLabel#analysisEvaluation {
            color:#E8E6E1; font-size:29pt; font-weight:700;
            font-family:"Consolas","Cascadia Mono",monospace;
        }
        QFrame#analysisStatTile { background:#25282D; border:1px solid #2E3238; border-radius:6px; }
        QLabel#analysisMetricValue {
            color:#E8E6E1; font-size:18pt; font-weight:650;
            font-family:"Consolas","Cascadia Mono",monospace;
        }
        QFrame#analysisPvPanel { background:#1A1C20; border:1px solid #3A3F47; border-radius:6px; }
        QLabel#analysisPvHeading { color:#A6A29A; font-size:8pt; font-weight:650; letter-spacing:0.5px; }
        QTableWidget#analysisPvTable {
            background:#1A1C20; color:#E8E6E1; border:0;
            gridline-color:#2E3238; alternate-background-color:#22252A;
        }
        QTableWidget#analysisPvTable::item { padding:6px 8px; }
        QTableWidget#analysisPvTable::item:selected { background:#3A3021; color:#F0E5CF; }
        QTableWidget#analysisPvTable QHeaderView::section {
            background:#25282D; color:#A6A29A; border:0;
            border-bottom:1px solid #3A3F47; padding:6px 8px;
        }
        QListWidget#analysisMoveList { background:#1A1C20; border:1px solid #2E3238; border-radius:5px; padding:3px; }
        QListWidget#analysisMoveList::item { padding:4px 6px; color:#E8E6E1; }
        QListWidget#analysisMoveList::item:selected { background:#3A3021; color:#F0E5CF; }
        QPushButton#pauseResumeButton { background:#3A3021; border:1px solid #6A5433; color:#F0E5CF; }
        QPushButton#pauseResumeButton:hover { background:#463923; border-color:#8A6C3E; }
        QPushButton#pauseResumeButton:pressed { background:#2C251B; }
        QLabel#analysisStatus {
            color:#C7C2B8; background:#1E2024; border:1px solid #2E3238;
            border-radius:5px; padding:4px 10px;
        }


        QFrame#matchPlayerStrip {
            background:#1E2024; border:1px solid #3A3F47; border-radius:6px;
        }
        QLabel#matchPlayerName { color:#E8E6E1; font-weight:600; }
        QLabel#matchClock {
            color:#E8E6E1; font-size:17pt; font-weight:700;
            font-family:"Consolas","Cascadia Mono",monospace;
        }
        QGroupBox#matchSection {
            background:#1E2024; border:1px solid #2E3238; border-radius:8px;
        }
        QGroupBox#matchSection::title {
            color:#E8E6E1; font-size:10pt; font-weight:650;
        }
        QLabel#matchFieldLabel {
            color:#A6A29A; font-size:8pt; font-weight:650;
            letter-spacing:0.4px;
        }
        QLabel#matchTelemetryValue { color:#E8E6E1; font-size:9pt; }
        QLabel#matchTelemetrySide {
            color:#A6A29A; font-size:8pt; font-weight:700;
        }
        QTableWidget#matchMoveTable {
            background:#1A1C20; color:#E8E6E1; border:0;
            gridline-color:#2E3238; alternate-background-color:#22252A;
        }
        QTableWidget#matchMoveTable::item { padding:5px 8px; }
        QTableWidget#matchMoveTable QHeaderView::section {
            background:#25282D; color:#A6A29A; border:0;
            border-bottom:1px solid #3A3F47; padding:6px 8px;
        }
        QPushButton#startButton {
            background:#3A3021; border:1px solid #6A5433; color:#F0E5CF;
        }
        QPushButton#startButton:hover { background:#463923; border-color:#8A6C3E; }
        QPushButton#startButton:pressed { background:#2C251B; }
        QPushButton#stopButton {
            background:#25282D; border:1px solid #3A3F47; color:#C7C2B8;
        }
        QPushButton#stopButton:hover { background:#30291f; border-color:#5A4930; }
        QLabel#matchStatus {
            color:#C7C2B8; background:#1E2024; border:1px solid #2E3238;
            border-radius:5px; padding:4px 10px;
        }

        QLabel#libraryPageTitle { color:#E8E6E1; font-size:22pt; font-weight:700; }
        QLabel#libraryPageDescription { color:#A6A29A; font-size:10pt; }
        QLabel#libraryPageStatus { color:#A6A29A; font-size:9pt; }
        QListWidget#engineLibraryList {
            background:#1E2024; border:1px solid #2E3238; border-radius:8px; padding:8px;
        }
        QListWidget#engineLibraryList::item {
            padding:12px; color:#E8E6E1; border-bottom:1px solid #2E3238;
        }
        QListWidget#engineLibraryList::item:selected {
            background:#30291f; color:#F0E5CF;
        }
        QPushButton#primaryAction {
            background:#3A3021; border:1px solid #6A5433; color:#F0E5CF;
        }
        QPushButton#primaryAction:hover { background:#463923; border-color:#8A6C3E; }
        QFrame#libraryCard {
            background:#1E2024; border:1px solid #2E3238; border-radius:9px;
        }
        QListWidget#savedGamesList {
            background:#131416; color:#E8E6E1; border:1px solid #2E3238;
            border-radius:6px; padding:5px;
        }
        QListWidget#savedGamesList::item { padding:10px 8px; border-bottom:1px solid #25282D; }
        QListWidget#savedGamesList::item:selected { background:#30291f; color:#F0E5CF; }
        QLabel#savedGamesEmptyState {
            color:#A6A29A; background:#131416; border:1px dashed #3A3F47;
            border-radius:7px; padding:24px; font-size:10pt;
        }
        QLabel#savedGamesCount { color:#A6A29A; }
        QCheckBox { color:#E8E6E1; spacing:8px; }
        QCheckBox::indicator {
            width:16px; height:16px; border-radius:4px;
            background:#131416; border:1px solid #7C7972;
        }
        QCheckBox::indicator:hover { border-color:#C9A25E; }
        QCheckBox::indicator:checked { background:#C9A25E; border:1px solid #C9A25E; }
        QCheckBox::indicator:disabled { background:#25282D; border-color:#3A3F47; }

        QGroupBox#settingsSection {
            background:#1E2024; border:1px solid #2E3238; border-radius:8px;
            margin-top:0; padding:24px 14px 14px;
        }
        QGroupBox#settingsSection::title {
            subcontrol-origin:padding; subcontrol-position:top left;
            left:14px; top:7px; color:#E8E6E1; font-size:10pt; font-weight:650;
        }
        QLabel#settingsFieldLabel { color:#E8E6E1; font-size:9pt; font-weight:600; }
        QLabel#settingsPageNote { color:#A6A29A; font-size:9pt; }
        QScrollBar:vertical { background: transparent; width: 8px; margin: 2px 0; }
        QScrollBar::handle:vertical {
            background: #3A3F47; border-radius: 4px; min-height: 24px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QSplitter::handle { background: #2E3238; width: 1px; }
        QSplitter::handle:hover { background: #3A3F47; }

        QTabWidget#analysisWorkspaceTabs::pane {
            background:#1E2024; border:1px solid #2E3238; border-radius:7px;
            top:-1px;
        }
        QTabWidget#analysisWorkspaceTabs QTabBar::tab {
            background:#17181B; color:#A6A29A; padding:9px 15px;
            border:1px solid transparent; border-bottom:2px solid transparent;
            min-width:72px; min-height:30px; margin-right:5px;
        }
        QTabWidget#analysisWorkspaceTabs QTabBar::tab:selected {
            background:#1E2024; color:#E8E6E1;
            border-bottom:2px solid #C9A25E;
        }
        QTabWidget#analysisWorkspaceTabs QTabBar::tab:hover:!selected {
            background:#25282D; color:#E8E6E1;
        }
        QTabWidget#analysisSectionTabs::pane {
            background:transparent; border:0;
        }
        QTabWidget#analysisSectionTabs QTabBar::tab {
            background:#17181B; color:#A6A29A; padding:12px 9px;
            border:1px solid #2E3238; border-radius:5px;
            min-height:54px; min-width:58px; margin:3px 0;
        }
        QWidget#analysisSideRail {
            background:#17181B; border-left:1px solid #2E3238;
        }
        QPushButton#analysisSideTab {
            background:transparent; color:#A6A29A; border:0;
            border-radius:5px; padding:8px 5px; font-weight:500;
            text-align:center;
        }
        QPushButton#analysisSideTab:hover { background:#25282D; color:#E8E6E1; }
        QPushButton#analysisSideTab:checked {
            background:#30291f; color:#F0E5CF;
            border:1px solid #6A5433; border-left:3px solid #C9A25E;
        }
        QFrame#analysisMoveNavigation {
            background:#1E2024; border:1px solid #2E3238; border-radius:7px;
        }
        QLabel#analysisInfoText { color:#A6A29A; font-size:10pt; line-height:1.5; }

        QTableWidget {
            background: transparent; color: #E8E6E1; border: 0;
            gridline-color: #2E3238; alternate-background-color: #151c25;
        }
        QTableWidget::item { padding: 4px 8px; }
        QHeaderView::section {
            background: #1E2024; color: #A6A29A; border: 0;
            border-bottom: 1px solid #2E3238; padding: 6px 8px;
        }
    )");
}

} // namespace chesslab::ui
