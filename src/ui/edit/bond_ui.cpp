/**
 * @file bond_ui.cpp
 * @brief BondUI의 결합 생성/삭제, style, 거리 parameter, 성능 통계 ImGui section을 구현한다.
 *
 * @details 이 구현은 UI 입력을 직접 bond domain container에 쓰지 않고 AtomsSceneRuntime API로 위임한다.
 * 결합 생성/삭제와 거리 parameter 변경은 BondEditViewModel을 통해 bond state와
 * VTK bond group pipeline을 갱신한다. 두께와 opacity는 기존 bond group의
 * renderer property 갱신 경로를 사용한다.
 *
 * @warning distance factor와 tolerance factor는 결합 판정 기준을 바꾸므로 slider 변경만으로도
 * 전체 bond rebuild가 발생한다.
 */
#include "bond_ui.h"
#include "../../config/log_config.h"
#include "../../edit/application/bond_edit_view_model.h"

namespace ui::edit {

BondUI::BondUI(AtomsSceneRuntime* parent)
    : m_parent(parent) {
    SPDLOG_DEBUG("BondUI initialized");
}

void BondUI::render() {
    // parent가 없으면 domain/container와 renderer 갱신 경로가 없으므로 action UI를 노출하지 않는다.
    if (!::edit::application::BondEditViewModel::IsConnected(m_parent)) {
        ImGui::TextColored(
            ImVec4(1.0f, 0.2f, 0.2f, 1.0f),
            "Bond UI is not connected to AtomsSceneRuntime."
        );
        return;
    }

    // 1. 고수준 생성/삭제 -> 2. 시각 style -> 3. 생성 parameter -> 4. 성능 통계 순서로 배치한다.
    // 앞쪽 section일수록 bond data에 직접적인 side effect가 크다.
    renderBondOperationsSection();
    ImGui::Separator();
    renderBondStyleSection();
    ImGui::Separator();
    renderBondDistanceSection();
    ImGui::Separator();
    renderPerformanceSection();
}

void BondUI::renderBondOperationsSection() {
    ImGui::Text("Bond Operations:");

    // 1. 현재 atom/boundary 상태와 거리 parameter를 기준으로 전체 bond graph를 다시 만든다.
    // full rebuild이므로 BatchGuard로 renderer update를 묶어 중간 상태 노출을 줄인다.
    if (ImGui::Button("Add Bonds (All)")) {
        SPDLOG_INFO("User requested to create all bonds");

        ::edit::application::BondEditViewModel::CreateAllBonds(m_parent);

        SPDLOG_INFO("All bonds recreated successfully");
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Create bonds between all atoms\n"
            "based on current distance and tolerance settings."
        );
    }

    ImGui::SameLine();

    // 2. 모든 bond group과 label/visibility 상태를 제거한다. atom 자체는 삭제하지 않는다.
    if (ImGui::Button("Clear Bonds (All)")) {
        SPDLOG_INFO("User requested to clear all bonds");

        ::edit::application::BondEditViewModel::ClearAllBonds(m_parent);

        SPDLOG_INFO("All bonds cleared successfully");
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Remove all existing bonds from the scene.\n"
            "This will not delete atoms themselves."
        );
    }
}

void BondUI::renderBondStyleSection() {
    ImGui::Text("Bond Style:");

    // 1. parent에 저장된 현재 thickness 값을 UI 임시 값으로 가져오고, 변경 여부만 추적한다.
    float thickness = ::edit::application::BondEditViewModel::GetBondThickness(m_parent);
    bool thicknessChanged = false;

    if (ImGui::SliderFloat("Thickness", &thickness, 0.1f, 3.0f, "%.1f")) {
        thicknessChanged = true;
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Control visual thickness of bonds.\n"
            "Larger values make bonds appear thicker."
        );
    }

    ImGui::SameLine();
    if (ImGui::SmallButton("Reset##BondThickness")) {
        thickness = 1.0f;
        thicknessChanged = true;
    }

    // 2. thickness는 결합 판정에는 영향을 주지 않으므로 bond data rebuild 없이 renderer group만 갱신한다.
    if (thicknessChanged) {
        SPDLOG_DEBUG("Bond thickness changed to {:.2f}", thickness);
        ::edit::application::BondEditViewModel::SetBondThickness(m_parent, thickness);
    }

    // 3. opacity도 style 값이므로 같은 frame에서 parent 값과 renderer property를 동기화한다.
    float opacity = ::edit::application::BondEditViewModel::GetBondOpacity(m_parent);
    bool opacityChanged = false;

    if (ImGui::SliderFloat("Opacity", &opacity, 0.1f, 1.0f, "%.2f")) {
        opacityChanged = true;
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Control transparency of bonds.\n"
            "Lower values make bonds more transparent."
        );
    }

    ImGui::SameLine();
    if (ImGui::SmallButton("Reset##BondOpacity")) {
        opacity = 1.0f;
        opacityChanged = true;
    }

    // 4. opacity 변경은 기존 bond geometry를 유지하고 actor/material property만 갱신한다.
    if (opacityChanged) {
        SPDLOG_DEBUG("Bond opacity changed to {:.2f}", opacity);
        ::edit::application::BondEditViewModel::SetBondOpacity(m_parent, opacity);
    }
}

