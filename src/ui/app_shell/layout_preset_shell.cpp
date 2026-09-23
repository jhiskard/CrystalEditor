/**
 * @file layout_preset_shell.cpp
 * @brief Layout preset application state를 ImGui dock layout에 적용한다.
 */
#include "layout_preset_shell.h"

#include <imgui_internal.h>

namespace ui::app_shell {
namespace {

void DockLeftPanelWindows(ImGuiID dockNodeId) {
    using windows::domain::WindowId;

    ImGui::DockBuilderDockWindow(
        windows::application::FocusService::WindowTitle(WindowId::ModelTree),
        dockNodeId);
    ImGui::DockBuilderDockWindow(
        windows::application::FocusService::WindowTitle(WindowId::CreatedAtoms),
        dockNodeId);
    ImGui::DockBuilderDockWindow(
        windows::application::FocusService::WindowTitle(WindowId::BondsManagement),
        dockNodeId);
    ImGui::DockBuilderDockWindow(
        windows::application::FocusService::WindowTitle(WindowId::CellInformation),
        dockNodeId);
    ImGui::DockBuilderDockWindow(
        windows::application::FocusService::WindowTitle(WindowId::PeriodicTable),
        dockNodeId);
    ImGui::DockBuilderDockWindow(
        windows::application::FocusService::WindowTitle(WindowId::CrystalTemplates),
        dockNodeId);
    ImGui::DockBuilderDockWindow(
        windows::application::FocusService::WindowTitle(WindowId::BrillouinZonePlot),
        dockNodeId);
    ImGui::DockBuilderDockWindow(
        windows::application::FocusService::WindowTitle(WindowId::LatticePlane),
        dockNodeId);
}

void SelectModelTreeTab(ImGuiID dockNodeId) {
    if (ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockNodeId)) {
        node->SelectedTabId = ImGui::GetID(
            windows::application::FocusService::WindowTitle(
                windows::domain::WindowId::ModelTree));
    }
}

void ApplyDefaultFloating(
    windows::domain::WindowState& windowState,
    bool& requestModelTreeFocus) {
    windowState.ResetToDefaultVisibility();
    requestModelTreeFocus = false;
}

void ApplyDockRight(
    windows::domain::WindowState& windowState,
    bool& requestModelTreeFocus) {
    windowState.viewer = true;
    windowState.modelTree = true;
    windowState.periodicTable = false;
    windowState.crystalTemplates = false;
    windowState.brillouinZonePlot = false;
    windowState.latticePlane = false;
    windowState.createdAtoms = false;
    windowState.bondsManagement = false;
    windowState.cellInformation = false;
    windowState.chargeDensityViewer = true;
    windowState.sliceViewer = true;
    windowState.magnetizationArrowViewer = false;
    requestModelTreeFocus = true;
}

void ApplyDockBottom(
    windows::domain::WindowState& windowState,
    bool& requestModelTreeFocus) {
    windowState.ResetToDefaultVisibility();
    windowState.modelTree = true;
    requestModelTreeFocus = true;
}

void ApplyResetDocking(
    windows::domain::WindowState& windowState,
    bool& requestModelTreeFocus,
    int& resetGeometryPassesRemaining) {
    windowState.viewer = true;
    windowState.modelTree = true;
    windowState.periodicTable = true;
    windowState.crystalTemplates = true;
    windowState.brillouinZonePlot = true;
    windowState.latticePlane = true;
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

void LayoutPresetShell::ApplyPendingLayout(
    const DockspaceFrame& frame,
    windows::application::LayoutPreset& pendingPreset,
    windows::domain::WindowState& windowState,
    bool& shouldApplyInitialLayout,
    bool& requestModelTreeFocus,
    windows::application::FocusRequestState& focusState,
    int& resetGeometryPassesRemaining) {
    using windows::application::LayoutPreset;

    if (shouldApplyInitialLayout && pendingPreset == LayoutPreset::None) {
        pendingPreset = LayoutPreset::DefaultFloating;
        shouldApplyInitialLayout = false;
    }

    if (pendingPreset == LayoutPreset::None) {
        return;
    }

    if (frame.dockingEnabled) {
        windows::application::FocusService::Clear(focusState);

        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::DockBuilderRemoveNode(frame.dockspaceId);
        ImGui::DockBuilderAddNode(
            frame.dockspaceId,
            ImGuiDockNodeFlags_DockSpace | frame.dockspaceFlags);
        ImGui::DockBuilderSetNodePos(frame.dockspaceId, viewport->WorkPos);
        ImGui::DockBuilderSetNodeSize(frame.dockspaceId, viewport->WorkSize);

        if (pendingPreset == LayoutPreset::DefaultFloating) {
            ImGuiID dockMainId = frame.dockspaceId;
            ImGuiID dockLeftId = ImGui::DockBuilderSplitNode(
                dockMainId,
                ImGuiDir_Left,
                0.30f,
                nullptr,
                &dockMainId);
            ImGui::DockBuilderDockWindow(
                windows::application::FocusService::WindowTitle(
                    windows::domain::WindowId::Viewer),
                dockMainId);
            DockLeftPanelWindows(dockLeftId);
            SelectModelTreeTab(dockLeftId);

            ApplyDefaultFloating(windowState, requestModelTreeFocus);
        }
        else if (pendingPreset == LayoutPreset::DockRight) {
            ApplyDockRight(windowState, requestModelTreeFocus);

            ImGuiID dockMainId = frame.dockspaceId;
            ImGuiID dockLeftId = ImGui::DockBuilderSplitNode(
                dockMainId,
                ImGuiDir_Left,
                0.30f,
                nullptr,
                &dockMainId);
            ImGuiID dockRightId = ImGui::DockBuilderSplitNode(
                dockMainId,
                ImGuiDir_Right,
                20.0f / 70.0f,
                nullptr,
                &dockMainId);
            ImGui::DockBuilderDockWindow(
                windows::application::FocusService::WindowTitle(
                    windows::domain::WindowId::Viewer),
                dockMainId);

            DockLeftPanelWindows(dockLeftId);
            SelectModelTreeTab(dockLeftId);

            ImGui::DockBuilderDockWindow(
                windows::application::FocusService::WindowTitle(
                    windows::domain::WindowId::ChargeDensityViewer),
                dockRightId);
            ImGuiID dockRightBottomId = ImGui::DockBuilderSplitNode(
                dockRightId,
                ImGuiDir_Down,
                0.50f,
                nullptr,
                &dockRightId);
            ImGui::DockBuilderDockWindow(
                windows::application::FocusService::WindowTitle(
                    windows::domain::WindowId::SliceViewer),
                dockRightBottomId);
            if (ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockRightId)) {
                node->SelectedTabId = ImGui::GetID(
                    windows::application::FocusService::WindowTitle(
                        windows::domain::WindowId::ChargeDensityViewer));
            }
        }
        else if (pendingPreset == LayoutPreset::DockBottom) {
            ApplyDockBottom(windowState, requestModelTreeFocus);

            ImGuiID dockMainId = frame.dockspaceId;
            ImGuiID dockBottomId = ImGui::DockBuilderSplitNode(
                dockMainId,
                ImGuiDir_Down,
                0.40f,
                nullptr,
                &dockMainId);
            ImGui::DockBuilderDockWindow(
                windows::application::FocusService::WindowTitle(
                    windows::domain::WindowId::Viewer),
                dockMainId);
            DockLeftPanelWindows(dockBottomId);
            SelectModelTreeTab(dockBottomId);
        }
        else if (pendingPreset == LayoutPreset::ResetDocking) {
            ApplyResetDocking(
                windowState,
                requestModelTreeFocus,
                resetGeometryPassesRemaining);
        }

        ImGui::DockBuilderFinish(frame.dockspaceId);
        ImGui::MarkIniSettingsDirty();
    }

    pendingPreset = LayoutPreset::None;
}

} // namespace ui::app_shell
