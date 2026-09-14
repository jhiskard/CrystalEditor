/**
 * @file bz_plot_ui.cpp
 * @brief BZ path 입력, option 변경, BZ/crystal mode 전환, special point table을 구현한다.
 */
#include "bz_plot_ui.h"

#include "ui/app_shell/app_runtime.h"
#include "../../config/log_config.h"
#include "../../utilities/application/utilities_actions.h"

#include <algorithm>
#include <imgui.h>
#include <string>

namespace ui::utilities {

BZPlotUI::BZPlotUI() {
    SPDLOG_DEBUG("BZPlotUI initialized");
}

void BZPlotUI::SetShowingBZ(bool showing) {
    // 외부 lifecycle에서 BZ actor가 정리된 경우 UI status와 오류 메시지도 함께 정리한다.
    m_state.showingBZ = showing;
    if (!m_state.showingBZ) {
        m_state.lastErrorMessage.clear();
    }
}

void BZPlotUI::syncModeState() {
    const bool actualMode =
        ::utilities::application::UtilitiesActions::IsBrillouinZoneModeActive();
    if (!actualMode && m_state.showingBZ) {
        SetShowingBZ(false);
        return;
    }
    m_state.showingBZ = actualMode;
}

::utilities::brillouin_zone::BrillouinZoneOptions BZPlotUI::currentOptions() const {
    ::utilities::brillouin_zone::BrillouinZoneOptions options {};
    options.path = m_pathInput;
    options.npoints = m_npointsInput;
    options.showVectors = m_showVectors;
    options.showLabels = m_showLabels;
    return options;
}

void BZPlotUI::render() {
    syncModeState();

    // Phase 9 계약 보존: section 내 UI 순서와 label을 Phase 8과 동일하게 유지한다.
    renderBandpathConfig();
    ImGui::Spacing();
    renderOptions();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    renderToggleAndClearButtons();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    renderStatus();
    ImGui::Spacing();
    renderSpecialPointsTable();
}

void BZPlotUI::renderBandpathConfig() {
    ImGui::Text("Bandpath Configuration:");
    ImGui::Spacing();

    ImGui::AlignTextToFramePadding();
    ImGui::Text("Path:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(250.0f);
    ImGui::InputText("##path", m_pathInput, IM_ARRAYSIZE(m_pathInput));
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Enter k-point path using special point symbols\n"
            "Examples:\n"
            "  - All (automatic path selection based on lattice)\n"
            "  - GXMGRX (cubic)\n"
            "  - GXMGRX,MR (with branch)\n"
            "  - GKLUWLK (hexagonal)"
        );
    }

    ImGui::AlignTextToFramePadding();
    ImGui::Text("Npoints:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(240.0f);
    if (ImGui::InputInt("##npoints", &m_npointsInput)) {
        if (m_npointsInput < 10) {
            m_npointsInput = 10;
        }
        if (m_npointsInput > 500) {
            m_npointsInput = 500;
        }
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Number of interpolation points along each path segment.\n"
            "Typical range: 10 - 200."
        );
    }
}

void BZPlotUI::renderOptions() {
    ImGui::Text("Options:");
    ImGui::Spacing();

    const bool prevShowVectors = m_showVectors;
    const bool prevShowLabels = m_showLabels;

    ImGui::Checkbox("Show reciprocal vectors", &m_showVectors);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Toggle visibility of reciprocal lattice vectors.");
    }

    ImGui::Checkbox("Show special point labels", &m_showLabels);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Toggle labels for special k-points.");
    }

    const bool optionsChanged =
        prevShowVectors != m_showVectors || prevShowLabels != m_showLabels;
    if (!optionsChanged || !m_state.showingBZ) {
        return;
    }

    m_state.lastErrorMessage.clear();
    const bool success =
        ::utilities::application::UtilitiesActions::EnterBrillouinZoneMode(
            currentOptions(),
            m_state.lastErrorMessage);
    if (!success && !m_state.lastErrorMessage.empty()) {
        SPDLOG_ERROR("Failed to update BZ options: {}", m_state.lastErrorMessage);
    }
    m_state.showingBZ = success || ::utilities::application::UtilitiesActions::IsBrillouinZoneModeActive();
}

