/**
 * @file ui_metrics.h
 * @brief 공통 UI 크기 계산에 쓰는 metric facade를 선언한다.
 *
 * @details Phase 10 책임 분리: feature UI가 `App` singleton의 sizing helper를
 * 직접 호출하지 않고 이 얇은 helper를 통해 같은 값을 읽는다. 표시 크기와
 * 기존 ImGui layout 계약은 변경하지 않는다.
 */
#pragma once

namespace ui::common {

/**
 * @brief 기존 App UI metric 값을 보존해 제공하는 공통 UI helper.
 */
class UiMetrics {
public:
    /**
     * @brief device pixel ratio 기반 정수 scale을 반환한다.
     */
    static int DevicePixelRatio();

    /**
     * @brief 기존 `App::UiScale()`과 같은 UI scale을 반환한다.
     */
    static float UiScale();

    /**
     * @brief 기존 `App::TextBaseWidth()`와 같은 text 기준 폭을 반환한다.
     */
    static float TextBaseWidth();
};

} // namespace ui::common
