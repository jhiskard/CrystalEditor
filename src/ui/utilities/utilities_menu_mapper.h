/**
 * @file utilities_menu_mapper.h
 * @brief Utilities menu request와 표시 label mapping을 선언한다.
 */
#pragma once

#include "../../utilities/application/utilities_menu_request.h"

namespace ui::utilities {

/**
 * @brief Utilities menu item label을 반환한다.
 *
 * @details Phase 9 계약 보존: `Utilities > Brillouin Zone` 표시 문자열은 변경하지 않는다.
 */
const char* UtilitiesMenuLabel(::utilities::domain::UtilitiesMenuRequest request);

} // namespace ui::utilities
