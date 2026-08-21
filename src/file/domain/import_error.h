/**
 * @file import_error.h
 * @brief structure import failure popup으로 전달할 error payload를 정의한다.
 */
#pragma once

#include <string>

namespace file::domain {

/**
 * @brief routing/parser 진입 전 실패를 UI thread popup과 cleanup으로 넘기는 값.
 */
struct ImportError {
    std::string title;    ///< popup title. 비어 있으면 기본 import failure title을 사용한다.
    std::string message;  ///< popup 본문 메시지.
    std::string filePath; ///< cleanup 대상 MemFS path. 예: `/POSCAR`.
};

} // namespace file::domain
