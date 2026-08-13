#pragma once

/**
 * @file build_profile.h
 * @brief Compile-time WASM build profile 값을 조회하는 작은 platform helper를 제공한다.
 *
 * @details Phase 0 리팩터링에서 `WB_VSCODE_EXTENSION`과 `WB_USE_PTHREADS` 분기의 의미를
 * App/UI 코드 밖으로 모으기 위해 추가했다. UI와 application 계층은 직접 preprocessor
 * 분기를 반복하지 않고 이 파일의 read-only helper를 통해 build target 차이를 확인한다.
 *
 * @warning 반환값을 바꾸면 `BUILD_TARGET=web`의 `createViewer` 계약, VSCode/WebView의
 * `_onBrowserResize` 계약, File menu visibility, default font preset smoke test를 함께 확인해야 한다.
 */

namespace platform {

/**
 * @brief 현재 build가 VSCode/WebView extension profile인지 반환한다.
 *
 * @return `WB_VSCODE_EXTENSION`이 true로 정의된 build이면 true, 일반 web build이면 false.
 *
 * @note Phase 0 리팩터링으로 App의 직접 compile-time 분기를 이 helper에 모았다.
 */
inline constexpr bool IsVscodeExtensionBuild() {
    // VSCode/WebView build는 non-modular bootstrap, resize callback, 작은 기본 font preset을 사용한다.
#if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
    return true;
#else
    return false;
#endif
}

/**
 * @brief 현재 build가 Emscripten pthread profile인지 반환한다.
 *
 * @return `WB_USE_PTHREADS`가 true로 정의된 build이면 true.
 *
 * @note 현재 `BUILD_TARGET=web`은 pthread profile이고, `BUILD_TARGET=vscode`는 non-pthread profile이다.
 */
inline constexpr bool IsPthreadsBuild() {
    // pthread 여부는 generated JS bootstrap 형태와 CMake export option 계약에 연결된다.
#if defined(WB_USE_PTHREADS) && WB_USE_PTHREADS
    return true;
#else
    return false;
#endif
}

/**
 * @brief 현재 build profile 이름을 host contract 문서와 같은 문자열로 반환한다.
 *
 * @return VSCode/WebView build이면 `"vscode"`, 일반 web build이면 `"web"`.
 */
inline constexpr const char* BuildProfileName() {
    return IsVscodeExtensionBuild() ? "vscode" : "web";
}

/**
 * @brief build profile별 기본 ImGui font size preset 값을 반환한다.
 *
 * @return VSCode/WebView build는 Small에 해당하는 `0`, 일반 web build는 Large에 해당하는 `2`.
 *
 * @post `App::SetInitFontSize()`는 이 값을 localStorage fallback 기본값으로 사용한다.
 * @warning 이 값은 기존 UI scale 동작 보존 계약이므로 web/vscode smoke test와 함께 변경해야 한다.
 */
inline constexpr int DefaultFontSizePresetValue() {
    return IsVscodeExtensionBuild() ? 0 : 2;
}

} // namespace platform
