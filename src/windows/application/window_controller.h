/**
 * @file window_controller.h
 * @brief window 표시와 focus 제어 port를 선언한다.
 *
 * @details Phase 2에서는 legacy App singleton이 window flag를 계속 소유한다.
 * 이후 Phase에서 menu action과 layout logic을 작은 application 경계 뒤로
 * 이동하기 위한 전환기 interface이다.
 */
#pragma once

#include "../domain/window_id.h"

namespace windows::application {

class IWindowController {
public:
    virtual ~IWindowController() = default;

    /**
     * @brief window 표시 또는 숨김을 요청한다.
     * @return backing 구현이 요청한 id를 지원하면 true.
     */
    virtual bool Show(windows::domain::WindowId id, bool show) = 0;

    /**
     * @brief window focus 이동을 요청한다.
     * @return backing 구현이 요청한 id를 지원하면 true.
     */
    virtual bool Focus(windows::domain::WindowId id) = 0;
};

} // namespace windows::application
