/**
 * @file layout_preset_service.cpp
 * @brief Phase 3 기준 DockBuilder layout preset 적용 규칙을 구현한다.
 */

#include "layout_preset_service.h"

#include <imgui_internal.h>

namespace windows::application {
namespace {

void DockLeftPanelWindows(ImGuiID dockNodeId) {
    using windows::domain::WindowId;

    ImGui::DockBuilderDockWindow(FocusService::WindowTitle(WindowId::ModelTree), dockNodeId);
    ImGui::DockBuilderDockWindow(FocusService::WindowTitle(WindowId::CreatedAtoms), dockNodeId);
    ImGui::DockBuilderDockWindow(FocusService::WindowTitle(WindowId::BondsManagement), dockNodeId);
    ImGui::DockBuilderDockWindow(FocusService::WindowTitle(WindowId::CellInformation), dockNodeId);
    ImGui::DockBuilderDockWindow(FocusService::WindowTitle(WindowId::PeriodicTable), dockNodeId);
    ImGui::DockBuilderDockWindow(FocusService::WindowTitle(WindowId::CrystalTemplates), dockNodeId);
    ImGui::DockBuilderDockWindow(FocusService::WindowTitle(WindowId::BrillouinZonePlot), dockNodeId);
}

void SelectModelTreeTab(ImGuiID dockNodeId) {
    if (ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockNodeId)) {
        node->SelectedTabId = ImGui::GetID(FocusService::WindowTitle(windows::domain::WindowId::ModelTree));
    }
}

void ApplyDefaultFloating(windows::domain::WindowState& windowState, bool& requestModelTreeFocus) {
    // Phase 4 계약 보존: Layout 1은 Viewer만 표시하고 보조 창은 기본 숨김으로 둔다.
    windowState.ResetToDefaultVisibility();
    requestModelTreeFocus = false;
}

void ApplyDockRight(windows::domain::WindowState& windowState, bool& requestModelTreeFocus) {
    // Phase 4 계약 보존: Layout 2의 표시 창 조합을 Phase 3와 동일하게 유지한다.
    windowState.viewer = true;
    windowState.modelTree = true;
    windowState.periodicTable = false;
    windowState.crystalTemplates = false;
    windowState.brillouinZonePlot = false;
    windowState.createdAtoms = false;
    windowState.bondsManagement = false;
    windowState.cellInformation = false;
    windowState.chargeDensityViewer = true;
    windowState.sliceViewer = true;
    windowState.magnetizationArrowViewer = false;
    requestModelTreeFocus = true;
}

void ApplyDockBottom(windows::domain::WindowState& windowState, bool& requestModelTreeFocus) {
    // Phase 4 계약 보존: Layout 3은 Viewer/Model Tree만 열어 하단 tool tab stack을 만든다.
    windowState.ResetToDefaultVisibility();
    windowState.modelTree = true;
    requestModelTreeFocus = true;
}

void ApplyResetDocking(
    windows::domain::WindowState& windowState,
    bool& requestModelTreeFocus,
    int& resetGeometryPassesRemaining) {
    // Phase 4 계약 보존: Reset은 기존처럼 주요 창을 띄우고 일부 data 창은 숨긴다.
    windowState.viewer = true;
    windowState.modelTree = true;
    windowState.periodicTable = true;
    windowState.crystalTemplates = true;
    windowState.brillouinZonePlot = true;
    windowState.createdAtoms = true;
    windowState.bondsManagement = true;
    windowState.cellInformation = true;
    windowState.chargeDensityViewer = true;
    windowState.sliceViewer = false;
    windowState.magnetizationArrowViewer = false;
    requestModelTreeFocus = false;
    resetGeometryPassesRemaining = 2;
}

} // namespace

void LayoutPresetService::Request(LayoutPreset& pendingPreset, LayoutPreset preset) {
    pendingPreset = preset;
}

