/**
 * @file brillouin_zone_cell_info.h
 * @brief BZ 계산에 필요한 cell matrix DTO를 선언한다.
 */
#pragma once

namespace utilities::brillouin_zone {

/**
 * @brief real-space cell과 reciprocal cell matrix snapshot.
 */
struct BrillouinZoneCellInfo {
    double cell[3][3] {};
    double reciprocalCell[3][3] {};
};

} // namespace utilities::brillouin_zone
