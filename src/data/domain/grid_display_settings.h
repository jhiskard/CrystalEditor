/**
 * @file grid_display_settings.h
 * @brief Data grid 표시 상태 DTO를 선언한다.
 */
#pragma once

#include <cstdint>
#include <string>

namespace data::domain {

/**
 * @brief grid 이름과 표시 상태를 UI boundary로 전달하는 값 객체.
 */
struct GridVisibilityEntry {
    std::string name;        ///< grid 표시 이름.
    bool visible = false;    ///< 해당 grid 표시 여부.
};

/**
 * @brief surface/volume advanced grid 표시 상태.
 */
struct AdvancedGridVisibility {
    int32_t meshId = -1;       ///< MeshManager grid mesh id.
    bool surfaceVisible = false; ///< surface actor 표시 여부.
    bool volumeVisible = false;  ///< volume actor 표시 여부.
};

/**
 * @brief toolbar simple charge density control 상태.
 */
struct SimpleChargeDensityToolbarState {
    bool available = false;   ///< toolbar control을 표시할 수 있으면 true.
    bool playing = false;     ///< 등가면 level animation 재생 여부.
    float levelPercent = 0.0f; ///< 0.0~1.0 범위의 현재 level 비율.
};

} // namespace data::domain
