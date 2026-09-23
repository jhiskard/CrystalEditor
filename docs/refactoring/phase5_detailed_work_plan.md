# Phase 5 세부 작업계획서 - File 기능 분리

작성일: 2026-08-19

상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`

기준 결과보고서: `docs/refactoring/phase4_detailed_work_result.md`

대상 범위: Phase 5. File 기능 분리

## 0. 별도 대화창 실행 지시문

다음 대화창에서 Phase 5를 바로 실행할 때는 아래 문장을 사용한다.

```text
docs/refactoring/phase5_detailed_work_plan.md를 기준으로 Phase 5 작업을 실행한다.
Phase 4 결과 평가서를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며,
먼저 P5-0과 P5-1 기준선 inventory를 작성한 뒤 File 기능 책임을 작게 분리한다.
FileLoader의 UI popup 렌더링, browser/host file dialog, structure import request/handle/routing,
format별 parser routing, export/integrate 흐름을 ui/file, file/application, file/domain,
file/infrastructure 경계로 나눈다.
main.cpp bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름,
web/vscode File menu 표시/숨김, progress popup, MemFS 파일 전달, window.vscodeApi exportFile
postMessage 우선 동작, browser download fallback, /api/integrate-xsf 계약은 변경하지 않는다.
기능 추가가 아니라 책임 분리만 수행하고, 신규/수정 코드에는 한글 Doxygen/계약 보존 주석을 남긴다.
About Phase 정보를 Phase 5 completed로 갱신한 뒤 web/vscode build, Docker /workbench,
VSCode extension package/install, Phase 1 기준 전체 수동 확인 체크리스트,
phase5_detailed_work_result.md 작성까지 진행한다.
```

## 1. 목적

Phase 5의 목적은 `FileLoader` singleton에 집중되어 있는 File 메뉴, browser file dialog, MemFS 파일 전달, structure import transaction, format routing, parser thread dispatch, import popup, export/integrate 경고 popup, host export bridge 호출 책임을 기능별 경계로 나누는 것이다.

Phase 5는 사용자-visible 기능 추가 단계가 아니다. 지원 포맷, 메뉴명, embind 함수명, JS host 호출 이름, parser 적용 순서, progress popup 의미, replace scene rollback 의미, export download 및 VSCode Save Dialog 경로는 Phase 4 기준과 동일해야 한다.

Phase 5 완료 후 기대 상태:

- `FileLoader`는 legacy facade 또는 embind bridge 수준으로 축소되어 있다.
- File menu UI는 `ui::menu::MainMenuBarActions`의 file action을 통해서만 File 기능을 호출한다.
- File action 연결은 `src/file/application/file_actions.*` 또는 동등한 application facade를 통해 이루어진다.
- structure import request, replace confirmation, deferred file 처리, rollback state가 `src/file/application` 경계로 분리되어 있다.
- XSF, XSF grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF routing 규칙이 `FileFormatRegistry` 또는 동등한 registry/helper로 분리되어 있다.
- File 관련 popup 렌더링은 `src/ui/file` 아래에 위치한다.
- Emscripten/browser/VSCode concrete host 호출은 `src/file/infrastructure` 아래 adapter에 위치한다.
- `bind_function.cpp`의 embind public API 이름은 유지되며 내부 구현만 새 service/facade로 위임한다.
- web/vscode build, Docker `/workbench`, VSCode extension package/install, Phase 1 기준 전체 수동 확인이 완료된다.

## 2. 최신 기준선

Phase 5는 `docs/refactoring/phase4_detailed_work_result.md`의 최종 상태를 기준선으로 삼는다.

Phase 4 완료 상태:

- 평가 결론은 "Phase 4 완료"이다.
- App UI shell, menu, dialogs, window state, layout/focus, settings 책임 분리가 완료되었다.
- `main.cpp` bootstrap 순서와 `bind_function.cpp` embind public API 이름은 변경되지 않았다.
- web build의 `createViewer(moduleConfig)` 계약이 유지된다.
- vscode build의 `callMain`, `_onBrowserResize`, resize export 계약이 유지된다.
- web File menu `Open Structure File` 표시와 Large font default가 유지된다.
- vscode File menu browser import 숨김과 Small font default가 유지된다.
- window visibility key와 legacy group key는 Phase 4 실제 구현 기준으로 보존되었다.
- `BUILD_TARGET=web`, `BUILD_TARGET=vscode` WASM build가 완료되었다.
- Docker `/workbench` HTTP smoke가 완료되었다.
- VSIX package 생성과 VS Code extension 설치가 완료되었다.
- 2026-08-19 사용자 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인이 완료되었고, Phase 4 변경으로 인한 신규 회귀는 발견되지 않았다.

Phase 4 이후 File 기능 기준 상태:

- `App::renderDockSpaceAndMenu()`는 `ui::menu::MainMenuBarActions`에 file callback을 채우지만, 현재 callback은 아직 `FileLoader::Instance()`를 직접 호출한다.
- `App::renderImGuiWindows()`는 아직 `FileLoader::Instance().RenderXsfGridImportPopups()`와 `RenderExportWarningPopup()`를 직접 호출한다.
- `src/file/application/file_dialog.h`, `structure_import_service.h`, `structure_export_service.h`는 interface 수준으로 존재한다.
- `src/file/domain/structure_export_format.h`가 존재한다.
- `src/file/infrastructure/host_import_bridge.*`, `host_export_bridge.*`, `legacy_file_loader_adapter.*`가 존재한다.
- `host_export_bridge.*`는 `download_text_file`, `post_xsf_to_api` Emscripten host bridge를 이미 감싸고 있다.
- `host_import_bridge.*`는 통합 structure import browser picker를 이미 감싸고 있다.
- `FileLoader`에는 여전히 UI popup, replace transaction state, format detector/routing, parser thread dispatch, main runtime apply callback, export text 생성 흐름이 함께 남아 있다.

Phase 5 제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 기존 오동작이므로 Phase 5 회귀 체크리스트에서도 제외한다.
- `/settings/window_visibility.ini` legacy key 직접 수동 주입 확인은 현재 수동 검증 환경에서 제외하고, Phase 4 inventory를 기준으로 보존 여부만 확인한다.
- Phase 3 참고사항인 `VTK-Workbench.js` preload warning과 Brillouin Zone Plot 반복 `[info]` 로그는 Phase 5 blocker가 아니다.

보존 파일:

- `CMakeLists_0.0.4.txt`는 리팩터링 착수 전 `CMakeLists.txt` 보존본이다. Phase 5에서 수정하지 않는다.

## 3. Phase 5 보호 계약

### 3.1 bootstrap/export/embind 계약

Phase 5는 아래 항목을 변경하지 않는다.

- `src/main.cpp` bootstrap 실행 순서
- web build의 `createViewer(moduleConfig)` bootstrap
- vscode build의 `callMain` bootstrap
- `_onBrowserResize` C linkage, `EMSCRIPTEN_KEEPALIVE`, export symbol
- `RegisterVscodeResizeWindow(window)` 호출 위치
- CMake link/export option 값
- `src/bind_function.cpp`의 embind public 함수 이름

보존할 embind public API 이름:

- `initIdbfs`
- `saveImGuiIniFile`
- `loadImGuiIniFile`
- `loadArrayBuffer`
- `loadChgcarFile`
- `handleXSFGridFile`
- `handleStructureFile`
- `printMeshTree`
- `writeChunk`
- `closeFile`
- `processFileInBackground`
- `showProgressPopup`
- `setProgressPopupText`

Phase 5 구현 중 static wrapper의 내부 위임 대상은 바꿀 수 있으나, 이름, 인자 의미, host 호출 순서는 바꾸지 않는다.

### 3.2 web/vscode File menu 계약

반드시 유지할 사용자-visible 계약:

- web build에서는 File menu에 `Open Structure File`이 표시된다.
- vscode build에서는 File menu의 browser `Open Structure File` 항목이 숨겨진다.
- `Export XSF`, `Export CIF`, `Export MOL` label과 submenu 구조를 유지한다.
- File menu UI는 `MenuVisibilityPolicy::ShouldShowBrowserStructureImport()` 또는 동등한 기존 policy를 통해 host 차이를 판단한다.
- Integrate XSF가 현재 사용자-visible 메뉴로 노출되어 있지 않다면 Phase 5에서 새로 노출하지 않는다.

### 3.3 import host/MemFS 계약

보존할 import 계약:

- browser file input에서 선택한 파일은 `VtkModule.FS.createDataFile('/', file.name, data, true, false, true)` 또는 동등한 MemFS root 파일 생성 경로를 통해 전달된다.
- 같은 이름의 MemFS 파일이 이미 있으면 stale data를 피하기 위해 기존 경로와 동일하게 unlink 후 다시 생성한다.
- structure import host callback은 `VtkModule.handleStructureFile(file.name)` 이름을 유지한다.
- XSF grid 전용 경로는 `VtkModule.handleXSFGridFile(file.name)` 이름을 유지한다.
- CHGCAR 전용 legacy 경로는 `VtkModule.loadChgcarFile(file.name)` 이름을 유지한다.
- 일반 mesh streaming 경로는 `writeChunk`, `closeFile`, `processFileInBackground`, `loadArrayBuffer` 의미를 유지한다.
- progress popup title/text와 show/hide 호출 순서를 변경하지 않는다.

### 3.4 format routing/parser 계약

보존할 format routing 결과:

| 입력 | 기대 routing |
| --- | --- |
| XSF DATAGRID_3D 포함 파일 | XSF grid import 경로 |
| 일반 `.xsf` structure | XSF structure import 경로 |
| `CHGCAR` 파일명 또는 CHGCAR content marker | CHGCAR parser 경로 |
| `POSCAR`, `CONTCAR`, POSCAR 계열 content | POSCAR parser 경로 |
| `.cif` | CIF parser 경로 |
| `.mol` | MOL parser 경로 |
| `.fdf` | FDF parser 경로 |
| unknown format | import failure popup 및 cleanup 경로 |

보존할 parser/apply 계약:

- pthread web build에서는 가능한 parser 작업을 background thread에서 수행하고 main runtime thread apply callback으로 돌아온다.
- non-pthread vscode build에서는 현재 runtime thread에서 parser를 수행하되 기존처럼 apply callback 경로를 사용한다.
- XSF, XSF grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF parser result 적용 순서와 cleanup 의미를 유지한다.
- 기존 `Apply...ParseResult` callback 이름은 C++ 내부 이름이므로 이동할 수 있으나, main runtime thread apply 의미는 유지한다.
- parser class 자체를 물리적으로 옮기는 것은 Phase 5 필수 목표가 아니다. 기존 `atoms/infrastructure` parser를 호출하는 registry/service만 먼저 분리해도 된다.

### 3.5 replace transaction/rollback 계약

보존할 import transaction 의미:

- scene이 비어 있으면 structure browser dialog를 바로 연다.
- scene 데이터가 있으면 `Clear Current Data and Import?` popup으로 사용자 확인을 받는다.
- 사용자가 Yes를 누르면 deferred MemFS 파일을 계속 import하거나 새 browser dialog를 연다.
- 사용자가 No를 누르면 deferred MemFS 파일을 삭제하고 progress popup을 닫는다.
- replace import 실패 시 새로 등록된 structure/mesh를 제거하고 이전 selection, current structure id, charge density structure id, loaded file name을 복원한다.
- import failure는 JS boundary로 예외를 전파하지 않고 popup, rollback, temporary file cleanup, progress popup close로 변환한다.

### 3.6 XSF grid popup 계약

보존할 popup:

- `Replace Atoms and Cell?`
- `XSF Cell Warning`
- `Import Structure Failed`
- `Clear Current Data and Import?`

보존할 동작:

- XSF grid ATOMS/cell payload가 있으면 기존 atomistic state 대체 여부를 확인한다.
- cell vector가 여러 grid block에서 불일치하면 cell rendering skip warning을 표시한다.
- popup title과 button label은 기존 docking/layout 저장에 영향이 없도록 변경하지 않는다.

### 3.7 export/integrate 계약

보존할 export 계약:

- export는 정확히 하나의 structure가 로드되어 있을 때만 허용한다.
- 조건을 만족하지 않으면 `Export Warning` popup을 표시한다.
- XSF/CIF/MOL text 생성 결과와 file extension을 유지한다.
- browser/web에서는 Blob download fallback을 유지한다.
- VSCode/WebView에서는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 우선 사용한다.
- VSCode postMessage 실패 또는 일반 browser 환경에서는 browser download fallback을 사용한다.
- `IntegrateXSF()`는 `/api/integrate-xsf` POST, `Content-Type: text/plain; charset=utf-8`, `X-File-Name` header 계약을 유지한다.

### 3.8 주석과 문서 계약

- 신규/수정 C++ header와 주요 class/function에는 한글 Doxygen 주석을 추가한다.
- 기존 코드 변경 지점에는 "Phase 5 책임 분리" 또는 "계약 보존" 의도를 짧게 남긴다.
- `docs/doxygen_comment_guide.md`가 있으면 해당 기준을 우선한다.

## 4. 포함 범위

### 4.1 코드 포함 범위

Phase 5에서 수정할 수 있는 기존 파일:

- `src/file_loader.cpp`
- `src/file_loader.h`
- `src/app.cpp`
- `src/ui/menu/main_menu_bar.h`
- `src/ui/menu/main_menu_bar.cpp`
- `src/file/application/file_dialog.h`
- `src/file/application/structure_import_service.h`
- `src/file/application/structure_export_service.h`
- `src/file/domain/structure_export_format.h`
- `src/file/infrastructure/host_import_bridge.h`
- `src/file/infrastructure/host_import_bridge.cpp`
- `src/file/infrastructure/host_export_bridge.h`
- `src/file/infrastructure/host_export_bridge.cpp`
- `src/file/infrastructure/legacy_file_loader_adapter.h`
- `src/file/infrastructure/legacy_file_loader_adapter.cpp`
- `src/bind_function.cpp`
- `CMakeLists.txt`

주의:

- `src/bind_function.cpp`는 embind 이름 보존 확인과 wrapper 위임 대상 변경이 필요한 경우에만 수정한다.
- `src/main.cpp`, `src/platform/vscode_webview_bridge.*`, CMake export option block은 수정하지 않는 것을 기본으로 한다.
- parser concrete class를 `atoms/infrastructure`에서 물리적으로 이동하지 않는다. Phase 5에서 필요한 경우 file registry/service가 기존 parser를 호출하는 형태로 둔다.

Phase 5에서 추가할 수 있는 후보 파일:

```text
src/file/domain/structure_file_format.h
src/file/domain/structure_file_kind.h
src/file/domain/import_request.h
src/file/domain/import_error.h
src/file/domain/export_request.h

