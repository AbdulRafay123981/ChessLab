#include "chesslab/ui/workspace_style.hpp"

namespace chesslab::ui {

QString workspaceStyleSheet()
{
    return QStringLiteral(R"(
        QWidget {
            background: #0f141b;
            color: #e6eaf0;
            font-family: "Segoe UI";
            font-size: 9pt;
        }
        QLabel { background: transparent; border: 0; color: #e6eaf0; }

        QLineEdit, QComboBox, QSpinBox {
            background: #0f141b;
            color: #e6eaf0;
            border: 1px solid #394454;
            border-radius: 6px;
            padding: 5px 10px;
            min-height: 24px;
            selection-background-color: #39495d;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border: 1px solid #65758a; }
        QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled {
            color: #9aa4b2; background: #171d26;
        }
        QLineEdit::placeholder { color: #7d8590; }
        QComboBox::drop-down { width: 28px; border: 0; }
        QComboBox::down-arrow {
            image: none; width: 0; height: 0;
            border-left: 4px solid transparent;
            border-right: 4px solid transparent;
            border-top: 5px solid #a6a29a;
        }
        QComboBox:disabled::down-arrow { border-top-color: #697078; }
        QComboBox QAbstractItemView {
            background: #1a212c; color: #e6eaf0; selection-background-color: #315b42;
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
            background: #202a36; color: #e6eaf0; border: 1px solid #394454;
            border-radius: 6px; padding: 5px 12px; min-height: 24px; font-weight: 600;
        }
        QPushButton:hover { background: #2a3645; }
        QPushButton:pressed { background: #17202a; }
        QPushButton:disabled { color: #a6a29a; background: #24262a; border-color: #3a3f47; }
        QPushButton:focus { border: 1px solid #c9a25e; }

        QGroupBox, QFrame#analysisCard {
            background: #1a212c; border: 1px solid #2a3340; border-radius: 8px;
        }
        QGroupBox {
            margin-top: 0; padding: 24px 10px 10px; color: #c9d1d9; font-weight: 650;
        }
        QGroupBox::title {
            subcontrol-origin: padding; subcontrol-position: top left;
            left: 10px; top: 6px; padding: 0; color: #c9d1d9;
        }

        QScrollBar:vertical { background: transparent; width: 8px; margin: 2px 0; }
        QScrollBar::handle:vertical {
            background: #465364; border-radius: 4px; min-height: 24px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QSplitter::handle { background: #303b49; width: 1px; }
        QSplitter::handle:hover { background: #465364; }

        QTableWidget {
            background: transparent; color: #e6eaf0; border: 0;
            gridline-color: #303b49; alternate-background-color: #151c25;
        }
        QTableWidget::item { padding: 4px 8px; }
        QHeaderView::section {
            background: #141b24; color: #9aa4b2; border: 0;
            border-bottom: 1px solid #303b49; padding: 6px 8px;
        }
    )");
}

} // namespace chesslab::ui