void BZPlotUI::renderToggleAndClearButtons() {
    const char* buttonText = m_state.showingBZ ? "Show Crystal" : "Show BZ Plot";
    const ImGuiStyle& style = ImGui::GetStyle();
    const float maxLabelWidth = std::max(
        std::max(ImGui::CalcTextSize("Show BZ Plot").x, ImGui::CalcTextSize("Show Crystal").x),
        ImGui::CalcTextSize("Clear BZ").x);
    const float minButtonWidth =
        maxLabelWidth + style.FramePadding.x * 2.0f + (App::UiScale() * 12.0f);
    const float availableWidth = ImGui::GetContentRegionAvail().x;
    const bool sameLineButtons =
        availableWidth >= (minButtonWidth * 2.0f + style.ItemSpacing.x);
    const float buttonWidth = sameLineButtons
        ? std::max(minButtonWidth, (availableWidth - style.ItemSpacing.x) * 0.5f)
        : availableWidth;
    const ImVec2 buttonSize(buttonWidth, 0.0f);

    if (ImGui::Button(buttonText, buttonSize)) {
        m_state.lastErrorMessage.clear();
        if (!m_state.showingBZ) {
            const bool success =
                ::utilities::application::UtilitiesActions::EnterBrillouinZoneMode(
                    currentOptions(),
                    m_state.lastErrorMessage);
            if (success) {
                m_state.showingBZ = true;
            }
        } else {
            ::utilities::application::UtilitiesActions::ExitBrillouinZoneMode();
            SetShowingBZ(false);
        }
    }

    if (sameLineButtons) {
        ImGui::SameLine();
    }

    if (ImGui::Button("Clear BZ", buttonSize)) {
        m_state.lastErrorMessage.clear();
        ::utilities::application::UtilitiesActions::ExitBrillouinZoneMode();
        SetShowingBZ(false);
    }
}

void BZPlotUI::renderStatus() {
    ImGui::Spacing();

    if (m_state.showingBZ) {
        ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "● BZ Plot Mode");
        ImGui::SameLine();
        ImGui::TextColored(
            ImVec4(0.6f, 0.6f, 0.6f, 1.0f),
            "(vectors: %s, labels: %s)",
            m_showVectors ? "ON" : "OFF",
            m_showLabels ? "ON" : "OFF");
    } else {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "● Crystal Mode");
    }

    if (!m_state.lastErrorMessage.empty()) {
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
        ImGui::TextWrapped("Error: %s", m_state.lastErrorMessage.c_str());
        ImGui::PopStyleColor();
    }
}

void BZPlotUI::renderSpecialPointsTable() {
    const auto table =
        ::utilities::application::UtilitiesActions::GetSpecialPointTable();

    ImGui::Spacing();
    ImGui::Text("Special k-points for lattice: %s", table.latticeType.c_str());
    ImGui::Spacing();

    if (table.points.empty()) {
        ImGui::TextColored(
            ImVec4(1.0f, 0.6f, 0.0f, 1.0f),
            "No special points to display");
        return;
    }

    ImGui::Text("Total points: %zu", table.points.size());
    ImGui::Separator();
    ImGui::Spacing();

    constexpr ImGuiTableFlags tableFlags =
        ImGuiTableFlags_Borders |
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_SizingFixedFit;

    if (ImGui::BeginTable("SpecialPointsTable", 4, tableFlags)) {
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableSetupColumn("a", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("b", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("c", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableHeadersRow();

        const ImVec4 labelColor(0.8f, 0.9f, 1.0f, 1.0f);
        for (const auto& point : table.points) {
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(labelColor, "%s", point.label.c_str());

            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%.6f", point.position[0]);

            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%.6f", point.position[1]);

            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%.6f", point.position[2]);
        }

        ImGui::EndTable();
    }
}

} // namespace ui::utilities
