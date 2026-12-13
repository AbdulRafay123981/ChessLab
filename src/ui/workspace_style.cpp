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
            font-size: 17pt;
            font-weight: 750;
            color: #E8E6E1;
            padding: 4px 2px 18px;
        }
        QPushButton#navigationButton {
            text-align: left;
            padding: 0 12px;
            background: transparent;
            border: 0;
            border-radius: 6px;
            color: #A6A29A;
            font-size: 10pt;
        }
        QPushButton#navigationButton:hover {
            background: #25282D;
            color: #E8E6E1;
        }
        QPushButton#navigationButton:checked {
            background: #29251e;
            color: #f0e5cf;
            border-left: 3px solid #c9a25e;
            font-weight: 650;
        }
        QLabel#navigationFooter {
            color: #7C7972;
            font-size: 8pt;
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

        QLineEdit, QComboBox, QSpinBox {
            background: #17181B;
            color: #E8E6E1;
            border: 1px solid #3A3F47;
            border-radius: 6px;
            padding: 5px 10px;
            min-height: 24px;
            selection-background-color: #39495d;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border: 1px solid #65758a; }
        QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled {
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
        QPushButton:hover { background: #2a3645; }
        QPushButton:pressed { background: #17202a; }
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

        QScrollBar:vertical { background: transparent; width: 8px; margin: 2px 0; }
        QScrollBar::handle:vertical {
            background: #3A3F47; border-radius: 4px; min-height: 24px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QSplitter::handle { background: #2E3238; width: 1px; }
        QSplitter::handle:hover { background: #3A3F47; }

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
