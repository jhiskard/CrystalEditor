/**
 * @file layout_preset_service.cpp
 * @brief layout preset 요청 상태와 reset geometry 계산을 구현한다.
 */

#include "layout_preset_service.h"

namespace windows::application {

void LayoutPresetService::Request(LayoutPreset& pendingPreset, LayoutPreset preset) {
    pendingPreset = preset;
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