src/file/application/file_actions.h
src/file/application/file_actions.cpp
src/file/application/file_format_registry.h
src/file/application/file_format_registry.cpp
src/file/application/import_transaction.h
src/file/application/import_transaction.cpp
src/file/application/structure_import_coordinator.h
src/file/application/structure_import_coordinator.cpp
src/file/application/structure_export_coordinator.h
src/file/application/structure_export_coordinator.cpp
src/file/application/structure_export_formatter.h
src/file/application/structure_export_formatter.cpp

src/file/infrastructure/emscripten_file_dialog.h
src/file/infrastructure/emscripten_file_dialog.cpp
src/file/infrastructure/wasm_file_system.h
src/file/infrastructure/wasm_file_system.cpp
src/file/infrastructure/legacy_structure_scene_gateway.h
src/file/infrastructure/legacy_structure_scene_gateway.cpp
src/file/infrastructure/legacy_structure_parser_gateway.h
src/file/infrastructure/legacy_structure_parser_gateway.cpp
src/file/infrastructure/legacy_structure_export_gateway.h
src/file/infrastructure/legacy_structure_export_gateway.cpp

src/ui/file/structure_import_dialogs.h
src/ui/file/structure_import_dialogs.cpp
src/ui/file/export_warning_dialog.h
src/ui/file/export_warning_dialog.cpp
```

실제 파일명은 P5-1 inventory 후 기존 구조와 충돌하지 않도록 조정할 수 있다. 단, 새 `.cpp/.h` 파일을 추가하면 `CMakeLists.txt`의 `add_executable()` source list에는 `webassembly/src/...` prefix로 누락 없이 추가한다.

### 4.2 문서 포함 범위

Phase 5 실행 중 생성할 산출물:

```text
docs/refactoring/phase5/
  README.md
  inventories/
    file_loader_responsibility_before_phase5.md
    file_import_contract_before_phase5.md
    file_export_contract_before_phase5.md
    file_format_routing_before_phase5.md
    file_popup_state_before_phase5.md
    embind_host_contract_before_phase5.md
    cmake_source_list_before_phase5.txt
    file_loader_responsibility_after_phase5.md
    file_import_contract_after_phase5.md
    file_export_contract_after_phase5.md
    file_format_routing_after_phase5.md
    file_popup_state_after_phase5.md
    embind_host_contract_after_phase5.md
    cmake_source_list_after_phase5.txt
  logs/
    static_scan_before_phase5.log
    static_scan_after_phase5.log
    file_contract_scan_before_phase5.log
    file_contract_scan_after_phase5.log
    dependency_boundary_scan_after_phase5.log
    build_web_phase5.log
    build_vscode_phase5.log
    docker_workbench_phase5.log
    vscode_extension_package_phase5.log
    about_strings_web_phase5.log
    about_strings_vscode_phase5.log
    embind_public_api_phase5.log
    export_host_bridge_strings_phase5.log
  smoke_tests/
    manual_checklist_phase5.md
    file_import_export_smoke_matrix_phase5.md

