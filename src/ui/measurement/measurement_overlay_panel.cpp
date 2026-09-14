/**
 * @file measurement_overlay_panel.cpp
 * @brief Measurement overlay panel renderer 구현.
 */
#include "measurement_overlay_panel.h"

#include "ui/app_shell/app_runtime.h"

#include <imgui.h>

namespace ui::measurement {

void MeasurementOverlayPanel::RenderModeOverlay(
    const MeasurementOverlayPanelState& state,
    const MeasurementOverlayPanelActions& actions) {
    using ::measurement::domain::IsCenterMeasurementMode;
    using ::measurement::domain::MeasurementModeOverlayLabel;

    const bool centerMode = IsCenterMeasurementMode(state.mode);
    const ImVec2 contentMin = ImGui::GetWindowContentRegionMin();
    const float overlayX = contentMin.x + 12.0f * App::UiScale();
    const float toolbarTopPadding = 5.0f * static_cast<float>(App::DevicePixelRatio());
    const float toolbarReservedHeight = 56.0f * App::UiScale();
    const float overlayY = contentMin.y + toolbarTopPadding + toolbarReservedHeight;
    ImGui::SetCursorPos(ImVec2(overlayX, overlayY));

    const ImVec2 overlayPadding(12.0f * App::UiScale(), 10.0f * App::UiScale());
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, overlayPadding);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.35f));

    const ImGuiChildFlags overlayChildFlags =
        ImGuiChildFlags_AutoResizeX |
        ImGuiChildFlags_AutoResizeY |
        ImGuiChildFlags_AlwaysUseWindowPadding;
    if (ImGui::BeginChild(
            "##MeasurementModeOverlay",
            ImVec2(0.0f, 0.0f),
            overlayChildFlags,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(MeasurementModeOverlayLabel(state.mode));
        ImGui::SameLine();
        if (ImGui::Button("Exit") && actions.exitMode) {
            actions.exitMode();
        }

        if (centerMode) {
            const bool canApply = state.pickedCount >= 2;

            ImGui::Spacing();
            ImGui::Text("Selected: %zu", state.pickedCount);

            bool applyTriggered = false;
            ImGui::BeginDisabled(!canApply);
            if (ImGui::Button("Apply")) {
                applyTriggered = true;
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (ImGui::Button("Clear") && actions.clearPicked) {
                actions.clearPicked();
            }

            const ImGuiIO& io = ImGui::GetIO();
            const bool typing = io.WantTextInput || ImGui::IsAnyItemActive();
            if (!typing && canApply &&
                (ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                 ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false))) {
                applyTriggered = true;
            }

            if (applyTriggered && actions.applyPicked) {
                actions.applyPicked();
            }
        }

        ImGui::Spacing();
        if (ImGui::Button(state.stylePanelExpanded ? "Preference (Collapse)" : "Preference (Expand)") &&
            actions.toggleStylePanel) {
            actions.toggleStylePanel();
        }
        if (state.stylePanelExpanded && actions.renderStyleOptions) {
            actions.renderStyleOptions();
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);
}

MeasurementStylePanelResult MeasurementOverlayPanel::RenderStyleControls(MeasurementStylePanelState state) {
    using ::measurement::domain::MeasurementMode;

    MeasurementStylePanelResult result {};
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextUnformatted("Style");

    constexpr ImGuiColorEditFlags colorFlags = ImGuiColorEditFlags_NoInputs;

    switch (state.mode) {
    case MeasurementMode::Distance:
        result.styleChanged |= ImGui::ColorEdit3(
            "Line Color##DistanceStyle",
            state.distanceStyle.lineColor.data(),
            colorFlags);
        result.styleChanged |= ImGui::SliderFloat(
            "Line Width (px)##DistanceStyle",
            &state.distanceStyle.lineWidth,
            state.bounds.minLineWidth,
            state.bounds.maxLineWidth,
            "%.1f");
        result.styleChanged |= ImGui::SliderFloat(
            "Value Label Size##DistanceStyle",
            &state.distanceStyle.labelScale,
            state.bounds.minLabelScale,
            state.bounds.maxLabelScale,
            "%.1fx");
        if (ImGui::Button("Reset Style##DistanceStyle")) {
            state.distanceStyle = ::measurement::domain::DistanceStyle {};
            result.styleChanged = true;
        }
        break;
    case MeasurementMode::Angle:
        result.styleChanged |= ImGui::ColorEdit3(
            "Line(1,2) Color##AngleStyle",
            state.angleStyle.lineColor.data(),
            colorFlags);
        result.styleChanged |= ImGui::SliderFloat(
            "Line Width (px)##AngleStyle",
            &state.angleStyle.lineWidth,
            state.bounds.minLineWidth,
            state.bounds.maxLineWidth,
            "%.1f");
        if (ImGui::SliderFloat(
                "Arc Radius Scale##AngleStyle",
                &state.angleStyle.arcRadiusScale,
                state.bounds.minAngleArcRadiusScale,
                state.bounds.maxAngleArcRadiusScale,
                "%.1fx")) {
            result.styleChanged = true;
            result.rebuildAngleGeometry = true;
        }
        result.styleChanged |= ImGui::SliderFloat(
            "Value Label Size##AngleStyle",
            &state.angleStyle.labelScale,
            state.bounds.minLabelScale,
            state.bounds.maxLabelScale,
            "%.1fx");
        if (ImGui::Button("Reset Style##AngleStyle")) {
            state.angleStyle = ::measurement::domain::AngleStyle {};
            result.styleChanged = true;
            result.rebuildAngleGeometry = true;
        }
        break;
    case MeasurementMode::Dihedral:
        result.styleChanged |= ImGui::ColorEdit3(
            "Base Line Color##DihedralStyle",
            state.dihedralStyle.baseLineColor.data(),
            colorFlags);
        result.styleChanged |= ImGui::SliderFloat(
            "Base Line Width (px)##DihedralStyle",
            &state.dihedralStyle.baseLineWidth,
            state.bounds.minLineWidth,
            state.bounds.maxLineWidth,
            "%.1f");
        result.styleChanged |= ImGui::ColorEdit3(
            "Helper Plane 1 Color##DihedralStyle",
            state.dihedralStyle.helperPlane1Color.data(),
            colorFlags);
        result.styleChanged |= ImGui::SliderFloat(
            "Helper Plane 1 Opacity##DihedralStyle",
            &state.dihedralStyle.helperPlane1Opacity,
            state.bounds.minDihedralPlaneOpacity,
            state.bounds.maxDihedralPlaneOpacity,
            "%.2f");
        result.styleChanged |= ImGui::ColorEdit3(
            "Helper Plane 2 Color##DihedralStyle",
            state.dihedralStyle.helperPlane2Color.data(),
            colorFlags);
        result.styleChanged |= ImGui::SliderFloat(
            "Helper Plane 2 Opacity##DihedralStyle",
            &state.dihedralStyle.helperPlane2Opacity,
            state.bounds.minDihedralPlaneOpacity,
            state.bounds.maxDihedralPlaneOpacity,
            "%.2f");
        result.styleChanged |= ImGui::SliderFloat(
            "Value Label Size##DihedralStyle",
            &state.dihedralStyle.labelScale,
            state.bounds.minLabelScale,
            state.bounds.maxLabelScale,
            "%.1fx");
        if (ImGui::Button("Reset Style##DihedralStyle")) {
            state.dihedralStyle = ::measurement::domain::DihedralStyle {};
            result.styleChanged = true;
        }
        break;
    case MeasurementMode::GeometricCenter: {
        auto& style = state.geometricCenterStyle;
        result.styleChanged |= ImGui::ColorEdit3(
            "Center + Color##GeometricCenterStyle",
            style.centerPlusColor.data(),
            colorFlags);
        result.styleChanged |= ImGui::SliderFloat(
            "Center + Size##GeometricCenterStyle",
            &style.centerPlusScale,
            state.bounds.minLabelScale,
            state.bounds.maxLabelScale,
            "%.1fx");
        result.styleChanged |= ImGui::ColorEdit3(
            "Selected + Color##GeometricCenterStyle",
            style.selectedPlusColor.data(),
            colorFlags);
        result.styleChanged |= ImGui::SliderFloat(
            "Selected + Size##GeometricCenterStyle",
            &style.selectedPlusScale,
            state.bounds.minLabelScale,
            state.bounds.maxLabelScale,
            "%.1fx");
        result.styleChanged |= ImGui::SliderFloat(
            "Coordinate Text Size##GeometricCenterStyle",
            &style.coordinateLabelScale,
            state.bounds.minLabelScale,
            state.bounds.maxLabelScale,
            "%.1fx");
        if (ImGui::Button("Reset Style##GeometricCenterStyle")) {
            style = ::measurement::domain::CenterStyle {};
            result.styleChanged = true;
        }
        break;
    }
    case MeasurementMode::CenterOfMass: {
        auto& style = state.centerOfMassStyle;
        result.styleChanged |= ImGui::ColorEdit3(
            "Center + Color##CenterOfMassStyle",
            style.centerPlusColor.data(),
            colorFlags);
        result.styleChanged |= ImGui::SliderFloat(
            "Center + Size##CenterOfMassStyle",
            &style.centerPlusScale,
            state.bounds.minLabelScale,
            state.bounds.maxLabelScale,
            "%.1fx");
        result.styleChanged |= ImGui::ColorEdit3(
            "Selected + Color##CenterOfMassStyle",
            style.selectedPlusColor.data(),
            colorFlags);
        result.styleChanged |= ImGui::SliderFloat(
            "Selected + Size##CenterOfMassStyle",
            &style.selectedPlusScale,
            state.bounds.minLabelScale,
            state.bounds.maxLabelScale,
            "%.1fx");
        result.styleChanged |= ImGui::SliderFloat(
            "Coordinate Text Size##CenterOfMassStyle",
            &style.coordinateLabelScale,
            state.bounds.minLabelScale,
            state.bounds.maxLabelScale,
            "%.1fx");
        if (ImGui::Button("Reset Style##CenterOfMassStyle")) {
            style = ::measurement::domain::CenterStyle {};
            result.styleChanged = true;
        }
        break;
    }
    case MeasurementMode::None:
    default:
        break;
    }

    return result;
}

} // namespace ui::measurement
