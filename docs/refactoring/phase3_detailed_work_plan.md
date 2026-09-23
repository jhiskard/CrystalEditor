# Phase 3 세부 작업계획서 - main.cpp bootstrap 보호

작성일: 2026-08-13

상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`

기준 결과보고서: `docs/refactoring/phase2_detailed_work_result.md`

대상 범위: Phase 3. `main.cpp` bootstrap 보호

## 0. 별도 대화창 실행 지시문

다음 대화창에서 Phase 3를 바로 실행할 때는 아래 문장을 사용한다.

```text
docs/refactoring/phase3_detailed_work_plan.md를 기준으로 Phase 3 작업을 실행한다.
Phase 2 결과 평가서를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며,
먼저 P3-0과 P3-1 기준선 inventory를 작성한 뒤 main.cpp bootstrap 실행 순서와
web/vscode Emscripten export 계약을 문서로 고정한다.
기능 이동이나 runtime wiring 변경은 하지 않고, 필요 시 계약 보존 주석만 한글로 보강한다.
About Phase 정보를 Phase 3 completed로 갱신한 뒤 web/vscode build, Docker /workbench,
VSCode extension package/install, Phase 1 기준 전체 수동 확인 체크리스트,
phase3_detailed_work_result.md 작성까지 진행한다.
```

## 1. 목적

Phase 3의 목적은 이후 Phase 4 이상의 App UI shell, File 기능, Viewer 기능 분리 과정에서 WASM 실행 진입점과 host bootstrap 계약이 흔들리지 않도록 `main.cpp` 실행 순서와 Emscripten export 계약을 기준선으로 고정하는 것이다.

Phase 3는 기능 이동 단계가 아니다. `main.cpp`의 초기화 순서, web build의 `createViewer` bootstrap, vscode build의 `callMain` 및 `_onBrowserResize` 계약, 기존 embind 함수 이름을 보존한다. 허용되는 사용자-visible 변경은 About popup의 Phase 표시를 Phase 3로 갱신하는 것뿐이다.

Phase 3 완료 후 기대 상태:

- `main.cpp`의 bootstrap 실행 순서가 문서화되어 다음 Phase에서 비교 기준으로 사용된다.
- web/vscode Emscripten export option과 runtime method 계약이 before/after inventory로 고정된다.
- VSCode/WebView resize callback의 C linkage, `EMSCRIPTEN_KEEPALIVE`, export 이름 `_onBrowserResize` 보존 여부가 검증된다.
- `g_vscodeResizeWindow` 또는 동등한 resize window pointer가 VSCode build에서만 사용되는지 확인된다.
- `bind_function.cpp` embind public 함수 이름이 변경되지 않았음이 기록된다.
- web/vscode WASM build, Docker `/workbench`, VSCode extension package/install, 실제 UI 수동 확인이 완료된다.
- Phase 3 결과 평가서가 Phase 1 결과 평가서 형식과 Phase 1 기준 수동 테스트 항목을 따른다.

## 2. 최신 기준선

Phase 3는 `docs/refactoring/phase2_detailed_work_result.md`의 최종 상태를 기준선으로 삼는다.

Phase 2 완료 상태:

- Phase 2 평가 결론은 "Phase 2 완료"이다.
- `BUILD_TARGET=web` 및 `BUILD_TARGET=vscode` WASM build가 완료되었다.
- Docker `/workbench` HTTP smoke가 완료되었다.
- VSIX package 생성과 VS Code extension 설치가 완료되었다.
- 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인이 완료되었고 특이사항은 없었다.
- Phase 2 아키텍처 골격 추가로 인한 신규 회귀는 발견되지 않았다.
- 신규/수정 코드 주석은 이전 Phase와 일관되도록 한글 Doxygen 스타일로 정리되었다.
- `IStructureImportService`는 현재 `HandleStructureFile(fileName)` 자동 판별 경로를 표현하므로 별도 `StructureImportFormat` domain enum은 추가하지 않았다.

Phase 2 이후 제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 `0.0.4` 기준본에서도 재현된 기존 오동작이다. Phase 3 회귀 체크리스트와 향후 Phase 체크리스트에서 제외한다.
- `window visibility 저장/복원 key가 기존 설정과 호환된다` 항목은 `/settings/window_visibility.ini`에 직접 접근하거나 legacy key를 주입해 확인해야 한다. 현재 수동 검증 환경에서는 접근 방법이 없으므로 Phase 3 회귀 체크리스트와 향후 Phase 체크리스트에서 제외한다.

보존 파일:

- `CMakeLists_0.0.4.txt`는 리팩터링 착수 전 `CMakeLists.txt` 보존본이다. Phase 3에서 수정하지 않는다.

## 3. 현재 bootstrap 계약 기준

### 3.1 web build 계약

`BUILD_TARGET=web`의 현재 계약은 아래와 같다.

- `WB_USE_PTHREADS=ON`
- `WB_VSCODE_EXTENSION=0`
- Emscripten pthread 옵션 유지
- `EXPORTED_FUNCTIONS=['_main','_malloc','_free']`
- `EXPORTED_RUNTIME_METHODS=['FS','WORKERFS']`
- `MODULARIZE=1`
- `EXPORT_NAME='createViewer'`
- Next.js workbench는 `createViewer(moduleConfig)` 방식으로 WASM module을 생성한다.
- web build의 public host bootstrap에 `callMain` 기반 초기화를 섞지 않는다. 단, Emscripten이 생성한 JS 내부 구현에 `callMain` 문자열이 포함될 수 있으므로, 검증 기준은 CMake의 web branch `EXPORTED_RUNTIME_METHODS`와 `createViewer` export 계약이다.

### 3.2 vscode build 계약

`BUILD_TARGET=vscode`의 현재 계약은 아래와 같다.

- `WB_USE_PTHREADS=OFF`
- `WB_VSCODE_EXTENSION=1`
- `EXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize`
- `EXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain`
- VSCode WebView host는 non-pthread build 산출물을 extension `media/`에 포함한다.
- VSCode WebView host는 `callMain`으로 runtime을 시작할 수 있어야 한다.
- VSCode WebView host는 `_onBrowserResize(w,h)` export를 호출할 수 있어야 한다.
- vscode build에서 `createViewer` 전제를 강제하지 않는다.

### 3.3 resize callback 계약

현재 VSCode/WebView resize callback은 `src/platform/vscode_webview_bridge.h/cpp`가 소유한다.

보존해야 할 계약:

- `extern "C"` linkage를 유지한다.
- C++ 함수 이름은 `onBrowserResize`로 유지한다.
- Emscripten export symbol은 `_onBrowserResize`로 유지한다.
- `EMSCRIPTEN_KEEPALIVE`를 유지한다.
- resize callback 구현과 resize window pointer는 `WB_VSCODE_EXTENSION` build에서만 컴파일되도록 유지한다.
- callback 내부 갱신 순서는 `glfwSetWindowSize`, `ImGuiIO::DisplaySize`, `DisplayFramebufferScale`, `glViewport` 순서를 보존한다.
- `main.cpp`는 GLFW window 생성 직후 `platform::RegisterVscodeResizeWindow(window)` 호출만 수행한다.

### 3.4 embind public API 계약

`src/bind_function.cpp`의 public embind 함수 이름은 Phase 3에서 변경하지 않는다.

현재 보존 대상:

- `initIdbfs`
- `saveImGuiIniFile`
- `loadImGuiIniFile`
- `loadArrayBuffer`
- `loadChgcarFile`
- `handleXSFGridFile`
- `handleStructureFile`
- `writeChunk`
- `closeFile`
- `processFileInBackground`
- `showProgressPopup`
- `setProgressPopupText`
- `printMeshTree`는 `DEBUG_BUILD`에서만 유지되는 debug binding이다.

### 3.5 `main.cpp` 실행 순서 기준

Phase 3 시작 시점의 `main.cpp` 실행 순서는 다음 순서로 문서화하고, Phase 3 후에도 동일해야 한다.

1. bootstrap 시작 로그 기록
2. `App::Instance()` 준비
3. `MeshManager::Instance()` 준비
4. `glfwInit()` 실행 및 실패 시 종료
5. OpenGL context hint 설정
6. `emscripten_get_canvas_element_size("#canvas", &width, &height)`로 초기 canvas 크기 조회
7. `glfwCreateWindow(width, height, "VTK-Workbench", nullptr, nullptr)` 실행
8. GLFW window 생성 실패 시 `glfwTerminate()` 후 종료
9. `platform::RegisterVscodeResizeWindow(window)` 호출
10. `glfwMakeContextCurrent(window)` 호출
11. OpenGL/WebGL context version 로그 기록
12. `IMGUI_CHECKVERSION()`, `ImGui::CreateContext()` 실행
13. `ImGuiIO` 설정 및 `io.IniFilename = nullptr`
14. ImGui config flag 설정
15. `FontManager::Instance()` 준비
16. `app.SetInitColorStyle()`
17. `app.SetInitFontSize()`
18. `app.SetDetailedStyle()`
19. `ImGui::GetStyle().ScaleAllSizes(app.DevicePixelRatio())`
20. GLSL version `#version 300 es` 지정
21. `ImGui_ImplGlfw_InitForOpenGL(window, true)`
22. `ImGui_ImplGlfw_InstallEmscriptenCallbacks(window, "#canvas")`
23. `ImGui_ImplOpenGL3_Init(glsl_version)`
24. `app.InitImGuiWindows()`
25. `emscripten_set_main_loop()`에 연결되는 frame loop 등록
26. 매 frame에서 `glfwPollEvents()`
27. iconified 상태면 sleep 후 frame skip
28. ImGui new frame 시작
29. `app.Render()`
30. ImGui render 및 OpenGL draw data render
31. multi-viewport platform window update/render 후 context 복원
32. `glfwSwapBuffers(window)`
33. main loop 종료 후 ImGui backend/context, GLFW window/runtime 정리

