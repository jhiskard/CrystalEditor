/**
 * @file charge_density_grid.h
 * @brief charge density grid 요약 DTO를 선언한다.
 */
#pragma once

#include <array>
#include <string>

namespace data::domain {

/**
 * @brief UI와 결과 문서에서 공유할 charge density grid 요약.
 */
struct ChargeDensityGridSummary {
    std::string name;                    ///< grid 표시 이름.
    std::array<int, 3> dims = {0, 0, 0}; ///< grid shape.
    float minValue = 0.0f;               ///< scalar 최솟값.
    float maxValue = 0.0f;               ///< scalar 최댓값.
};

} // namespace data::domain
