/**
 * @file layout_preset_service.h
 * @brief layout preset 요청 상태와 reset geometry 계산을 분리한다.
 *
 * @details Phase 11 재정의 기준에 따라 application service는 preset 상태와 geometry DTO만
 * 다룬다. Concrete UI layout 적용은 ui/app_shell adapter가 담당한다.
 */
#pragma once

#include "focus_service.h"

namespace windows::application {

/**
 * @brief Dock layout preset 요청 상태.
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
     * @brief viewport 작업 영역을 기준으로 reset layout geometry를 계산한다.
     */
    static ResetWindowLayout BuildResetWindowLayout(
        float workPosX,
        float workPosY,
        float workSizeX,
        float workSizeY);
};

} // namespace windows::application