docs/refactoring/phase5_detailed_work_result.md
```

## 5. 제외 범위

Phase 5에서는 아래 작업을 하지 않는다.

- `main.cpp` bootstrap 순서를 바꾸지 않는다.
- CMake export/link option 값을 바꾸지 않는다.
- embind public 함수 이름을 변경하지 않는다.
- `createViewer`, `callMain`, `_onBrowserResize` 계약을 변경하지 않는다.
- 새로운 import/export 포맷을 추가하지 않는다.
- File menu label, popup title, button label을 변경하지 않는다.
- Integrate XSF 메뉴가 현재 노출되어 있지 않다면 새로 노출하지 않는다.
- Parser algorithm, atom/cell 생성 규칙, charge density normalization, mesh actor 생성 규칙을 변경하지 않는다.
- Build/Edit/Measurement/Data/Utilities 기능 분리는 수행하지 않는다. 해당 작업은 Phase 6 이후 범위이다.
- Phase 3 참고사항인 `VTK-Workbench.js` script URL 안정화와 Brillouin Zone Plot cache 구현은 수행하지 않는다.

## 6. 작업 원칙

- 기존 사용자 변경을 되돌리지 않는다.
- 먼저 inventory를 작성하고, 그 다음 코드 이동을 수행한다.
- `FileLoader`를 한 번에 제거하려 하지 않는다. public static embind wrapper와 compatibility facade는 Phase 5 동안 유지한다.
- UI popup 이동, host bridge 이동, routing registry 이동, export formatter 이동을 작은 단계로 나눈다.
- import background thread와 main runtime callback 경로는 가장 보수적으로 다룬다.
- application/domain header는 가능하면 ImGui, Emscripten, VTK concrete header include를 피한다.
- infrastructure adapter는 legacy singleton, Emscripten, browser/VSCode bridge, VTK/MeshManager/AtomsTemplate concrete 호출을 감싼다.
- 기능 동작을 바꾸는 cleanup이나 UX 개선은 Phase 5 범위 밖으로 문서화만 한다.
- 신규/수정 파일에는 한글 Doxygen 주석과 계약 보존 주석을 남긴다.

## 7. 세부 작업 패키지

### P5-0. 기준선 준비 및 보호 규칙 확인

작업:

- `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`의 Phase 5, 7.3 File 기능, 11.5, 11.6, 12 완료 정의를 확인한다.
- `docs/refactoring/phase4_detailed_work_result.md`의 Phase 4 완료, 수동 확인 완료, Phase 5 진입 조건을 확인한다.
- `git status --short`로 기존 변경과 untracked 파일을 확인한다.
- 기존 사용자 변경은 되돌리지 않는다는 원칙을 작업 기록에 남긴다.
- `docs/doxygen_comment_guide.md` 존재 여부를 확인한다.

완료 기준:

- Phase 5 기준선이 Phase 4 결과 평가서임을 명시한다.
- Phase 4에서 보존된 host/export/embind/menu/font/resize 계약을 Phase 5 보호 계약으로 재확인한다.

### P5-1. Phase 5 시작 기준선 inventory 작성

작업:

- `docs/refactoring/phase5/README.md`와 하위 디렉터리를 만든다.
- `src/file_loader.cpp`, `src/file_loader.h`의 책임을 inventory로 기록한다.
- File menu callback이 현재 어떤 `FileLoader` 함수로 연결되는지 기록한다.
- embind public 함수와 host JS 호출 이름을 before inventory로 기록한다.
- import dialog, MemFS create/unlink, progress popup, handle callback 이름을 기록한다.
- format detector/routing 규칙을 입력별로 기록한다.
- parser thread와 main runtime apply callback 흐름을 기록한다.
- replace transaction state와 rollback state를 기록한다.
- XSF grid/import/export popup state와 title/button label을 기록한다.
- export formatter, host download, VSCode postMessage, browser fallback, integrate API 계약을 기록한다.
- CMake source list before snapshot을 저장한다.
- static scan before log와 file contract scan before log를 저장한다.

권장 명령:

```powershell
New-Item -ItemType Directory -Force docs/refactoring/phase5/inventories,docs/refactoring/phase5/logs,docs/refactoring/phase5/smoke_tests
rg -n "FileLoader::|RenderXsfGridImportPopups|RenderExportWarningPopup|RequestOpenStructureImport|OpenStructureFileBrowser|HandleStructureFile|HandleXSFGridFile|LoadArrayBuffer|WriteChunk|CloseFile|ProcessFileInBackground|ExportStructure|IntegrateXSF|EM_ASM|EM_JS|ImGui::" src/file_loader.cpp src/file_loader.h src/file src/ui/menu src/app.cpp src/bind_function.cpp > docs/refactoring/phase5/logs/static_scan_before_phase5.log
rg -n "initIdbfs|loadArrayBuffer|loadChgcarFile|handleXSFGridFile|handleStructureFile|writeChunk|closeFile|processFileInBackground|download_text_file|post_xsf_to_api|exportFile|createDataFile|showProgressPopup|setProgressPopupText" src app types > docs/refactoring/phase5/logs/file_contract_scan_before_phase5.log
rg -n "webassembly/src/.*(file|file_loader|ui/menu|app|platform)" CMakeLists.txt > docs/refactoring/phase5/inventories/cmake_source_list_before_phase5.txt
```

완료 기준:

- before inventory가 FileLoader 책임, import/export host 계약, format routing, popup state, embind contract를 모두 포함한다.
- Phase 4 결과 평가서를 기준선으로 삼았음을 README에 기록한다.

### P5-2. File domain type과 format registry 분리

작업:

- `StructureFileKind` 또는 `StructureFileFormat` domain enum을 `src/file/domain`으로 이동한다.
- `detectStructureFileKind()`와 관련 helper를 `FileFormatRegistry` 또는 동등한 application helper로 이동한다.
- extension 기반 판정과 content marker 기반 판정 우선순위를 before inventory와 동일하게 유지한다.
- unknown format error message를 변경하지 않는다.
- parser concrete class 이동은 하지 않고, routing 결과 enum만 먼저 분리한다.

완료 기준:

- `.xsf`, XSF DATAGRID_3D, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF, unknown routing 결과가 Phase 4와 동일하다.
- `FileLoader::routeStructureFileInBackground()`가 직접 detector 구현을 소유하지 않고 registry/helper를 호출한다.
- domain/application header가 ImGui/Emscripten/VTK를 include하지 않는다.

### P5-3. File action facade 도입 및 menu wiring 정리

작업:

- `src/file/application/file_actions.*` 또는 동등한 facade를 추가한다.
- `FileActions`는 structure import request, export XSF/CIF/MOL, integrate XSF compatibility entry를 제공한다.
- `App::renderDockSpaceAndMenu()`의 file callback이 직접 `FileLoader::Instance()`를 호출하지 않고 `FileActions` 또는 application service를 통하도록 변경한다.
- `ui::menu::MainMenuBarActions`의 public callback 이름과 의미는 유지하거나 더 명확한 file action wrapper로만 교체한다.
- `MenuVisibilityPolicy` 호출 위치와 결과는 유지한다.

완료 기준:

- File menu UI가 File 기능 concrete singleton을 직접 알지 않는다.
- web/vscode File menu 표시/숨김 계약이 유지된다.
- `Open Structure File`, `Export XSF`, `Export CIF`, `Export MOL` label과 동작이 유지된다.

### P5-4. Browser/host file dialog adapter 정리

작업:

- 기존 `host_import_bridge.*`를 기준으로 `EmscriptenFileDialog` 또는 동등한 file dialog adapter를 정리한다.
- structure import browser picker의 MemFS create/unlink, progress popup, `VtkModule.handleStructureFile(file.name)` 호출 순서를 보존한다.
- 가능하면 legacy mesh picker, XSF 전용 picker, XSF grid picker, CHGCAR 전용 picker도 같은 infrastructure 경계로 이동한다.
- 이동 범위가 커지면 P5에서는 통합 structure picker와 XSF grid/CHGCAR wrapper만 우선 분리하고, 일반 mesh streaming picker는 compatibility facade로 남긴다.
- non-Emscripten build warning log 의미를 유지한다.

완료 기준:

- `FileLoader` 안의 browser dialog `EM_ASM` 직접 호출이 줄어든다.
- host import adapter가 MemFS와 embind callback 이름 계약을 명시적으로 문서화한다.
- browser file dialog smoke에서 동일 파일명이 stale data를 만들지 않는다.

### P5-5. Structure import transaction service 분리

작업:

- scene replace confirmation, deferred file name, replace transaction active flag, pre-import snapshot을 `ImportTransaction` 또는 동등한 application state로 분리한다.
- `hasSceneDataForStructureImport()`, `beginReplaceSceneImportTransaction()`, `clearReplaceSceneImportTransaction()`, `finalizeReplaceSceneImportSuccess()`, `rollbackFailedStructureImport()`를 작은 service/gateway로 옮긴다.
- MeshManager/AtomsTemplate concrete 호출은 `legacy_structure_scene_gateway` 같은 infrastructure adapter에 모은다.
- `FileLoader::RequestOpenStructureImport()`와 `HandleStructureFile()`은 compatibility wrapper로 남겨 새 service에 위임한다.
- exception boundary는 유지한다. JS/embind 호출면 밖으로 C++ exception이 전파되지 않게 한다.

완료 기준:

- scene empty이면 dialog 없이 바로 browser picker를 여는 동작이 유지된다.
- scene non-empty이면 `Clear Current Data and Import?` popup 흐름이 유지된다.
- replace import 실패 rollback이 Phase 4와 동일하다.
- `FileLoader`가 transaction snapshot 필드를 직접 소유하지 않거나, 남은 필드가 명확한 transitional state로 문서화되어 있다.

### P5-6. File import popup UI 분리

작업:

- `RenderXsfGridImportPopups()`의 ImGui modal rendering을 `src/ui/file/structure_import_dialogs.*`로 이동한다.
- popup state는 application state object 또는 `StructureImportDialogState`로 분리한다.
- popup button action은 callback/action object를 통해 application service로 돌려준다.
- popup title, body text, button label을 변경하지 않는다.
- App render loop에서는 `FileActions::RenderDialogs()` 또는 `ui::file::StructureImportDialogs::Render(...)` 같은 얇은 호출만 남긴다.

완료 기준:

- File import 관련 ImGui popup 코드가 `src/ui/file` 아래에 있다.
- `FileLoader`가 popup 렌더링 자체를 직접 소유하지 않는다.
- replace confirm, import failure, XSF grid replace, XSF cell warning popup이 기존처럼 표시된다.

### P5-7. Structure import coordinator와 parser dispatch 분리

작업:

- `processStructureFileInBackground()`, `routeStructureFileInBackground()`, `processXSFFileInBackground()`, `processXSFGridFileInBackground()`, `processChgcarFileInBackground()`, `processPOSCARFileInBackground()`, `processCIFFileInBackground()`, `processMOLFileInBackground()`, `processFDFFileInBackground()`를 `StructureImportCoordinator` 또는 동등한 application service로 점진 이동한다.
- parser concrete 호출은 `legacy_structure_parser_gateway` 또는 작은 private adapter에 모은다.
- `runInMainRuntimeThreadAsync()`와 `runInMainRuntimeThreadSync()` 의미를 유지한다.
- thread slot 공유 규칙을 보존한다. 현재 CIF/MOL은 POSCAR 공통 apply callback 경로를 사용한다.
- apply callback 함수는 한 번에 모두 이동하지 않아도 된다. 이동할 경우 payload type과 cleanup ownership을 inventory에 남긴다.

완료 기준:

- `FileLoader::HandleStructureFile()`은 coordinator 위임으로 축소된다.
- parser routing 결과와 progress popup show/hide 시점이 Phase 4와 동일하다.
- web pthread build와 vscode non-pthread build가 모두 성공한다.

### P5-8. Export formatter와 export service 분리

작업:

- `StructureSelection`, `ExportData`, `resolveSingleStructure()`, `collectExportData()`, `makeExportFileName()`, `buildXSFContent()`, `buildCIFContent()`, `buildMOLContent()`를 `StructureExportCoordinator` 또는 `StructureExportFormatter`로 이동한다.
- `src/file/domain/structure_export_format.h`를 기존처럼 application interface의 enum으로 사용한다.
- `FileLoader::ExportFormat`은 embind/menu compatibility가 필요하면 facade enum으로 유지하고, 내부에서 `file::domain::StructureExportFormat`으로 변환한다.
- `ExportStructure()`와 `IntegrateXSF()`는 compatibility wrapper로 남겨 새 export service에 위임한다.
- `host_export_bridge.*`의 `DownloadTextFileToHost()`와 `PostXsfToIntegrateApi()` 호출 순서는 유지한다.
- export warning popup state는 application state로 분리하고 UI rendering은 P5-9에서 처리한다.

완료 기준:

- export text 생성과 host bridge 호출이 `FileLoader`에서 분리된다.
- XSF/CIF/MOL output content가 Phase 4와 동일하다.
- VSCode `exportFile` postMessage 우선, browser Blob fallback 순서가 유지된다.
- `/api/integrate-xsf` POST 계약이 유지된다.

### P5-9. Export warning dialog UI 분리

작업:

- `RenderExportWarningPopup()`의 ImGui modal rendering을 `src/ui/file/export_warning_dialog.*`로 이동한다.
- `Export Warning` title, default message, OK button label, size/position 의미를 유지한다.
- export service가 warning state를 세우고 UI dialog renderer가 다음 frame에서 popup을 연다.
- App render loop에는 얇은 dialog render 호출만 남긴다.

완료 기준:

- export/integrate warning popup UI가 `src/ui/file` 아래에 있다.
- 단일 structure 조건 실패 시 Phase 4와 동일한 popup이 표시된다.

### P5-10. Legacy facade 축소와 embind wrapper 보존

작업:

- `FileLoader` public static functions는 그대로 유지하되 내부 구현을 새 coordinator/service로 위임한다.
- `FileLoader::Instance()`가 필요한 legacy state는 최소한으로 남기고, 남은 이유를 주석과 inventory에 기록한다.
- `bind_function.cpp`는 함수 이름을 변경하지 않는다. 필요 시 호출 대상 type만 기존 static wrapper로 유지한다.
- `legacy_file_loader_adapter`가 새 FileActions/service를 사용할지, compatibility facade로 유지할지 결정하고 after inventory에 기록한다.

완료 기준:

- embind public API 이름과 인자 의미가 변경되지 않는다.
- 외부 host가 MemFS에 파일을 넣고 `handleStructureFile(fileName)`을 호출하는 path가 유지된다.
- `FileLoader`의 직접 ImGui/EM_ASM/export formatter 책임이 Phase 4보다 줄어든다.

### P5-11. CMake source list 갱신 및 주석 점검

작업:

- 새 `.cpp/.h` 파일을 `CMakeLists.txt` source list에 추가한다.
- `webassembly/src/...` prefix를 유지한다.
- Phase 3/4에서 보호한 link/export option block은 변경하지 않는다.
- 신규/수정 파일의 한글 Doxygen 주석과 계약 보존 주석을 점검한다.

완료 기준:

- CMake source list에 새 파일 누락이 없다.
- export option, compile definition, build target branch 의미가 Phase 4와 동일하다.

### P5-12. after inventory 및 정적 scan

작업:

- FileLoader responsibility after inventory를 작성한다.
- File import/export contract after inventory를 작성한다.
- File format routing after inventory를 작성한다.
- File popup state after inventory를 작성한다.
- embind/host contract after inventory를 작성한다.
- CMake source list after snapshot을 저장한다.
- `FileLoader` 직접 ImGui/EM_ASM/EM_JS scan, embind/export scan, host bridge string scan을 저장한다.
- `git diff --check`를 실행한다.

권장 명령:

```powershell
rg -n "FileLoader::|RenderXsfGridImportPopups|RenderExportWarningPopup|EM_ASM|EM_JS|ImGui::|download_text_file|post_xsf_to_api" src/file_loader.cpp src/file_loader.h src/file src/ui/file src/ui/menu src/app.cpp src/bind_function.cpp > docs/refactoring/phase5/logs/static_scan_after_phase5.log
rg -n "initIdbfs|loadArrayBuffer|loadChgcarFile|handleXSFGridFile|handleStructureFile|writeChunk|closeFile|processFileInBackground|download_text_file|post_xsf_to_api|exportFile|createDataFile|showProgressPopup|setProgressPopupText" src app types > docs/refactoring/phase5/logs/file_contract_scan_after_phase5.log
rg -n "createViewer|callMain|onBrowserResize|_onBrowserResize|EMSCRIPTEN_KEEPALIVE|emscripten::function" CMakeLists.txt src/main.cpp src/platform src/bind_function.cpp > docs/refactoring/phase5/logs/dependency_boundary_scan_after_phase5.log
rg -n "webassembly/src/.*(file|file_loader|ui/file|ui/menu|app|platform)" CMakeLists.txt > docs/refactoring/phase5/inventories/cmake_source_list_after_phase5.txt
git diff --check
```

완료 기준:

- `FileLoader`의 직접 UI popup, host dialog, export formatter 책임이 Phase 4보다 줄어든 것이 inventory에 나타난다.
- Phase 4 bootstrap/export/embind/menu/font/resize 계약 변경이 없음을 기록한다.

### P5-13. web build 및 Docker smoke

작업:

- `BUILD_TARGET=web` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `createViewer` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 5 About 문자열을 확인한다.
- `VTK-Workbench.js` 또는 source scan에서 File embind/host callback 문자열을 확인한다.
- Docker image를 빌드하고 `/workbench` HTTP 200을 확인한다.

권장 명령:

```powershell
$env:BUILD_TARGET='web'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase5\logs\build_web_phase5.log 2>&1"
rg -a --no-filename --no-line-number -o "createViewer" build-wasm-output/web/VTK-Workbench.js > docs/refactoring/phase5/logs/export_host_bridge_strings_phase5.log
rg -a --no-filename --no-line-number -o "Phase 5|completed|File Feature Separation|Build target" build-wasm-output/web/VTK-Workbench.wasm > docs/refactoring/phase5/logs/about_strings_web_phase5.log
cmd /c "docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy . > docs\refactoring\phase5\logs\docker_workbench_phase5.log 2>&1"
```

Docker `/workbench` 확인은 기존 Phase 4 방식처럼 임의 포트를 사용해 HTTP 200을 확인하고 컨테이너를 중지한다.

완료 기준:

- web build가 성공한다.
- Docker `/workbench`가 HTTP 200을 반환한다.
- About popup이 Phase 5 completed와 Build target web을 표시한다.
- File menu import/export smoke가 Phase 4와 동일하다.

### P5-14. vscode build 및 extension smoke

작업:

- `BUILD_TARGET=vscode` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `callMain`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 5 About 문자열을 확인한다.
- VSCode extension `media/`에 vscode 산출물을 복사한다.
- VSIX package를 생성하고 VS Code에 설치한다.

권장 명령:

```powershell
$env:BUILD_TARGET='vscode'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase5\logs\build_vscode_phase5.log 2>&1"
rg -a --no-filename --no-line-number -o "callMain|_onBrowserResize|onBrowserResize|window.vscodeApi|exportFile" build-wasm-output/vscode/VTK-Workbench.js >> docs/refactoring/phase5/logs/export_host_bridge_strings_phase5.log
rg -a --no-filename --no-line-number -o "Phase 5|completed|File Feature Separation|Build target" build-wasm-output/vscode/VTK-Workbench.wasm > docs/refactoring/phase5/logs/about_strings_vscode_phase5.log
```

확인:

- extension root는 `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`를 우선 사용한다.
- VSIX package가 생성된다.
- 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4` 또는 현재 package id가 확인된다.
- 기존 `undefined_publisher.crystal-viewer@0.0.1`가 설치 목록에 함께 보이더라도 Phase 5 작업에서는 제거하지 않는다.

