# CrystalViewer 기능 기반 구조 및 SOLID 리팩터링 작업계획서 - Version 2

작성일: 2026-08-03
문서 버전: Version 2
기준 문서: `feature_based_solid_refactoring_plan.md` Version 1

## 1. Version 2의 목적

Version 1의 기능 기반 구조와 SOLID 리팩터링 방향을 유지하되, 리팩터링 이후에도 `BUILD_TARGET=web` 산출물이 현재와 동일하게 동작하고, 외부 VSCode extension/WebView host에서 사용할 때 필요한 호환 계약이 깨지지 않도록 별도 보존 계획을 추가한다.

핵심 관찰:

- `build-wasm-windows.bat`의 기본값은 `BUILD_TARGET=web`이다.
- `BUILD_TARGET=web`은 CMake에 `WB_USE_PTHREADS=ON`을 전달하고, CMake는 `WB_VSCODE_EXTENSION=0`을 정의한다.
- `BUILD_TARGET=vscode`는 `WB_USE_PTHREADS=OFF`, `WB_VSCODE_EXTENSION=1`로 빌드된다.
- `main.cpp`는 `WB_VSCODE_EXTENSION`에 따라 VSCode/WebView 전용 `_onBrowserResize` export와 `g_window` resize bridge를 포함한다.
- `app.cpp`는 `WB_VSCODE_EXTENSION`에 따라 기본 font size와 File 메뉴의 import 항목 노출을 다르게 처리한다.
- `file_loader.cpp`의 export bridge는 compile target과 별개로 runtime에서 `window.vscodeApi.postMessage`를 먼저 시도하고, 없으면 browser download fallback을 사용한다.

따라서 V2의 리팩터링 원칙은 다음이다.

- `BUILD_TARGET=web`의 기존 Next.js workbench 동작은 절대 회귀시키지 않는다.
- `WB_VSCODE_EXTENSION` 분기는 UI 기능 분리 중 사라지지 않도록 platform/bootstrap 계층에 명시적으로 보존한다.
- 외부 VSCode extension이 web 산출물을 embedding할 가능성을 고려해, compile-time target과 runtime host capability를 분리한다.

## 2. 현재 빌드 타깃 계약

| 항목 | `BUILD_TARGET=web` | `BUILD_TARGET=vscode` |
| --- | --- | --- |
| 스크립트 설정 | `PTHREADS_OPT=ON` | `PTHREADS_OPT=OFF` |
| CMake 정의 | `WB_USE_PTHREADS=1`, `WB_VSCODE_EXTENSION=0` | `WB_USE_PTHREADS=0`, `WB_VSCODE_EXTENSION=1` |
| Emscripten pthread | `-sUSE_PTHREADS=1`, `-sSHARED_MEMORY=1`, `-pthread` | `-sUSE_PTHREADS=0` |
| JS module 형태 | `-sMODULARIZE=1`, `-sEXPORT_NAME='createViewer'` | non-modular, `callMain` runtime method |
| exported functions | `_main`, `_malloc`, `_free` | `_main`, `_malloc`, `_free`, `_onBrowserResize` |
| exported runtime methods | `FS`, `WORKERFS` | `FS`, `WORKERFS`, `callMain` |
| 기본 font preset | Large | Small |
| File > Open Structure File | 표시 | 숨김 |
| resize bridge | Next.js host resize와 ImGui/Viewer frame 흐름에 의존 | JS host가 `_onBrowserResize(w,h)` 호출 가능 |

리팩터링 중 이 표의 동작은 명시적 변경 요청이 없는 한 보존한다.

## 3. Host 호환성 계약

### 3.1 Web/Next.js host 계약

`app/workbench/page.tsx`는 web build 산출물에 대해 다음 계약을 기대한다.

