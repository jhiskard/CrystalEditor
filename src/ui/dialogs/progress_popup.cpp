/**
 * @file progress_popup.cpp
 * @brief loading progress modal renderer 구현.
 */

#include "progress_popup.h"

#include <cstdio>

#include <imgui.h>

namespace ui::dialogs {

void ProgressPopup::Render(const ProgressPopupState& state) {
    ImGui::OpenPopup(state.title.c_str());

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal(
            state.title.c_str(),
            nullptr,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
        ImGui::Text("%s", state.text.c_str());

        char progressText[32];
        std::snprintf(progressText, sizeof(progressText), "%.1f%%", state.progress * 100.0f);

        ImGui::ProgressBar(state.progress, ImVec2(-1, 0), progressText);
        ImGui::EndPopup();
    }
}

void ProgressPopup::ResetForShow(ProgressPopupState& state) {
    state.progress = 0.0f;
}

void ProgressPopup::ResetForHide(ProgressPopupState& state) {
    state.title = "Loading...";
    state.text = "Loading...";
}

} // namespace ui::dialogs