완료 기준:

- vscode build가 성공한다.
- `_onBrowserResize`, `callMain`, File menu import 숨김, default Small font 계약이 유지된다.
- VSCode WebView export가 Save Dialog 경로를 우선 사용한다.

### P5-15. File import/export smoke matrix 작성

작업:

- `docs/refactoring/phase5/smoke_tests/file_import_export_smoke_matrix_phase5.md`를 작성한다.
- 자동/CLI로 확인 가능한 항목과 실제 UI 확인 항목을 분리한다.
- 대표 파일별 expected routing, parser, expected UI popup, expected cleanup을 기록한다.

필수 matrix 항목:

| Case | 기대 결과 |
| --- | --- |
| `.xsf` structure | XSF structure import, Viewer/Model Tree 갱신 |
| XSF DATAGRID_3D | XSF grid import, Charge Density/Volume entry 갱신, ATOMS/cell popup 유지 |
| `.cif` | CIF parser 경로, atom/cell 표시 |
| `.mol` | MOL parser 경로 |
| `POSCAR` 또는 `CONTCAR` | POSCAR parser 경로 |
| `.fdf` | FDF parser 경로 |
| `CHGCAR` | CHGCAR parser 경로, grid confirm/popup 흐름 유지 |
| unknown/invalid | `Import Structure Failed` popup, temp file cleanup, progress popup close |
| export XSF/CIF/MOL web | browser download fallback |
| export XSF/CIF/MOL vscode | VSCode Save Dialog/postMessage 우선 |
| replace import Yes/No | deferred import 또는 cancel cleanup |

