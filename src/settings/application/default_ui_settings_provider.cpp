/**
 * @file default_ui_settings_provider.cpp
 * @brief build profile helper를 통해 기본 UI 설정값을 구현한다.
 */

#include "default_ui_settings_provider.h"

#include "../../platform/build_profile.h"

namespace settings::application {

int DefaultUiSettingsProvider::DefaultFontSizePresetValue() {
    // Phase 4 계약 보존: web은 Large, VSCode/WebView는 Small 기본값을 유지한다.
    return platform::DefaultFontSizePresetValue();
}

} // namespace settings::application
