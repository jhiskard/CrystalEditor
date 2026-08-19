/**
 * @file dockspace_shell.cpp
 * @brief 최상위 DockSpace parent window 렌더링 helper 구현.
 */

#include "dockspace_shell.h"

#include <imgui_internal.h>

namespace ui::app_shell {
namespace {

ImGuiDockNodeFlags& DockspaceFlags() {
    static ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_None;
    return dockspaceFlags;
}

} // namespace

DockspaceFrame DockspaceShell::Begin(bool fullDockSpace) {
    ImGuiDockNodeFlags& dockspaceFlags = DockspaceFlags();

    // Phase 4 책임 분리: parent DockSpace window setup만 shell helper가 소유한다.
    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
    if (fullDockSpace) {
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        windowFlags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
        windowFlags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
    }
    else {
        dockspaceFlags &= ~ImGuiDockNodeFlags_PassthruCentralNode;
    }

    if (dockspaceFlags & ImGuiDockNodeFlags_PassthruCentralNode) {
        windowFlags |= ImGuiWindowFlags_NoBackground;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("DockSpace", nullptr, windowFlags);
    ImGui::PopStyleVar();

    if (fullDockSpace) {
        ImGui::PopStyleVar(2);
    }

    ImGuiIO& io = ImGui::GetIO();

    DockspaceFrame frame {};
    frame.dockspaceId = ImGui::GetID("DockSpace");
    frame.dockspaceFlags = dockspaceFlags;
    frame.dockingEnabled = (io.ConfigFlags & ImGuiConfigFlags_DockingEnable) != 0;
    return frame;
}

void DockspaceShell::SubmitDockspace(const DockspaceFrame& frame) {
    if (frame.dockingEnabled) {
        ImGui::DockSpace(frame.dockspaceId, ImVec2(0.0f, 0.0f), frame.dockspaceFlags);
    }
}

void DockspaceShell::End() {
    ImGui::End();
}

} // namespace ui::app_shell