## 4. 포함 범위

### 4.1 코드 포함 범위

Phase 3에서 수정할 수 있는 파일:

- `src/app.cpp`
  - About popup Phase 정보를 Phase 3로 갱신한다.
- `src/main.cpp`
  - 실행 순서와 bootstrap 계약을 설명하는 한글 주석 보강만 허용한다.
  - 함수 추출, 초기화 순서 변경, main loop 구조 변경은 기본적으로 금지한다.
- `src/platform/vscode_webview_bridge.h`
- `src/platform/vscode_webview_bridge.cpp`
  - `_onBrowserResize` 계약을 설명하는 한글 주석 보강만 허용한다.
  - C linkage, symbol 이름, `EMSCRIPTEN_KEEPALIVE`, compile guard 변경은 금지한다.
- `CMakeLists.txt`
  - export contract를 설명하는 한글 주석 보강만 허용한다.
  - link option, compile definition, source prefix 변경은 금지한다.

Phase 3 기본 계획에는 새 C++ 코드 파일 추가가 없다. 새 `.cpp/.h` 파일을 반드시 추가해야 할 상황이 생기면, 먼저 그 필요성을 Phase 3 결과 평가서에 기록하고 `CMakeLists.txt`에는 한국어 Phase 3 주석 아래 `webassembly/src/...` prefix로만 추가한다.

