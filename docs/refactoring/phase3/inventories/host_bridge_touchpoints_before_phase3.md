# Phase 3 host bridge touchpoints before

작성일: 2026-08-13

## web / Next.js workbench

| 위치 | touchpoint | 계약 |
| ---- | ---------- | ---- |
| `CMakeLists.txt` | `-sMODULARIZE=1`, `-sEXPORT_NAME='createViewer'` | web build JS는 `createViewer(config)` bootstrap을 제공한다. |
| `CMakeLists.txt` | `EXPORTED_RUNTIME_METHODS=['FS','WORKERFS']` | workbench는 module instance의 FS와 embind API를 사용한다. |
| `app/workbench/page.tsx` | `createViewer(moduleConfig).then(...)` | module 생성 후 `window.VtkModule`에 저장한다. |
| `app/workbench/page.tsx` | `module.initIdbfs()` | WASM module 준비 후 IDBFS를 mount한다. |
| `app/workbench/page.tsx` | `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile` | parent/opener 또는 file payload import 시 기존 embind loader 이름을 사용한다. |

## vscode / WebView

| 위치 | touchpoint | 계약 |
| ---- | ---------- | ---- |
| `CMakeLists.txt` | `EXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize` | host script가 `_onBrowserResize(w,h)`를 호출할 수 있어야 한다. |
| `CMakeLists.txt` | `EXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain` | host script가 non-modular runtime을 `callMain`으로 시작할 수 있어야 한다. |
| `src/main.cpp` | `platform::RegisterVscodeResizeWindow(window)` | GLFW window 생성 직후 resize callback 대상 window를 등록한다. |
| `src/platform/vscode_webview_bridge.h` | `RegisterVscodeResizeWindow(GLFWwindow*)` | web build에서는 no-op, vscode build에서는 callback 대상 window를 저장한다. |
| `src/platform/vscode_webview_bridge.cpp` | `extern "C"`, `EMSCRIPTEN_KEEPALIVE`, `onBrowserResize` | C++ 함수 이름은 `onBrowserResize`, exported symbol은 `_onBrowserResize`로 유지한다. |
| `src/platform/vscode_webview_bridge.cpp` | `g_vscodeResizeWindow` | `WB_VSCODE_EXTENSION` build guard 안에서만 컴파일되는 window pointer이다. |

## build profile / UI policy

| 위치 | touchpoint | 계약 |
| ---- | ---------- | ---- |
| `src/platform/build_profile.h` | `WB_VSCODE_EXTENSION`, `WB_USE_PTHREADS` helper | build target 의미를 App/UI에서 직접 해석하지 않도록 보조한다. |
| `src/ui/menu/menu_visibility_policy.h` | File import menu visibility | vscode build에서 `Open Structure File` 메뉴 숨김 계약을 유지한다. |
| `src/app.cpp` | `platform::BuildProfileName()` | About popup에 build target을 표시한다. |
| `src/app.cpp` | `platform::DefaultFontSizePresetValue()` | web Large, vscode Small 기본 font preset 계약을 유지한다. |

## resize callback 순서

`onBrowserResize(w,h)`는 다음 순서를 유지한다.

1. `g_vscodeResizeWindow`가 없으면 조기 반환한다.
2. `glfwSetWindowSize(g_vscodeResizeWindow, w, h)`
3. `ImGui::GetIO().DisplaySize = ImVec2(w, h)`
4. `ImGui::GetIO().DisplayFramebufferScale = ImVec2(1.0f, 1.0f)`
5. `glViewport(0, 0, w, h)`

## Phase 3 protection decision

- host bridge touchpoint는 문서화 대상이며 Phase 3에서 이동하거나 wiring하지 않는다.
- false-positive를 제외하면 `_onBrowserResize` 관련 executable touchpoint는 CMake export, `main.cpp` registration, `vscode_webview_bridge.*`로 제한된다.
