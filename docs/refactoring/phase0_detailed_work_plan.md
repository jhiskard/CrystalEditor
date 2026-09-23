# Phase 0 세부 작업계획서 - 기준선 확보 및 Build/Host 계약 고정

작성일: 2026-08-07
상위 계획서: `feature_based_solid_refactoring_plan_integrated.md`
대상 범위: Phase 0 및 13장 "첫 번째 실제 작업 제안" 포함

## 1. 목적

Phase 0의 목적은 본격적인 기능 이동 전에 현재 동작과 외부 계약을 기준선으로 고정하는 것이다. 이 단계에서는 대규모 리팩터링을 수행하지 않는다. 대신 현재 `src` 구조, ImGui 사용 위치, singleton 직접 참조, Web/VSCode build contract, embind API, 수동 smoke test 절차를 문서화하고, 13장에서 제안한 최소한의 build/host 계약 고정 코드를 준비한다.

Phase 0 완료 후에는 이후 Phase 1 이상에서 구조를 이동하더라도 다음 질문에 즉시 답할 수 있어야 한다.

- 변경 전 `src` 파일과 주요 결합 지점은 무엇이었는가?
- `BUILD_TARGET=web` 산출물이 어떤 JS/WASM/embind 계약을 제공했는가?
- `BUILD_TARGET=vscode` 산출물이 어떤 VSCode/WebView 전용 계약을 제공했는가?
- ImGui 직접 호출과 singleton 직접 호출은 어디에 있었는가?
- 첫 번째 실제 코드 변경이 기존 동작을 바꾸지 않았음을 어떻게 확인했는가?

## 2. Phase 0 범위

포함:

- 현재 코드 inventory 작성
- host/build contract inventory 작성
- static scan 결과 저장
- `BUILD_TARGET=web` 기준선 빌드와 로그 저장
- 가능하면 `BUILD_TARGET=vscode` 기준선 빌드와 로그 저장
- 수동 smoke test 시나리오와 결과 기록 양식 작성
- 13장 제안 사항 중 build/host 계약 고정을 위한 최소 코드 추가 계획 수립
- `src/platform/build_profile.h`
- `src/platform/host_capabilities.h`
- `MenuVisibilityPolicy` 또는 동등한 작은 helper
- `App::SetInitFontSize()` 기본값 결정 helper 감싸기
- File menu import 표시 조건 helper 감싸기
- embind 함수 목록과 CMake export option smoke checklist 문서화
- `App::renderAboutPopup()`에 Phase 0 완료 정보 직접 표시

코드 주석 방침:

- Phase 0에서 신규 작성하는 C++ header/cpp는 `docs/doxygen_comment_guide.md`를 따른다.
- 신규 header에는 `@file`, class/struct, public helper 함수의 역할과 build/host 계약을 Doxygen 주석으로 남긴다.
- 신규 cpp에는 `@file` 주석과 구현 전용 주의점만 작성하고, header에 있는 API 설명을 반복하지 않는다.
- `src/app.cpp`처럼 기존 코드 파일을 수정하는 경우에는 수정 지점 근처에 Phase 0 리팩터링으로 어떤 책임을 helper/policy로 분리했는지 명시한다.
- 이후 Phase별 세부계획서에도 신규/수정 코드 주석 확인 항목을 작업 목록과 완료 기준에 포함한다.

Phase 표시 방침:

- 별도 metadata 파일은 만들지 않는다.
- 현재 Phase 정보는 `App::renderAboutPopup()` 안의 문자열 블록에 직접 기록한다.
- 표시 항목은 Phase, 상태, `BUILD_TARGET`, Phase title, 계획서 버전, update date, summary를 기준으로 한다.
- 리팩터링 과정에서 `renderAboutPopup()`을 더 이상 사용하지 않게 되면 동일한 역할의 About renderer에서 같은 항목을 표시한다.
- 이후 Phase별 세부계획서에도 About Phase 정보 갱신과 Docker `/workbench`에서 About 창 표시 확인을 작업 목록과 완료 기준에 포함한다.

제외:

- `src/ui`로 ImGui 파일 이동
- `src/edit`, `src/file`, `src/data` 등 기능 모듈의 본격 구현 이동
- `AtomsTemplate`, `FileLoader`, `VtkViewer` 책임 분해
- embind API 이름 변경
- CMake build target 정책 변경
- VSCode/WebView와 web build의 동작 차이 변경