### 4.2 문서 포함 범위

Phase 3 실행 중 생성할 산출물:

```text
docs/refactoring/phase3/
  README.md
  inventories/
    bootstrap_sequence_before_phase3.md
    bootstrap_contract_before_phase3.md
    cmake_export_contract_before_phase3.txt
    embind_api_before_phase3.txt
    host_bridge_touchpoints_before_phase3.md
    bootstrap_contract_after_phase3.md
    cmake_export_contract_after_phase3.txt
    embind_api_after_phase3.txt
    host_bridge_touchpoints_after_phase3.md
  logs/
    static_scan_before_phase3.log
    static_scan_after_phase3.log
    dependency_boundary_scan_after_phase3.log
    build_web_phase3.log
    docker_workbench_phase3.log
    build_vscode_phase3.log
    vscode_extension_package_phase3.log
  smoke_tests/
    manual_checklist_phase3.md

docs/refactoring/phase3_detailed_work_result.md
```

## 5. 제외 범위

Phase 3에서는 아래 작업을 하지 않는다.

- App UI shell, menu renderer, popup, DockSpace를 `src/ui/*`로 이동하지 않는다. 해당 작업은 Phase 4 범위이다.
- File import/export 기능을 `StructureImportService`, `StructureExportService`, `IFileDialog`로 wiring하지 않는다. 해당 작업은 Phase 5 범위이다.
- `main.cpp`의 App/MeshManager singleton 초기화 순서를 바꾸지 않는다.
- Emscripten main loop macro를 함수 또는 class로 추출하지 않는다.
- web build에 `callMain` runtime method를 추가하지 않는다.
- vscode build에 `createViewer` modularized bootstrap을 강제하지 않는다.
- `_onBrowserResize`, `callMain`, `createViewer` 이름을 변경하지 않는다.
- `bind_function.cpp`의 embind 함수 이름을 변경하지 않는다.
- `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION` compile definition 의미를 변경하지 않는다.
- `CMakeLists_0.0.4.txt`를 수정하지 않는다.
- `StructureImportFormat` 또는 import format enum을 새로 만들지 않는다. 현재 import는 filename/content 기반 자동 판별 경로를 유지한다.

## 6. 설계 및 보호 원칙

- Phase 3의 핵심은 동작 추가가 아니라 bootstrap 계약 고정이다.
- 코드 변경은 About Phase 갱신과 계약 주석 보강으로 제한한다.
- 신규/수정 코드 주석은 이전 Phase와 일관되게 한글 Doxygen 또는 한글 설명 주석으로 작성한다.
- `main.cpp` 실행 순서는 3.5절 목록과 다르면 안 된다.
- `src/platform/vscode_webview_bridge.cpp`의 VSCode 전용 global pointer는 web build에 노출하지 않는다.
- CMake export option은 before/after inventory에서 동일해야 한다.
- embind public 함수 이름은 before/after inventory에서 동일해야 한다.
- Phase 3 결과 평가는 Phase 1 결과 평가서 양식과 Phase 1 수동 테스트 항목을 기준으로 작성한다.
- 기존 사용자 변경을 되돌리지 않는다. 작업 중 예상 밖 변경이 발견되면 해당 변경과 협업하며, 관련 없는 변경은 무시한다.

