/**
 * @file structure_import_dialogs.cpp
 * @brief File import 관련 ImGui modal renderer를 구현한다.
 */
#include "structure_import_dialogs.h"

#include <cfloat>
#include <imgui.h>

namespace ui::file {

void RenderStructureImportDialogs(
    StructureImportDialogState state,
    const StructureImportDialogCallbacks& callbacks) {
    if (state.showStructureReplacePopup) {
        ImGui::OpenPopup("Clear Current Data and Import?");
        state.showStructureReplacePopup = false;
    }
    ImGui::SetNextWindowSizeConstraints(ImVec2(520.0f, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
    if (ImGui::BeginPopupModal("Clear Current Data and Import?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("Viewer is not empty.");
        ImGui::TextWrapped("Do you want to clear all current data and continue importing?");

        if (ImGui::Button("Yes")) {
            if (callbacks.confirmSceneReplace) {
                callbacks.confirmSceneReplace();
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("No")) {
            if (callbacks.cancelSceneReplace) {
                callbacks.cancelSceneReplace();
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (state.showStructureImportErrorPopup) {
        ImGui::OpenPopup("Import Structure Failed");
        state.showStructureImportErrorPopup = false;
    }
    ImGui::SetNextWindowSizeConstraints(ImVec2(540.0f, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
    if (ImGui::BeginPopupModal("Import Structure Failed", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (!state.structureImportErrorTitle.empty()) {
            ImGui::TextUnformatted(state.structureImportErrorTitle.c_str());
            ImGui::Separator();
        }
        if (state.structureImportErrorMessage.empty()) {
            ImGui::TextWrapped("The selected structure file could not be imported.");
        } else {
            ImGui::TextWrapped("%s", state.structureImportErrorMessage.c_str());
        }
        if (ImGui::Button("OK")) {
            if (callbacks.closeImportError) {
                callbacks.closeImportError();
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (state.showXsfGridReplacePopup) {
        ImGui::OpenPopup("Replace Atoms and Cell?");
        state.showXsfGridReplacePopup = false;
    }
    if (ImGui::BeginPopupModal("Replace Atoms and Cell?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("Existing atoms or unit cell detected.");
        ImGui::TextWrapped("Replace them with ATOMS data from the XSF grid file?");

        if (ImGui::Button("Yes")) {
            if (callbacks.confirmXsfGridReplace) {
                callbacks.confirmXsfGridReplace();
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("No")) {
            if (callbacks.cancelXsfGridReplace) {
                callbacks.cancelXsfGridReplace();
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (state.showXsfGridCellWarningPopup) {
        ImGui::OpenPopup("XSF Cell Warning");
        state.showXsfGridCellWarningPopup = false;
    }
    if (ImGui::BeginPopupModal("XSF Cell Warning", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (state.xsfGridCellWarningText.empty()) {
            ImGui::TextWrapped("Cell vectors differ across DATAGRID_3D blocks.");
        } else {
            ImGui::TextWrapped("%s", state.xsfGridCellWarningText.c_str());
        }
        if (ImGui::Button("OK")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

} // namespace ui::file