void BondUI::renderBondDistanceSection() {
    ImGui::Text("Bond Distance Parameters:");

    // 1. distance factor는 원자 반경 합으로 계산한 기준 결합 거리를 확대/축소한다.
    // 변경되면 어떤 원자 쌍이 결합되는지가 달라질 수 있다.
    float scalingFactor = ::edit::application::BondEditViewModel::GetBondScalingFactor(m_parent);
    bool scalingChanged = false;

    if (ImGui::SliderFloat("Distance factor", &scalingFactor, 0.1f, 2.0f, "%.2f")) {
        scalingChanged = true;
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Scale the maximum allowed distance for bond creation.\n"
            "Higher values allow longer bonds to be created."
        );
    }

    ImGui::SameLine();
    if (ImGui::SmallButton("Reset##BondDistanceFactor")) {
        scalingFactor = 1.0f;
        scalingChanged = true;
    }

    // 2. distance factor 변경은 전체 bond 판정 재실행이 필요하므로 batch 안에서 full rebuild한다.
    if (scalingChanged) {
        SPDLOG_DEBUG("Bond distance factor changed to {:.2f}", scalingFactor);
        ::edit::application::BondEditViewModel::SetBondScalingFactorAndRebuild(
            m_parent,
            scalingFactor);
    }

    // 3. tolerance factor는 경계값 근처의 결합 판정을 완화/강화하는 보정값이다.
    float toleranceFactor = ::edit::application::BondEditViewModel::GetBondToleranceFactor(m_parent);
    bool toleranceChanged = false;

    if (ImGui::SliderFloat("Tolerance factor", &toleranceFactor, 0.0f, 0.5f, "%.3f")) {
        toleranceChanged = true;
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Fine-tune the tolerance for bond distance checks.\n"
            "Higher values make bond detection more lenient."
        );
    }

    ImGui::SameLine();
    if (ImGui::SmallButton("Reset##BondToleranceFactor")) {
        toleranceFactor = 0.10f;
        toleranceChanged = true;
    }

    // 4. tolerance도 bond graph 자체를 바꾸므로 style 갱신이 아니라 full rebuild 경로를 사용한다.
    if (toleranceChanged) {
        SPDLOG_DEBUG("Bond tolerance factor changed to {:.3f}", toleranceFactor);
        ::edit::application::BondEditViewModel::SetBondToleranceFactorAndRebuild(
            m_parent,
            toleranceFactor);
    }
}

void BondUI::renderPerformanceSection() {
    ImGui::Text("Bond Performance:");

    // 1. BatchUpdateSystem에서 집계된 마지막/평균 update 시간을 읽어 표시한다.
    // 아직 update가 없으면 빈 수치를 보여주지 않고 section을 조기 종료한다.
    auto stats = ::edit::application::BondEditViewModel::GetPerformanceStats(m_parent);
    if (stats.updateCount <= 0) {
        ImGui::TextDisabled("No bond performance data available yet.");
        return;
    }

    ImGui::BulletText("Last update time: %.2f ms", stats.lastUpdateTime);
    ImGui::BulletText("Average update time: %.2f ms", stats.averageUpdateTime);
    ImGui::BulletText("Total bond updates: %d", stats.updateCount);

    // 2. 50ms를 넘는 update가 반복되면 사용자가 조정할 수 있는 UI parameter를 안내한다.
    if (stats.lastUpdateTime > 50.0f || stats.averageUpdateTime > 50.0f) {
        ImGui::TextColored(
            ImVec4(1.0f, 0.5f, 0.1f, 1.0f),
            "Tip: Bond update is relatively slow.\n"
            "- Try reducing the number of atoms.\n"
            "- Reduce the distance factor.\n"
            "- Hide boundary atoms when not needed."
        );
    }

    // 3. batch mode 활성 상태를 같은 section에 표시해 느린 rebuild 중에도 update 최적화 여부를 알린다.
    if (::edit::application::BondEditViewModel::IsBatchMode(m_parent)) {
        ImGui::TextColored(
            ImVec4(0.2f, 0.8f, 0.2f, 1.0f),
            "Batch mode is active - bond updates are optimized."
        );
    }
}

} // namespace ui::edit
