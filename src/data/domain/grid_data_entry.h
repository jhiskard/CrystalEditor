/**
 * @file grid_data_entry.h
 * @brief CHGCAR/XSF grid 원본 데이터 DTO를 선언한다.
 */
#pragma once

#include <array>
#include <string>
#include <vector>

namespace data::domain {

/**
 * @brief scalar grid sample 좌표 해석 방식.
 *
 * @details legacy CHGCAR parser의 좌표 convention 이름과 의미를 domain 계약으로 복제한다.
 * parser enum과의 변환은 infrastructure 경계에서만 수행한다.
 */
enum class GridCoordinateConvention {
    PeriodicPoint,
    EndpointPoint,
    CellCentered
};

/**
 * @brief renderer/UI에 전달 가능한 scalar grid data.
 *
 * @details Phase 8에서는 legacy ChargeDensityUI::GridDataEntry와 호환되는 형태를
 * domain boundary에도 둔다. 실제 대량 전달 경로는 회귀 위험을 줄이기 위해 legacy DTO를
 * 유지하며, 후속 Phase에서 이 타입으로 완전히 대체한다.
 */
struct GridDataEntry {
    std::string name;                         ///< UI와 visibility map에 사용하는 grid 이름.
    std::array<int, 3> dims = {0, 0, 0};      ///< x, y, z 축 grid 해상도.
    float origin[3] = {0.0f, 0.0f, 0.0f};    ///< grid 원점의 Cartesian 좌표.
    float vectors[3][3] = {};                ///< grid cell basis vector.
    GridCoordinateConvention coordinateConvention =
        GridCoordinateConvention::PeriodicPoint; ///< 좌표 해석 계약.
    std::vector<float> values;                ///< scalar field 값 배열.
};

} // namespace data::domain
