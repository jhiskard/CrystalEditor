/**
 * @file data_menu_mapper.h
 * @brief Data menu label과 domain request 매핑 helper를 선언한다.
 */
#pragma once

#include "../../data/domain/data_menu_request.h"

namespace ui::data {

/**
 * @brief Data menu item label을 반환한다.
 *
 * @details Phase 8 계약 보존: 기존 menu label 문자열은 여기서 한 곳에 고정한다.
 */
const char* DataMenuLabel(::data::domain::DataMenuRequest request);

} // namespace ui::data
