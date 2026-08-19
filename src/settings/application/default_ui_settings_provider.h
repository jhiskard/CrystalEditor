/**
 * @file default_ui_settings_provider.h
 * @brief build profile별 기본 UI 설정값을 제공한다.
 *
 * @details Phase 4 책임 분리로 App의 초기 UI 설정 fallback 선택을 settings application
 * 경계로 이동한다. localStorage에 저장된 사용자 설정을 덮어쓰지 않고, 값이 없을 때만
 * web/vscode 기본 font preset 계약을 제공한다.
 */
#pragma once

namespace settings::application {

/**
 * @brief build target별 기본 UI 설정값 provider.
 */
class DefaultUiSettingsProvider {
public:
    /**
     * @brief build profile별 기본 ImGui font size preset 값을 반환한다.
     *
     * @return web build는 Large에 해당하는 `2`, vscode build는 Small에 해당하는 `0`.
     */
    static int DefaultFontSizePresetValue();
};

} // namespace settings::application
