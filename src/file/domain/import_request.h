/**
 * @file import_request.h
 * @brief structure import application service가 주고받는 요청 값을 정의한다.
 *
 * @details Phase 5에서는 embind public API와 MemFS file name 계약을 유지하기 위해
 * request가 MemFS root 기준 파일명만 소유한다. 실제 parser와 scene 적용은 legacy
 * callback 경로로 계속 이어진다.
 */
#pragma once

#include <string>

namespace file::domain {

/**
 * @brief MemFS에 이미 올라간 structure file import 요청.
 */
struct ImportRequest {
    std::string fileName; ///< MemFS root 기준 파일명. 앞의 '/'는 포함하지 않는다.
};

} // namespace file::domain
