/**
 * @file brillouin_zone_options.h
 * @brief Brillouin Zone Plot 입력 option DTO를 선언한다.
 */
#pragma once

#include <array>
#include <string>
#include <vector>

namespace utilities::brillouin_zone {

/**
 * @brief BZ Plot 생성과 option 재적용에 필요한 사용자 입력값.
 *
 * @details Phase 9 계약 보존: `All`/`all`/`ALL` path, interpolation point 수,
 * reciprocal vector 표시, special point label 표시 의미는 Phase 8과 동일하다.
 */
struct BrillouinZoneOptions {
    std::string path = "All"; ///< band path 문자열. `All`이면 lattice별 기본 path를 자동 선택한다.
    int npoints = 50;         ///< segment별 interpolation point 수. UI에서 10~500 범위로 clamp한다.
    bool showVectors = true;  ///< reciprocal lattice vector 표시 여부.
    bool showLabels = true;   ///< special k-point label 표시 여부.
};

/**
 * @brief special k-point table의 단일 행 DTO.
 */
struct SpecialPointEntry {
    std::string label;              ///< special point label.
    std::array<double, 3> position; ///< reciprocal fractional coordinate.
};

/**
 * @brief 현재 cell에서 표시할 special k-point table DTO.
 */
struct SpecialPointTable {
    std::string latticeType;              ///< 감지된 lattice type.
    std::vector<SpecialPointEntry> points; ///< UI table에 표시할 point 목록.
};

} // namespace utilities::brillouin_zone