## 3. 산출물 목록

문서 산출물:

```text
docs/refactoring/phase0/
  README.md
  inventories/
    src_file_inventory.txt
    imgui_usage_inventory.txt
    singleton_usage_inventory.txt
    host_contract_inventory.md
    embind_api_inventory.md
    cmake_build_contract_inventory.md
  logs/
    build_web_baseline.log
    build_vscode_baseline.log
    static_scan_baseline.log
  smoke_tests/
    web_smoke_test_checklist.md
    vscode_smoke_test_checklist.md
    smoke_test_results.md
```

코드 산출물:

```text
src/platform/
  build_profile.h
  host_capabilities.h

src/ui/menu/
  menu_visibility_policy.h
  menu_visibility_policy.cpp
```

수정 대상:

- `src/app.cpp`
- `CMakeLists.txt`

수정 원칙:

- 동작 변경 없이 compile-time 조건을 helper로 감싼다.
- 새 파일 추가 외에는 기존 control flow를 유지한다.
- `BUILD_TARGET=web`의 File import 메뉴 표시와 Large font 기본값을 유지한다.
- `BUILD_TARGET=vscode`의 File import 메뉴 숨김과 Small font 기본값을 유지한다.

## 4. 작업 패키지

### P0-1. 작업 디렉터리와 문서 틀 생성

작업:

- `docs/refactoring/phase0/` 하위 디렉터리를 만든다.
- Phase 0 산출물 위치와 파일명을 고정한다.
- `README.md`에 Phase 0 목적, 실행 순서, 완료 기준을 요약한다.

완료 기준:

- Phase 0 산출물 저장 위치가 명확하다.
- 이후 scan/build/smoke 결과를 덮어쓰지 않고 보관할 수 있다.

### P0-2. 현재 `src` 파일 inventory 작성

작업:

- `src` 아래 전체 파일 목록을 저장한다.
- 파일 크기 기준 상위 파일 목록을 저장한다.
- 현재 CMake source list와 실제 `src` 파일 사이의 차이를 기록한다.
- `webassembly/src/...`가 컨테이너 내부 mount 경로라는 점을 inventory에 명시한다.

권장 명령:

```powershell
rg --files src | Sort-Object
Get-ChildItem src -Recurse -File | Sort-Object Length -Descending | Select-Object FullName,Length
rg -n "webassembly/src" CMakeLists.txt
```

산출물:

- `src_file_inventory.txt`
- `cmake_build_contract_inventory.md`

완료 기준:

- 이후 파일 이동 전후를 비교할 기준선이 있다.

### P0-3. ImGui 사용 위치 inventory 작성

작업:

- `ImGui::` 직접 호출 위치를 저장한다.
- `BeginMenu`, `MenuItem`, `Begin`, `Button`, `Checkbox`, `Slider`, `Combo`, `Input`, `TreeNode`, `Selectable` 등 UI trigger 위치를 저장한다.
- UI 분리 우선순위 파일을 분류한다.

권장 명령:

```powershell
rg -n "ImGui::" src
rg -n "BeginMenu|MenuItem|Button|Checkbox|Slider|Combo|Input|TreeNode|Selectable" src
rg --count "ImGui::" src
```

분류 기준:

- 1순위: `src/app.cpp`, `src/file_loader.cpp`, `src/vtk_viewer.cpp`
- 2순위: `src/model_tree.cpp`, `src/mesh_detail.cpp`, `src/mesh_group_detail.cpp`, `src/toolbar.cpp`
- 3순위: `src/atoms/ui/*`, `src/font_manager.cpp`, `src/test_window.cpp`

산출물:

- `imgui_usage_inventory.txt`

완료 기준:

- UI 계층으로 이동할 후보와 전환기 예외 후보가 구분되어 있다.

### P0-4. Singleton 및 concrete 의존 inventory 작성

작업:

- `::Instance()` 직접 호출 위치를 저장한다.
- `App::Instance()`, `VtkViewer::Instance()`, `AtomsTemplate::Instance()`, `FileLoader::Instance()`, `MeshManager::Instance()` 호출을 별도로 분류한다.
- Infrastructure adapter로 이동해야 할 호출 후보를 기록한다.

