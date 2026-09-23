# Phase 6 세부 작업계획서 - Build/Edit 기능 분리

작성일: 2026-08-21

상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`

호환성 보조 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_v2.md`

기준 결과보고서: `docs/refactoring/phase5_detailed_work_result.md`

대상 범위: Phase 6. Build와 Edit 기능 분리

## 0. 별도 대화창 실행 지시문

다음 대화창에서 Phase 6을 바로 실행할 때는 아래 문장을 사용한다.

```text
docs/refactoring/phase6_detailed_work_plan.md를 기준으로 Phase 6 작업을 실행한다.
Phase 5 결과 평가서를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며,
먼저 P6-0과 P6-1 기준선 inventory를 작성한 뒤 Build/Edit 기능 책임을 작게 분리한다.
AtomsTemplate에 남아 있는 Build/Edit menu 진입, PeriodicTableUI, BravaisLatticeUI,
AtomEditorUI, BondUI, CellInfoUI, atom 생성, Bravais lattice 적용, atom/bond/cell 편집 흐름을
ui/build, ui/edit, build/application, build/domain, build/infrastructure,
edit/application, edit/domain, edit/infrastructure 경계로 나눈다.
main.cpp bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름,
web/vscode File menu 표시/숨김, progress popup, MemFS 파일 전달, window.vscodeApi exportFile
postMessage 우선 동작, browser download fallback, /api/integrate-xsf 계약은 변경하지 않는다.
File 기능의 Phase 5 전환기 잔여부는 악화시키지 말고, Phase 6에서 직접 건드린 경우에만
정리하거나 결과 평가서의 "전환기 잔여부 및 후속 Phase 제거 예정 항목"에 현재 라인번호와 함께 갱신한다.
기능 추가가 아니라 책임 분리만 수행하고, 신규/수정 코드에는 한글 Doxygen/계약 보존 주석을 남긴다.
About Phase 정보를 Phase 6 completed로 갱신한 뒤 web/vscode build, Docker /workbench,
VSCode extension package/install, Build/Edit smoke matrix, Phase 1 기준 전체 수동 확인 체크리스트,
phase6_detailed_work_result.md 작성까지 진행한다.
```

## 1. 목적

Phase 6의 목적은 `AtomsTemplate`에 집중되어 있는 Build/Edit 관련 UI와 기능 진입을 메뉴 기능별 경계로 분리하는 것이다.

Phase 6은 사용자-visible 기능 추가 단계가 아니다. 메뉴 label, window title, popup title, atom/bond/cell 편집 의미, Bravais lattice 적용 의미, Viewer/ModelTree 동기화 의미, build/host/export 계약은 Phase 5 기준과 동일해야 한다.

Phase 6 완료 후 기대 상태:

- Build menu의 `Add atoms`, `Bravais Lattice Templates` 실행은 `build/application/BuildActions` 또는 동등한 facade를 통해 이루어진다.
- Edit menu의 `Atoms`, `Bonds`, `Cell` 실행은 `edit/application/EditActions` 또는 동등한 facade를 통해 이루어진다.
- `src/atoms/ui`에 있던 Build/Edit UI 파일 중 `PeriodicTableUI`, `BravaisLatticeUI`는 `src/ui/build` 아래로 이동되어 있다.
- `src/atoms/ui`에 있던 `AtomEditorUI`, `BondUI`, `CellInfoUI`는 `src/ui/edit` 아래로 이동되어 있다.
- Build/Edit application/domain header는 ImGui, VTK, Emscripten, browser/VSCode concrete API를 직접 include하지 않는다.
- 기존 `AtomsTemplate` singleton은 Build/Edit의 legacy scene/editor gateway 또는 compatibility facade로 축소되는 방향을 갖는다.
- `App`은 Build/Edit menu callback과 개별 Build/Edit window rendering에서 `AtomsTemplate` concrete 호출을 직접 알지 않거나, 남는 경우 결과 평가서에 전환기 잔여부로 명확히 기록된다.
- web/vscode build, Docker `/workbench`, VSCode extension package/install, Phase 1 기준 전체 수동 확인이 완료된다.

## 2. 최신 기준선

Phase 6은 `docs/refactoring/phase5_detailed_work_result.md`의 최종 상태를 기준선으로 삼는다.

Phase 5 완료 상태:

- 평가 결론은 "Phase 5 완료"이다.
- File 기능 책임이 `ui/file`, `file/application`, `file/domain`, `file/infrastructure` 경계로 분리되었다.
- `FileLoader`는 embind/static API, legacy parser thread, main runtime apply callback, rollback state facade로 축소되었다.
- `BUILD_TARGET=web`, `BUILD_TARGET=vscode` WASM build가 완료되었다.
- Docker `/workbench` HTTP smoke가 완료되었다.
- VSIX package 생성과 VS Code extension 설치가 완료되었다.
- 2026-08-21 사용자 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인이 완료되었고 특이사항은 없었다.
- web export 저장 위치 동작은 Chrome profile download 설정 차이이며, 리팩터링 이전 버전과 동일하게 확인되었다.

Phase 6 시작 시 현재 Build/Edit 기준 상태:

- `src/app.cpp:413-437`에서 Build/Edit menu callback이 `AtomsTemplate::Instance().RequestEditorSection()` 및 `RequestBuilderSection()`을 직접 호출한다.
- `src/app.cpp:580-597`에서 개별 Build/Edit window rendering이 `AtomsTemplate::RenderPeriodicTableWindow()`, `RenderCrystalTemplatesWindow()`, `RenderCreatedAtomsWindow()`, `RenderBondsManagementWindow()`, `RenderCellInformationWindow()`를 직접 호출한다.
- `src/atoms/atoms_template.h:54-58`은 Build/Edit UI class를 `atoms::ui` namespace로 forward declare한다.
- `src/atoms/atoms_template.h:576-580`은 menu section request API를 `AtomsTemplate` public API로 노출한다.
- `src/atoms/atoms_template.h:605-621`은 Build/Edit 단독 window render API를 `AtomsTemplate` public API로 노출한다.
- `src/atoms/atoms_template.h:1656-1661`은 Build/Edit UI object를 `AtomsTemplate`이 직접 소유한다.
- `src/atoms/atoms_template.h:1669-1673`은 Build/Edit UI class를 friend로 열어 둔다.
- `src/atoms/atoms_template.cpp:1455-1462`에서 Build/Edit UI object를 생성한다.
- `src/atoms/atoms_template.cpp:2122-2234`에서 Build/Edit 단독 window title과 render 흐름을 직접 구현한다.
- `src/atoms/atoms_template.cpp:2433-2558`에서 legacy 통합 `Crystal Builder`/`Crystal Editor` window를 직접 렌더링한다.
- `src/atoms/atoms_template.cpp:3032-3149`에는 Bravais lattice 적용과 renderer/domain 동기화가 남아 있다.
- `src/atoms/atoms_template.cpp:3611-3639`에는 atom/cell edit apply 흐름이 남아 있다.
- `CMakeLists.txt:199-208`은 Build/Edit UI 파일을 `webassembly/src/atoms/ui/...` 경로로 나열한다.