## 7. 작업 패키지

### P3-0. 기준선 준비 및 보호 규칙 확인

작업:

- `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`의 Phase 3, 11.5, 11.6, 완료 정의를 확인한다.
- `docs/refactoring/phase2_detailed_work_result.md`의 Phase 2 완료, 수동 확인 완료, 제외 항목, 회귀 없음 판정을 확인한다.
- `src/main.cpp`, `src/platform/vscode_webview_bridge.h/cpp`, `src/bind_function.cpp`, `CMakeLists.txt`, `src/app.cpp`의 현재 상태를 읽는다.
- 기존 사용자 변경을 되돌리지 않는다는 원칙을 기록한다.

산출물:

- `docs/refactoring/phase3/README.md`
- `docs/refactoring/phase3/inventories/bootstrap_contract_before_phase3.md`

### P3-1. Phase 3 시작 기준선 inventory 작성

작업:

- `main.cpp` 실행 순서를 `bootstrap_sequence_before_phase3.md`에 기록한다.
- web/vscode CMake export option과 compile definition을 `cmake_export_contract_before_phase3.txt`에 저장한다.
- embind 함수 목록을 `embind_api_before_phase3.txt`에 저장한다.
- resize callback, `RegisterVscodeResizeWindow`, `WB_VSCODE_EXTENSION`, `WB_USE_PTHREADS` 사용 위치를 `host_bridge_touchpoints_before_phase3.md`에 저장한다.
- `::Instance()` 직접 호출과 ImGui/Emscripten include 위치를 static scan 로그로 저장한다.

권장 명령:

```powershell
rg -n "EXPORTED_FUNCTIONS|EXPORTED_RUNTIME_METHODS|EXPORT_NAME|createViewer|callMain|WB_USE_PTHREADS|WB_VSCODE_EXTENSION" CMakeLists.txt
rg -n "EMSCRIPTEN_KEEPALIVE|extern \"C\"|onBrowserResize|_onBrowserResize|RegisterVscodeResizeWindow|g_vscodeResizeWindow" src CMakeLists.txt
rg -n "EMSCRIPTEN_BINDINGS|emscripten::function" src/bind_function.cpp
rg -n "emscripten_set_main_loop|EMSCRIPTEN_MAINLOOP|glfwInit|glfwCreateWindow|ImGui::CreateContext|InitImGuiWindows|App::Instance|MeshManager::Instance" src/main.cpp
rg -n "::Instance\\(" src
rg -n "#include <imgui.h>|#include \"imgui|ImGui::" src
```

산출물:

- `docs/refactoring/phase3/inventories/bootstrap_sequence_before_phase3.md`
- `docs/refactoring/phase3/inventories/cmake_export_contract_before_phase3.txt`
- `docs/refactoring/phase3/inventories/embind_api_before_phase3.txt`
- `docs/refactoring/phase3/inventories/host_bridge_touchpoints_before_phase3.md`
- `docs/refactoring/phase3/logs/static_scan_before_phase3.log`

### P3-2. bootstrap 실행 순서 문서화

작업:

- 3.5절의 실행 순서를 기준으로 `bootstrap_sequence_before_phase3.md`를 보강한다.
- 각 단계가 어떤 계약을 보호하는지 기록한다.
- Phase 4 이후 `main.cpp`를 분리할 때 변경 금지 순서와 비교 방법을 명시한다.

완료 기준:

- `main.cpp` 실행 순서를 코드 라인 또는 함수 단위로 추적할 수 있다.
- web/vscode host 초기화와 관련된 단계가 별도로 표시되어 있다.

### P3-3. bootstrap/export 계약 주석 보강

작업:

- `src/main.cpp`에 이미 한글 주석이 충분한지 확인한다.
- 부족한 경우에만 `platform::RegisterVscodeResizeWindow(window)` 호출 위치, main loop 등록 위치, `createViewer`/`callMain` 분리 계약을 설명하는 한글 주석을 보강한다.
- `src/platform/vscode_webview_bridge.cpp`에 `_onBrowserResize` export 계약이 이미 충분히 설명되어 있는지 확인한다.
- 부족한 경우에만 C linkage, `EMSCRIPTEN_KEEPALIVE`, `WB_VSCODE_EXTENSION` guard 보존 주석을 보강한다.
- `CMakeLists.txt`의 web/vscode export option 주석이 계약 보존 의도를 설명하는지 확인하고, 부족하면 한글 주석으로 보강한다.