완료 기준:

- File 기능 변경 범위를 직접 겨냥한 smoke matrix가 작성되어 있다.
- 실패 시 Phase 5 변경 책임인지 기존 오동작인지 분리 기록할 기준이 있다.

### P5-16. 전체 기능 수동 확인

작업:

- Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영한다.
- `About`의 Phase 번호와 build target만 Phase 5 기준으로 갱신한다.
- web `/workbench`에서 8.1~8.10 항목을 확인한다.
- VSCode Extension에서 8.11 항목을 확인한다.
- Phase 5에서는 File 메뉴 항목을 특히 상세히 확인한다.
- 수행하지 못한 항목이 있으면 삭제하지 않고 `[ ]`와 `미수행`으로 남긴다.
- 특이사항이 없으면 결과 기록란에 `발견 이슈: 없음`, `Phase 5 회귀 판정: 없음`으로 기록한다.

완료 기준:

- `docs/refactoring/phase5/smoke_tests/manual_checklist_phase5.md`가 작성된다.
- Phase 5 결과 평가서 8절에 체크리스트가 병합된다.
- File import/export smoke matrix 결과가 결과 평가서에 반영된다.

### P5-17. Phase 5 결과 평가서 작성

작업:

- `docs/refactoring/phase5_detailed_work_result.md`를 작성한다.
- Phase 4 결과 평가서의 양식을 따른다.
- Phase 4 기준선, 제외 항목, 수동 확인 완료/특이사항 상태를 반영한다.
- 변경 파일, 신규 파일, CMake source list, build 결과, File smoke matrix, 전체 수동 확인 결과를 기록한다.