라인번호는 2026-08-21 현재 작업 트리 기준이다. Phase 6 실제 착수 시 P6-1 inventory에서 현재 라인번호를 다시 갱신한다.

Phase 5 전환기 잔여부 중 Phase 6에서 주의할 항목:

- `src/file/application/file_actions.cpp`의 `file_loader.h` include와 `FileLoader::Instance()` 호출은 Phase 6의 주 범위가 아니다.
- `FileLoader` parser/apply/transaction gateway 정리는 Phase 6에서 직접 수행하지 않는다.
- 단, Build/Edit 분리 중 `AtomsTemplate`, `ModelTree`, `MeshManager`, `VtkViewer` 연결이 File import/export 적용 경로와 충돌하지 않도록 smoke matrix에 File 회귀 확인을 포함한다.

Phase 6 제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 Phase 4/5 결과 평가서에서 기존 오동작으로 분리되어 있다. Phase 6에서 별도 수정 지시가 없으면 이를 기능 개선으로 고치지 않는다.
- `/settings/window_visibility.ini` legacy key 직접 수동 주입 확인은 현재 수동 검증 환경에서 제외하고, inventory와 코드 scan으로 보존 여부를 확인한다.
- Phase 3 참고사항인 `VTK-Workbench.js` preload warning과 Brillouin Zone Plot 반복 `[info]` 로그는 Phase 6 blocker가 아니다.

## 3. Phase 6 보호 계약

### 3.1 bootstrap/export/embind 계약

Phase 6은 아래 항목을 변경하지 않는다.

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

### 3.2 web/vscode host와 File 계약

Phase 6은 Build/Edit 분리 단계이므로 File 기능 계약은 변경하지 않는다.

- web build에서는 File menu에 `Open Structure File`이 표시된다.
- vscode build에서는 File menu의 browser `Open Structure File` 항목이 숨겨진다.
- `Export XSF`, `Export CIF`, `Export MOL` label과 submenu 구조를 유지한다.
- progress popup title/text와 show/hide 의미를 유지한다.
- MemFS root 파일 생성, `handleStructureFile(fileName)`, `handleXSFGridFile(fileName)`, `loadChgcarFile(fileName)`, `writeChunk`, `closeFile`, `processFileInBackground`, `loadArrayBuffer` 의미를 유지한다.
- VSCode/WebView export는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 우선 사용한다.
- 일반 browser에서는 Blob download fallback을 유지한다.
- `/api/integrate-xsf` POST, `Content-Type: text/plain; charset=utf-8`, `X-File-Name` header 계약을 유지한다.

### 3.3 Build menu/UI 계약

보존할 menu label:

- `Build`
- `Add atoms`
- `Bravais Lattice Templates`

보존할 window title:

- `Periodic Table`
- `Crystal Templates`
- legacy 통합 window `Crystal Builder`

보존할 동작:

- `Add atoms` menu는 Periodic Table window 또는 해당 builder section을 연다.
- `Bravais Lattice Templates` menu는 Crystal Templates window 또는 해당 builder section을 연다.
- Periodic Table의 element filter, element selection, coordinate mode, atom creation form, atom 생성 결과를 보존한다.
- Bravais lattice의 결정계 filter, 14개 lattice parameter preset, overlap warning popup, preserve existing atoms 흐름을 보존한다.
- Bravais lattice type enum 순서와 parameter 배열 index 대응을 변경하지 않는다.
- layout preset과 reset layout이 Build window 위치와 크기를 기존처럼 적용한다.
- window visibility key와 focus target 의미를 변경하지 않는다.

### 3.4 Edit menu/UI 계약

보존할 menu label:

- `Edit`
- `Atoms`
- `Bonds`
- `Cell`

보존할 window title:

- `Created Atoms`
- `Bonds Management`
- `Cell Information`
- legacy 통합 window `Crystal Editor`

보존할 동작:

- `Atoms` menu는 Created Atoms window 또는 editor section을 연다.
- `Bonds` menu는 Bonds Management window 또는 editor section을 연다.
- `Cell` menu는 Cell Information window 또는 editor section을 연다.
- Created Atoms table, selection, coordinate edit, radius/symbol edit, bulk action, apply timing을 보존한다.
- Bonds Management의 create/update/delete, style, distance parameter, visibility 조작을 보존한다.
- Cell Information의 3x3 cell matrix 표시/편집, edit mode 종료 시 apply, inverse matrix/renderer refresh 의미를 보존한다.
- atom/bond/cell 변경 후 Viewer, selection visual, bond renderer, unit cell actor, ModelTree 표시 상태 동기화 의미를 보존한다.

### 3.5 Measurement/Data/Utilities 경계 보존

Phase 6은 Build/Edit 분리 단계이다. 아래 항목은 직접 분리하지 않는다.

- Measurement mode, picking workflow, overlay actor
- ChargeDensityUI, Slice Viewer, Magnetization Arrow Viewer
- Brillouin Zone Plot의 domain/infrastructure/UI 추가 분리
- VtkViewer, Toolbar, ModelTree, MeshDetail, MeshGroupDetail UI 분리

단, `AtomsTemplate`의 Build/Edit UI 이동 중 Brillouin Zone Plot이나 Charge Density UI include/namespace가 같이 깨지지 않도록 CMake와 include scan에 포함한다.

### 3.6 주석과 문서 계약

- 신규/수정 C++ header와 주요 class/function에는 한글 Doxygen 주석을 추가한다.
- 기존 코드 변경 지점에는 "Phase 6 책임 분리" 또는 "계약 보존" 의도를 짧게 남긴다.
- `docs/doxygen_comment_guide.md` 기준을 따른다.
- 결과 평가서의 "4. 코드 변경 평가"에는 Phase 6에서 새로 남긴 전환기 잔여부와 후속 Phase 제거 예정 항목을 현재 라인번호와 함께 기록한다.
- Phase 5에서 이미 기록한 File 전환기 잔여부는 악화 여부를 확인하고, Phase 6에서 건드리지 않았다면 "변경 없음"으로 기록한다.

## 4. 포함 범위

### 4.1 코드 포함 범위

Phase 6에서 수정할 수 있는 기존 파일:

- `src/app.cpp`
- `src/app.h`
- `src/ui/menu/main_menu_bar.h`
- `src/ui/menu/main_menu_bar.cpp`
- `src/atoms/atoms_template.h`
- `src/atoms/atoms_template.cpp`
- `src/atoms/ui/periodic_table_ui.h`
- `src/atoms/ui/periodic_table_ui.cpp`
- `src/atoms/ui/bravais_lattice_ui.h`
- `src/atoms/ui/bravais_lattice_ui.cpp`
- `src/atoms/ui/atom_editor_ui.h`
- `src/atoms/ui/atom_editor_ui.cpp`
- `src/atoms/ui/bond_ui.h`
- `src/atoms/ui/bond_ui.cpp`
- `src/atoms/ui/cell_info_ui.h`
- `src/atoms/ui/cell_info_ui.cpp`
- `src/atoms/ui/ui_color_utils.h`
- `CMakeLists.txt`
- `src/ui/dialogs/about_dialog.cpp`

주의:

- `src/main.cpp`, `src/bind_function.cpp`, `src/platform/vscode_webview_bridge.*`, CMake export option block은 수정하지 않는 것을 기본으로 한다.
- `src/file_loader.*`, `src/file/application/*`, `src/file/infrastructure/*`는 Phase 6 주 범위가 아니다. File 계약 scan 또는 결과 평가서 갱신 외 코드 변경은 피한다.
- `src/atoms/ui/bz_plot_ui.*`, `src/atoms/ui/charge_density_ui.*`는 Build/Edit UI 이동 중 include 경로 영향이 있을 때만 최소 수정한다. 본격 분리는 Phase 7 이후 범위이다.
- atom/bond/cell domain algorithm 자체를 재작성하지 않는다. 먼저 action/service/gateway 경계와 UI 파일 위치를 정리한다.

Phase 6에서 추가할 수 있는 후보 파일:

```text
src/build/domain/build_section.h
src/build/domain/build_result.h
src/build/domain/bravais_lattice_command.h

src/build/application/build_actions.h
src/build/application/build_actions.cpp
src/build/application/build_service.h
src/build/application/build_service.cpp
src/build/application/build_window_controller.h
src/build/application/build_window_controller.cpp
src/build/application/build_atoms_gateway.h

src/build/infrastructure/legacy_atoms_template_build_gateway.h
src/build/infrastructure/legacy_atoms_template_build_gateway.cpp

src/edit/domain/edit_section.h
src/edit/domain/edit_result.h
src/edit/domain/atom_edit_command.h
src/edit/domain/bond_edit_command.h
src/edit/domain/cell_edit_command.h

src/edit/application/edit_actions.h
src/edit/application/edit_actions.cpp
src/edit/application/atom_edit_service.h
src/edit/application/atom_edit_service.cpp
src/edit/application/bond_edit_service.h
src/edit/application/bond_edit_service.cpp
src/edit/application/cell_edit_service.h
src/edit/application/cell_edit_service.cpp
src/edit/application/edit_window_controller.h
src/edit/application/edit_window_controller.cpp
src/edit/application/edit_atoms_gateway.h

src/edit/infrastructure/legacy_atoms_template_edit_gateway.h
src/edit/infrastructure/legacy_atoms_template_edit_gateway.cpp

src/ui/build/periodic_table_ui.h
src/ui/build/periodic_table_ui.cpp
src/ui/build/bravais_lattice_ui.h
src/ui/build/bravais_lattice_ui.cpp
src/ui/build/build_windows.h
src/ui/build/build_windows.cpp

src/ui/edit/atom_editor_ui.h
src/ui/edit/atom_editor_ui.cpp
src/ui/edit/bond_ui.h
src/ui/edit/bond_ui.cpp
src/ui/edit/cell_info_ui.h
src/ui/edit/cell_info_ui.cpp
src/ui/edit/edit_windows.h
src/ui/edit/edit_windows.cpp
```

실제 파일명은 P6-1 inventory 후 기존 구조와 충돌하지 않도록 조정할 수 있다. 단, 새 `.cpp/.h` 파일을 추가하면 `CMakeLists.txt`의 `add_executable()` source list에는 `webassembly/src/...` prefix로 누락 없이 추가한다.

### 4.2 문서 포함 범위

Phase 6 실행 중 생성할 산출물:

```text
docs/refactoring/phase6/
  README.md
  inventories/
    build_edit_responsibility_before_phase6.md
    build_edit_menu_wiring_before_phase6.md
    atoms_template_build_edit_before_phase6.md
    atoms_ui_file_inventory_before_phase6.md
    build_edit_window_contract_before_phase6.md
    build_edit_domain_gateway_before_phase6.md
    cmake_source_list_before_phase6.txt
    build_edit_responsibility_after_phase6.md
    build_edit_menu_wiring_after_phase6.md
    atoms_template_build_edit_after_phase6.md
    atoms_ui_file_inventory_after_phase6.md
    build_edit_window_contract_after_phase6.md
    build_edit_domain_gateway_after_phase6.md
    cmake_source_list_after_phase6.txt
  logs/
    static_scan_before_phase6.log
    static_scan_after_phase6.log
    build_edit_boundary_scan_before_phase6.log
    build_edit_boundary_scan_after_phase6.log
    build_edit_contract_scan_before_phase6.log
    build_edit_contract_scan_after_phase6.log
    file_contract_regression_scan_after_phase6.log
    dependency_boundary_scan_after_phase6.log
    git_diff_check_phase6.log
    build_web_phase6.log
    build_vscode_phase6.log
    docker_workbench_phase6.log
    vscode_extension_package_phase6.log
    about_strings_web_phase6.log
    about_strings_vscode_phase6.log
    embind_public_api_phase6.log
    export_host_bridge_strings_phase6.log
  smoke_tests/
    build_edit_smoke_matrix_phase6.md
    manual_checklist_phase6.md

docs/refactoring/phase6_detailed_work_result.md
```

## 5. 제외 범위

Phase 6에서는 아래 작업을 하지 않는다.

