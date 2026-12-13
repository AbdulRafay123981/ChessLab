#pragma once

#include "chesslab/engines/engine_registry.hpp"
#include "chesslab/uci/engine_process.hpp"
#include <QWidget>

class QLabel;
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
    void configureSelected();
    void finishProbe();
    engines::EngineRegistry* registry_ = nullptr;
    QListWidget* list_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    uci::EngineProcess* probingEngine_ = nullptr;
    engines::EngineProfile pendingProfile_;
    bool probeHandshakeComplete_ = false;
    bool probeFailed_ = false;
    QString probeError_;
};
} // namespace chesslab::ui
