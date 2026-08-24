/**
 * @file edit_result.h
 * @brief Edit feature action 결과 타입을 선언한다.
 */
#pragma once

namespace edit::domain {

/**
 * @brief Edit action 수행 결과.
 */
struct EditResult {
    bool accepted = true;             ///< action이 gateway에 전달되었으면 true.
    const char* reason = "accepted";  ///< 내부 진단용 결과 설명.

    static EditResult Accepted() { return {}; }
};

} // namespace edit::domain