void LayoutPresetService::ApplyPendingLayout(
    ImGuiID dockspaceId,
    ImGuiDockNodeFlags dockspaceFlags,
    LayoutPreset& pendingPreset,
    windows::domain::WindowState& windowState,
    bool& shouldApplyInitialLayout,
    bool& requestModelTreeFocus,
    FocusRequestState& focusState,
    int& resetGeometryPassesRemaining) {
    if (shouldApplyInitialLayout && pendingPreset == LayoutPreset::None) {
        pendingPreset = LayoutPreset::DefaultFloating;
        shouldApplyInitialLayout = false;
    }

    if (pendingPreset == LayoutPreset::None) {
        return;
    }

    ImGuiIO& io = ImGui::GetIO();
    if (io.ConfigFlags & ImGuiConfigFlags_DockingEnable) {
        // 레이아웃 전환 시 기존 메뉴 기반 포커스 요청은 초기화한다.
        FocusService::Clear(focusState);

        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::DockBuilderRemoveNode(dockspaceId);
        ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace | dockspaceFlags);
        ImGui::DockBuilderSetNodePos(dockspaceId, viewport->WorkPos);
        ImGui::DockBuilderSetNodeSize(dockspaceId, viewport->WorkSize);

        if (pendingPreset == LayoutPreset::DefaultFloating) {
            ImGuiID dockMainId = dockspaceId;
            ImGuiID dockLeftId = ImGui::DockBuilderSplitNode(
                dockMainId, ImGuiDir_Left, 0.30f, nullptr, &dockMainId);
            ImGui::DockBuilderDockWindow(
                FocusService::WindowTitle(windows::domain::WindowId::Viewer),
                dockMainId);
            DockLeftPanelWindows(dockLeftId);
            SelectModelTreeTab(dockLeftId);

            ApplyDefaultFloating(windowState, requestModelTreeFocus);
        }
        else if (pendingPreset == LayoutPreset::DockRight) {
            ApplyDockRight(windowState, requestModelTreeFocus);

            ImGuiID dockMainId = dockspaceId;
            ImGuiID dockLeftId = ImGui::DockBuilderSplitNode(
                dockMainId, ImGuiDir_Left, 0.30f, nullptr, &dockMainId);
            // Remaining width is 70%. To allocate 15% of total width on the right:
            // ratio_on_remaining = 15 / 70.
            ImGuiID dockRightId = ImGui::DockBuilderSplitNode(
                dockMainId, ImGuiDir_Right, 20.0f / 70.0f, nullptr, &dockMainId);
            ImGui::DockBuilderDockWindow(
                FocusService::WindowTitle(windows::domain::WindowId::Viewer),
                dockMainId);

            DockLeftPanelWindows(dockLeftId);
            SelectModelTreeTab(dockLeftId);

            ImGui::DockBuilderDockWindow(
                FocusService::WindowTitle(windows::domain::WindowId::ChargeDensityViewer),
                dockRightId);
            ImGuiID dockRightBottomId = ImGui::DockBuilderSplitNode(
                dockRightId, ImGuiDir_Down, 0.50f, nullptr, &dockRightId);
            ImGui::DockBuilderDockWindow(
                FocusService::WindowTitle(windows::domain::WindowId::SliceViewer),
                dockRightBottomId);
            if (ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockRightId)) {
                node->SelectedTabId = ImGui::GetID(
                    FocusService::WindowTitle(windows::domain::WindowId::ChargeDensityViewer));
            }
        }
        else if (pendingPreset == LayoutPreset::DockBottom) {
            ApplyDockBottom(windowState, requestModelTreeFocus);

            ImGuiID dockMainId = dockspaceId;
            ImGuiID dockBottomId = ImGui::DockBuilderSplitNode(
                dockMainId, ImGuiDir_Down, 0.40f, nullptr, &dockMainId);
            ImGui::DockBuilderDockWindow(
                FocusService::WindowTitle(windows::domain::WindowId::Viewer),
                dockMainId);
            DockLeftPanelWindows(dockBottomId);
            SelectModelTreeTab(dockBottomId);
        }
        else if (pendingPreset == LayoutPreset::ResetDocking) {
            ApplyResetDocking(windowState, requestModelTreeFocus, resetGeometryPassesRemaining);
        }

        ImGui::DockBuilderFinish(dockspaceId);
        ImGui::MarkIniSettingsDirty();
    }

    pendingPreset = LayoutPreset::None;
}

ResetWindowLayout LayoutPresetService::BuildResetWindowLayout(
    float workPosX,
    float workPosY,
    float workSizeX,
    float workSizeY) {
    const float viewerWidth = workSizeX * 0.5f;
    const float viewerHeight = workSizeY * 0.5f;
    const float viewerX = workPosX + (workSizeX - viewerWidth) * 0.5f;
    const float viewerY = workPosY + (workSizeY - viewerHeight) * 0.5f;

    const float panelWidth = workSizeX * 0.3f;
    const float panelHeight = workSizeY * 0.5f;
    const float inset5x = workSizeX * 0.05f;
    const float inset5y = workSizeY * 0.05f;
    const float inset10x = workSizeX * 0.10f;
    const float inset10y = workSizeY * 0.10f;

    ResetWindowLayout layout {};
    layout.viewer = { viewerX, viewerY, viewerWidth, viewerHeight };
    layout.panel = { 0.0f, 0.0f, panelWidth, panelHeight };
    layout.modelTree = {
        workPosX + workSizeX - panelWidth - inset5x,
        workPosY + inset5y,
        panelWidth,
        panelHeight
    };
    layout.advancedView = {
        workPosX + workSizeX - panelWidth - inset10x,
        workPosY + inset10y,
        panelWidth,
        panelHeight
    };
    layout.crystalBuilder = { workPosX + inset5x, workPosY + inset5y, panelWidth, panelHeight };
    layout.crystalEditor = { workPosX + inset10x, workPosY + inset10y, panelWidth, panelHeight };
    return layout;
}

} // namespace windows::application
