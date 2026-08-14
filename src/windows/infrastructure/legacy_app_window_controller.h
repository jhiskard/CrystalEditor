/**
 * @file legacy_app_window_controller.h
 * @brief window/progress application port를 legacy App singleton에 연결하는 adapter를 선언한다.
 *
 * @details Phase 2에서는 이미 public으로 열려 있는 App operation만 구현한다.
 * 아직 지원할 수 없는 window는 Show() 또는 Focus()에서 false를 반환한다.
 */
#pragma once

#include "../application/progress_reporter.h"
#include "../application/window_controller.h"

namespace windows::infrastructure {

class LegacyAppWindowController final
    : public windows::application::IWindowController
    , public windows::application::IProgressReporter {
public:
    bool Show(windows::domain::WindowId id, bool show) override;
    bool Focus(windows::domain::WindowId id) override;

    void SetProgressText(const std::string& title, const std::string& text) override;
    void SetProgress(float progress) override;
    void ShowProgress(bool show) override;
};

} // namespace windows::infrastructure