- `main.cpp` bootstrap 순서를 바꾸지 않는다.
- CMake export/link option 값을 바꾸지 않는다.
- embind public 함수 이름을 변경하지 않는다.
- `createViewer`, `callMain`, `_onBrowserResize` 계약을 변경하지 않는다.
- File import/export host 계약을 변경하지 않는다.
- 새로운 atom 생성 기능, Bravais lattice type, bond type, cell edit mode를 추가하지 않는다.
- menu label, popup title, window title, button label을 변경하지 않는다.
- `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록 기존 오동작을 기능 개선으로 고치지 않는다.
- Measurement, Data, Utilities, Viewer, Mesh, ModelTree, Toolbar 분리는 수행하지 않는다.
- Phase 5 File 전환기 잔여부를 Phase 6 범위로 확대해 대규모 cleanup하지 않는다.

## 6. 작업 원칙

- 기존 사용자 변경을 되돌리지 않는다.
- 먼저 inventory를 작성하고, 그 다음 코드 이동을 수행한다.
- `AtomsTemplate`를 한 번에 제거하려 하지 않는다. Measurement/Data/Utilities/File import apply 경로가 아직 공유하므로 compatibility facade는 Phase 6 동안 유지한다.
- Build/Edit menu action, Build/Edit window renderer, Build/Edit UI file 이동, atom/bond/cell service extraction을 작은 단계로 나눈다.
- `src/build/application`과 `src/edit/application`은 ImGui를 include하지 않는다.
- `src/build/domain`과 `src/edit/domain`은 ImGui, VTK, Emscripten, singleton을 include하지 않는다.
- 기존 UI class가 `AtomsTemplate* parent`와 friend 접근에 의존하는 부분은 가능한 한 gateway/service로 옮기되, 한 번에 제거하기 위험하면 결과 평가서에 전환기 잔여부로 남긴다.
- `src/ui/build`와 `src/ui/edit`은 ImGui를 알고 application action/service를 호출한다.
- legacy singleton 호출은 `build/infrastructure`와 `edit/infrastructure` adapter에 모은다.
- 기능 동작을 바꾸는 cleanup이나 UX 개선은 Phase 6 범위 밖으로 문서화만 한다.
- 신규/수정 파일에는 한글 Doxygen 주석과 계약 보존 주석을 남긴다.

## 7. 세부 작업 패키지

### P6-0. 기준선 준비 및 보호 규칙 확인

작업:

- `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`의 Phase 6, 7.4 Edit 기능, 7.5 Build 기능, 11.6 수동 확인, 12 완료 정의를 확인한다.
- `docs/refactoring/phase5_detailed_work_result.md`의 Phase 5 완료, 수동 확인 완료, Phase 6 진입 조건, 전환기 잔여부를 확인한다.
- `git status --short`로 기존 변경과 untracked 파일을 확인한다.
- 기존 사용자 변경은 되돌리지 않는다는 원칙을 작업 기록에 남긴다.
- `docs/doxygen_comment_guide.md` 기준을 확인한다.

완료 기준:

- Phase 6 기준선이 Phase 5 결과 평가서임을 명시한다.
- Phase 5에서 보존된 host/export/embind/menu/font/resize/File 계약을 Phase 6 보호 계약으로 재확인한다.

### P6-1. Phase 6 시작 기준선 inventory 작성

작업:

- `docs/refactoring/phase6/README.md`와 하위 디렉터리를 만든다.
- Build/Edit responsibility before inventory를 작성한다.
- App menu Build/Edit wiring before inventory를 작성한다.
- AtomsTemplate Build/Edit before inventory를 작성한다.
- `src/atoms/ui` Build/Edit UI file before inventory를 작성한다.
- Build/Edit window title/focus/layout contract before inventory를 작성한다.
- Build/Edit domain/gateway 후보 before inventory를 작성한다.
- CMake source list before snapshot을 저장한다.
- Phase 5 File 전환기 잔여부가 Phase 6 시작 기준에서 변하지 않았는지 문서화한다.

권장 명령:

```powershell
rg -n "RequestBuilderSection|RequestEditorSection|RenderPeriodicTableWindow|RenderCrystalTemplatesWindow|RenderCreatedAtomsWindow|RenderBondsManagementWindow|RenderCellInformationWindow|AtomsTemplate::Instance" src/app.cpp src/ui/menu src/atoms > docs/refactoring/phase6/logs/build_edit_contract_scan_before_phase6.log
rg -n "PeriodicTableUI|BravaisLatticeUI|AtomEditorUI|BondUI|CellInfoUI|atoms/ui|ui/build|ui/edit|friend class atoms::ui" src CMakeLists.txt > docs/refactoring/phase6/logs/build_edit_boundary_scan_before_phase6.log
rg -n "webassembly/src/(atoms/ui|ui/build|ui/edit|build|edit|atoms/atoms_template)" CMakeLists.txt > docs/refactoring/phase6/inventories/cmake_source_list_before_phase6.txt
```

완료 기준:

- 현재 라인번호 기준으로 Build/Edit 잔여 책임이 기록되어 있다.
- Phase 6에서 건드리지 않을 File/Measurement/Data/Utilities 경계가 명확히 표시되어 있다.

### P6-2. Build/Edit action과 section domain type 설계

작업:

- `build/domain/build_section.h`에 `BuildSection` enum을 정의한다.
- `edit/domain/edit_section.h`에 `EditSection` enum을 정의한다.
- 필요하면 `BuildResult`, `EditResult` 같은 작은 결과 type을 추가한다.
- `AtomsTemplate::BuilderSectionRequest`, `EditorSectionRequest`와 1:1 mapping되는 adapter helper를 둔다.
- domain type은 ImGui, VTK, AtomsTemplate를 include하지 않는다.

완료 기준:

- Build/Edit menu 요청을 feature domain 값으로 표현할 수 있다.
- 기존 enum 순서와 의미는 보존된다.

### P6-3. BuildActions와 EditActions facade 도입

작업:

- `src/build/application/build_actions.*`를 추가한다.
- `src/edit/application/edit_actions.*`를 추가한다.
- `BuildActions`는 `OpenAddAtoms()`, `OpenBravaisLatticeTemplates()` 또는 동등한 command를 제공한다.
- `EditActions`는 `OpenAtoms()`, `OpenBonds()`, `OpenCell()` 또는 동등한 command를 제공한다.
- action은 window visibility, focus request, section request를 한 곳에서 조정한다.
- 초기 구현은 legacy gateway를 통해 `AtomsTemplate`에 위임해도 된다.

완료 기준:

- `App`의 Build/Edit menu callback이 직접 `AtomsTemplate::RequestBuilderSection()`/`RequestEditorSection()`을 호출하지 않는다.
- menu label과 focus 동작은 Phase 5와 동일하다.

### P6-4. Build/Edit legacy gateway 도입

작업:

- `build/application/build_atoms_gateway.h`에 Build가 필요한 legacy port를 정의한다.
- `edit/application/edit_atoms_gateway.h`에 Edit가 필요한 legacy port를 정의한다.
- `build/infrastructure/legacy_atoms_template_build_gateway.*`에서 `AtomsTemplate` 호출을 감싼다.
- `edit/infrastructure/legacy_atoms_template_edit_gateway.*`에서 `AtomsTemplate` 호출을 감싼다.
- gateway는 section request, window render 위임, atom creation, Bravais lattice apply, atom/bond/cell apply 중 실제 Phase 6에서 옮긴 범위만 작게 감싼다.

완료 기준:

- application facade가 `AtomsTemplate::Instance()`를 직접 호출하지 않거나, 직접 호출이 남으면 결과 평가서의 전환기 잔여부로 기록된다.
- `AtomsTemplate` concrete include가 `build/infrastructure`, `edit/infrastructure`, 또는 명시된 composition root에 제한된다.

### P6-5. App menu Build/Edit wiring 재연결

작업:

- `src/app.cpp`의 `actions.openEditAtoms`, `openEditBonds`, `openEditCell`, `openBuildAddAtoms`, `openBuildBravais` callback을 `BuildActions`/`EditActions` 호출로 바꾼다.
- `src/ui/menu/main_menu_bar.*`의 label, menu order, callback field name은 가능하면 유지한다.
- `MainMenuBarActions`가 feature action object를 직접 받을지, 기존 callback field를 유지할지 결정한다.
- 후자의 경우 App에서 callback을 채우되 내부 구현은 feature action facade로 위임한다.

완료 기준:

- `src/ui/menu`는 Build/Edit concrete singleton을 알지 않는다.
- `src/app.cpp`의 Build/Edit menu callback에서 direct `AtomsTemplate::Instance().Request...` 호출이 제거되어 있다.

### P6-6. Build UI 파일을 `src/ui/build`로 이동

작업:

- `PeriodicTableUI` 파일을 `src/ui/build/periodic_table_ui.*`로 이동한다.
- `BravaisLatticeUI` 파일을 `src/ui/build/bravais_lattice_ui.*`로 이동한다.
- include path와 CMake source list를 갱신한다.
- namespace는 `ui::build`로 바꾸는 것을 목표로 하되, 변경량이 과도하면 파일 위치 이동을 먼저 수행하고 namespace 전환은 전환기 잔여부로 기록한다.
- `ui_color_utils.h`가 Build/Edit 양쪽에서 필요하면 `src/ui/common` 또는 `src/ui/widgets`로 이동할지 inventory 후 결정한다. 단순 경로 보정만 필요한 경우 Phase 6에서는 최소 변경한다.

완료 기준:

- Build UI 파일이 `src/ui/build` 아래에 있다.
- `CMakeLists.txt`가 `webassembly/src/ui/build/...` 경로를 사용한다.
- Build UI rendering은 기존 window title, popup title, button label, layout size를 유지한다.

### P6-7. Edit UI 파일을 `src/ui/edit`로 이동

작업:

- `AtomEditorUI` 파일을 `src/ui/edit/atom_editor_ui.*`로 이동한다.
- `BondUI` 파일을 `src/ui/edit/bond_ui.*`로 이동한다.
- `CellInfoUI` 파일을 `src/ui/edit/cell_info_ui.*`로 이동한다.
- include path와 CMake source list를 갱신한다.
- namespace는 `ui::edit`로 바꾸는 것을 목표로 하되, 변경량이 과도하면 파일 위치 이동을 먼저 수행하고 namespace 전환은 전환기 잔여부로 기록한다.

완료 기준:

- Edit UI 파일이 `src/ui/edit` 아래에 있다.
- `CMakeLists.txt`가 `webassembly/src/ui/edit/...` 경로를 사용한다.
- Edit UI rendering은 기존 window title, button label, table id, edit/apply timing을 유지한다.

### P6-8. Build window renderer facade 분리

작업:

- `src/ui/build/build_windows.*` 또는 동등한 renderer를 추가한다.
- `Periodic Table`, `Crystal Templates`, legacy `Crystal Builder` window title과 size/layout 적용을 UI build 경계로 옮긴다.
- `AtomsTemplate::RenderPeriodicTableWindow()`, `RenderCrystalTemplatesWindow()`, `Render()`의 Build 부분은 compatibility wrapper로 남기거나 `BuildWindows`에 위임한다.
- `App::renderImGuiWindows()`에서 Build window rendering이 `BuildActions`/`BuildWindowController` 또는 `ui::build::BuildWindows`를 통하도록 바꾼다.

완료 기준:

- Build window의 ImGui `Begin/End` 렌더링 코드가 `src/ui/build` 아래에 있다.
- `App`의 Build window rendering에서 direct `AtomsTemplate` 호출이 제거되거나, 남는 이유가 전환기 잔여부로 기록된다.

### P6-9. Edit window renderer facade 분리

작업:

- `src/ui/edit/edit_windows.*` 또는 동등한 renderer를 추가한다.
- `Created Atoms`, `Bonds Management`, `Cell Information`, legacy `Crystal Editor` window title과 size/layout 적용을 UI edit 경계로 옮긴다.
- `AtomsTemplate::RenderCreatedAtomsWindow()`, `RenderBondsManagementWindow()`, `RenderCellInformationWindow()`, `Render()`의 Edit 부분은 compatibility wrapper로 남기거나 `EditWindows`에 위임한다.
- `App::renderImGuiWindows()`에서 Edit window rendering이 `EditActions`/`EditWindowController` 또는 `ui::edit::EditWindows`를 통하도록 바꾼다.

완료 기준:

- Edit window의 ImGui `Begin/End` 렌더링 코드가 `src/ui/edit` 아래에 있다.
- `App`의 Edit window rendering에서 direct `AtomsTemplate` 호출이 제거되거나, 남는 이유가 전환기 잔여부로 기록된다.

### P6-10. Build service 경계 분리

작업:

- Periodic Table의 atom 생성 요청을 `BuildService` 또는 `BuildAtomsGateway` 호출로 감싼다.
- Bravais lattice 적용 요청을 `BuildService` 또는 `BuildAtomsGateway` 호출로 감싼다.
- Bravais overlap warning 판단이 UI-local state인지, application/gateway가 수행할 검증인지 구분한다.
- `AtomsTemplate::createAtomSphere()`와 `setBravaisLattice()`를 즉시 제거하지 말고, compatibility wrapper 또는 gateway 대상 API로 남긴다.

완료 기준:

- Build UI가 직접 `AtomsTemplate` private method를 호출하는 지점이 감소한다.
- 남은 `AtomsTemplate* parent` 또는 friend class 의존은 결과 평가서에 라인번호와 함께 기록된다.

### P6-11. Edit service 경계 분리

작업:

- Created Atoms 편집 apply를 `AtomEditService` 또는 `EditAtomsGateway` 호출로 감싼다.
- Bond create/update/delete/style/distance parameter 조작을 `BondEditService` 또는 `EditAtomsGateway` 호출로 감싼다.
- Cell matrix edit apply를 `CellEditService` 또는 `EditAtomsGateway` 호출로 감싼다.
- `AtomsTemplate::applyAtomChanges()`, `applyCellChanges()`, `createBond()`, `createBondsForAtoms()`를 즉시 제거하지 말고, compatibility wrapper 또는 gateway 대상 API로 남긴다.

완료 기준:

- Edit UI가 직접 `AtomsTemplate` private method를 호출하는 지점이 감소한다.
- 남은 `AtomsTemplate* parent` 또는 friend class 의존은 결과 평가서에 라인번호와 함께 기록된다.

### P6-12. AtomsTemplate Build/Edit facade 축소와 전환기 잔여부 정리

작업:

- `AtomsTemplate`에 남은 Build/Edit UI 소유권, render wrapper, section request, friend class를 점검한다.
- 제거 가능한 direct UI ownership은 Build/Edit UI/window controller로 이동한다.
- 제거하기 위험한 항목은 "전환기 잔여부 및 후속 Phase 제거 예정 항목"으로 결과 평가서에 기록한다.
- Measurement/Data/Utilities가 쓰는 `AtomsTemplate` API는 건드리지 않는다.

완료 기준:

- `AtomsTemplate`의 Build/Edit 책임이 Phase 5 기준보다 줄어든다.
- 남은 책임은 line number, 남은 이유, 후속 Phase 정리 방향과 함께 문서화되어 있다.

### P6-13. CMake source list 갱신 및 주석 점검

작업:

- 새 `.cpp/.h` 파일을 `CMakeLists.txt` source list에 추가한다.
- 이동한 UI 파일 경로를 `webassembly/src/ui/build/...`, `webassembly/src/ui/edit/...`로 갱신한다.
- 삭제 또는 이동된 `webassembly/src/atoms/ui/...` Build/Edit entry가 남아 있지 않은지 확인한다.
- Phase 3/4/5에서 보호한 link/export option block은 변경하지 않는다.
- 신규/수정 파일의 한글 Doxygen 주석과 계약 보존 주석을 점검한다.

완료 기준:

- CMake source list에 새 파일 누락과 이전 경로 잔여가 없다.
- export option, compile definition, build target branch 의미가 Phase 5와 동일하다.

### P6-14. after inventory 및 정적 scan

작업:

- Build/Edit responsibility after inventory를 작성한다.
- Build/Edit menu wiring after inventory를 작성한다.
- AtomsTemplate Build/Edit after inventory를 작성한다.
- Build/Edit UI file after inventory를 작성한다.
- Build/Edit window contract after inventory를 작성한다.
- Build/Edit domain/gateway after inventory를 작성한다.
- CMake source list after snapshot을 저장한다.
- `git diff --check`를 실행하고 로그를 저장한다.

권장 명령:

```powershell
rg -n "RequestBuilderSection|RequestEditorSection|RenderPeriodicTableWindow|RenderCrystalTemplatesWindow|RenderCreatedAtomsWindow|RenderBondsManagementWindow|RenderCellInformationWindow|AtomsTemplate::Instance" src/app.cpp src/ui/menu src/build src/edit src/ui/build src/ui/edit src/atoms > docs/refactoring/phase6/logs/build_edit_contract_scan_after_phase6.log
rg -n "PeriodicTableUI|BravaisLatticeUI|AtomEditorUI|BondUI|CellInfoUI|atoms/ui|ui/build|ui/edit|friend class" src CMakeLists.txt > docs/refactoring/phase6/logs/build_edit_boundary_scan_after_phase6.log
rg -n "#include <imgui.h>|ImGui::" src/build src/edit > docs/refactoring/phase6/logs/static_scan_after_phase6.log
rg -n "createViewer|callMain|onBrowserResize|_onBrowserResize|EMSCRIPTEN_KEEPALIVE|emscripten::function" CMakeLists.txt src/main.cpp src/platform src/bind_function.cpp > docs/refactoring/phase6/logs/dependency_boundary_scan_after_phase6.log
rg -n "handleStructureFile|handleXSFGridFile|loadArrayBuffer|writeChunk|download_text_file|exportFile|post_xsf_to_api|/api/integrate-xsf" src app types > docs/refactoring/phase6/logs/file_contract_regression_scan_after_phase6.log
rg -n "webassembly/src/(atoms/ui|ui/build|ui/edit|build|edit|atoms/atoms_template)" CMakeLists.txt > docs/refactoring/phase6/inventories/cmake_source_list_after_phase6.txt
git diff --check > docs/refactoring/phase6/logs/git_diff_check_phase6.log 2>&1
```

완료 기준:

- `src/build/application`, `src/build/domain`, `src/edit/application`, `src/edit/domain`의 ImGui include가 없다.
- Build/Edit UI 파일 위치가 `src/ui/build`, `src/ui/edit`로 정리되어 있다.
- Phase 5 File/host/export/embind 계약 변경이 없음을 기록한다.

### P6-15. web build 및 Docker smoke

작업:

- `BUILD_TARGET=web` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `createViewer` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 6 About 문자열을 확인한다.
- generated JS 또는 source scan에서 File embind/host callback 문자열을 확인한다.
- Docker image를 빌드하고 `/workbench` HTTP 200을 확인한다.

권장 명령:

```powershell
$env:BUILD_TARGET='web'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase6\logs\build_web_phase6.log 2>&1"
rg -a --no-filename --no-line-number -o "createViewer" build-wasm-output/web/VTK-Workbench.js > docs/refactoring/phase6/logs/export_host_bridge_strings_phase6.log
rg -a --no-filename --no-line-number -o "Phase 6|completed|Build/Edit Feature Separation|Build target" build-wasm-output/web/VTK-Workbench.wasm > docs/refactoring/phase6/logs/about_strings_web_phase6.log
cmd /c "docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy . > docs\refactoring\phase6\logs\docker_workbench_phase6.log 2>&1"
```

Docker `/workbench` 확인은 기존 Phase 5 방식처럼 임의 포트를 사용해 HTTP 200을 확인하고 컨테이너를 중지한다.

완료 기준:

- web build가 성공한다.
- Docker `/workbench`가 HTTP 200을 반환한다.
- About popup이 Phase 6 completed와 Build target web을 표시한다.
- Build/Edit menu와 window smoke가 Phase 5와 동일하다.

### P6-16. vscode build 및 extension smoke

작업:

- `BUILD_TARGET=vscode` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `callMain`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 6 About 문자열을 확인한다.
- VSCode extension `media/`에 vscode 산출물을 복사한다.
- VSIX package를 생성하고 VS Code에 설치한다.

권장 명령:

```powershell
$env:BUILD_TARGET='vscode'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase6\logs\build_vscode_phase6.log 2>&1"
rg -a --no-filename --no-line-number -o "callMain|_onBrowserResize|onBrowserResize|window.vscodeApi|exportFile" build-wasm-output/vscode/VTK-Workbench.js >> docs/refactoring/phase6/logs/export_host_bridge_strings_phase6.log
rg -a --no-filename --no-line-number -o "Phase 6|completed|Build/Edit Feature Separation|Build target" build-wasm-output/vscode/VTK-Workbench.wasm > docs/refactoring/phase6/logs/about_strings_vscode_phase6.log
```

확인:

- extension root는 `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`를 우선 사용한다.
- VSIX package가 생성된다.
- 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4` 또는 현재 package id가 확인된다.
- 기존 `undefined_publisher.crystal-viewer@0.0.1`가 설치 목록에 함께 보이더라도 Phase 6 작업에서는 제거하지 않는다.

