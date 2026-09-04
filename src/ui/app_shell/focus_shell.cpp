/**
 * @file focus_shell.cpp
 * @brief Window focus application state를 ImGui focus 호출에 연결한다.
 */
#include "focus_shell.h"

#include <imgui.h>

namespace ui::app_shell {

void FocusShell::ApplyModelTreeFocusRequest(
    bool& requestModelTreeFocus,
    const windows::domain::WindowState& windowState) {
    if (const char* title =
            windows::application::FocusService::ConsumeModelTreeFocusRequest(
                requestModelTreeFocus,
                windowState)) {
        ImGui::SetWindowFocus(title);
    }
}

void FocusShell::ApplyPendingFocus(
    windows::application::FocusRequestState& state,
    const windows::domain::WindowState& windowState) {
    if (const char* title =
            windows::application::FocusService::ConsumePendingFocusTarget(
                state,
                windowState)) {
        ImGui::SetWindowFocus(title);
    }
}

} // namespace ui::app_shell