금지:

- `main.cpp` 실행 순서를 바꾸지 않는다.
- `vscode_webview_bridge.cpp`의 함수명, linkage, macro guard를 바꾸지 않는다.
- CMake export option 문자열을 바꾸지 않는다.

산출물:

- 필요 시 `src/main.cpp`
- 필요 시 `src/platform/vscode_webview_bridge.cpp`
- 필요 시 `CMakeLists.txt`

### P3-4. About Phase 정보 갱신

작업:

- `src/app.cpp`의 About popup Phase 정보를 Phase 3로 갱신한다.
- 권장 표시값:
  - Phase: `Phase 3`
  - Status: `completed`
  - Title: `Main Bootstrap Protection`
  - Summary: `main.cpp bootstrap and Emscripten export contracts protected`
- `platform::BuildProfileName()` 또는 기존 build target 표시 경로는 유지한다.

검증:

- web/vscode WASM 산출물에서 `Phase 3`, `completed`, `Main Bootstrap Protection`, `Build target` 문자열이 검색되어야 한다.

### P3-5. Phase 3 후 계약 inventory 및 정적 scan

작업:

- P3-1과 같은 명령으로 after inventory를 작성한다.
- before/after CMake export option이 같은지 확인한다.
- before/after embind 함수 이름이 같은지 확인한다.
- `onBrowserResize` 관련 C linkage와 export 이름이 유지되는지 확인한다.
- `WB_VSCODE_EXTENSION` 직접 분기가 platform/bootstrap 또는 기존 policy 계층 밖으로 늘어나지 않았는지 확인한다.
- 신규/수정 코드 주석이 한글 기준을 만족하는지 확인한다.
- `git diff --check`를 실행한다.

산출물:

- `docs/refactoring/phase3/inventories/bootstrap_contract_after_phase3.md`
- `docs/refactoring/phase3/inventories/cmake_export_contract_after_phase3.txt`
- `docs/refactoring/phase3/inventories/embind_api_after_phase3.txt`
- `docs/refactoring/phase3/inventories/host_bridge_touchpoints_after_phase3.md`
- `docs/refactoring/phase3/logs/static_scan_after_phase3.log`
- `docs/refactoring/phase3/logs/dependency_boundary_scan_after_phase3.log`

### P3-6. web build smoke

작업:

- `BUILD_TARGET=web`으로 WASM build를 수행한다.
- 산출물 크기와 timestamp를 기록한다.
- `VTK-Workbench.js`에서 `createViewer` 문자열을 확인한다.
- CMake web branch의 `EXPORTED_RUNTIME_METHODS`가 `['FS','WORKERFS']`로 유지되어 public host bootstrap에 `callMain`이 추가되지 않았는지 확인한다.
- `VTK-Workbench.wasm`에서 Phase 3 About 문자열을 확인한다.
- Docker deploy image를 빌드하고 `/workbench` HTTP 200을 확인한다.

권장 명령:

```powershell
$env:BUILD_TARGET = "web"
cmd /c build-wasm-windows.bat 2>&1 | Tee-Object -FilePath docs/refactoring/phase3/logs/build_web_phase3.log
rg -a -n "createViewer" build-wasm-output/web/VTK-Workbench.js
rg -n "EXPORTED_RUNTIME_METHODS=\['FS','WORKERFS'\]|EXPORT_NAME='createViewer'" CMakeLists.txt
rg -a -n "Phase 3|completed|Main Bootstrap Protection|Build target" build-wasm-output/web/VTK-Workbench.wasm
docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy . 2>&1 | Tee-Object -FilePath docs/refactoring/phase3/logs/docker_workbench_phase3.log
docker run --rm -p 3000:3000 --name crystalviewer-test-phase3 crystalviewer-nextjs:0.0.4
```

HTTP 확인은 테스트 서버가 실행 중일 때 별도 PowerShell에서 수행한다.

```powershell
(Invoke-WebRequest -Uri http://localhost:3000/workbench -UseBasicParsing).StatusCode
```

포트 3000이 사용 중이면 다른 포트를 사용하고 결과 평가서에 실제 포트를 기록한다.

### P3-7. vscode build 및 extension smoke

작업:

