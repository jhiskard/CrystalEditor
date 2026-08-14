/**
 * @file progress_reporter.h
 * @brief loading progress 보고 port를 선언한다.
 *
 * @details import/export use case가 App에 직접 의존하지 않고 progress UI를
 * 갱신할 수 있게 하는 interface이다. Phase 2에서는 port와 legacy adapter만
 * 추가하고 기존 호출 경로는 유지한다.
 */
#pragma once

#include <string>

namespace windows::application {

class IProgressReporter {
public:
    virtual ~IProgressReporter() = default;

    virtual void SetProgressText(const std::string& title, const std::string& text) = 0;
    virtual void SetProgress(float progress) = 0;
    virtual void ShowProgress(bool show) = 0;
};

} // namespace windows::application
