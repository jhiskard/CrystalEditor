# Phase 3 bootstrap 계약 after

작성일: 2026-08-13

## 변경 요약

Phase 3 코드 변경은 다음으로 제한했다.

- `src/app.cpp` About popup 표시 정보를 `Phase 3`, `completed`, `Main Bootstrap Protection`으로 갱신했다.
- `src/main.cpp`에 `RegisterVscodeResizeWindow(window)` 호출 위치와 main loop 순서를 보호 계약으로 설명하는 한글 주석을 보강했다.
- `src/platform/vscode_webview_bridge.cpp`에 `_onBrowserResize` C symbol, `EMSCRIPTEN_KEEPALIVE`, build guard, resize 갱신 순서가 Phase 3 보호 계약임을 보강했다.
- `CMakeLists.txt`에 web/vscode export option을 보호 계약으로 설명하는 한글 주석을 보강했다.

기능 이동, function 추출, runtime wiring 변경, CMake option 값 변경은 수행하지 않았다.

## main.cpp bootstrap 순서 검증

`src/main.cpp` bootstrap 순서는 `bootstrap_sequence_before_phase3.md`와 동등하게 유지된다.

- `App::Instance()` 후 `MeshManager::Instance()` 준비
- `glfwInit()` 후 OpenGL context hint 설정
- `emscripten_get_canvas_element_size()` 후 `glfwCreateWindow()`
- `glfwCreateWindow()` 직후 `platform::RegisterVscodeResizeWindow(window)` 호출
- `glfwMakeContextCurrent()` 이후 OpenGL/WebGL context logging
- `ImGui::CreateContext()` 이후 FontManager와 App style/font 초기화
- ImGui GLFW/Emscripten/OpenGL backend 초기화 후 `app.InitImGuiWindows()`
- Emscripten main loop 내부의 event polling, iconified skip, new frame, `app.Render()`, render, multi-viewport 처리, swap buffer 순서 유지

## web export 계약 검증

before와 after의 web 계약은 동일하다.

- `WB_USE_PTHREADS=ON`
- `WB_VSCODE_EXTENSION=0`
- `EXPORTED_FUNCTIONS=['_main','_malloc','_free']`
- `EXPORTED_RUNTIME_METHODS=['FS','WORKERFS']`
- `MODULARIZE=1`
- `EXPORT_NAME='createViewer'`
- web public host bootstrap에 `callMain`을 추가하지 않았다.

## vscode export 계약 검증

before와 after의 vscode 계약은 동일하다.

- `WB_USE_PTHREADS=OFF`
- `WB_VSCODE_EXTENSION=1`
- `EXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize`
- `EXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain`
- vscode build에 `createViewer` bootstrap 전제를 추가하지 않았다.

## resize callback 계약 검증

before와 after의 resize callback 계약은 동일하다.

- `onBrowserResize` 함수명 유지
- `_onBrowserResize` export 이름 유지
- `extern "C"` linkage 유지
- `EMSCRIPTEN_KEEPALIVE` 유지
- `WB_VSCODE_EXTENSION` compile guard 유지
- `g_vscodeResizeWindow`는 vscode build guard 안에서만 사용
- `glfwSetWindowSize`, `ImGuiIO::DisplaySize`, `DisplayFramebufferScale`, `glViewport` 순서 유지

## embind API 계약 검증

`src/bind_function.cpp`는 Phase 3에서 수정하지 않았다. before/after embind public API 이름은 동일하다.

## About 표시 계약

`src/app.cpp`의 `renderAboutPopup()`은 다음 값을 표시하도록 갱신되었다.

- Phase: `Phase 3`
- Status: `completed`
- Title: `Main Bootstrap Protection`
- Summary: `main.cpp bootstrap and Emscripten export contracts protected`
- Build target: `platform::BuildProfileName()` 결과 유지
