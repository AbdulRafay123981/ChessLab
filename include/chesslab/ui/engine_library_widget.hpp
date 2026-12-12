#pragma once

#include "chesslab/engines/engine_registry.hpp"
#include <QWidget>

class QListWidget;

namespace chesslab::ui {
class EngineLibraryWidget final : public QWidget {
    Q_OBJECT
public:
    explicit EngineLibraryWidget(engines::EngineRegistry* registry, QWidget* parent = nullptr);
private:
    void refresh();
    void importEngine();
    void removeSelected();
    engines::EngineRegistry* registry_ = nullptr;
    QListWidget* list_ = nullptr;
};
} // namespace chesslab::ui