권장 명령:

```powershell
rg -n "::Instance\\(\\)" src
rg -n "App::Instance|VtkViewer::Instance|AtomsTemplate::Instance|FileLoader::Instance|MeshManager::Instance" src
```

산출물:

- `singleton_usage_inventory.txt`

완료 기준:

- 새 Application 계층에서 직접 호출하면 안 되는 concrete dependency 목록이 명확하다.

### P0-5. Build/Host contract inventory 작성

작업:

- `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION`, `BUILD_TARGET` 분기를 문서화한다.
- `main.cpp`의 `onBrowserResize`, `g_window`, Emscripten main loop 계약을 문서화한다.
- `app.cpp`의 default font preset과 File import menu 표시 조건을 문서화한다.
- `file_loader.cpp`의 `download_text_file`, `post_xsf_to_api` runtime host bridge 계약을 문서화한다.
- `app/workbench/page.tsx`의 `createViewer`, `window.VtkModule`, MemFS import path를 문서화한다.

권장 명령:

```powershell
rg -n "WB_VSCODE_EXTENSION|WB_USE_PTHREADS|BUILD_TARGET" src CMakeLists.txt build-wasm-windows.bat build-wasm-linux.sh
rg -n "EMSCRIPTEN_KEEPALIVE|onBrowserResize|_onBrowserResize" src CMakeLists.txt
rg -n "createViewer|callMain|EXPORTED_RUNTIME_METHODS|EXPORTED_FUNCTIONS" CMakeLists.txt app types
rg -n "download_text_file|post_xsf_to_api|vscodeApi|postMessage" src app components
```

산출물:

- `host_contract_inventory.md`
- `cmake_build_contract_inventory.md`

완료 기준:

- `BUILD_TARGET=web`과 `BUILD_TARGET=vscode`의 차이가 표로 정리되어 있다.
- 이후 helper 추출 시 보존해야 할 동작이 명확하다.

### P0-6. Embind API inventory 작성

작업:

- `src/bind_function.cpp`의 embind 함수 목록을 문서화한다.
- `app/workbench/page.tsx`와 `types/vtk.d.ts`가 기대하는 module method를 비교한다.
- 누락 또는 타입 정의 불일치를 기록하되, Phase 0에서는 API 이름을 변경하지 않는다.

보존 API:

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

권장 명령:

```powershell
Get-Content src\\bind_function.cpp -Encoding UTF8
rg -n "initIdbfs|handleStructureFile|writeChunk|showProgressPopup|setProgressPopupText" src app types
```

산출물:

- `embind_api_inventory.md`

완료 기준:

- web host와 외부 extension host가 호출할 수 있는 API 이름이 기준선으로 고정되어 있다.

### P0-7. 기준선 빌드 실행 및 로그 저장

작업:

- `BUILD_TARGET=web` 빌드를 실행하고 로그를 저장한다.
- 가능하면 `BUILD_TARGET=vscode` 빌드도 실행하고 로그를 저장한다.
- 빌드 실패 시 실패 원인과 현재 상태를 기록한다.

권장 명령:

```bat
set BUILD_TARGET=web
build-wasm-windows.bat
```

```bat
set BUILD_TARGET=vscode
build-wasm-windows.bat
```

산출물:

- `build_web_baseline.log`
- `build_vscode_baseline.log`

완료 기준:

- web build의 성공 또는 실패 상태가 로그로 남아 있다.
- vscode build는 실행 가능 여부와 결과가 기록되어 있다.

주의:

- 빌드가 Docker와 외부 dependency에 의존하므로 실패하더라도 Phase 0 문서화는 진행한다.
- 실패 시 이후 phase의 code change 검증 전에 먼저 빌드 환경 문제를 해결해야 한다.

### P0-8. 수동 smoke test 시나리오 작성

작업:

- web build smoke test checklist를 작성한다.
- vscode build smoke test checklist를 작성한다.
- 실제 수행 결과를 기록할 `smoke_test_results.md`를 만든다.

web 확인 항목:

- `createViewer(moduleConfig)` 성공
- `window.VtkModule` 설정
- `initIdbfs()` 호출 성공
- File 메뉴의 `Open Structure File` 표시
- 기본 font preset Large
- parent/opener `postMessage` import path
- browser download export
- `window.vscodeApi` mock 주입 시 exportFile postMessage 우선 동작

