# Phase 1 세부 작업계획서 - Platform/Host adapter 선행 도입

작성일: 2026-08-11

상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`

참조 결과보고서: `docs/refactoring/phase0_detailed_work_result.md`

대상 범위: Phase 1. Platform/Host adapter 선행 도입

## 1. 목적

Phase 1의 목적은 이후 UI/File/App bootstrap 리팩터링에서 `BUILD_TARGET=web`과 `BUILD_TARGET=vscode` 계약이 흔들리지 않도록 platform/host adapter 경계를 먼저 세우는 것이다.

Phase 0에서 이미 `src/platform/build_profile.h`, `src/platform/host_capabilities.h`, `src/ui/menu/menu_visibility_policy.*`가 추가되었으므로, Phase 1은 같은 파일을 다시 만들지 않는다. 대신 다음 작업에 집중한다.

- VSCode/WebView resize callback을 `src/platform` 계층으로 분리한다.
- File export host bridge를 `src/file/infrastructure`로 분리한다.
- File import host bridge의 첫 adapter를 `src/file/infrastructure`에 만든다.
- 기존 `FileLoader`, `App`, `main.cpp`의 외부 동작과 embind API 이름은 유지한다.
- CMake source list에는 새 파일 추가만 반영한다.
- Phase 1 완료 후 About 표시, web build, vscode build, VSCode extension 설치, 11.6절 수동 체크리스트 기준 평가문서 작성까지 수행한다.

## 2. 현재 기준 상태

Phase 0 완료 후 현재 코드 기준:

- `src/platform/build_profile.h`
  - `platform::IsVscodeExtensionBuild()`
  - `platform::IsPthreadsBuild()`
  - `platform::BuildProfileName()`
  - `platform::DefaultFontSizePresetValue()`
- `src/platform/host_capabilities.h`
  - `platform::HostCapabilities`
  - `platform::DefaultHostCapabilities()`
- `src/ui/menu/menu_visibility_policy.h/cpp`
  - `ui::menu::MenuVisibilityPolicy::ShouldShowBrowserStructureImport()`
- `src/app.cpp`
  - File menu import 표시 조건이 `MenuVisibilityPolicy`를 사용한다.
  - default font preset이 `BuildProfile` helper를 사용한다.
  - `App::renderAboutPopup()`이 Phase 정보를 직접 표시한다.
- `src/main.cpp`
  - 아직 `WB_VSCODE_EXTENSION` 분기, `g_window`, `onBrowserResize()`가 직접 존재한다.
- `src/file_loader.cpp`
  - 아직 `download_text_file`, `post_xsf_to_api`, browser file picker `EM_ASM` 코드가 직접 존재한다.

Phase 0 완료 기준선:

- Phase 0 결과보고서는 2026/08/11 기준 `Phase 0 완료` 상태로 업데이트되어 있다.
- web `/workbench` 전체 기능 확인과 VSCode Extension 전체 기능 확인은 수행 완료로 기록되어 있다.
- Phase 0 수동 확인에서 발견 이슈는 `없음`으로 기록되어 있다.
- Phase 1 실행자는 Phase 0 완료 상태를 기준선으로 삼고, 최신 통합 계획서 11.6절 체크리스트를 기준으로 Phase 1 결과보고서에 새 검증 결과를 기록한다.

## 3. 포함 범위

### 3.1 코드 포함 범위

신규 후보:

```text
src/platform/
  vscode_webview_bridge.h
  vscode_webview_bridge.cpp

src/file/infrastructure/
  host_export_bridge.h
  host_export_bridge.cpp
  host_import_bridge.h
  host_import_bridge.cpp
