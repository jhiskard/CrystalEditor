/**
 * @file lattice_plane_ui.cpp
 * @brief Implements Lattice Plane window controls.
 */
#include "lattice_plane_ui.h"

#include "../../atoms/infrastructure/atoms_scene_runtime.h"
#include "../../utilities/lattice_plane/vtk_lattice_plane_session.h"

#include <algorithm>
#include <cmath>
#include <imgui.h>

namespace {

float SnapFloat(float value, float step) {
    if (step <= 0.0f) {
        return value;
    }
    return std::round(value / step) * step;
}

bool IsEnterPressed() {
    return ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
           ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
}

bool IsEscapePressed() {
    return ImGui::IsKeyPressed(ImGuiKey_Escape, false);
}

} // namespace

namespace ui::utilities {

LatticePlaneUI::LatticePlaneUI(AtomsSceneRuntime* parent)
    : m_parent(parent) {
    m_settings = ::utilities::lattice_plane::SanitizeLatticePlaneSettings(m_settings);
}

void LatticePlaneUI::render() {
    if (m_parent == nullptr) {
        ImGui::TextColored(
            ImVec4(1.0f, 0.25f, 0.2f, 1.0f),
            "LatticePlaneUI: AtomsSceneRuntime is not available.");
        return;
    }

    auto* session = m_parent->latticePlaneSession();
    if (session == nullptr) {
        ImGui::TextColored(
            ImVec4(1.0f, 0.25f, 0.2f, 1.0f),
            "Lattice plane session is not available.");
        return;
    }

    bool changed = false;
    const bool hasCell = m_parent->hasUnitCell();
    const bool bzModeActive = m_parent->IsBZPlotMode();
    const float controlWidth = std::max(
        120.0f,
        std::min(260.0f, ImGui::GetContentRegionAvail().x * 0.65f));

    if (!hasCell) {
        if (m_settings.visible) {
            m_settings.visible = false;
            changed = true;
        }
        session->ClearCell();
        ImGui::TextDisabled("No unit cell available");
    } else {
        m_parent->syncLatticePlaneCellState();
        if (bzModeActive) {
            ImGui::TextDisabled("Hidden while BZ Plot mode is active");
        }
    }

    ImGui::BeginDisabled(!hasCell);

    if (ImGui::Checkbox("Show Plane", &m_settings.visible)) {
        changed = true;
    }

    if (ImGui::Checkbox("Show crystal vectors", &m_settings.showCrystalVectors)) {
        changed = true;
    }

    const bool abcAllowed =
        ::utilities::lattice_plane::IsAbcPlaneTypeAllowed(
            m_settings.h,
            m_settings.k,
            m_settings.l);
    if (!abcAllowed &&
        m_settings.type == ::utilities::lattice_plane::LatticePlaneType::Abc) {
        m_settings.type = ::utilities::lattice_plane::LatticePlaneType::InCell;
        changed = true;
    }

    ImGui::BeginDisabled(!abcAllowed);
    const char* typeLabel =
        (m_settings.type == ::utilities::lattice_plane::LatticePlaneType::InCell)
            ? "In-Cell"
            : "a-b-c";
    if (ImGui::Button(typeLabel, ImVec2(controlWidth, 0.0f))) {
        m_settings.type =
            (m_settings.type == ::utilities::lattice_plane::LatticePlaneType::InCell)
                ? ::utilities::lattice_plane::LatticePlaneType::Abc
                : ::utilities::lattice_plane::LatticePlaneType::InCell;
        changed = true;
    }
    ImGui::EndDisabled();
    if (!abcAllowed && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::SetTooltip("a-b-c is disabled for {100} planes.");
    }
    ImGui::SameLine();
    ImGui::TextUnformatted("Show Type");

    int nextH = m_settings.h;
    int nextK = m_settings.k;
    int nextL = m_settings.l;
    bool millerChanged = false;
    ImGui::SetNextItemWidth(controlWidth);
    millerChanged |= ImGui::SliderInt("h", &nextH, 0, 6);
    ImGui::SetNextItemWidth(controlWidth);
    millerChanged |= ImGui::SliderInt("k", &nextK, 0, 6);
    ImGui::SetNextItemWidth(controlWidth);
    millerChanged |= ImGui::SliderInt("l", &nextL, 0, 6);
    if (millerChanged) {
        nextH = std::clamp(nextH, 0, 6);
        nextK = std::clamp(nextK, 0, 6);
        nextL = std::clamp(nextL, 0, 6);
        if (::utilities::lattice_plane::IsValidMillerIndices(nextH, nextK, nextL)) {
            m_settings.h = nextH;
            m_settings.k = nextK;
            m_settings.l = nextL;
            m_lastValidH = nextH;
            m_lastValidK = nextK;
            m_lastValidL = nextL;
        } else {
            m_settings.h = m_lastValidH;
            m_settings.k = m_lastValidK;
            m_settings.l = m_lastValidL;
        }
        enforceCurrentTypeRules();
        clampDistanceToCurrentRange();
        changed = true;
    }
    if (!::utilities::lattice_plane::IsValidMillerIndices(nextH, nextK, nextL)) {
        ImGui::TextColored(
            ImVec4(1.0f, 0.55f, 0.35f, 1.0f),
            "h, k, l cannot all be 0.");
    }

    clampDistanceToCurrentRange();
    const float minDistance =
        ::utilities::lattice_plane::GetLatticePlaneDistanceMin(
            m_settings.h,
            m_settings.k,
            m_settings.l);
    const float maxDistance =
        ::utilities::lattice_plane::GetLatticePlaneDistanceMax(
            m_settings.h,
            m_settings.k,
            m_settings.l);
    float distance = m_settings.distanceFromOrigin;
    ImGui::SetNextItemWidth(controlWidth);
    if (m_distanceDirectInput) {
        if (m_distanceDirectInputFocus) {
            ImGui::SetKeyboardFocusHere();
            m_distanceDirectInputFocus = false;
        }

        float inputValue = distance;
        const bool inputCommitted = ImGui::InputFloat(
            "Distance from origin",
            &inputValue,
            0.0f,
            0.0f,
            "%.2f",
            ImGuiInputTextFlags_CharsScientific | ImGuiInputTextFlags_EnterReturnsTrue);
        const bool inputDeactivatedAfterEdit = ImGui::IsItemDeactivatedAfterEdit();
        const bool inputDeactivated = ImGui::IsItemDeactivated();

        if (IsEscapePressed()) {
            m_distanceDirectInput = false;
            m_distanceDirectInputFocus = false;
        } else if (inputCommitted || inputDeactivatedAfterEdit) {
            inputValue = SnapFloat(inputValue, 0.01f);
            m_settings.distanceFromOrigin = std::clamp(inputValue, minDistance, maxDistance);
            m_distanceDirectInput = false;
            m_distanceDirectInputFocus = false;
            changed = true;
        } else if (inputDeactivated) {
            m_distanceDirectInput = false;
            m_distanceDirectInputFocus = false;
        }
    } else {
        if (ImGui::SliderFloat(
                "Distance from origin",
                &distance,
                minDistance,
                maxDistance,
                "%.2f")) {
            distance = SnapFloat(distance, 0.01f);
            m_settings.distanceFromOrigin = std::clamp(distance, minDistance, maxDistance);
            changed = true;
        }
        if ((ImGui::IsItemHovered() || ImGui::IsItemFocused()) && IsEnterPressed()) {
            m_distanceDirectInput = true;
            m_distanceDirectInputFocus = true;
        }
    }

    ImGui::SetNextItemWidth(controlWidth);
    if (ImGui::ColorEdit3("Color", m_settings.color, ImGuiColorEditFlags_Float)) {
        for (float& channel : m_settings.color) {
            channel = std::clamp(channel, 0.0f, 1.0f);
        }
        changed = true;
    }

    float opacity = m_settings.opacity;
    ImGui::SetNextItemWidth(controlWidth);
    if (ImGui::SliderFloat("Transparency", &opacity, 0.1f, 1.0f, "%.1f")) {
        opacity = SnapFloat(opacity, 0.1f);
        m_settings.opacity = std::clamp(opacity, 0.1f, 1.0f);
        changed = true;
    }

    ImGui::EndDisabled();

    ImGui::Spacing();
    if (ImGui::Button("Reset", ImVec2(controlWidth, 0.0f))) {
        resetSettings();
        changed = false;
    }

    if (changed) {
        syncSession();
    }
}

void LatticePlaneUI::syncSession() {
    if (m_parent == nullptr) {
        return;
    }
    auto* session = m_parent->latticePlaneSession();
    if (session == nullptr) {
        return;
    }

    m_settings = ::utilities::lattice_plane::SanitizeLatticePlaneSettings(m_settings);
    m_parent->syncLatticePlaneCellState();
    session->SetSettings(m_settings);
}

void LatticePlaneUI::clampDistanceToCurrentRange() {
    const float minDistance =
        ::utilities::lattice_plane::GetLatticePlaneDistanceMin(
            m_settings.h,
            m_settings.k,
            m_settings.l);
    const float maxDistance =
        ::utilities::lattice_plane::GetLatticePlaneDistanceMax(
            m_settings.h,
            m_settings.k,
            m_settings.l);
    m_settings.distanceFromOrigin =
        std::clamp(m_settings.distanceFromOrigin, minDistance, maxDistance);
}

void LatticePlaneUI::enforceCurrentTypeRules() {
    if (!::utilities::lattice_plane::IsAbcPlaneTypeAllowed(
            m_settings.h,
            m_settings.k,
            m_settings.l)) {
        m_settings.type = ::utilities::lattice_plane::LatticePlaneType::InCell;
    }
}

void LatticePlaneUI::resetSettings() {
    m_settings = ::utilities::lattice_plane::SanitizeLatticePlaneSettings(
        ::utilities::lattice_plane::LatticePlaneSettings {});
    m_lastValidH = m_settings.h;
    m_lastValidK = m_settings.k;
    m_lastValidL = m_settings.l;
    m_distanceDirectInput = false;
    m_distanceDirectInputFocus = false;
    syncSession();
}

} // namespace ui::utilities
