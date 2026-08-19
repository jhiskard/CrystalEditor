/**
 * @file layout_bar.cpp
 * @brief Layout preset button renderer 구현.
 */

#include "layout_bar.h"

#include <imgui.h>

namespace ui::app_shell {
namespace {

void AddTooltip(const char* label, const char* desc) {
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
        ImGui::TextUnformatted(label);
        if (desc) {
            ImGui::Separator();
            ImGui::TextDisabled("%s", desc);
        }
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void RequestLayout(
    const LayoutBarActions& actions,
    windows::application::LayoutPreset preset) {
    if (actions.requestLayout) {
        actions.requestLayout(preset);
    }
}

} // namespace

void LayoutBar::Render(const LayoutBarActions& actions) {
    using windows::application::LayoutPreset;

    ImGui::Separator();
    if (ImGui::SmallButton("Layout 1")) {
        RequestLayout(actions, LayoutPreset::DefaultFloating);
    }
    AddTooltip("Layout 1", "Viewer window uses the default floating placement.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Layout 2")) {
        RequestLayout(actions, LayoutPreset::DockRight);
    }
    AddTooltip("Layout 2", "Left 30%: Model Tree/tool windows, Right 15%: Charge Density(top)+Plane(bottom), Center: Viewer.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Layout 3")) {
        RequestLayout(actions, LayoutPreset::DockBottom);
    }
    AddTooltip("Layout 3", "Dock Viewer (60%) top -- Model Tree and split tool windows (40%) bottom.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset")) {
        RequestLayout(actions, LayoutPreset::ResetDocking);
    }
    AddTooltip("Reset", "Reset docking and restore default window geometry.");
}

} // namespace ui::app_shell