- `BUILD_TARGET=vscode`로 WASM build를 수행한다.
- `VTK-Workbench.js`에서 `callMain`과 `onBrowserResize` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 3 About 문자열을 확인한다.
- CMake export option에 `_onBrowserResize`가 유지되는지 확인한다.
- vscode build 산출물을 VSCode extension `media/`에 복사한다.
- VSIX package를 생성하고 VS Code에 설치한다.
- 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4` 또는 현재 extension id/version을 확인한다.

권장 명령:

```powershell
$env:BUILD_TARGET = "vscode"
cmd /c build-wasm-windows.bat 2>&1 | Tee-Object -FilePath docs/refactoring/phase3/logs/build_vscode_phase3.log
rg -a -n "callMain|onBrowserResize" build-wasm-output/vscode/VTK-Workbench.js
rg -a -n "Phase 3|completed|Main Bootstrap Protection|Build target" build-wasm-output/vscode/VTK-Workbench.wasm
```

기본 extension root는 Phase 2에서 확인한 아래 경로를 우선 사용한다.

```text
C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main
```

해당 경로가 없으면 사용자에게 경로를 확인받거나 결과 평가서에 blocker로 기록한다.

### P3-8. 전체 기능 수동 확인

작업:

- `docs/refactoring/phase3/smoke_tests/manual_checklist_phase3.md`를 작성한다.
- Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영한다.
- `About`의 Phase 번호와 build target만 Phase 3 기준으로 갱신한다.
- web `/workbench` 전체 기능 UI 확인을 수행한다.
- VSCode Extension 전체 기능 UI 확인을 수행한다.
- 수행하지 못한 항목이 있으면 삭제하지 않고 `[ ]`와 `미수행`으로 남긴다.
- 특이사항이 없으면 결과 기록란에 `발견 이슈: 없음`, `Phase 3 회귀 판정: 없음`으로 기록한다.

### P3-9. Phase 3 결과 평가서 작성

작업:

- `docs/refactoring/phase3_detailed_work_result.md`를 작성한다.
- 양식은 `docs/refactoring/phase1_detailed_work_result.md`를 따른다.
- Phase 2 결과 평가서에서 확정된 기준선, 제외 항목, 수동 확인 완료/특이사항 없음 상태를 반영한다.

권장 목차:

1. 종합 평가
2. 주요 산출물 평가
3. 작업 패키지별 평가
4. 코드 변경 평가
5. 빌드 및 계약 검증 결과
6. 완료 정의 충족 여부
7. 수동 확인 완료 및 참고 사항
8. Phase 3 이후 전체 기능 수동 확인 체크리스트
9. Phase 4 진입 조건 확인
10. 최종 판정

### P3-10. 최종 자체 점검

작업:

- `git diff --check`를 수행한다.
- About 표시값, 결과 평가 결론, 수동 체크리스트 제목처럼 Phase 3 고유값이어야 하는 위치에 `Phase 2`가 실수로 남아 있지 않은지 확인한다.
- `phase3_detailed_work_plan.md`와 `phase3_detailed_work_result.md`의 Phase 번호, 날짜, 산출물 경로가 일치하는지 확인한다.
- 다음 Phase 진입 조건을 결과 평가서에 명확히 남긴다.

## 8. CMake 갱신 기준

Phase 3 기본 원칙은 CMake link/export option을 변경하지 않는 것이다.

변경 금지:

- `WB_USE_PTHREADS` option 의미
- `WB_VSCODE_EXTENSION` compile definition 의미
- web build의 `MODULARIZE=1`
- web build의 `EXPORT_NAME='createViewer'`
- web build의 `EXPORTED_FUNCTIONS=['_main','_malloc','_free']`
- web build의 `EXPORTED_RUNTIME_METHODS=['FS','WORKERFS']`
- vscode build의 `EXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize`
- vscode build의 `EXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain`
- `webassembly/src/...` source prefix

주석 보강이 필요하면 한국어로 작성한다.

예시:

```cmake
# Phase 3 리팩터링: web bootstrap은 Next.js workbench의 createViewer 계약을 유지한다.
```

## 9. 검증 기준

### 9.1 정적 확인

필수 확인:

- `src/main.cpp` 실행 순서가 3.5절과 동일하다.
- `src/platform/vscode_webview_bridge.cpp`가 `onBrowserResize`를 `extern "C"`와 `EMSCRIPTEN_KEEPALIVE`로 보존한다.
- `_onBrowserResize` export 이름이 CMake에 남아 있다.
- web build의 `createViewer` 계약이 CMake와 산출물에 남아 있다.
- vscode build의 `callMain` 계약이 CMake와 산출물에 남아 있다.
- embind 함수 이름이 before/after 동일하다.
- 신규/수정 주석은 한글로 작성되어 있다.

### 9.2 build smoke

필수 build:

- `BUILD_TARGET=web` WASM build
- Docker `/workbench` HTTP smoke
- `BUILD_TARGET=vscode` WASM build
- VSIX package 생성
- VS Code extension 설치

### 9.3 수동 smoke

필수 수동 확인:

- web `/workbench`에서 Phase 1 기준 8.1~8.10 항목 확인
- VSCode Extension에서 Phase 1 기준 8.11 항목 확인
- 수동 확인 결과 기록란 작성

## 10. 완료 정의

Phase 3는 다음 조건을 모두 만족해야 완료로 판정한다.

- Phase 3 기준선 inventory가 `docs/refactoring/phase3/inventories/`에 작성되어 있다.
- `main.cpp` bootstrap 실행 순서가 문서화되어 있다.
- Phase 3 후 `main.cpp` 실행 순서가 Phase 3 전과 동일하다.
- web/vscode CMake export option before/after가 동일하다.
- embind public 함수 이름 before/after가 동일하다.
- `_onBrowserResize`의 C linkage, `EMSCRIPTEN_KEEPALIVE`, export 이름이 유지된다.
- resize window pointer는 VSCode build에서만 컴파일된다.
- web build의 `createViewer` 계약이 유지된다.
- vscode build의 `callMain` 계약이 유지된다.
- `src/app.cpp` About popup에 Phase 3 정보가 반영되어 있다.
- `BUILD_TARGET=web` build가 성공한다.
- Docker `/workbench` HTTP smoke가 성공한다.
- `BUILD_TARGET=vscode` build가 성공한다.
- VSIX package 생성과 VS Code extension 설치가 성공한다.
- Phase 1 기준 전체 기능 수동 확인 체크리스트가 Phase 3 결과서에 반영되어 있다.
- 실제 web/vscode UI 수동 확인이 완료되고 특이사항이 없거나, 발견 이슈가 기존 오동작/신규 회귀/미수행으로 분리 기록되어 있다.
- `phase3_detailed_work_result.md`가 작성되어 있다.

## 11. Phase 3 이후 전체 기능 수동 확인 체크리스트 기준

Phase 3 결과 평가서에는 Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영한다. `About`의 Phase 번호와 수행 결과 기록만 Phase 3 기준으로 갱신한다.

제외:

- `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 기존 오동작으로 제외한다.
- `window visibility 저장/복원 key가 기존 설정과 호환된다`는 `/settings/window_visibility.ini` 접근 불가로 제외한다.