- `/wasm/VTK-Workbench.js`가 `createViewer(config)`를 전역으로 제공한다.
- `createViewer(config)`는 Promise로 module instance를 반환한다.
- module instance는 최소한 다음 embind 함수를 제공한다.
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
- module instance는 `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`를 사용 가능한 형태로 노출한다.
- host는 `window.VtkModule = module`로 저장한 뒤 `module.initIdbfs()`를 호출한다.
- 외부 page 또는 parent/opener는 `postMessage`로 XSF text, URL, ArrayBuffer payload를 전달할 수 있다.

### 3.2 VSCode/WebView host 계약

현재 `BUILD_TARGET=vscode` 빌드의 핵심 계약은 다음이다.

- `_onBrowserResize`가 export되어 host JS가 canvas 크기 변경을 C++/GLFW/ImGui에 전달할 수 있다.
- `main.cpp`의 `g_window`는 VSCode resize callback에서만 사용된다.
- `App::SetInitFontSize()`는 좁은 WebView 환경을 고려해 Small을 기본값으로 사용한다.
- File 메뉴의 `Open Structure File`은 숨긴다. 파일 선택과 전달은 extension host가 담당한다.
- export는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 우선 사용한다.

### 3.3 외부 VSCode extension이 `BUILD_TARGET=web` 산출물을 사용하는 경우

외부 extension이 web build 산출물을 직접 WebView에 embedding하는 요구가 있다면 다음을 보존한다.

- web build는 계속 `createViewer(config)` bootstrap 방식을 유지한다.
- export는 compile-time `WB_VSCODE_EXTENSION`에 의존하지 않고 runtime의 `window.vscodeApi` 탐지로 동작해야 한다.
- import는 host가 MemFS에 파일을 쓰고 `handleStructureFile(fileName)` 또는 `loadArrayBuffer(fileName, true)`를 호출할 수 있어야 한다.
- resize는 `_onBrowserResize`가 없으므로 host가 canvas 크기를 먼저 맞추고, Viewer/ImGui frame이 기존 web 방식으로 따라가도록 유지한다.
- `Open Structure File` 메뉴가 web build에서 보이는 현재 동작은 유지한다. extension embedding에서 숨김이 필요하면 compile-time macro가 아니라 runtime host capability로 제어하는 후속 변경으로 분리한다.

## 4. V2 아키텍처 보완안

Version 1의 목표 구조에 다음 계층을 추가한다.

```text
src/
  platform/
    build_profile.h
    host_capabilities.h
    emscripten_runtime.h/cpp
    vscode_webview_bridge.h/cpp
    browser_host_bridge.h/cpp

  ui/
    app_shell/
    menu/
    file/
    settings/

  file/
    application/
    infrastructure/
      host_export_bridge.h/cpp
      host_import_bridge.h/cpp
```

역할:

- `BuildProfile`: compile-time `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION` 값을 C++ 코드 한 곳에서 읽는 얇은 API이다.
- `HostCapabilities`: runtime에서 `window.vscodeApi`, browser download, parent/opener postMessage, File System Access API 사용 가능 여부를 표현한다.
- `EmscriptenRuntime`: `EM_ASM`, `EM_JS`, `emscripten_get_device_pixel_ratio`, IDBFS mount 등 Emscripten 구체 API를 모은다.
- `VscodeWebviewBridge`: `_onBrowserResize`, export postMessage, extension host file transfer 계약을 문서화하고 adapter로 감싼다.
- `BrowserHostBridge`: Blob download, Next.js `/api/integrate-xsf`, parent/opener postMessage 계약을 감싼다.

중요한 분리 원칙:

- `WB_VSCODE_EXTENSION`은 `platform` 또는 bootstrap 코드에서만 직접 사용한다.
- `src/ui/menu`는 `BuildProfile` 또는 `HostCapabilities`를 통해 메뉴 노출 여부를 판단한다.
- `src/file/application`은 VSCode/Web/Next.js를 직접 알지 않는다.
- `EM_JS` helper는 가능한 한 `file/infrastructure` 또는 `platform`에 남기고, application service는 `IHostExportBridge`만 호출한다.

## 5. Version 1 대비 단계 변경

### Phase 0. 기준선 확보 확장