vscode 확인 항목:

- `_onBrowserResize` export 유지
- resize 호출 시 canvas, ImGui display size, viewport 갱신
- File 메뉴 import 숨김
- 기본 font preset Small
- VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드되는지 확인
- VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성되는지 확인

산출물:

- `web_smoke_test_checklist.md`
- `vscode_smoke_test_checklist.md`
- `smoke_test_results.md`

완료 기준:

- 이후 리팩터링 phase마다 재사용할 수 있는 smoke test 양식이 있다.

### P0-9. 13장 제안 사항을 Phase 0 후반 작업으로 준비

13장의 "첫 번째 실제 작업 제안"은 기능 이동이 아니라 build/host 계약을 코드로 명시하는 준비 작업이다. Phase 0에서는 이 작업을 기준선 확보 이후 수행할 수 있는 최소 변경으로 포함한다.

작업:

1. `src/platform/build_profile.h` 추가
2. `src/platform/host_capabilities.h` 추가
3. `App::SetInitFontSize()`의 기본값 결정을 `BuildProfile` 기반 helper로 감싸되 동작 유지
4. File menu import 표시 조건을 `MenuVisibilityPolicy` 또는 작은 helper로 감싸되 동작 유지
5. `bind_function.cpp` embind 함수 목록과 `CMakeLists.txt` export option을 smoke checklist로 문서화
6. 신규 helper 파일에는 `docs/doxygen_comment_guide.md`에 따른 Doxygen 주석을 작성
7. `src/app.cpp` 수정 지점에는 Phase 0 리팩터링으로 인한 책임 분리 의도를 주석으로 명시
8. `App::renderAboutPopup()`에 Phase 0 완료 정보와 `BUILD_TARGET` 표시를 직접 추가
9. `BUILD_TARGET=web` 빌드로 회귀 여부 확인

세부 설계:

```text
src/platform/build_profile.h
  - platform::IsVscodeExtensionBuild()
  - platform::IsPthreadsBuild()
  - platform::BuildProfileName()
  - platform::DefaultFontSizePresetValue()

src/platform/host_capabilities.h
  - platform::HostCapabilities struct
  - canOpenBrowserFileDialog
  - canUseVscodePostMessage
  - canUseBrowserDownload
  - canUseParentPostMessage
  - canUseResizeCallback

src/ui/menu/menu_visibility_policy.h/cpp
  - ui::menu::MenuVisibilityPolicy
  - shouldShowBrowserStructureImport()

src/app.cpp
  - App::renderAboutPopup()
  - refactoringPhase
  - phaseTitle
  - phaseStatus
  - planVersion
  - phaseUpdated
  - phaseSummary
```

보존할 결과:

- web build에서 `DefaultFontSizePresetValue()`는 Large에 해당하는 `2`를 반환한다.
- vscode build에서 `DefaultFontSizePresetValue()`는 Small에 해당하는 `0`을 반환한다.
- web build에서 `shouldShowBrowserStructureImport()`는 true이다.
- vscode build에서 `shouldShowBrowserStructureImport()`는 false이다.
- `bind_function.cpp`의 embind 함수 이름은 바뀌지 않는다.
- CMake의 `BUILD_TARGET=web` export option은 바뀌지 않는다.

수정 범위:

- `src/app.cpp`의 `SetInitFontSize()` 내부 기본값 결정 부분
- `src/app.cpp`의 File menu import 노출 전처리 조건 부분
- 새 header/source 추가
- `CMakeLists.txt` source list 추가

완료 기준:

- 기존 UI 동작은 바뀌지 않았고, build/host 차이가 코드상 helper로 명확해졌다.

### P0-10. Phase 0 회귀 검증

작업:

- P0-9 변경 후 static scan을 다시 실행한다.
- `BUILD_TARGET=web` 빌드를 다시 실행한다.
- 가능하면 `BUILD_TARGET=vscode` 빌드도 다시 실행한다.
- 변경 전 inventory와 변경 후 scan 결과를 비교한다.

검증 기준:

- embind API 이름 변경 없음
- `createViewer` web contract 변경 없음
- `_onBrowserResize` vscode contract 변경 없음
- File menu import 표시 조건 결과 동일
- default font preset 결과 동일
- CMake source list 누락 없음