완료 기준:

- vscode build가 성공한다.
- `_onBrowserResize`, `callMain`, File menu import 숨김, default Small font 계약이 유지된다.
- VSCode WebView에서 Build/Edit window와 File export 경로가 기존처럼 동작한다.

### P6-17. Build/Edit smoke matrix와 전체 수동 확인

작업:

- `docs/refactoring/phase6/smoke_tests/build_edit_smoke_matrix_phase6.md`를 작성한다.
- 자동/CLI로 확인 가능한 항목과 실제 UI 확인 항목을 분리한다.
- Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영해 `manual_checklist_phase6.md`를 작성한다.
- `About`의 Phase 번호와 build target만 Phase 6 기준으로 갱신한다.
- web `/workbench`에서 8.1~8.10 항목을 확인한다.
- VSCode Extension에서 8.11 항목을 확인한다.
- Phase 6에서는 Build/Edit 메뉴 항목을 특히 상세히 확인한다.
- 수행하지 못한 항목이 있으면 삭제하지 않고 `[ ]`와 `미수행`으로 남긴다.
- 특이사항이 없으면 결과 기록란에 `발견 이슈: 없음`, `Phase 6 회귀 판정: 없음`으로 기록한다.

필수 Build/Edit matrix 항목:

| Case | 기대 결과 |
| --- | --- |
| Build menu `Add atoms` | Periodic Table window 또는 section이 열리고 focus가 이동한다. |
| Periodic Table atom add | 선택한 원소와 좌표로 atom이 Viewer에 추가된다. |
| Periodic Table atom select/delete | 생성/선택/삭제 흐름이 기존처럼 동작한다. |
| Build menu `Bravais Lattice Templates` | Crystal Templates window 또는 section이 열리고 focus가 이동한다. |
| Bravais lattice apply | lattice parameter 적용 후 unit cell/atom/bond state가 기존처럼 갱신된다. |
| Bravais overlap warning | 기존 atom 유지 흐름에서 overlap warning popup과 선택 동작이 유지된다. |
| Edit menu `Atoms` | Created Atoms window 또는 section이 열리고 focus가 이동한다. |
| Created Atoms edit | atom symbol/radius/position 변경이 Viewer와 domain state에 반영된다. |
| Edit menu `Bonds` | Bonds Management window 또는 section이 열리고 focus가 이동한다. |
| Bonds Management | bond 생성, 갱신, 삭제 또는 visibility/style 조작이 기존처럼 동작한다. |
| Edit menu `Cell` | Cell Information window 또는 section이 열리고 focus가 이동한다. |
| Cell Information edit | cell matrix 변경 또는 표시값 갱신이 기존처럼 동작한다. |
| Window/layout | layout preset, reset layout, window visibility/focus가 기존처럼 동작한다. |
| File regression smoke | 대표 structure import/export가 Phase 5와 동일하게 동작한다. |

