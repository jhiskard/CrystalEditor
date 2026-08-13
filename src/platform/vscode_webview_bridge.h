#pragma once

/**
 * @file vscode_webview_bridge.h
 * @brief VSCode/WebView host가 호출하는 browser resize callback bridge를 선언한다.
 *
 * @details Phase 1 리팩터링에서 `_onBrowserResize` export 계약과 GLFW/ImGui/OpenGL viewport
 * 갱신 순서를 `main.cpp` 밖의 platform adapter로 분리한다. 일반 web build에서는 등록 함수가
 * no-op이며, VSCode/WebView build에서만 callback이 GLFW window 포인터를 사용한다.
 *
 * @warning CMake의 `_onBrowserResize` export 이름, VSCode extension WebView script의 호출 이름,
 * glfwSetWindowSize(), ImGui DisplaySize, DisplayFramebufferScale, glViewport 갱신 순서를 함께
 * 보존해야 한다.
 */

struct GLFWwindow;

namespace platform {

/**
 * @brief VSCode/WebView resize callback에서 갱신할 GLFW window를 등록한다.
 *
 * @param[in] window glfwCreateWindow()가 반환한 window 포인터. 소유권은 GLFW에 있다.
 *
 * @post VSCode/WebView build에서는 `_onBrowserResize(w,h)` 호출 시 이 window 크기와 ImGui/OpenGL
 * display state가 갱신된다. 일반 web build에서는 호출해도 상태 변화가 없다.
 */
void RegisterVscodeResizeWindow(GLFWwindow* window);

} // namespace platform