### 11.1 수동 확인 공통 조건

- [ ] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다.
- [ ] Docker 테스트 서버를 실행하고 `/workbench` HTTP 200을 확인한다.

```powershell
docker run --rm -p 3000:3000 --name crystalviewer-test-phase3 crystalviewer-nextjs:0.0.4
```

- [ ] 브라우저에서 `http://localhost:3000/workbench`에 접속해 실제 UI를 연다.
- [ ] 테스트에 사용할 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF.
- [ ] 브라우저 개발자 도구 Console에 치명적인 JavaScript error가 없는지 확인한다.

### 11.2 공통 UI 및 Viewer

- [ ] 앱이 기동되고 Viewer canvas가 표시된다.
- [ ] `About Crystal Viewer` 창이 열리고 `Phase 3`, `completed`, `Build target: web`이 표시된다.
- [ ] Viewer가 빈 scene 상태에서도 렌더링 오류 없이 유지된다.
- [ ] 구조 파일 로드 후 pan, rotate, zoom이 동작한다.
- [ ] Viewer resize 후 canvas, ImGui layout, viewport가 깨지지 않는다.
- [ ] toolbar의 display mode, projection mode, orientation 관련 조작이 기존처럼 동작한다.

### 11.3 File 메뉴

- [ ] web build에서 File 메뉴의 `Open Structure File` 항목이 표시된다.
- [ ] XSF structure import가 성공하고 Model Tree와 Viewer가 갱신된다.
- [ ] CIF import가 성공하고 atom/cell 정보가 표시된다.
- [ ] MOL import가 성공한다.
- [ ] POSCAR 또는 CONTCAR import가 성공한다.
- [ ] FDF import가 성공한다.
- [ ] CHGCAR 또는 grid 포함 파일 import 시 관련 confirm/popup 흐름이 기존처럼 동작한다.
- [ ] import 실패 파일을 열었을 때 warning 또는 failure popup이 표시되고 앱이 계속 동작한다.
- [ ] Export Structure의 XSF export가 동작한다.
- [ ] Export Structure의 CIF export가 동작한다.
- [ ] Export Structure의 MOL export가 동작한다.
- [ ] browser download fallback으로 파일이 저장된다.

### 11.4 Build 메뉴

- [ ] Periodic Table 또는 Add atoms 관련 창이 열린다.
- [ ] 원자 추가, 선택, 삭제가 동작한다.
- [ ] Crystal Templates 창이 열린다.
- [ ] Bravais lattice template 생성이 동작한다.

### 11.5 Edit 메뉴

- [ ] Created Atoms 창이 열린다.
- [ ] Atom 편집 값 변경이 Viewer와 Model Tree에 반영된다.
- [ ] Bonds Management 창이 열린다.
- [ ] bond 생성, 갱신, 삭제 또는 visibility 조작이 동작한다.
- [ ] Cell Information 창이 열린다.
- [ ] cell parameter 변경 또는 표시값 갱신이 기존처럼 동작한다.