완료 기준:

- Phase 0 변경이 기능 이동 없이 build/host 계약을 명시화한 것임을 확인했다.

## 5. 작업 순서

권장 순서:

1. P0-1 문서/디렉터리 틀 생성
2. P0-2 `src` 파일 inventory
3. P0-3 ImGui 사용 inventory
4. P0-4 singleton 사용 inventory
5. P0-5 build/host contract inventory
6. P0-6 embind API inventory
7. P0-7 기준선 빌드 실행
8. P0-8 smoke test checklist 작성
9. P0-9 13장 제안 사항 최소 코드 준비 및 적용
10. P0-10 회귀 검증

이 순서를 지키면 코드 변경 전에 기준선이 먼저 남고, 변경 후 회귀 여부를 비교할 수 있다.

## 6. Phase 0 완료 정의

Phase 0은 다음 조건을 만족하면 완료로 본다.

- `src` 파일 목록, ImGui 사용 위치, singleton 직접 참조 위치가 inventory로 저장되어 있다.
- Web/VSCode build target 차이와 host contract가 문서화되어 있다.
- embind API 이름 목록이 기준선으로 고정되어 있다.
- `BUILD_TARGET=web` 빌드 로그가 저장되어 있다.
- 가능하면 `BUILD_TARGET=vscode` 빌드 로그도 저장되어 있다.
- web/vscode smoke test checklist와 결과 기록 양식이 있다.
- `src/platform/build_profile.h`, `src/platform/host_capabilities.h`, `MenuVisibilityPolicy` 또는 동등 helper의 설계/적용이 완료되어 있다.
- `App::SetInitFontSize()`와 File menu import 표시 조건은 helper를 통해 표현되지만 동작은 기존과 동일하다.
- `App::renderAboutPopup()`에서 Phase 0, completed 상태, `BUILD_TARGET`을 확인할 수 있다.
- 신규/수정 코드 파일의 주석이 `docs/doxygen_comment_guide.md`를 따르고, 리팩터링으로 인한 수정 의도가 코드 근처에 남아 있다.
- P0-9 적용 후 `BUILD_TARGET=web` 회귀 검증 결과가 남아 있다.

## 7. Phase 0 이후 다음 단계 진입 조건

Phase 1로 넘어가기 전에 다음을 확인한다.

- Phase 0 산출물이 최신 commit 또는 작업 상태에 맞게 갱신되어 있다.
- web build가 성공하거나, 실패한다면 실패 원인이 코드 리팩터링과 무관한 환경 문제로 문서화되어 있다.
- `BUILD_TARGET=web`의 `createViewer`, embind API, File menu import 표시, Large font 기본값이 유지된다.
- `BUILD_TARGET=vscode` 검증을 수행하지 못했다면, 수행하지 못한 이유와 Phase 1에서 반드시 확인할 항목이 남아 있다.
- 13장 제안 사항의 최소 helper 도입이 기능 이동으로 확대되지 않았다.
- 신규/수정 코드 파일의 Doxygen 주석과 리팩터링 의도 주석이 확인되어 있다.
- Docker `/workbench` 테스트에서 About 창의 Phase 표시값이 현재 세부계획서와 일치한다.

## 8. 주의사항

- Phase 0은 "기준선을 남기는 단계"가 주 목적이다. 기능 구조 이동을 시작하지 않는다.
- 새 helper를 추가하더라도 사용자-visible behavior는 변경하지 않는다.
- `WB_VSCODE_EXTENSION` 분기는 삭제하지 않고 helper 내부로 감싼다.
- `src/platform`은 build/host contract를 설명하는 계층이지, 모든 전역 상태를 모으는 장소가 아니다.
- `src/common`, `src/config`, `src/enum`, `src/macro` 정리는 Phase 0에서 수행하지 않는다.
- 빌드 로그는 성공 로그뿐 아니라 실패 로그도 보존한다.
- 이후 Phase별 세부계획서를 작성할 때는 `docs/doxygen_comment_guide.md` 준수 여부를 공통 gate로 포함한다.
- 이후 Phase별 세부계획서를 작성할 때는 About Phase 정보 갱신과 표시 확인을 공통 gate로 포함한다.
