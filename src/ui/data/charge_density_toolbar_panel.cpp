/**
 * @file charge_density_toolbar_panel.cpp
 * @brief Viewer toolbar simple charge density controls renderer 구현.
 */
#include "charge_density_toolbar_panel.h"

#include "ui/app_shell/app_runtime.h"
#include "../../data/application/data_actions.h"
#include "../icons/FontAwesome6.h"

#include <imgui.h>

namespace ui::data {

void ChargeDensityToolbarPanel::Render() {
    auto state = ::data::application::DataActions::GetSimpleToolbarState();
    if (!state.available) {
        return;
    }

    float level = state.levelPercent * 100.0f;

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 6.0f));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.1f, 0.2f, 0.3f, 0.2f));

    const char* playIcon = state.playing ? ICON_FA6_PAUSE : ICON_FA6_PLAY;
    const char* playTooltip = state.playing
        ? "Pause animation"
        : "Play from current charge density level";

    if (ImGui::Button(playIcon, ImVec2(46.0f, 46.0f))) {
        if (state.playing) {
            ::data::application::DataActions::StopSimpleAnimation();
        } else {
            ::data::application::DataActions::StartSimpleAnimation(10.0f);
        }
    }
    App::AddTooltip("Play/Pause", playTooltip);

    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    ImGui::SameLine();

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 6.0f));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.15f, 0.25f));

    if (ImGui::Button(ICON_FA6_ROTATE_LEFT, ImVec2(46.0f, 46.0f))) {
        ::data::application::DataActions::RestartSimpleAnimation(10.0f);
    }
    App::AddTooltip("Restart", "Restart charge density animation from beginning");

    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    ImGui::SameLine();

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 4.0f));
    ImGui::PushItemWidth(120.0f);

    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.1f, 0.1f, 0.1f, 0.6f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.2f, 0.2f, 0.2f, 0.7f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.3f, 0.3f, 0.3f, 0.8f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.4f, 0.7f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(0.5f, 0.8f, 1.0f, 1.0f));

    const float sliderHeight = ImGui::GetFrameHeight();
    const float buttonHeight = 46.0f;
    const float offsetY = (buttonHeight - sliderHeight) * 0.5f;
    const ImVec2 cursorPos = ImGui::GetCursorPos();
    ImGui::SetCursorPosY(cursorPos.y + offsetY);

    if (ImGui::SliderFloat("##DensityLevel", &level, 0.0f, 100.0f, "%.0f%%")) {
        ::data::application::DataActions::StopSimpleAnimation();
        ::data::application::DataActions::SetSimpleLevelPercent(level / 100.0f, true);
    }

    ImGui::PopStyleColor(5);
    ImGui::PopItemWidth();
    ImGui::PopStyleVar();

    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Charge density level: %.1f%%\nDrag to adjust manually",
            level);
    }
}

} // namespace ui::data