### 11.6 Measurement 메뉴

- [ ] Distance mode 진입과 측정 결과 표시가 동작한다.
- [ ] Angle mode 진입과 측정 결과 표시가 동작한다.
- [ ] Dihedral mode 진입과 측정 결과 표시가 동작한다.
- [ ] Geometric Center 측정이 동작한다.
- [ ] Center of Mass 측정이 동작한다.
- [ ] 측정 label, overlay actor, visibility toggle, clear 동작이 유지된다.
- [ ] 측정 mode 해제 후 Viewer 일반 interaction이 정상으로 돌아온다.

### 11.7 Data 메뉴

- [ ] Charge Density Viewer가 열린다.
- [ ] CHGCAR grid load 후 Isosurface 표시가 동작한다.
- [ ] Surface, Volumetric, Plane 표시 mode가 동작한다.
- [ ] 2D Slice Viewer가 열린다.
- [ ] Magnetization Arrow Viewer가 열린다.
- [ ] volume window/level 또는 iso value 조작이 Viewer에 반영된다.

### 11.8 Utilities 메뉴

- [ ] Brillouin Zone Plot 창이 열린다.
- [ ] special point 선택 또는 path 입력 UI가 동작한다.
- [ ] BZ actor 생성, 갱신, 삭제가 Viewer에 반영된다.

### 11.9 Settings 메뉴

- [ ] Color style 변경이 즉시 적용된다.
- [ ] Font Size 변경이 적용되고 localStorage 저장/복원 흐름이 유지된다.
- [ ] web build의 초기 font preset이 Large인지 확인한다.
- [ ] node tooltip, FPS overlay, background color, full screen 관련 설정이 기존처럼 동작한다.

### 11.10 Windows 메뉴와 Layout

- [ ] Viewer, Model Tree, Mesh Detail, Mesh Group, Build/Edit/Data 계열 window visibility toggle이 동작한다.
- [ ] layout preset 적용 후 주요 창 위치가 깨지지 않는다.
- [ ] reset docking 또는 reset window geometry가 동작한다.
- [ ] menu에서 창을 다시 열 때 focus 이동이 동작한다.

### 11.11 VSCode Extension 수동 확인

- [ ] `BUILD_TARGET=vscode` 산출물을 extension `media/`에 복사한다.
- [ ] VSIX package를 생성하고 VS Code에 설치한다.
- [ ] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 연다.
- [ ] `About Crystal Viewer` 창에 `Phase 3`, `completed`, `Build target: vscode`가 표시된다.
- [ ] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다.
- [ ] 기본 font preset이 Small인지 확인한다.
- [ ] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다.
- [ ] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드된다.
- [ ] VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

### 11.12 수동 확인 결과 기록란

| 항목                                  | 결과 | 비고 |
| ------------------------------------- | ---- | ---- |
| 수행일                                | 미기록 |      |
| 수행자                                | 미기록 |      |
| web`/workbench` HTTP smoke            | 미수행 |      |
| web`/workbench` 전체 기능 UI 확인     | 미수행 |      |
| VSCode Extension package/install 확인 | 미수행 |      |
| VSCode Extension 전체 기능 UI 확인    | 미수행 |      |
| 제외 항목                             | 제외 | 기존 오동작 및 접근 불가 항목 |
| 발견 이슈                             | 없음으로 판정 불가 | 수동 확인 후 갱신 |
| Phase 3 회귀 판정                     | 없음으로 판정 불가 | 수동 확인 후 갱신 |

## 12. Phase 4 진입 조건

Phase 4는 App UI shell, Windows, Settings 분리 단계이다. Phase 4 진입 전에는 다음 조건을 확인한다.

- Phase 3 결과 평가서가 작성되어 있다.
- `main.cpp` bootstrap 실행 순서 before/after가 동일하다.
- web build의 `createViewer` 계약이 유지된다.
- vscode build의 `callMain`, `_onBrowserResize` 계약이 유지된다.
- `bind_function.cpp` embind 함수 이름이 유지된다.
- About popup은 Phase 3 completed를 표시한다.
- web/vscode build, Docker `/workbench`, VSIX package/install이 완료되어 있다.
- Phase 1 기준 전체 기능 수동 확인이 완료되었고 특이사항이 없거나, 발견 이슈가 Phase 4 착수 전 처리 필요 항목과 후속 Phase known issue로 분리 기록되어 있다.
- App UI shell 분리 중에도 `main.cpp` 실행 순서와 CMake export 계약은 변경하지 않는다는 보호 기준이 결과 평가서에 명시되어 있다.