```

수정 후보:

```text
src/main.cpp
src/file_loader.cpp
src/app.cpp
CMakeLists.txt
```

조건부 수정 후보:

```text
src/file_loader.h
```

`src/file_loader.h`는 public API를 바꾸지 않는 것을 원칙으로 한다. 구현 분리를 위해 private helper 선언이 필요할 때만 수정한다.

### 3.2 문서 포함 범위

Phase 1 실행 중 생성할 산출물:

```text
docs/refactoring/phase1/
  README.md
  inventories/
    macro_usage_before_phase1.txt
    host_bridge_touchpoints_before_phase1.md
    singleton_usage_before_phase1.txt
    cmake_source_list_before_phase1.txt
    macro_usage_after_phase1.txt
    host_bridge_touchpoints_after_phase1.md
  logs/
    static_scan_before_phase1.log
    static_scan_after_phase1.log
    build_web_phase1.log
    build_vscode_phase1.log
    vscode_extension_package_phase1.log
  smoke_tests/
    manual_checklist_phase1.md
```

Phase 1 완료 후 별도 평가문서:

```text
docs/refactoring/phase1_detailed_work_result.md
```

평가문서는 통합 계획서 11.6절의 "전체 기능 수동 확인 체크리스트"를 포함해야 한다.

## 4. 제외 범위

Phase 1에서는 다음 작업을 하지 않는다.

- `src/ui/app_shell`, `src/ui/menu/main_menu_bar`로 menu rendering 전체 이동
- File import/export service, parser registry, transaction service 본격 분리
- `AtomsTemplate`, `VtkViewer`, `MeshManager` 구조 분해
- embind 함수 이름 변경
- `bind_function.cpp`의 embind 등록 이름 변경
- CMake build target 정책 변경
- `BUILD_TARGET=web`의 `createViewer` bootstrap 변경
- `BUILD_TARGET=vscode`의 `callMain`, `_onBrowserResize` 계약 변경
- `App::renderDockSpaceAndMenu()` 전체 리팩터링

## 5. 의존성 원칙

통합 계획서 6장의 규칙을 따른다.

- `src/platform`은 compile-time build profile, runtime host capability, bootstrap/host bridge를 담당한다.
- `src/file/infrastructure`는 Emscripten FS, browser file dialog, browser/VSCode export bridge 같은 concrete host API를 감싼다.
- `src/file/infrastructure`는 `src/platform`의 read-only helper 또는 runtime bridge를 사용할 수 있다.
- `src/file/domain`은 Phase 1에서 만들지 않는다.
- `src/file/application`은 Phase 1에서 본격 도입하지 않는다.
- 기존 `FileLoader`는 Phase 1 동안 transitional facade로 유지한다.

Phase 1에서 허용되는 전환기 예외:

- `FileLoader`가 새 `src/file/infrastructure/*` adapter를 호출한다.
- `main.cpp`가 `src/platform/vscode_webview_bridge.h`를 호출한다.
- 기존 singleton 호출은 제거 대상 inventory로 유지한다.

Phase 1에서 금지되는 것:

- `src/ui/*`가 `src/file/infrastructure/*`를 직접 include하는 것
- `src/<feature>/domain/*`이 `src/platform` 또는 Emscripten API에 의존하는 것
- `EM_JS`, `EM_ASM`, `EMSCRIPTEN_KEEPALIVE`를 새 UI/Application/Domain 파일에 추가하는 것

## 6. 작업 패키지

### P1-0. 착수 준비와 보호 규칙 확인

작업:

- `git status --short`로 기존 변경 상태를 확인한다.
- `docs/refactoring/phase0_detailed_work_result.md`가 `Phase 0 완료` 상태이고 수동 확인 결과가 완료로 기록되어 있음을 확인한다.
- Phase 0에서 만든 helper 파일이 존재하는지 확인한다.
- Phase 0과 무관한 기존 삭제/미추적 파일은 건드리지 않는다.
- `docs/doxygen_comment_guide.md`를 읽고 신규/수정 코드 주석 기준을 확인한다.
- `docs/refactoring/phase1/` 하위 디렉터리를 만든다.

권장 명령:

```powershell
Set-Location C:\Users\user\Downloads\CrystalViewer-master
git status --short
rg -n "Phase 0 완료|web `/workbench` 전체 기능 확인|VSCode Extension 전체 기능 확인|발견 이슈" docs\refactoring\phase0_detailed_work_result.md
rg --files src/platform src/ui/menu
Get-Content -Encoding UTF8 docs\doxygen_comment_guide.md | Select-Object -First 180
```

완료 기준:

- 작업 시작 전 dirty worktree 상태가 기록되어 있다.
- Phase 0 완료 평가서가 Phase 1 기준선으로 확인되어 있다.
- Phase 1 산출물 저장 위치가 준비되어 있다.

### P1-1. Phase 1 시작 기준선 inventory 작성

작업:

- build macro 사용 위치를 저장한다.
- Emscripten host bridge 사용 위치를 저장한다.
- singleton 직접 호출 위치를 저장한다.
- CMake source list의 `webassembly/src/...` 경로를 저장한다.

권장 명령:

```powershell
rg -n "WB_VSCODE_EXTENSION|WB_USE_PTHREADS|__EMSCRIPTEN__" src CMakeLists.txt
rg -n "EM_JS|EM_ASM|EMSCRIPTEN_KEEPALIVE|onBrowserResize|_onBrowserResize|vscodeApi|showOpenFilePicker|postMessage" src CMakeLists.txt
rg -n "::Instance\\(\\)" src
rg -n "webassembly/src" CMakeLists.txt
```

산출물:

- `docs/refactoring/phase1/inventories/macro_usage_before_phase1.txt`
- `docs/refactoring/phase1/inventories/host_bridge_touchpoints_before_phase1.md`
- `docs/refactoring/phase1/inventories/singleton_usage_before_phase1.txt`
- `docs/refactoring/phase1/inventories/cmake_source_list_before_phase1.txt`

완료 기준:

- Phase 1 변경 전 host/build 직접 의존 위치가 문서화되어 있다.
- 남겨둘 전환기 예외와 이번 Phase에서 이동할 대상이 구분되어 있다.

### P1-2. Phase 0 helper 재사용 정책 확정

작업:

- `src/platform/build_profile.h`와 `src/platform/host_capabilities.h`를 중복 생성하지 않는다.
- host adapter 구현에서 build profile이 필요하면 `platform::DefaultHostCapabilities()` 또는 기존 helper를 사용한다.
- 새 helper가 필요할 경우 기존 파일에 작게 추가하되, 반환값 의미와 smoke test 영향 범위를 Doxygen으로 기록한다.

권장 확인:

```powershell
Get-Content -Encoding UTF8 src\platform\build_profile.h
Get-Content -Encoding UTF8 src\platform\host_capabilities.h
```

완료 기준:

- Phase 1 코드가 `WB_VSCODE_EXTENSION`과 `WB_USE_PTHREADS` 직접 분기를 새 위치에 반복하지 않는다.
- 직접 분기가 필요한 경우 `src/platform` 또는 concrete infrastructure adapter 내부로 제한된다.

### P1-3. VSCode/WebView resize bridge 분리

목표:

- `src/main.cpp`의 VSCode resize callback 책임을 `src/platform/vscode_webview_bridge.*`로 이동한다.
- 외부 symbol 계약은 그대로 둔다.

신규 파일:

```text
src/platform/vscode_webview_bridge.h
src/platform/vscode_webview_bridge.cpp
```

권장 API:

```cpp
namespace platform {
void RegisterVscodeResizeWindow(GLFWwindow* window);
}
```

구현 계약:

- `GLFWwindow`는 header에서 forward declaration으로 처리한다.
- `onBrowserResize(int w, int h)`는 `extern "C"`와 `EMSCRIPTEN_KEEPALIVE`를 유지한다.
- C symbol export 이름 `_onBrowserResize`가 유지되어야 한다.
- `glfwSetWindowSize`, `ImGui::GetIO().DisplaySize`, `DisplayFramebufferScale`, `glViewport` 갱신 순서를 유지한다.
- web build에서는 함수가 no-op이거나 callback block이 compile되지 않도록 한다.

수정 파일:

```text
src/main.cpp
```

수정 방식:

- `g_window` 전역과 `onBrowserResize()` 구현을 `vscode_webview_bridge.cpp`로 이동한다.
- `glfwCreateWindow()` 성공 후 `platform::RegisterVscodeResizeWindow(window)`를 호출한다.
- 기존 main loop, GLFW/ImGui 초기화 순서는 바꾸지 않는다.

완료 기준:

- `src/main.cpp`에서 VSCode resize 구현 세부사항이 사라지고, platform bridge 호출만 남는다.
- vscode build 산출물 JS에서 `onBrowserResize` 문자열이 확인된다.
- CMake export option `_onBrowserResize`는 변경하지 않는다.

### P1-4. File export host bridge 분리

목표:

- `src/file_loader.cpp` 상단의 `download_text_file`, `post_xsf_to_api` JS bridge를 `src/file/infrastructure/host_export_bridge.*`로 이동한다.
- `FileLoader::ExportStructure()`와 `FileLoader::IntegrateXSF()`는 새 adapter를 호출한다.

신규 파일:

```text
src/file/infrastructure/host_export_bridge.h
src/file/infrastructure/host_export_bridge.cpp
```

권장 API:

```cpp
namespace file::infrastructure {
void DownloadTextFileToHost(const std::string& fileName, const std::string& content);
void PostXsfToIntegrateApi(const std::string& fileName, const std::string& content);
}
```

보존해야 할 동작:

- VSCode/WebView에서는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 먼저 시도한다.
- 실패하거나 vscode API가 없으면 browser Blob download fallback을 사용한다.
- XSF integrate는 `/api/integrate-xsf` POST와 parent/opener postMessage 계약을 유지한다.
- `ExportStructure()`의 XSF/CIF/MOL format 분기와 파일명 생성 규칙은 변경하지 않는다.

수정 파일:

```text
src/file_loader.cpp
```

수정 방식:

- `FileLoader::ExportStructure()` 내부의 `download_text_file(...)` 호출을 `file::infrastructure::DownloadTextFileToHost(...)`로 바꾼다.
- `FileLoader::IntegrateXSF()` 내부의 `post_xsf_to_api(...)` 호출을 `file::infrastructure::PostXsfToIntegrateApi(...)`로 바꾼다.
- non-WASM warning 동작은 adapter 내부 또는 호출부에서 기존과 동일하게 유지한다.

완료 기준:

- `download_text_file`과 `post_xsf_to_api` 구현이 `src/file/infrastructure/host_export_bridge.cpp`에 있다.
- `src/file_loader.cpp`는 export text 생성과 adapter 호출만 담당한다.
- browser download fallback과 VSCode WebView의 Save Dialog 기반 export가 모두 smoke test 항목에 남아 있다.

### P1-5. File import host bridge 첫 adapter 도입

목표:

- browser structure file picker JS를 `src/file/infrastructure/host_import_bridge.*`로 이동한다.
- 기존 `FileLoader::OpenStructureFileBrowser()` public API와 호출 흐름은 유지한다.

신규 파일:

```text
src/file/infrastructure/host_import_bridge.h
src/file/infrastructure/host_import_bridge.cpp
```

권장 API:

```cpp
namespace file::infrastructure {
void OpenBrowserStructureFileDialog();
}
```

보존해야 할 동작:

- `input[type=file]`을 생성한다.
- structure file picker의 `accept`는 비워 둔다.
- 선택 파일을 MemFS root에 올린다.
- 같은 이름의 MemFS 파일이 있으면 unlink 후 새 bytes를 올린다.
- `VtkModule.handleStructureFile(file.name)` 호출 경로를 유지한다.
- loading popup 표시/해제 흐름을 유지한다.

수정 파일:

```text
src/file_loader.cpp
```

수정 방식:

- `FileLoader::OpenStructureFileBrowser()` 본문을 새 adapter 호출로 줄인다.
- `RequestOpenStructureImport()`의 replace-scene confirm 흐름은 변경하지 않는다.
- `OpenFileBrowser()`, `OpenFileStreamingBrowser()`, `OpenXSFFileBrowser()`, `OpenXSFGridFileBrowser()`의 JS picker는 Phase 1에서 필수 이동 대상이 아니다. 이동하지 않은 항목은 `host_bridge_touchpoints_after_phase1.md`에 전환기 잔여 항목으로 기록한다.

완료 기준:

- File menu의 `Open Structure File`에서 기존처럼 structure import가 동작한다.
- vscode build에서는 해당 menu item이 계속 숨겨진다.
- 외부 host가 MemFS에 파일을 넣고 `handleStructureFile(fileName)`을 호출하는 embind 경로는 변경되지 않는다.

### P1-6. Legacy singleton adapter 범위 기록

목표:

- 통합 계획서의 "기존 singleton 호출을 감싸는 legacy adapter" 원칙을 Phase 1 범위 안에서 무리 없이 시작한다.
- 본격적인 `AtomsTemplate`, `VtkViewer`, `MeshManager` adapter는 Phase 2 이후 Application port가 생긴 뒤 연결한다.

작업:

- Phase 1에서 직접 건드린 host/file 경로의 singleton 사용 여부를 inventory에 기록한다.
- 새 host bridge 파일에는 legacy singleton을 직접 호출하지 않는다.
- `FileLoader`가 transitional facade로 남는다는 점을 `host_bridge_touchpoints_after_phase1.md`에 명시한다.
- 필요하면 `src/file/infrastructure` 파일 주석에 "현재 adapter는 host API만 감싸며, FileLoader singleton 분해는 File 기능 Phase에서 진행한다"는 주석을 남긴다.

완료 기준:

- 새 infrastructure adapter가 `App::Instance()`, `FileLoader::Instance()`, `AtomsTemplate::Instance()`, `VtkViewer::Instance()`를 직접 호출하지 않는다.
- 기존 singleton 직접 호출 목록이 Phase 1 결과 inventory에 남아 있다.
- 후속 Phase에서 어떤 singleton adapter를 먼저 만들어야 하는지 기록되어 있다.

### P1-7. CMake source list 갱신

작업:

- 새 `.cpp`와 `.h` 파일을 root `CMakeLists.txt`의 `add_executable()` source list에 추가한다.
- 경로는 컨테이너 내부 mount 기준인 `webassembly/src/...`를 사용한다.
- build option, exported functions, runtime methods는 변경하지 않는다.

추가 후보:

```cmake
webassembly/src/platform/vscode_webview_bridge.cpp
webassembly/src/platform/vscode_webview_bridge.h
webassembly/src/file/infrastructure/host_export_bridge.cpp
webassembly/src/file/infrastructure/host_export_bridge.h
webassembly/src/file/infrastructure/host_import_bridge.cpp
webassembly/src/file/infrastructure/host_import_bridge.h
```

완료 기준:

- 새 source file 누락으로 인한 link error가 없다.
- `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION`, `_onBrowserResize`, `createViewer`, `callMain` 관련 CMake option은 변경되지 않았다.

### P1-8. 코드 주석과 리팩터링 이력 표기

작업:

- 신규 header에는 `@file`, namespace/API 계약, host/build 계약, 변경 시 검증해야 할 항목을 Doxygen으로 작성한다.
- 신규 cpp에는 `@file` 주석과 EM_JS/EM_ASM/conditional compile block의 구현상 주의점을 작성한다.
- `src/main.cpp`, `src/file_loader.cpp`, `src/app.cpp`, `CMakeLists.txt` 수정 지점 근처에는 Phase 1 리팩터링 의도를 짧게 남긴다.

완료 기준:

- `docs/doxygen_comment_guide.md`의 "header가 API 계약을 소유하고 cpp는 구현 전용 설명만 보강" 원칙을 따른다.
- 기존 함수 구현부에 `@copydoc`만 붙인 중복 주석을 추가하지 않는다.

### P1-9. About Phase 정보 갱신

작업:

- `App::renderAboutPopup()`의 Phase 표시 블록을 Phase 1 완료 상태로 갱신한다.
- 리팩터링 결과로 `renderAboutPopup()`을 쓰지 않게 된 경우 동일 역할의 About renderer에서 같은 정보를 직접 표시한다.

권장 표시값:

```text
Phase: Phase 1
Status: completed
Title: Platform/Host Adapter Introduction
Plan: Integrated Plan
Updated: 실제 완료일
Summary: Phase 1 introduces platform/file host adapters for VSCode resize, import, and export while preserving web/vscode build contracts.
```

완료 기준:

- web build의 `Crystal Viewer > About`에서 `Phase 1`, `completed`, `Build target: web`을 확인할 수 있다.
- vscode build의 `Crystal Viewer > About`에서 `Phase 1`, `completed`, `Build target: vscode`를 확인할 수 있다.

### P1-10. 변경 후 정적 scan

작업:

- Phase 1 전후로 직접 macro/host bridge 위치가 어떻게 변했는지 비교한다.
- 남은 `EM_JS`, `EM_ASM`, singleton 호출은 전환기 예외로 분류한다.

권장 명령:

```powershell
rg -n "WB_VSCODE_EXTENSION|WB_USE_PTHREADS|__EMSCRIPTEN__" src CMakeLists.txt
rg -n "EM_JS|EM_ASM|EMSCRIPTEN_KEEPALIVE|onBrowserResize|_onBrowserResize|vscodeApi|showOpenFilePicker|postMessage" src CMakeLists.txt
rg -n "::Instance\\(\\)" src
rg -n "webassembly/src/platform|webassembly/src/file/infrastructure" CMakeLists.txt
```

완료 기준:

- `onBrowserResize` 구현은 `src/platform/vscode_webview_bridge.cpp`에 있다.
- export host bridge 구현은 `src/file/infrastructure/host_export_bridge.cpp`에 있다.
- structure file picker adapter 구현은 `src/file/infrastructure/host_import_bridge.cpp`에 있다.
- `src/file_loader.cpp`에 남은 host bridge 직접 코드는 after inventory에 전환기 잔여 항목으로 기록되어 있다.

### P1-11. web build smoke test

명령:

```powershell
Set-Location C:\Users\user\Downloads\CrystalViewer-master
$env:BUILD_TARGET = "web"
.\build-wasm-windows.bat
docker build --network host -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

확인:

- `build-wasm-output\web\VTK-Workbench.js`
- `build-wasm-output\web\VTK-Workbench.wasm`
- `build-wasm-output\web\VTK-Workbench.data`
- `VTK-Workbench.js`에 `createViewer` 문자열 존재
- `Crystal Viewer > About`에서 Phase 1, completed, `Build target: web` 확인
- File 메뉴의 `Open Structure File` 표시
- 대표 structure import 성공
- Export Structure browser download fallback 동작
- 기본 font preset Large

로그:

```text
docs/refactoring/phase1/logs/build_web_phase1.log
```

### P1-12. vscode build 및 extension smoke test

Phase 1은 Platform/Host adapter 도입 직후이므로 vscode build를 반드시 수행한다.

명령:

```powershell
Set-Location C:\Users\user\Downloads\CrystalViewer-master
$env:BUILD_TARGET = "vscode"
.\build-wasm-windows.bat

$extensionRoot = "C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.js   "$extensionRoot\media\VTK-Workbench.js"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.wasm "$extensionRoot\media\VTK-Workbench.wasm"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.data "$extensionRoot\media\VTK-Workbench.data"

Set-Location $extensionRoot
vsce.cmd package

$vsix = Get-ChildItem -Filter "crystal-viewer-*.vsix" |
  Sort-Object LastWriteTime -Descending |
  Select-Object -First 1
code --install-extension $vsix.FullName --force
```

`vsce.cmd`가 없으면 다음 명령을 사용한다.

```powershell
npx @vscode/vsce package
```

확인:

- `build-wasm-output\vscode\VTK-Workbench.js`
- `build-wasm-output\vscode\VTK-Workbench.wasm`
- `build-wasm-output\vscode\VTK-Workbench.data`
- `VTK-Workbench.js`에 `callMain` 문자열 존재
- `VTK-Workbench.js`에 `onBrowserResize` 문자열 존재
- VSIX package 생성
- VS Code에 `Crystal Viewer` extension 설치
- 지원 구조 파일을 `Open in Crystal Viewer`로 열기 성공
- `Crystal Viewer > About`에서 Phase 1, completed, `Build target: vscode` 확인
- File 메뉴의 `Open Structure File` 숨김
- 기본 font preset Small
- WebView resize 시 canvas, ImGui display size, OpenGL viewport 갱신
- VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드되는지 확인
- VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성되는지 확인

로그:

```text
docs/refactoring/phase1/logs/build_vscode_phase1.log
docs/refactoring/phase1/logs/vscode_extension_package_phase1.log
```

## 7. 예상 변경 파일별 세부 지침

### 7.1 `src/platform/vscode_webview_bridge.h`

- `@file` Doxygen 주석을 작성한다.
- `GLFWwindow` forward declaration을 사용한다.
- public API는 `RegisterVscodeResizeWindow(GLFWwindow*)` 하나로 시작한다.
- 이 header는 ImGui를 include하지 않는다.

### 7.2 `src/platform/vscode_webview_bridge.cpp`

- `@file` Doxygen 주석을 작성한다.
- VSCode/WebView resize callback의 C linkage와 export 이름 보존 이유를 주석으로 남긴다.
- 기존 `main.cpp` 구현의 resize 순서를 그대로 옮긴다.
- web build에서 불필요한 callback이 활성화되지 않도록 조건부 compile을 유지한다.

### 7.3 `src/file/infrastructure/host_export_bridge.h`

- `@file` Doxygen 주석을 작성한다.
- VSCode postMessage 우선, browser download fallback, integrate API POST 계약을 API 설명에 포함한다.
- `FileLoader` 타입을 include하지 않는다.

### 7.4 `src/file/infrastructure/host_export_bridge.cpp`

- 기존 `download_text_file`, `post_xsf_to_api` JS body를 동작 변경 없이 이동한다.
- JS helper 이름은 C++ 내부 구현 이름이므로 변경 가능하지만, console log와 message payload 계약은 유지한다.
- non-WASM build에서는 warning 또는 no-op 결과가 기존과 동일해야 한다.

### 7.5 `src/file/infrastructure/host_import_bridge.h`

- `@file` Doxygen 주석을 작성한다.
- Phase 1의 첫 API는 browser structure file dialog로 제한한다.
- 추후 mesh/XSF/grid picker를 추가할 여지를 주석으로 남긴다.

### 7.6 `src/file/infrastructure/host_import_bridge.cpp`

- 기존 `OpenStructureFileBrowser()`의 `EM_ASM` body를 동작 변경 없이 이동한다.
- `VtkModule.handleStructureFile(file.name)` embind 호출 이름을 변경하지 않는다.
- 실패 시 progress popup 해제 동작을 유지한다.

### 7.7 `src/main.cpp`

- bootstrap 순서와 main loop는 변경하지 않는다.
- `glfwCreateWindow()` 성공 후 resize bridge에 window를 등록한다.
- 수정 지점에 "Phase 1 리팩터링: VSCode/WebView resize callback 구현을 platform bridge로 분리" 의도를 남긴다.

### 7.8 `src/file_loader.cpp`

- import/export의 사용자-visible 흐름은 변경하지 않는다.
- `ExportStructure()`, `IntegrateXSF()`, `OpenStructureFileBrowser()`는 adapter 호출로만 얇아진다.
- 수정 지점에 "Phase 1 리팩터링: host API 접근을 file infrastructure adapter로 분리" 의도를 남긴다.

### 7.9 `src/app.cpp`

- About Phase 표시 문자열만 Phase 1로 갱신한다.
- File menu structure는 변경하지 않는다.

### 7.10 `CMakeLists.txt`

- 새 source/header path를 `webassembly/src/...` 기준으로 추가한다.
- `EMSCRIPTEN_LINK_OPTIONS`, `EXPORTED_FUNCTIONS`, `EXPORTED_RUNTIME_METHODS`, `target_compile_definitions` 의미는 변경하지 않는다.

## 8. 위험 요소와 대응

| 위험                                      | 영향                                      | 대응 |
| ----------------------------------------- | ----------------------------------------- | ---- |
| `_onBrowserResize` export 누락             | VSCode/WebView resize 실패                 | CMake export option은 변경하지 않고, vscode JS 산출물에서 `onBrowserResize` 문자열 확인 |
| `g_window` 등록 시점 변경                  | resize callback이 window를 찾지 못함        | `glfwCreateWindow()` 성공 직후, 기존 위치와 같은 타이밍에 등록 |
| export JS bridge 이동 중 payload 변경       | VSCode extension export 실패               | `type: 'exportFile'`, `fileName`, `content` payload 유지 |
| browser download fallback 순서 변경         | web/vscode 공통 export 회귀                | vscode postMessage 우선, Blob download fallback 순서 유지 |
| structure picker JS 이동 중 MemFS path 변경 | web import 실패                            | `FS.createDataFile('/', file.name, ...)`, `handleStructureFile(file.name)` 유지 |
| CMake source 누락                          | build/link 실패                            | `rg -n "webassembly/src/file/infrastructure|webassembly/src/platform" CMakeLists.txt` 확인 |
| Phase 1이 File 기능 분리까지 확장됨         | 범위 초과, 회귀 위험 증가                  | FileLoader public API와 menu 흐름은 유지하고 host adapter만 도입 |

## 9. 완료 기준

Phase 1은 다음 조건을 모두 만족해야 완료로 본다.

- `src/platform/vscode_webview_bridge.h/cpp`가 추가되어 VSCode resize callback 구현을 소유한다.
- `src/file/infrastructure/host_export_bridge.h/cpp`가 추가되어 export/integrate host bridge를 소유한다.
- `src/file/infrastructure/host_import_bridge.h/cpp`가 추가되어 browser structure import picker adapter를 소유한다.
- `src/main.cpp`에는 resize bridge 등록 호출만 남고 callback 구현 세부사항은 platform으로 이동한다.
- `src/file_loader.cpp`의 `ExportStructure()`, `IntegrateXSF()`, `OpenStructureFileBrowser()`가 새 adapter를 호출한다.
- `bind_function.cpp`의 embind 이름은 변경되지 않는다.
- CMake source list에 새 파일이 누락되지 않는다.
- 신규/수정 코드 주석이 `docs/doxygen_comment_guide.md` 원칙을 따른다.
- `App::renderAboutPopup()` 또는 동일 역할 renderer에 Phase 1 완료 정보가 표시된다.
- `BUILD_TARGET=web` build가 성공한다.
- `BUILD_TARGET=vscode` build가 성공한다.
- VSCode extension package 생성과 VS Code 설치가 성공한다.
- 통합 계획서 11.6절 체크리스트 기준 수동 확인 결과가 `phase1_detailed_work_result.md`에 기록된다.

## 10. Phase 1 결과보고서 작성 기준

Phase 1 완료 후 다음 파일을 작성한다.

```text
docs/refactoring/phase1_detailed_work_result.md
```

필수 포함 내용:

- 종합 평가
- 작업 패키지별 수행 결과
- 신규/수정 코드 파일 목록
- build/host contract 보존 여부
- web build 결과
- vscode build 및 VSIX 설치 결과
- 정적 scan 전후 비교
- 남은 전환기 예외
- 통합 계획서 11.6절 기준 전체 기능 수동 확인 체크리스트
- Phase 2 진입 전 권고

수동 체크리스트 결과값은 다음 중 하나로 기록한다.

```text
통과
실패
미수행
해당 없음
```

## 11. 별도 대화창 실행 시작 문구

Phase 1을 새 대화창에서 바로 시작할 때는 다음처럼 요청한다.

```text
docs/refactoring/phase1_detailed_work_plan.md를 기준으로 Phase 1 작업을 실행한다.
Phase 0 완료 평가서를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말고,
먼저 P1-0과 P1-1 기준선 inventory를 작성한 뒤
Platform/Host adapter 분리, web/vscode build, VSCode extension 설치 검증,
phase1_detailed_work_result.md 작성까지 진행한다.
```
