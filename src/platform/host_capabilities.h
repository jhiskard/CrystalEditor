#pragma once

/**
 * @file host_capabilities.h
 * @brief host runtime이 제공하는 file, message, resize 기능 차이를 표현한다.
 *
 * @details Phase 0 리팩터링에서 compile-time build profile과 runtime host capability를
 * 분리하기 위한 시작점으로 추가했다. 현재는 build profile에서 기본 capability를 계산하지만,
 * 후속 Phase에서는 browser, VSCode WebView, external embedding host가 주입하는 runtime
 * adapter의 입력값으로 확장할 수 있다.
 *
 * @warning capability 의미를 바꾸면 File import/export bridge, VSCode resize bridge,
 * Next.js workbench embedding 경로를 함께 검증해야 한다.
 */

#include "build_profile.h"

namespace platform {

/**
 * @brief CrystalViewer WASM host가 제공하는 선택적 기능 목록.
 *
 * @details UI menu policy와 feature infrastructure adapter가 host별 동작 차이를 판단할 때
 * 사용하는 값 객체이다. Domain 계층은 host capability를 알지 않아야 하며, 필요한 경우
 * Application port나 Infrastructure adapter에서만 소비한다.
 */
struct HostCapabilities {
    bool canOpenBrowserFileDialog = true; ///< Browser file dialog를 C++/Emscripten 경로에서 열 수 있는지 여부.
    bool canUseVscodePostMessage = false; ///< `window.vscodeApi.postMessage` bridge 사용 가능 여부.
    bool canUseBrowserDownload = true;    ///< Browser Blob download fallback 사용 가능 여부.
    bool canUseParentPostMessage = true;  ///< parent/opener `postMessage` bridge 사용 가능 여부.
    bool canUseResizeCallback = false;    ///< host가 `_onBrowserResize(w,h)` callback을 호출할 수 있는지 여부.
};

/**
 * @brief build profile에서 추론한 기본 host capability를 반환한다.
 *
 * @return 일반 web build는 browser file dialog를 열 수 있고, VSCode/WebView build는 resize callback을 사용한다.
 *
 * @note Phase 0에서는 기존 동작 보존을 위해 compile-time profile만 사용한다.
 * 후속 Phase에서 runtime host 탐지가 들어오더라도 이 함수의 기본값은 regression 기준으로 유지한다.
 */
inline constexpr HostCapabilities DefaultHostCapabilities() {
    return HostCapabilities {
        !IsVscodeExtensionBuild(),
        false,
        true,
        true,
        IsVscodeExtensionBuild()
    };
}

} // namespace platform