추가 작업:

- `BUILD_TARGET=web` 빌드 로그를 기준선으로 저장한다.
- 가능하면 `BUILD_TARGET=vscode`도 빌드해 `_onBrowserResize` export와 `callMain` runtime method 계약을 확인한다.
- `main.cpp`, `app.cpp`, `CMakeLists.txt`, `bind_function.cpp`, `app/workbench/page.tsx`, `file_loader.cpp`의 host 관련 계약을 inventory로 남긴다.

추가 검증:

- web build에서 `createViewer`가 존재한다.
- web build module에서 embind 함수 목록이 기존과 동일하다.
- web build에서 `Open Structure File` 메뉴가 표시된다.
- web build에서 기본 font preset이 Large이다.
- VSCode build에서 `_onBrowserResize`가 export된다.
- VSCode build에서 `Open Structure File` 메뉴가 숨겨진다.

### Phase 1. Platform/Host adapter 선행 도입

Version 1의 UI/기능 분리보다 먼저 다음 adapter를 추가한다.

- `platform/build_profile.h`
  - `bool IsVscodeExtensionBuild()`
  - `bool IsPthreadsBuild()`
  - `const char* BuildProfileName()`
- `platform/host_capabilities.h`
  - `bool canOpenBrowserFileDialog`
  - `bool canUseVscodePostMessage`
  - `bool canUseBrowserDownload`
  - `bool canUseParentPostMessage`
  - `bool canUseResizeCallback`
- `file/infrastructure/host_export_bridge.h`
  - `ExportText(fileName, content)`
  - 내부적으로 현재 `download_text_file`의 runtime 분기와 동일한 동작 유지
- `file/infrastructure/host_import_bridge.h`
  - browser file dialog, MemFS write, host-provided file import 진입점 구분

완료 기준:

- adapter를 추가했지만 기존 `FileLoader`, `App`, `main.cpp` 동작은 바뀌지 않는다.
- `WB_VSCODE_EXTENSION` 직접 사용 위치가 inventory에 등록된다.

### Phase 2. `main.cpp` bootstrap 보호

작업:

- `main.cpp`의 실행 순서를 리팩터링 전후 동일하게 문서화한다.
- VSCode 전용 `onBrowserResize`는 bootstrap/platform 파일로 이동하더라도 C linkage, `EMSCRIPTEN_KEEPALIVE`, export 이름 `_onBrowserResize`를 보존한다.
- `g_window` 접근은 VSCode build에서만 컴파일되도록 유지한다.
- `createViewer` web bootstrap 방식은 변경하지 않는다.

금지:

- web build에 `callMain` 기반 초기화를 섞지 않는다.
- vscode build에서 `createViewer` 전제를 강제하지 않는다.
- `_onBrowserResize` 이름을 바꾸지 않는다.

완료 기준:

- `BUILD_TARGET=web`과 `BUILD_TARGET=vscode`의 Emscripten export 계약이 CMake 기준선과 같다.

### Phase 3. App 설정/메뉴 분리 시 build profile 주입

작업:

- `App::SetInitFontSize()`의 `WB_VSCODE_EXTENSION` 분기를 `BuildProfile` 또는 `DefaultUiSettingsProvider`로 이동한다.
- File 메뉴의 `Open Structure File` 노출 조건을 `MenuVisibilityPolicy`로 이동한다.
- 현재 동작을 그대로 유지한다.
  - web build: import menu 표시, default Large
  - vscode build: import menu 숨김, default Small

주의:

- 이 단계에서는 runtime host capability로 동작을 바꾸지 않는다.
- 외부 extension에서 web artifact를 embedding하는 경우도 현재 web 동작을 보존한다.
- 메뉴 정책 변경은 별도 feature request로 분리한다.

완료 기준:

- `app.cpp`에 직접 preprocessor 분기가 줄어들어도 결과 UI는 동일하다.

### Phase 4. File 기능 분리 시 host export/import 계약 보존

작업:

