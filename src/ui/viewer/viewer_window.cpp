/**
 * @file viewer_window.cpp
 * @brief Viewer ImGui window wrapper와 overlay 배치를 구현한다.
 */
#include "viewer_window.h"

#include "toolbar.h"
#include "../../icon/FontAwesome6.h"
#include "../../viewer/application/viewer_input_dispatcher.h"

#include <cstdint>

#include <imgui_internal.h>

namespace ui::viewer {

void ApplyViewerWindowLayout(ViewerWindowLayoutState& state) {
    // Phase 10 계약 보존: App reset layout과 최초 Viewer placement 순서를 기존 Render()와 동일하게 유지한다.
    if (state.hasForcedWindowLayout && state.forcedWindowLayoutFramesRemaining > 0) {
        ImGui::SetNextWindowDockID(0, ImGuiCond_Always);
        ImGui::SetNextWindowPos(state.forcedWindowPos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(state.forcedWindowSize, ImGuiCond_Always);
        state.firstRender = false;
        state.requestInitialLayout = false;
        --state.forcedWindowLayoutFramesRemaining;
        if (state.forcedWindowLayoutFramesRemaining <= 0) {
            state.hasForcedWindowLayout = false;
        }
        return;
    }

    if (state.firstRender || state.requestInitialLayout) {
        const ImGuiCond cond =
            state.requestInitialLayout ? ImGuiCond_Always : ImGuiCond_FirstUseEver;
        state.firstRender = false;
        state.requestInitialLayout = false;

        const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(center, cond, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(state.preferredSize, cond);
    }
}

ViewerWindowFrame BeginViewerWindow(bool* openWindow) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin(ICON_FA6_DISPLAY "  Viewer", openWindow, ImGuiWindowFlags_NoScrollbar);

    ViewerWindowFrame frame {};
    frame.windowPos = ImGui::GetWindowPos();
    frame.viewportPos = ImGui::GetCursorStartPos();
    frame.contentSize = ImGui::GetContentRegionAvail();
    return frame;
}

void RenderViewerTextureAndOverlays(
    uint32_t colorTexture,
    int32_t width,
    int32_t height,
    const ImVec2& contentSize) {
    ImGui::Image(
        (ImTextureID)(intptr_t)colorTexture,
        ImVec2(static_cast<float>(width), static_cast<float>(height)),
        ImVec2(0.0f, 1.0f),
        ImVec2(1.0f, 0.0f));

    Toolbar::Instance().Render(contentSize);
    ::viewer::application::ViewerInputDispatcher::RenderFeatureModeOverlay();
}

bool IsViewerWindowHovered() {
    return ImGui::IsWindowHovered();
}

void EndViewerWindow() {
    ImGui::End();
    ImGui::PopStyleVar();
}

} // namespace ui::viewer
