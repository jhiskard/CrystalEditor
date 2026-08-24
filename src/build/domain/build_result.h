/**
 * @file build_result.h
 * @brief Build feature action 결과를 표현하는 작은 값 타입을 선언한다.
 */
#pragma once

namespace build::domain {

/**
 * @brief Build action 수행 결과.
 *
 * @details Phase 6에서는 기능 추가 없이 legacy 동작을 위임하므로 성공 여부와 계약 보존 메시지만
 * 보관한다. 후속 Phase에서 validation이 늘어나면 reason을 사용자-facing 오류로 확장할 수 있다.
 */
struct BuildResult {
    bool accepted = true;              ///< action이 gateway에 전달되었으면 true.
    const char* reason = "accepted";   ///< 내부 진단용 결과 설명.

    /**
     * @brief 성공 결과를 생성한다.
     */
    static BuildResult Accepted() { return {}; }
};

} // namespace build::domain