필수 섹션:

1. 요약 평가
2. 주요 산출물 평가
3. 작업 항목별 평가
4. 코드 변경 평가
5. 보호 계약 평가
6. 검증 결과
7. File import/export smoke matrix 결과
8. 수동 확인 완료 및 참고 사항
9. Phase 5 이후 전체 기능 수동 확인 체크리스트
10. Phase 6 진입 조건 확인
11. 최종 판정

완료 기준:

- Phase 5 완료 여부와 Phase 6 진입 조건이 명확히 기록된다.
- 수동 확인 체크리스트와 File smoke matrix가 결과 평가서에 병합되어 있다.

## 8. About Phase 갱신 기준

Phase 5 구현 마지막 단계에서 `src/ui/dialogs/about_dialog.cpp`의 Phase 정보를 아래 값으로 갱신한다.

- Phase: `Phase 5`
- Title: `File Feature Separation`
- Status: `completed`
- Updated: 실제 완료일
- Summary: `File import, export, dialog, routing, and host bridge responsibilities separated`
- Build target: `platform::BuildProfileName()` 결과 유지

web/vscode WASM 산출물에서 아래 문자열을 확인한다.

```text
Phase 5
completed
File Feature Separation
Build target
File import, export, dialog, routing, and host bridge responsibilities separated
```