완료 기준:

- Build/Edit 기능 변경 범위를 직접 겨냥한 smoke matrix가 작성되어 있다.
- 실패 시 Phase 6 변경 책임인지 기존 오동작인지 분리 기록할 기준이 있다.
- 전체 수동 확인 체크리스트가 결과 평가서에 반영되어 있다.

### P6-18. Phase 6 결과 평가서 작성

작업:

- `docs/refactoring/phase6_detailed_work_result.md`를 작성한다.
- Phase 5 결과 평가서의 양식을 따른다.
- Phase 5 기준선, 제외 항목, 수동 확인 완료/특이사항 상태를 반영한다.
- 변경 파일, 신규 파일, CMake source list, build 결과, Build/Edit smoke matrix, 전체 수동 확인 결과를 기록한다.
- "4. 코드 변경 평가"에는 `전환기 잔여부 및 후속 Phase 제거 예정 항목` 표를 포함하고 현재 라인번호를 기록한다.
- Phase 5 File 전환기 잔여부는 변경 없음/개선/악화 여부를 별도 문장으로 판정한다.

필수 섹션:

1. 요약 평가
2. 주요 산출물 평가
3. 작업 항목별 평가
4. 코드 변경 평가
5. 보호 계약 평가
6. 검증 결과
7. Build/Edit smoke matrix 결과
8. 수동 확인 완료 및 참고 사항
9. Phase 6 이후 전체 기능 수동 확인 체크리스트
10. Phase 7 진입 조건 확인
11. 최종 판정

