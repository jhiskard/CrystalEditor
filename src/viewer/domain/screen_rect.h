/**
 * @file screen_rect.h
 * @brief Viewer screen-space drag rectangle DTO를 선언한다.
 *
 * @details Phase 10 책임 분리: Measurement drag selection은 VTK renderer pointer 대신
 * 화면 좌표와 opaque renderer handle을 application 경계로 전달한다. 기존 screen height
 * 기준과 selection 동작은 legacy adapter에서 그대로 보존한다.
 */
#pragma once

namespace viewer::domain {

/**
 * @brief drag selection의 의미를 구분한다.
 */
enum class ScreenSelectionMode {
    Measurement,
    AtomSelection,
};

/**
 * @brief screen-space drag rectangle 입력.
 */
struct ScreenRect {
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    int screenHeight = 0;
    void* rendererHandle = nullptr; ///< VTK를 노출하지 않는 opaque renderer handle.
    ScreenSelectionMode mode = ScreenSelectionMode::Measurement;
};

} // namespace viewer::domain
