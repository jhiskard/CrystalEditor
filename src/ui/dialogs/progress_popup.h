/**
 * @file progress_popup.h
 * @brief loading progress modal renderer와 상태 구조를 선언한다.
 *
 * @details Phase 4 책임 분리로 progress popup UI와 popup state 묶음을 App에서
 * `src/ui/dialogs`로 이동한다. Viewer pause 제어는 기존 계약대로 App facade가 유지한다.
 */
#pragma once

#include <string>

namespace ui::dialogs {

/**
 * @brief loading progress popup에 필요한 표시 상태.
 */
struct ProgressPopupState {
    bool show = false;                         ///< popup 표시 여부.
    float progress = 0.0f;                     ///< 0.0f~1.0f 진행률.
    std::string title { "Loading..." };        ///< popup title.
    std::string text { "Loading..." };         ///< popup body text.
};

/**
 * @brief loading progress modal popup renderer.
 */
class ProgressPopup {
public:
    /**
     * @brief progress modal popup을 렌더링한다.
     */
    static void Render(const ProgressPopupState& state);

    /**
     * @brief popup을 표시하기 전 진행률을 Phase 3 기준으로 초기화한다.
     */
    static void ResetForShow(ProgressPopupState& state);

    /**
     * @brief popup을 숨길 때 title/text를 Phase 3 기준 기본값으로 되돌린다.
     */
    static void ResetForHide(ProgressPopupState& state);
};

} // namespace ui::dialogs
