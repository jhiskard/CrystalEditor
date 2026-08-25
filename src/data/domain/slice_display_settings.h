/**
 * @file slice_display_settings.h
 * @brief 2D slice 표시 설정 DTO를 선언한다.
 */
#pragma once

namespace data::domain {

/**
 * @brief slice plane preset.
 */
enum class SlicePlane {
    XY = 0,    ///< XY plane.
    XZ = 1,    ///< XZ plane.
    YZ = 2,    ///< YZ plane.
    Miller = 3 ///< Miller index 기반 plane.
};

/**
 * @brief slice display range와 Miller index 설정.
 */
struct SliceDisplaySettings {
    SlicePlane plane = SlicePlane::XY; ///< 현재 plane 종류.
    int millerH = 1;                   ///< Miller h.
    int millerK = 1;                   ///< Miller k.
    int millerL = 1;                   ///< Miller l.
    float position = 0.5f;             ///< 0.0~1.0 범위의 slice 위치.
    float displayMin = 0.0f;           ///< color mapping 최솟값.
    float displayMax = 1.0f;           ///< color mapping 최댓값.
};

} // namespace data::domain