## 9. build와 검증 gate

필수 자동/CLI 검증:

- `git diff --check`
- `BUILD_TARGET=web` WASM build
- web artifact `createViewer` 문자열 확인
- web wasm Phase 5 About 문자열 확인
- web generated JS 또는 source에서 `handleStructureFile`, `download_text_file`, `exportFile` 계약 확인
- Docker `/workbench` HTTP 200
- `BUILD_TARGET=vscode` WASM build
- vscode artifact `callMain`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열 확인
- vscode wasm Phase 5 About 문자열 확인
- VSIX package 생성 및 VS Code 설치
- CMake source list 누락 없음
- `bind_function.cpp` embind 이름 변경 없음
- `main.cpp` bootstrap 실행 순서 변경 없음
- File menu import 표시/숨김 정책 변경 없음

필수 File smoke 확인:

- `.xsf`, XSF DATAGRID_3D, `.cif`, `.mol`, `POSCAR`, `CONTCAR`, `.fdf`, `CHGCAR` import
- unsupported file import 실패 popup
- replace scene Yes/No popup
- XSF grid ATOMS/cell replace popup
- export XSF/CIF/MOL browser download
- VSCode export XSF/CIF/MOL Save Dialog/postMessage 경로

필수 수동 확인:

- web `/workbench`에서 Phase 1 기준 8.1~8.10 항목 확인
- VSCode Extension에서 Phase 1 기준 8.11 항목 확인
- 수동 확인 결과 기록란 작성

