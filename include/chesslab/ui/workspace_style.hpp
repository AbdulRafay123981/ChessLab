#pragma once

#include <QString>

namespace chesslab::ui {

// Shared visual language for the Match and Analysis workspaces.
[[nodiscard]] QString workspaceStyleSheet();

// Application chrome is kept separate from workspace-specific controls.
[[nodiscard]] QString applicationChromeStyleSheet();
[[nodiscard]] QString navigationRailStyleSheet();

} // namespace chesslab::ui
