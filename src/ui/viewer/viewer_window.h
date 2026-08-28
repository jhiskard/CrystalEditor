/**
 * @file viewer_window.h
 * @brief Viewer ImGui window wrapper와 overlay 배치를 선언한다.
 *
 * @details Phase 10 책임 분리: VtkViewer는 VTK render/resource 상태를 계속 소유하고,
 * Viewer window의 ImGui layout, texture draw, toolbar/overlay 배치는 UI 경계가 담당한다.
 */
#pragma once

#include <cstdint>

#include <imgui.h>

namespace ui::viewer {

/**
 * @brief Viewer window의 다음 frame layout 요청 상태.
 */
struct ViewerWindowLayoutState {
    bool firstRender = true; ///< 첫 render에서 기본 위치/크기를 적용할지 여부.
    bool requestInitialLayout = false; ///< 다음 render에서 초기 layout을 강제 적용할지 여부.
    ImVec2 preferredSize {1280.0f, 960.0f}; ///< 기본 Viewer window 크기.
    bool hasForcedWindowLayout = false; ///< reset layout 등 강제 배치가 대기 중인지 여부.
    ImVec2 forcedWindowPos {0.0f, 0.0f}; ///< 강제 적용할 window 위치.
    ImVec2 forcedWindowSize {0.0f, 0.0f}; ///< 강제 적용할 window 크기.
    int forcedWindowLayoutFramesRemaining = 0; ///< 강제 배치를 유지할 남은 frame 수.
};

/**
 * @brief Begin 후 VtkViewer가 event/picking 계산에 쓰는 Viewer content frame 값.
 */
struct ViewerWindowFrame {
    ImVec2 windowPos {0.0f, 0.0f}; ///< ImGui window absolute position.
    ImVec2 viewportPos {0.0f, 0.0f}; ///< content cursor start position.
    ImVec2 contentSize {0.0f, 0.0f}; ///< Viewer texture가 사용할 content size.
};

/**
 * @brief Viewer window next-layout 요청을 ImGui에 적용하고 상태를 갱신한다.
 */
void ApplyViewerWindowLayout(ViewerWindowLayoutState& state);

/**
 * @brief Viewer ImGui window를 시작하고 content frame 값을 반환한다.
 */
ViewerWindowFrame BeginViewerWindow(bool* openWindow);

/**
 * @brief Viewer texture와 toolbar/measurement overlay를 Viewer window 위에 배치한다.
 */
void RenderViewerTextureAndOverlays(
    uint32_t colorTexture,
    int32_t width,
    int32_t height,
    const ImVec2& contentSize);

/**
 * @brief 현재 Viewer window hover 상태를 반환한다.
 */
bool IsViewerWindowHovered();

/**
 * @brief Viewer ImGui window를 종료한다.
 */
void EndViewerWindow();

} // namespace ui::viewer