완료 기준:

- Phase 6 완료 여부와 Phase 7 진입 조건이 명확히 기록된다.
- 수동 확인 체크리스트와 Build/Edit smoke matrix가 결과 평가서에 병합되어 있다.
- 전환기 잔여부가 라인번호와 함께 기록되어 후속 Phase에서 이어받을 수 있다.

## 8. About Phase 갱신 기준

Phase 6 구현 마지막 단계에서 `src/ui/dialogs/about_dialog.cpp`의 Phase 정보를 아래 값으로 갱신한다.

- Phase: `Phase 6`
- Title: `Build/Edit Feature Separation`
- Status: `completed`
- Updated: 실제 완료일
- Summary: `Build and Edit menu actions, panels, and atom editing responsibilities separated`
- Build target: `platform::BuildProfileName()` 결과 유지

web/vscode WASM 산출물에서 아래 문자열을 확인한다.

```text
Phase 6
completed
Build/Edit Feature Separation
Build target
Build and Edit menu actions, panels, and atom editing responsibilities separated
```

## 9. build와 검증 gate

필수 자동/CLI 검증:

- `git diff --check`
- `BUILD_TARGET=web` WASM build
- web artifact `createViewer` 문자열 확인
- web wasm Phase 6 About 문자열 확인
- web generated JS 또는 source에서 File embind/host callback 문자열 확인
- Docker `/workbench` HTTP 200
- `BUILD_TARGET=vscode` WASM build
- vscode artifact `callMain`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열 확인
- vscode wasm Phase 6 About 문자열 확인
- VSIX package 생성 및 VS Code 설치
- CMake source list 누락 없음
- `bind_function.cpp` embind 이름 변경 없음
- `main.cpp` bootstrap 실행 순서 변경 없음
- File menu import 표시/숨김 정책 변경 없음
- `src/build/application`, `src/build/domain`, `src/edit/application`, `src/edit/domain`의 ImGui include 없음
- `src/ui/build`, `src/ui/edit` 파일이 CMake에 반영됨

