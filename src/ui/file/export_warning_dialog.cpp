/**
 * @file export_warning_dialog.cpp
 * @brief File export warning ImGui modal renderer를 구현한다.
 */
#include "export_warning_dialog.h"

#include <imgui.h>

namespace ui::file {

void RenderExportWarningDialog(ExportWarningDialogState state) {
    if (state.showWarningPopup) {
        ImGui::OpenPopup("Export Warning");
        state.showWarningPopup = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(420, 200), ImGuiCond_Appearing);

    if (ImGui::BeginPopupModal("Export Warning", nullptr,
                               ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        if (!state.warningText.empty()) {
            ImGui::TextWrapped("%s", state.warningText.c_str());
        } else {
            ImGui::TextWrapped("Export is available only when exactly one structure is loaded.");
        }

        if (ImGui::Button("OK")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

} // namespace ui::file
