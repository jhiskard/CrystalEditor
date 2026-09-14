/**
 * @file ui_metrics.cpp
 * @brief App sizing helper를 공통 UI metric facade 뒤로 위임한다.
 */
#include "ui_metrics.h"

#include "ui/app_shell/app_runtime.h"

namespace ui::common {

int UiMetrics::DevicePixelRatio() {
    return App::DevicePixelRatio();
}

float UiMetrics::UiScale() {
    return App::UiScale();
}

float UiMetrics::TextBaseWidth() {
    return App::TextBaseWidth();
}

} // namespace ui::common