- `download_text_file`의 다음 순서를 보존한다.
  1. `window.vscodeApi.postMessage` 가능하면 extension host로 export
  2. 실패하거나 없으면 browser Blob download fallback
- `post_xsf_to_api`의 `/api/integrate-xsf` POST와 parent/opener postMessage 계약을 유지한다.
- `bind_function.cpp`의 embind 함수 이름은 변경하지 않는다.
- web host가 사용하는 `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`의 의미를 바꾸지 않는다.

완료 기준:

- Next.js workbench import path가 기존과 동일하다.
- 외부 host가 MemFS에 파일을 넣고 `handleStructureFile(fileName)`을 호출하는 path가 유지된다.
- export warning popup은 UI 분리 후에도 동일한 조건에서 표시된다.

### Phase 5 이후. Version 1의 기능별 분리 적용

Build/Edit/Measurement/Data/Utilities/Windows/Viewers 분리는 Version 1의 Phase 5 이후 계획을 따른다. 다만 모든 phase에 다음 gate를 추가한다.

- web build smoke test가 통과해야 다음 phase로 간다.
- `WB_VSCODE_EXTENSION` 관련 branch가 삭제되거나 위치가 이동되면 반드시 export/menu/font/resize 계약을 재검증한다.
- embind API 이름 변경은 금지한다.
- `CMakeLists.txt`의 `webassembly/src/...` source list와 build script의 mount 방식이 동기화되어야 한다.

## 6. 보존해야 할 코드 계약 목록

### 6.1 `main.cpp`

보존할 계약:

- GLFW 초기화 후 canvas 크기 기준으로 window 생성
- ImGui context 생성
- FontManager 초기화
- `App::SetInitColorStyle()`
- `App::SetInitFontSize()`
- `App::SetDetailedStyle()`
- `ImGui_ImplGlfw_InstallEmscriptenCallbacks(window, "#canvas")`
- `app.InitImGuiWindows()`
- Emscripten main loop에서 `app.Render()` 호출
- VSCode build에서만 `onBrowserResize(int w, int h)` export

리팩터링 방향:

- bootstrap 코드를 `platform`으로 분리할 수 있지만, 초기화 순서와 export symbol은 유지한다.

### 6.2 `app.h/cpp`

보존할 계약:

- web build 기본 font preset: Large
- vscode build 기본 font preset: Small
- web build File 메뉴 import 표시
- vscode build File 메뉴 import 숨김
- window visibility 저장/복원 key 호환성은 코드 계약으로 유지하되, `/settings/window_visibility.ini` 접근 방법이 없어 수동 검증 항목에서는 제외한다.
- progress popup과 viewer pause 연동
- layout preset 동작

리팩터링 방향:

- `SetInitFontSize()`의 compile-time 분기는 `DefaultUiSettingsProvider`로 이동한다.
- File menu 노출 조건은 `MenuVisibilityPolicy`로 이동한다.
- App은 composition root와 frame orchestration만 남긴다.

### 6.3 `bind_function.cpp`

보존할 embind 이름:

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

리팩터링 방향:

- 함수 구현체가 새 service로 이동하더라도 embind 이름은 legacy facade에서 유지한다.

### 6.4 `CMakeLists.txt`

보존할 계약:

- web build는 `-sMODULARIZE=1`, `-sEXPORT_NAME='createViewer'`를 유지한다.
- web build는 `_main`, `_malloc`, `_free`, `FS`, `WORKERFS`를 유지한다.
- vscode build는 `_onBrowserResize`, `callMain`을 유지한다.
- `WB_VSCODE_EXTENSION` 값은 `WB_USE_PTHREADS`와 현재처럼 연결된다.

주의:

- 향후 web build와 external VSCode extension embedding을 동시에 공식 지원하려면 `BUILD_TARGET`과 `HOST_PROFILE`을 분리하는 CMake option을 추가하는 방안을 별도 phase로 검토한다.

## 7. 검증 게이트

### 7.1 정적 확인