필수 Build/Edit smoke 확인:

- `Add atoms` menu/window/focus
- Periodic Table 원소 선택, atom 추가, 선택, 삭제
- `Bravais Lattice Templates` menu/window/focus
- Bravais lattice template 생성과 overlap warning 흐름
- `Atoms` menu/window/focus
- Created Atoms 편집 적용
- `Bonds` menu/window/focus
- Bond 생성, 갱신, 삭제 또는 visibility 조작
- `Cell` menu/window/focus
- Cell parameter 변경 또는 표시값 갱신
- layout preset, reset layout, window visibility/focus

필수 회귀 smoke 확인:

- File import/export 대표 경로
- Measurement mode 진입/해제 최소 smoke
- Data menu window open 최소 smoke
- Utilities Brillouin Zone window open 최소 smoke
- Settings style/font/localStorage 최소 smoke
- VSCode resize/export/File menu 숨김 smoke

필수 수동 확인:

- web `/workbench`에서 Phase 1 기준 8.1~8.10 항목 확인
- VSCode Extension에서 Phase 1 기준 8.11 항목 확인
- 수동 확인 결과 기록란 작성

## 10. 완료 정의

Phase 6은 다음 조건을 모두 만족해야 완료로 판정한다.

- Phase 6 기준선 inventory가 `docs/refactoring/phase6/inventories/`에 작성되어 있다.
- Build/Edit responsibility before/after가 문서화되어 있다.
- Build/Edit menu callback이 feature action facade를 통해 기능을 호출한다.
- Build/Edit UI 파일이 `src/ui/build`, `src/ui/edit` 아래로 이동되어 있다.
- `CMakeLists.txt`가 이동/추가 파일을 `webassembly/src/...` 경로로 반영한다.
- `src/build/application`, `src/build/domain`, `src/edit/application`, `src/edit/domain`은 ImGui/VTK/Emscripten/browser/VSCode concrete API를 직접 include하지 않는다.
- legacy singleton 호출은 `build/infrastructure`, `edit/infrastructure`, 또는 명시된 compatibility facade에 제한되어 있다.
- `AtomsTemplate`의 Build/Edit 직접 UI ownership 또는 friend 의존이 줄어들었거나, 남은 이유가 결과 평가서에 라인번호와 함께 기록되어 있다.
- `Add atoms`, `Bravais Lattice Templates`, `Atoms`, `Bonds`, `Cell` menu label과 동작이 Phase 5와 동일하다.
- `Periodic Table`, `Crystal Templates`, `Created Atoms`, `Bonds Management`, `Cell Information`, `Crystal Builder`, `Crystal Editor` window title이 유지된다.
- atom 생성, Bravais lattice 적용, atom/bond/cell 편집 apply 동작이 Phase 5와 동일하다.
- `main.cpp` bootstrap 실행 순서와 CMake export 계약이 Phase 5와 동일하다.
- embind public API 이름과 인자 의미가 변경되지 않았다.
- File import/export host 계약이 변경되지 않았다.
- web build의 import menu 표시와 Large font default가 유지된다.
- vscode build의 import menu 숨김, Small font default, resize callback이 유지된다.
- About popup에 Phase 6 completed 정보가 반영되어 있다.
- `BUILD_TARGET=web` build와 Docker `/workbench` smoke가 성공한다.
- `BUILD_TARGET=vscode` build와 VSIX package/install이 성공한다.
- Build/Edit smoke matrix가 작성되어 있다.
- Phase 1 기준 전체 기능 수동 확인 체크리스트가 Phase 6 결과서에 반영되어 있다.
- 실제 web/vscode UI 수동 확인이 완료되고 특이사항이 없거나, 발견 이슈가 기존 오동작/신규 회귀/미수행으로 분리 기록되어 있다.
- `phase6_detailed_work_result.md`가 작성되어 있다.

## 11. Phase 6 이후 전체 기능 수동 확인 체크리스트 기준

Phase 6 결과 평가서에는 Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영한다. `About`의 Phase 번호와 수행 결과 기록만 Phase 6 기준으로 갱신한다.

제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 기존 오동작이므로 Phase 6 회귀 체크리스트에서 제외한다.
- `/settings/window_visibility.ini` legacy key 호환성은 수동 UI 체크리스트에서는 제외하되, inventory와 Phase 6 변경 범위 밖임을 결과서에 기록한다.

Phase 6에서 추가로 강조할 수동 확인:

- Build menu `Add atoms`와 `Bravais Lattice Templates`
- Periodic Table atom 추가/선택/삭제
- Bravais lattice template 생성과 overlap warning popup
- Edit menu `Atoms`, `Bonds`, `Cell`
- Created Atoms 편집 적용
- Bonds Management 생성/갱신/삭제 또는 visibility 조작
- Cell Information cell matrix 변경 또는 표시값 갱신
- Build/Edit window focus와 layout preset/reset layout
- File import/export 계약 회귀 없음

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

## 12. Phase 7 진입 조건

Phase 7은 Measurement 기능 분리 단계이다. Phase 7 진입 전에는 다음 조건을 확인한다.

- Phase 6 결과 평가서가 작성되어 있다.
- Build/Edit UI 파일이 `src/ui/build`, `src/ui/edit` 아래에 위치한다.
- Build/Edit menu UI가 `AtomsTemplate` 직접 호출 대신 feature actions를 호출한다.
- `AtomsTemplate`에 남은 Build/Edit legacy facade가 after inventory에 명확히 기록되어 있다.
- File import/export host 계약, embind 이름, MemFS path, VSCode export path가 보존되었다.
- web/vscode build, Docker `/workbench`, VSIX package/install이 완료되어 있다.
- 실제 브라우저와 VS Code WebView의 전체 기능 수동 클릭 검증이 완료되었다.
- Build/Edit smoke matrix에서 신규 회귀가 없거나, 발견 이슈가 기존 오동작/Phase 6 신규 회귀/미수행으로 분리 기록되어 있다.
- Phase 7에서 다룰 Measurement feature 분리 범위와 Build/Edit/AtomsTemplate 잔여 경계가 충돌하지 않도록 문서화되어 있다.
