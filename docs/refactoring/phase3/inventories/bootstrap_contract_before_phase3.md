# Phase 3 bootstrap 계약 기준선

작성일: 2026-08-13

## 기준 문서 확인

- 통합 계획서 Phase 3는 `main.cpp` 실행 순서 문서화, `_onBrowserResize` C linkage/export 보존, `createViewer` web bootstrap 보존, `callMain` vscode bootstrap 보존을 요구한다.
- 통합 계획서 11.5 gate는 web build, About Phase 표시, embind 이름, CMake source/export 계약, 전체 기능 체크리스트 반영을 요구한다.
- 통합 계획서 11.6은 Phase별 결과 평가서에 Phase 1 기준 전체 수동 확인 체크리스트를 포함하도록 요구한다.
- Phase 2 결과 평가서는 `BUILD_TARGET=web`, `BUILD_TARGET=vscode`, Docker `/workbench`, VSIX package/install, 실제 web/vscode UI 수동 확인 완료와 특이사항 없음 판정을 Phase 3 기준선으로 제공한다.

## 작업트리 기준선

작업 시작 시 `git status --short` 기준:

```text
 M CMakeLists.txt
 M src/app.cpp
?? src/file/application/
?? src/file/domain/
?? src/file/infrastructure/legacy_file_loader_adapter.cpp
?? src/file/infrastructure/legacy_file_loader_adapter.h
?? src/settings/
?? src/viewer/
?? src/windows/
```

위 변경은 Phase 2 산출물로 평가서에 기록된 상태와 일치하므로 되돌리지 않는다. Phase 3는 이 상태 위에서 계약 문서화, 주석 보강, About Phase 갱신만 수행한다.

## main.cpp bootstrap 보호 계약

- `App::Instance()`가 `MeshManager::Instance()`보다 먼저 준비된다.
- `glfwInit()` 실패 시 error callback 등록 후 종료하는 기존 흐름을 유지한다.
- canvas 크기는 `emscripten_get_canvas_element_size("#canvas", &width, &height)`로 조회한다.
- `glfwCreateWindow()` 직후, context current 설정 전에 `platform::RegisterVscodeResizeWindow(window)`를 호출한다.
- ImGui context 생성 이후 FontManager, App style/font/layout 초기화가 수행된다.
- `ImGui_ImplGlfw_InstallEmscriptenCallbacks(window, "#canvas")`와 `ImGui_ImplOpenGL3_Init()` 이후 `app.InitImGuiWindows()`를 호출한다.
- Emscripten main loop 안에서 `glfwPollEvents()`, iconified skip, ImGui new frame, `app.Render()`, ImGui render, multi-viewport 처리, `glfwSwapBuffers(window)` 순서를 유지한다.
- cleanup 순서는 ImGui backend/context, GLFW window/runtime 정리 흐름을 유지한다.

## web export 계약

- `WB_USE_PTHREADS=ON`
- `WB_VSCODE_EXTENSION=0`
- `EXPORTED_FUNCTIONS=['_main','_malloc','_free']`
- `EXPORTED_RUNTIME_METHODS=['FS','WORKERFS']`
- `MODULARIZE=1`
- `EXPORT_NAME='createViewer'`
- Next.js workbench는 `createViewer(moduleConfig)`로 module instance를 만들고 `module.initIdbfs()`를 호출한다.
- web build에는 public host bootstrap 계약으로 `callMain`을 추가하지 않는다.

## vscode export 계약

- `WB_USE_PTHREADS=OFF`
- `WB_VSCODE_EXTENSION=1`
- `EXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize`
- `EXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain`
- VSCode WebView host는 `callMain`으로 runtime을 시작할 수 있어야 한다.
- VSCode WebView host는 `_onBrowserResize(w,h)`를 호출할 수 있어야 한다.
- vscode build에서 `createViewer` modularized bootstrap 전제를 강제하지 않는다.

## resize callback 계약

- C++ 함수 이름은 `onBrowserResize`로 유지한다.
- Emscripten exported symbol은 `_onBrowserResize`로 유지한다.
- callback은 `extern "C"`와 `EMSCRIPTEN_KEEPALIVE`를 유지한다.
- `g_vscodeResizeWindow`는 `WB_VSCODE_EXTENSION` build guard 안에서만 컴파일된다.
- 갱신 순서는 `glfwSetWindowSize`, `ImGuiIO::DisplaySize`, `DisplayFramebufferScale`, `glViewport`를 유지한다.

## embind API 계약

`src/bind_function.cpp`의 public embind 이름은 Phase 3에서 변경하지 않는다. 기준 목록은 `embind_api_before_phase3.txt`에 별도 저장한다.