```powershell
rg -n "WB_VSCODE_EXTENSION|WB_USE_PTHREADS" src CMakeLists.txt
rg -n "EMSCRIPTEN_KEEPALIVE|onBrowserResize|_onBrowserResize" src CMakeLists.txt
rg -n "createViewer|callMain|EXPORTED_RUNTIME_METHODS|EXPORTED_FUNCTIONS" CMakeLists.txt app types
rg -n "initIdbfs|handleStructureFile|writeChunk|showProgressPopup|setProgressPopupText" src app types
```

### 7.2 web build smoke test

명령:

```bat
set BUILD_TARGET=web
build-wasm-windows.bat
```

확인:

- `build-wasm-output\web\VTK-Workbench.js`
- `build-wasm-output\web\VTK-Workbench.wasm`
- `build-wasm-output\web\VTK-Workbench.data`
- Next.js workbench에서 `createViewer(moduleConfig)` 성공
- `window.VtkModule`에 embind 함수 존재
- parent/opener `postMessage` import 동작
- File 메뉴 import 표시
- Export Structure browser download 동작
- `window.vscodeApi` mock 주입 시 exportFile postMessage 우선 동작

### 7.3 vscode build smoke test

명령:

```bat
set BUILD_TARGET=vscode
build-wasm-windows.bat
```

확인:

- `_onBrowserResize` export 유지
- host에서 resize 호출 시 canvas, ImGui display size, viewport 갱신
- File 메뉴 import 숨김
- 기본 font size Small
- VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드되는지 확인
- VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성되는지 확인

### 7.4 리팩터링 phase별 필수 게이트

각 phase 완료 전 다음을 확인한다.

- `BUILD_TARGET=web` 빌드 성공
- web workbench import/export smoke test 성공
- embind 함수 이름 변경 없음
- CMake source list 누락 없음
- `WB_VSCODE_EXTENSION` 분기 의미 변경 없음

VSCode build는 매 phase마다 수행하기 어렵다면 최소한 다음 시점에는 수행한다.

- Platform/Host adapter 도입 직후
- App menu/settings 분리 직후
- File 기능 분리 직후
- `main.cpp` 또는 CMake export option 변경 직후
- 전체 완료 직전

## 8. V2 완료 정의

Version 2 계획이 성공한 상태는 다음과 같다.

- Version 1의 `src/ui`와 메뉴별 기능 디렉터리 목표 구조가 유지된다.
- `BUILD_TARGET=web` 산출물이 기존 Next.js workbench에서 동일하게 동작한다.
- web build의 `createViewer` bootstrap과 embind API가 유지된다.
- VSCode build의 `_onBrowserResize`, `callMain`, File menu 숨김, 기본 Small font 동작이 유지된다.
- 외부 VSCode extension이 web build 산출물을 embedding해도 export/import host bridge를 사용할 수 있다.
- compile-time build profile과 runtime host capability가 코드상 구분된다.
- `WB_VSCODE_EXTENSION` 직접 분기는 platform/bootstrap 또는 policy 계층으로 모여 있다.

## 9. 첫 번째 실제 작업 제안

Version 2 기준 첫 작업은 Version 1의 메뉴 추출보다 작게 시작한다.

1. `src/platform/build_profile.h` 추가
2. `src/platform/host_capabilities.h` 추가
3. `App::SetInitFontSize()`의 기본값 결정을 `BuildProfile` 기반 helper로 감싸되 동작은 유지
4. File menu import 표시 조건을 `MenuVisibilityPolicy` 또는 작은 helper로 감싸되 동작은 유지
5. `bind_function.cpp` embind 함수 목록과 `CMakeLists.txt` export option을 문서화한 smoke checklist 추가
6. `BUILD_TARGET=web` 빌드로 회귀 여부 확인

이 첫 작업은 기능 이동 없이 build/host 계약을 먼저 고정하므로, 이후 대규모 파일 이동 중 web 산출물과 VSCode/WebView 호환성을 잃지 않게 해준다.
