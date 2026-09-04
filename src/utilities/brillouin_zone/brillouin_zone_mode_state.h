/**
 * @file brillouin_zone_mode_state.h
 * @brief BZ/crystal mode 표시 상태 DTO를 선언한다.
 */
#pragma once

#include <string>

namespace utilities::brillouin_zone {

/**
 * @brief UI가 표시하는 Brillouin Zone mode 상태.
 *
 * @details Phase 9 책임 분리: 실제 mode 여부는 application facade가 조회하고,
 * UI는 마지막 오류 메시지와 함께 표시 상태만 반영한다.
 */
struct BrillouinZoneModeState {
    bool showingBZ = false;          ///< 현재 BZ Plot mode이면 true.
    std::string lastErrorMessage {}; ///< 마지막 mode 전환/option 재적용 오류 메시지.
};

} // namespace utilities::brillouin_zone
