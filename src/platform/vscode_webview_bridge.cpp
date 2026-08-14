/**
 * @file vscode_webview_bridge.cpp
 * @brief VSCode/WebView resize callback의 Emscripten export와 render surface 갱신을 구현한다.
 *
 * @details `main.cpp`는 GLFW window 생성 직후 RegisterVscodeResizeWindow()만 호출하고,
 * 이 파일이 VSCode/WebView 전용 `_onBrowserResize` C symbol과 callback 구현을 소유한다.
 * Phase 3에서는 C linkage, `EMSCRIPTEN_KEEPALIVE`, build guard, resize 갱신 순서를
 * 이후 bootstrap 분리 작업의 보호 계약으로 고정한다.
 */
#include "vscode_webview_bridge.h"

#define GLFW_INCLUDE_ES3
#define GLFW_INCLUDE_GLEXT
#include <GLFW/glfw3.h>

#include <imgui.h>

#include <emscripten/emscripten.h>

#if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
namespace {
GLFWwindow* g_vscodeResizeWindow = nullptr;
}

extern "C" {
/**
 * @brief VSCode/WebView host script가 canvas resize 후 호출하는 exported C callback.
 *
 * @details Emscripten은 C symbol `_onBrowserResize`를 export하므로 C++ 함수 이름은
 * `onBrowserResize`로 유지한다. 기존 callback의 GLFW window resize, ImGui display state,
 * OpenGL viewport 갱신 순서를 그대로 보존한다.
 */
EMSCRIPTEN_KEEPALIVE
void onBrowserResize(int w, int h) {
    EM_ASM({
        console.log("onBrowserResize called:", $0, $1);
    }, w, h);

    if (!g_vscodeResizeWindow) {
        return;
    }

    glfwSetWindowSize(g_vscodeResizeWindow, w, h);

    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(w), static_cast<float>(h));
    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);

    glViewport(0, 0, w, h);
}
}
#endif

namespace platform {

void RegisterVscodeResizeWindow(GLFWwindow* window) {
#if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
    g_vscodeResizeWindow = window;
#else
    (void)window;
#endif
}

} // namespace platform
