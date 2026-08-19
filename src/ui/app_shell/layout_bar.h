/**
 * @file layout_bar.h
 * @brief menu bar 우측 layout preset button renderer를 선언한다.
 */
#pragma once

#include "../../windows/application/layout_preset_service.h"

#include <functional>

namespace ui::app_shell {

/**
 * @brief Layout 1/2/3/Reset button이 호출할 action 묶음.
 */
struct LayoutBarActions {
    std::function<void(windows::application::LayoutPreset)> requestLayout; ///< layout preset 요청 callback.
};

/**
 * @brief 기존 layout button label과 tooltip을 렌더링한다.
 */
class LayoutBar {
public:
    /**
     * @brief Layout 1/2/3/Reset button을 기존 순서와 문구로 렌더링한다.
     */
    static void Render(const LayoutBarActions& actions);
};

} // namespace ui::app_shell
