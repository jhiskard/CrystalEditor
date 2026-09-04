/**
 * @file focus_shell.h
 * @brief Window focus application state를 ImGui focus 호출에 연결한다.
 */
#pragma once

#include "../../windows/application/focus_service.h"
#include "../../windows/domain/window_state.h"

namespace ui::app_shell {

/**
 * @brief UI shell 경계에서 concrete focus API를 적용한다.
 */
class FocusShell {
public:
    static void ApplyModelTreeFocusRequest(
        bool& requestModelTreeFocus,
        const windows::domain::WindowState& windowState);

    static void ApplyPendingFocus(
        windows::application::FocusRequestState& state,
        const windows::domain::WindowState& windowState);
};

} // namespace ui::app_shell
