/**
 * @file layout_preset_service.h
 * @brief DockBuilder layout preset과 reset geometry 계산을 분리한다.
 *
 * @details Phase 4 책임 분리로 `App::renderDockSpaceAndMenu()`에 있던 layout preset
 * 적용 규칙을 application service로 이동한다. Header는 reset geometry를 단순 float 값으로
 * 표현해 App 이외 계층에 ImGui concrete type 노출을 줄인다.
 */
#pragma once

#include "focus_service.h"

#include <imgui.h>

namespace windows::application {

/**
 * @brief DockBuilder layout preset 요청 상태.
 */
enum class LayoutPreset {
    None,            ///< 적용 대기 중인 layout이 없다.
    DefaultFloating, ///< Viewer 중심의 기본 floating layout.
    DockRight,       ///< 좌측 도구/우측 data panel/중앙 viewer layout.
    DockBottom,      ///< 상단 viewer/하단 도구 panel layout.
    ResetDocking,    ///< docking node와 window geometry reset 요청.
};

/**
 * @brief window 위치와 크기를 float 값으로 표현한 layout geometry.
 */
struct WindowGeometry {
    float x = 0.0f;      ///< window 좌상단 x.
    float y = 0.0f;      ///< window 좌상단 y.
    float width = 0.0f;  ///< window 너비.
    float height = 0.0f; ///< window 높이.
};

/**
 * @brief reset layout 적용 시 강제로 배치할 주요 window geometry.
 */
struct ResetWindowLayout {
    WindowGeometry viewer;         ///< Viewer window geometry.
    WindowGeometry modelTree;      ///< Model Tree window 위치와 panel 크기.
    WindowGeometry advancedView;   ///< Advanced/Data 계열 window 위치와 panel 크기.
    WindowGeometry crystalBuilder; ///< Crystal Builder 계열 window 위치와 panel 크기.
    WindowGeometry crystalEditor;  ///< Crystal Editor 계열 window 위치와 panel 크기.
    WindowGeometry panel;          ///< 보조 panel 공통 크기.
};

/**
 * @brief layout preset 적용과 reset geometry 계산을 담당하는 service.
 */
class LayoutPresetService {
public:
    /**
     * @brief pending layout 요청을 설정한다.
     */
    static void Request(LayoutPreset& pendingPreset, LayoutPreset preset);

    /**
     * @brief pending layout preset을 DockBuilder와 WindowState에 적용한다.
     *
     * @param[in] dockspaceId 대상 DockSpace id.
     * @param[in] dockspaceFlags 기존 DockSpace 생성에 사용하던 flag.
     * @param[in,out] pendingPreset 적용 후 `None`으로 초기화할 pending preset.
     * @param[in,out] windowState layout별 표시 상태를 반영할 window state.
     * @param[in,out] shouldApplyInitialLayout 저장 layout이 없을 때 default layout 요청 flag.
     * @param[in,out] requestModelTreeFocus layout 후 Model Tree focus 요청 flag.
     * @param[in,out] focusState layout 전환 시 초기화할 pending focus state.
     * @param[in,out] resetGeometryPassesRemaining reset geometry 강제 적용 남은 frame 수.
     *
     * @note Phase 4 계약 보존: layout별 표시 창, DockBuilder split 비율, focus 초기화 규칙은
     * Phase 3 `App::renderDockSpaceAndMenu()`와 동일하게 유지한다.
     */
    static void ApplyPendingLayout(
        ImGuiID dockspaceId,
        ImGuiDockNodeFlags dockspaceFlags,
        LayoutPreset& pendingPreset,
        windows::domain::WindowState& windowState,
        bool& shouldApplyInitialLayout,
        bool& requestModelTreeFocus,
        FocusRequestState& focusState,
        int& resetGeometryPassesRemaining);

    /**
     * @brief viewport 작업 영역을 기준으로 reset layout geometry를 계산한다.
     */
    static ResetWindowLayout BuildResetWindowLayout(
        float workPosX,
        float workPosY,
        float workSizeX,
        float workSizeY);
};

} // namespace windows::application
