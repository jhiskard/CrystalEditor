/**
 * @file about_dialog.cpp
 * @brief About Crystal Viewer modal renderer 구현.
 */

#include "about_dialog.h"

#include "../icons/FontAwesome6.h"
#include "../../platform/build_profile.h"

#include <imgui.h>

namespace ui::dialogs {

void AboutDialog::Render(bool& showPopup) {
    ImGui::OpenPopup("About Crystal Viewer");

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(580, 470), ImGuiCond_Appearing);

    if (ImGui::BeginPopupModal("About Crystal Viewer", &showPopup,
                               ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {

        ImGui::Dummy(ImVec2(0, 25));

        float windowWidth = ImGui::GetWindowSize().x;

        const char* title = ICON_FA6_ATOM "  Crystal Viewer";

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.8f, 1.0f, 1.0f));
        float originalScale = ImGui::GetFont()->Scale;
        ImGui::GetFont()->Scale = 1.8f;
        ImGui::PushFont(ImGui::GetFont());

        float titleWidth = ImGui::CalcTextSize(title).x;
        ImGui::SetCursorPosX((windowWidth - titleWidth) * 0.5f);
        ImGui::Text("%s", title);

        ImGui::GetFont()->Scale = originalScale;
        ImGui::PopFont();
        ImGui::PopStyleColor();

        ImGui::Dummy(ImVec2(0, 8));
        const char* version = "Version 1.1";
        float versionWidth = ImGui::CalcTextSize(version).x;
        ImGui::SetCursorPosX((windowWidth - versionWidth) * 0.5f);
        ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "%s", version);

        ImGui::Dummy(ImVec2(0, 20));
        ImGui::Separator();
        ImGui::Dummy(ImVec2(0, 20));

        const char* copyright = "Copyright (c) 2026 by KISTI";
        float copyrightWidth = ImGui::CalcTextSize(copyright).x;
        ImGui::SetCursorPosX((windowWidth - copyrightWidth) * 0.5f);
        ImGui::Text("%s", copyright);

        ImGui::Dummy(ImVec2(0, 5));
        const char* subtitle = "Korea Institute of Science and Technology Information";
        float subtitleWidth = ImGui::CalcTextSize(subtitle).x;
        ImGui::SetCursorPosX((windowWidth - subtitleWidth) * 0.5f);
        ImGui::TextDisabled("%s", subtitle);

        // Phase 12 계약 보존: About renderer 표시 구조와 build target 계약은 유지하고 진행 상태 문자열만 갱신한다.
        const char* refactoringPhase = "Phase 12";
        const char* phaseTitle = "No-Handoff Final Structure Teardown";
        const char* phaseStatus = "blocker removal in progress";
        const char* planVersion = "Phase 12 Blocker Removal Code Modification Plan";
        const char* phaseUpdated = "2026-09-17";
        const char* phaseProgress = "Completed through P12-P";
        const char* phaseNext = "Next package: P12-Q App shell composition boundary";
        const char* phaseSummary =
            "P12-O closed Build/Edit/Toolbar UI boundary; P12-P closed Charge Density/Data UI boundary; remaining UI residual: app_runtime.cpp";

        ImGui::Dummy(ImVec2(0, 14));
        ImGui::Separator();
        ImGui::Dummy(ImVec2(0, 10));

        ImGui::TextDisabled("Refactoring information");
        ImGui::Text("Phase: %s", refactoringPhase);
        ImGui::Text("Status: %s", phaseStatus);
        ImGui::Text("Build target: %s", platform::BuildProfileName());
        ImGui::Text("Plan: %s", planVersion);
        ImGui::Text("Updated: %s", phaseUpdated);
        ImGui::Text("Progress: %s", phaseProgress);
        ImGui::TextWrapped("%s", phaseNext);
        ImGui::TextWrapped("Title: %s", phaseTitle);
        ImGui::TextWrapped("Summary: %s", phaseSummary);

        ImGui::Dummy(ImVec2(0, 18));

        float buttonWidth = 120.0f;
        ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
        if (ImGui::Button("Close", ImVec2(buttonWidth, 32))) {
            showPopup = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

} // namespace ui::dialogs
