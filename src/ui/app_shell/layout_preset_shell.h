/**
 * @file layout_preset_shell.h
 * @brief Layout preset application state를 ImGui dock layout에 적용한다.
 */
#pragma once

#include "dockspace_shell.h"
#include "../../windows/application/layout_preset_service.h"
#include "../../windows/domain/window_state.h"

namespace ui::app_shell {

/**
 * @brief UI shell 경계에서 concrete dock layout API를 적용한다.
 */
class LayoutPresetShell {
public:
    static void ApplyPendingLayout(
        const DockspaceFrame& frame,
        windows::application::LayoutPreset& pendingPreset,
        windows::domain::WindowState& windowState,
        bool& shouldApplyInitialLayout,
        bool& requestModelTreeFocus,
        windows::application::FocusRequestState& focusState,
        int& resetGeometryPassesRemaining);
};

} // namespace ui::app_shell