## 10. 완료 정의

Phase 5는 다음 조건을 모두 만족해야 완료로 판정한다.

- Phase 5 기준선 inventory가 `docs/refactoring/phase5/inventories/`에 작성되어 있다.
- FileLoader responsibility before/after가 문서화되어 있다.
- `FileLoader`의 UI popup, host dialog, format routing, export formatter 책임이 Phase 4보다 작게 분리되어 있다.
- File menu UI가 `FileActions` 또는 동등한 application facade를 통해 기능을 호출한다.
- embind public API 이름과 인자 의미가 변경되지 않았다.
- 외부 host가 MemFS에 파일을 넣고 `handleStructureFile(fileName)`을 호출하는 path가 유지된다.
- `download_text_file`의 VSCode postMessage 우선, browser download fallback 순서가 유지된다.
- `post_xsf_to_api`의 `/api/integrate-xsf` POST 계약이 유지된다.
- XSF, XSF grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF routing 결과가 Phase 4와 동일하다.
- replace scene confirm, import failure, XSF grid replace/cell warning, export warning popup이 기존처럼 동작한다.
- progress popup show/hide와 Viewer pause 의미가 유지된다.
- `main.cpp` bootstrap 실행 순서와 CMake export 계약이 Phase 4와 동일하다.
- web build의 import menu 표시와 Large font default가 유지된다.
- vscode build의 import menu 숨김, Small font default, resize callback이 유지된다.
- About popup에 Phase 5 completed 정보가 반영되어 있다.
- `BUILD_TARGET=web` build와 Docker `/workbench` smoke가 성공한다.
- `BUILD_TARGET=vscode` build와 VSIX package/install이 성공한다.
- File import/export smoke matrix가 작성되어 있다.
- Phase 1 기준 전체 기능 수동 확인 체크리스트가 Phase 5 결과서에 반영되어 있다.
- 실제 web/vscode UI 수동 확인이 완료되고 특이사항이 없거나, 발견 이슈가 기존 오동작/신규 회귀/미수행으로 분리 기록되어 있다.
- `phase5_detailed_work_result.md`가 작성되어 있다.

## 11. Phase 5 이후 전체 기능 수동 확인 체크리스트 기준

Phase 5 결과 평가서에는 Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영한다. `About`의 Phase 번호와 수행 결과 기록만 Phase 5 기준으로 갱신한다.

제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 기존 오동작이므로 Phase 5 회귀 체크리스트에서 제외한다.
- `/settings/window_visibility.ini` legacy key 호환성은 수동 UI 체크리스트에서는 제외하되, Phase 4 inventory와 Phase 5 변경 범위 밖임을 결과서에 기록한다.

Phase 5에서 추가로 강조할 수동 확인:

- File menu `Open Structure File`의 web 표시와 vscode 숨김
- 대표 structure format별 import
- XSF grid confirm popup
- replace scene confirm popup의 Yes/No
- import 실패 popup과 앱 계속 동작 여부
- XSF/CIF/MOL export
- browser download fallback
- VSCode Save Dialog/postMessage export 경로

체크리스트 구성:

- 수동 확인 공통 조건
- 공통 UI 및 Viewer
- File 메뉴
- Build 메뉴
- Edit 메뉴
- Measurement 메뉴
- Data 메뉴
- Utilities 메뉴
- Settings 메뉴
- Windows 메뉴와 Layout
- VSCode Extension 수동 확인
- 수동 확인 결과 기록란

## 12. Phase 6 진입 조건

Phase 6은 Build와 Edit 기능 분리 단계이다. Phase 6 진입 전에는 다음 조건을 확인한다.

- Phase 5 결과 평가서가 작성되어 있다.
- FileLoader가 legacy facade/embind bridge 수준으로 축소되었거나, 남은 책임이 after inventory에 명확히 기록되어 있다.
- File menu UI가 FileActions/application facade를 통해 기능을 호출한다.
- File import/export host 계약, embind 이름, MemFS path, VSCode export path가 보존되었다.
- web/vscode build, Docker `/workbench`, VSIX package/install이 완료되어 있다.
- 실제 브라우저와 VS Code WebView의 전체 기능 수동 클릭 검증이 완료되었다.
- File smoke matrix에서 신규 회귀가 없거나, 발견 이슈가 기존 오동작/Phase 5 신규 회귀/미수행으로 분리 기록되어 있다.
- Phase 6에서 다룰 Build/Edit feature 분리 범위와 File feature 경계가 충돌하지 않도록 문서화되어 있다.
