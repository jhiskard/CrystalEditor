# Phase 9 세부 작업계획서 - Utilities 기능 분리

작성일: 2026-08-25

상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`

호환성 보조 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_v2.md`

기준 결과 평가서: `docs/refactoring/phase8_detailed_work_result.md`

전환기 잔여부 추적 문서: `docs/refactoring/transitional_residuals_tracking.md`

대상 범위: Phase 9. Utilities 기능 분리

Phase 번호 참고: 원본 Version 1 계획서의 `Phase 8. Utilities 기능 분리`가 통합 계획서에서는 Phase 9로 조정되었다. 본 문서는 통합 계획서의 Phase 번호를 따른다.

## 0. 별도 대화창 실행 지시문

다음 대화창에서 Phase 9를 바로 실행할 때는 아래 문장을 사용한다.

```text
docs/refactoring/phase9_detailed_work_plan.md를 기준으로 Phase 9 작업을 실행한다.
Phase 8 결과 평가서를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며,
먼저 P9-0과 P9-1 기준선 inventory를 작성한 뒤 Utilities/BZ Plot 기능 책임을 작게 분리한다.

현재 App, MainMenuBar, AtomsTemplate, BZPlotUI, BZPlotController, special_points,
BZPlotLayer, VTKRenderer, Toolbar, Data/Measurement suppression 경로에 남아 있는
Utilities menu 진입, Brillouin Zone Plot window open/focus, BZ path/special point 입력,
BZ 계산/controller, BZ actor 생성/삭제/visibility, BZ mode 진입/종료,
crystal/Data/Measurement visibility suppress/restore, Toolbar BZ camera alignment mode 접근을
utilities/application, utilities/brillouin_zone, utilities/infrastructure, ui/utilities 경계로 나눈다.

main.cpp bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름,
web/vscode File menu 표시/숨김, progress popup, MemFS 파일 전달, window.vscodeApi exportFile
postMessage 우선 동작, browser download fallback, /api/integrate-xsf 계약은 변경하지 않는다.

Phase 5 File, Phase 6 Build/Edit, Phase 7 Measurement, Phase 8 Data 계약과 잔여부를 악화시키지 말고,
Phase 9에서 직접 건드린 잔여부만 정리하거나 docs/refactoring/transitional_residuals_tracking.md와
phase9_detailed_work_result.md의 "전환기 잔여부 및 후속 Phase 제거 예정 항목"에
현재 라인번호와 제거 예정 Phase를 함께 갱신한다. 특히 P8-DATA-06은 Phase 9의 첫 인계 항목으로 삼는다.

기능 추가가 아니라 책임 분리만 수행하고, 신규/수정 코드에는 한글 Doxygen/계약 보존 주석을 남긴다.
About Phase 정보를 Phase 9 completed로 갱신한 뒤 web/vscode build, Docker /workbench,
VSCode extension package/install, Utilities smoke matrix, Phase 1 기준 전체 수동 확인 체크리스트,
phase9_detailed_work_result.md 작성까지 진행한다.
```

## 1. 목적

Phase 9의 목적은 `Utilities > Brillouin Zone` 기능을 App, AtomsTemplate, atoms domain/UI/infrastructure에서 가능한 범위로 분리해 Utilities 기능 경계를 세우는 것이다.

Phase 9는 사용자-visible 기능 추가 단계가 아니다. 메뉴 label, window title, docking/window visibility key, BZ path 입력 의미, special point table 의미, `Show BZ Plot`/`Show Crystal`/`Clear BZ` 동작, BZ actor 생성/삭제/visibility 의미, Data와 Measurement suppress/restore 의미, build/host/export 계약은 Phase 8 기준과 동일해야 한다.

Phase 9 완료 후 기대 상태:

- Utilities menu의 `Brillouin Zone` 실행은 `utilities/application/UtilitiesActions` 또는 동등한 facade를 통한다.
- `App`과 `MainMenuBar`는 `AtomsTemplate::BuilderSectionRequest::BrillouinZone` 또는 BZ concrete API를 직접 알지 않는다.
- `BZPlotUI`의 활성 UI path는 `src/ui/utilities` 또는 동등한 UI 경계에 위치한다.
- BZ path option, special point 조회, BZ mode toggle/clear request는 `utilities/application` service 또는 `utilities/brillouin_zone` service를 통한다.
- `BZPlotController`, `special_points`, `BZPlotLayer`는 `src/utilities/brillouin_zone` 또는 동등한 Utilities 경계로 이동한다.
- BZ mode 진입/종료 시 Data와 Measurement visibility suppress/restore 계약은 application port로 표현된다.
- `Toolbar`의 BZ mode 여부 조회가 `AtomsTemplate::Instance().IsBZPlotMode()` 직접 호출에서 Utilities facade 또는 viewer/application port로 줄어든다.
- `VTKRenderer`의 BZ actor 생성 세부는 Phase 10 Viewer/Mesh 정리 대상일 수 있으므로, 이동이 위험하면 현재 라인번호와 제거 예정 Phase를 기록한다.
- web/vscode build, Docker `/workbench`, VSCode extension package/install, Utilities smoke matrix, Phase 1 기준 전체 수동 확인이 완료된다.

## 2. 최신 기준선

Phase 9는 `docs/refactoring/phase8_detailed_work_result.md`의 최종 상태를 기준선으로 삼는다.

Phase 8 완료 상태:

- 평가 결론은 "Phase 8 완료"이다.
- Data 책임은 `src/data/domain`, `src/data/application`, `src/data/infrastructure`, `src/ui/data` 경계로 작게 분리되었다.
- `BUILD_TARGET=web`, `BUILD_TARGET=vscode` WASM build가 완료되었다.
- Docker `/workbench` HTTP smoke가 완료되었다.
- VSIX package 생성과 VS Code extension 설치가 완료되었다.
- 2026-08-25 사용자 실제 브라우저와 VS Code WebView UI 클릭 기반 Data smoke 및 Phase 1 baseline 수동 확인이 완료되었고 특이사항은 없었다.
- About Phase 정보는 `Phase 8`, `Data Feature Separation`, `completed`, `2026-08-25`로 갱신되어 있다.
- 기존 bootstrap/export/embind/File/Build/Edit/Measurement 계약은 보존되었다.

Phase 9 시작 시 현재 Utilities/BZ 기준 상태:

- `src/ui/menu/main_menu_bar.h:73`은 `openUtilitiesBrillouinZone` callback을 노출한다.
- `src/ui/menu/main_menu_bar.cpp:186-190`은 Utilities menu와 `Brillouin Zone` item label을 직접 렌더링한다.
- `src/ui/menu/main_menu_bar.cpp:275`는 Windows menu의 `Brillouin Zone Plot` window toggle label을 보유한다.
- `src/app.cpp:440-443`은 Utilities menu callback에서 `m_WindowState.brillouinZonePlot`, focus request, `AtomsTemplate::RequestBuilderSection(BrillouinZone)`을 직접 호출한다.
- `src/app.cpp:550-551`은 `AtomsTemplate::RenderBrillouinZonePlotWindow()`를 직접 호출한다.
- `src/atoms/atoms_template.h:551`은 `BuilderSectionRequest::BrillouinZone`을 노출한다.
- `src/atoms/atoms_template.h:613-614`는 Brillouin Zone Plot 단독 window render wrapper를 public surface로 보유한다.
- `src/atoms/atoms_template.h:739-740`은 BZ plot mode 조회 API를 public surface로 보유한다.
- `src/atoms/atoms_template.h:1207`, `:1499-1500`은 Measurement visibility suppression state/helper를 보유한다.
- `src/atoms/atoms_template.h:1274-1282`, `:1329-1342`는 Data visibility suppression snapshot/restore state/helper를 보유한다.
- `src/atoms/atoms_template.h:1587-1605`는 `enterBZPlotMode()`/`exitBZPlotMode()` public-compatible helper를 보유한다.
- `src/atoms/atoms_template.h:1635-1638`, `:1653`은 `BZPlotController`, `BZPlotUI` 소유권과 friend 선언을 보유한다.
- `src/atoms/atoms_template.cpp:1098-1099`는 `BZPlotUI`와 `BZPlotController`를 생성한다.
- `src/atoms/atoms_template.cpp:1423-1424`는 builder section request를 BrillouinZone pending section으로 변환한다.
- `src/atoms/atoms_template.cpp:1797-1810`은 `Brillouin Zone Plot` ImGui window body를 보유한다.
- `src/atoms/atoms_template.cpp:2102-2117`은 builder window 내부의 `Brillouin Zone Plot` collapsed section을 보유한다.
- `src/atoms/atoms_template.cpp:2439-2444`, `:2805`, `:2816`, `:2832`는 BZ mode 진입/종료 시 Data grid/volume suppression을 처리한다.
- `src/atoms/atoms_template.cpp:2785-2833`은 BZ mode enter/exit와 Data/Measurement suppress/restore orchestration을 보유한다.
- `src/atoms/atoms_template.cpp:4068`, `:5096`, `:5108`, `:5126`, `:5153`, `:5177-5181`은 Measurement visibility suppression을 measurement actor 표시 경로에 반영한다.
- `src/atoms/ui/bz_plot_ui.h`와 `.cpp`는 band path, option, special point table, toggle/clear UI state를 보유하고 parent `AtomsTemplate*`에 의존한다.
- `src/atoms/ui/bz_plot_ui.cpp:316-571`에는 현재 활성 path가 아닌 legacy `renderBZplot()` helper가 남아 있으며, `m_parent->m_vtkRenderer` 직접 접근 path도 보존되어 있다.
- `src/atoms/domain/bz_plot.h/.cpp`는 BZ facet 계산과 `BZPlotController`를 함께 보유한다. controller는 `AtomsTemplate*`와 renderer 접근을 전제로 한다.
- `src/atoms/domain/special_points.h`는 lattice type별 special point와 path parser를 보유한다.
- `src/atoms/infrastructure/bz_plot_layer.h/.cpp`는 BZ actor group visibility/lifetime을 보유한다.
- `src/atoms/infrastructure/vtk_renderer.h:293-320`, `:444-457`과 `src/atoms/infrastructure/vtk_renderer.cpp:934-1457`은 BZ actor 생성/삭제/visibility와 actor vector를 보유한다.
- `src/toolbar.cpp:448-484`는 `AtomsTemplate::Instance().IsBZPlotMode()`로 BZ mode를 확인한 뒤 camera align target을 cell/icell로 전환한다.
- `CMakeLists.txt:277-278`, `:289-290`, `:307-308`, `:321-322`는 BZPlotLayer, BZ domain, BZPlotUI source list를 보유한다.

라인번호는 2026-08-25 Phase 8 작업 직후 작업 트리 기준이다. Phase 9 실제 착수 시 P9-1 inventory에서 현재 라인번호를 다시 갱신한다.

Phase 5/6/7/8 전환기 잔여부 중 Phase 9에서 주의할 항목:

- Phase 5 File 잔여부 `P5-FILE-01`부터 `P5-FILE-08`은 Phase 9의 주 범위가 아니다. host/API/import/export 경로는 scan과 smoke만 수행하고 변경하지 않는다.
- Phase 6 Build/Edit 잔여부 `P6-BE-01`부터 `P6-BE-07`은 Phase 9의 주 범위가 아니다. BZ가 builder window에 함께 표시되는 legacy 경로를 건드릴 때 Build/Edit window와 Bravais/Periodic Table smoke를 포함한다.
- Phase 7 Measurement 잔여부 `P7-MEAS-01`부터 `P7-MEAS-06`은 Phase 9에서 Measurement suppression 경로와 맞닿는다. Measurement mode, actor visibility, clear/list 계약을 악화시키지 않는다.
- Phase 8 Data 잔여부 중 `P8-DATA-06`은 Phase 9의 직접 인계 항목이다. BZ Plot owner와 Data visibility snapshot/restore service를 분리하거나, 남는 범위를 현재 라인번호와 제거 예정 Phase로 갱신한다.
- Phase 8 Data 잔여부 `P8-DATA-01`, `P8-DATA-02`, `P8-DATA-03`, `P8-DATA-04`, `P8-DATA-05`는 Phase 9의 주 범위가 아니다. Data smoke로 회귀만 확인한다.

Phase 9 제외 기준:

- Settings, Windows, Viewer/Mesh 전체 분리는 Phase 10 이후 범위이다.
- `VTKRenderer` 전체를 viewer/infrastructure로 이동하거나 BZ actor 생성 pipeline을 재설계하지 않는다. Phase 9에서는 BZ actor 생성 호출 경계만 줄이고, 필요 시 Phase 10 잔여부로 남긴다.
- `ModelTree`, `MeshDetail`, `MeshGroupDetail`, `Toolbar` 전체 UI 이동은 Phase 10 범위이다. Phase 9는 Toolbar의 BZ mode 조회만 작게 정리할 수 있다.
- File import/export host 계약, MemFS 전달, `/api/integrate-xsf` route, embind public API 이름을 변경하지 않는다.
- Phase 3에 기록된 Brillouin Zone Plot 반복 info log는 기능 회귀로 보지 않는다. cache를 넣는 변경은 책임 분리 과정에서 자연스럽게 가능할 때만 수행하고, 동작 의미 변경이나 로그 억제만을 목적으로 하지 않는다.
- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 기존 오동작은 Phase 9에서 기능 개선으로 고치지 않는다.

## 3. Phase 9 보호 계약

### 3.1 bootstrap/export/embind 계약

Phase 9은 아래 항목을 변경하지 않는다.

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
- `writeChunk`
- `closeFile`
- `processFileInBackground`
- `showProgressPopup`
- `setProgressPopupText`

### 3.2 web/vscode host와 File 계약

Phase 9은 Utilities 분리 단계이지만 전체 수동 확인에서 File/import/export 회귀를 확인한다.

- web build에서는 File menu의 browser `Open Structure File` 항목이 표시된다.
- vscode build에서는 File menu의 browser `Open Structure File` 항목이 숨겨진다.
- progress popup의 표시, text update, 닫힘 의미를 유지한다.
- MemFS root 파일 생성, `handleStructureFile(fileName)`, `handleXSFGridFile(fileName)`, `loadChgcarFile(fileName)`, `writeChunk`, `closeFile`, `processFileInBackground`, `loadArrayBuffer` 의미를 유지한다.
- VSCode/WebView export는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 우선 사용한다.
- browser fallback download는 `download_text_file` 흐름을 유지한다.
- `/api/integrate-xsf` route와 request/response 계약은 변경하지 않는다.

### 3.3 Utilities UI label/window title 계약

아래 문자열은 docking layout, 수동 테스트, 사용자 muscle memory를 위해 유지한다.

- Utilities menu: `Utilities`
- Utilities menu item: `Brillouin Zone`
- Windows menu item: `Brillouin Zone Plot`
- ImGui window title: `Brillouin Zone Plot`
- Panel/section label: `Brillouin Zone Plot`
- Toggle button: `Show BZ Plot`
- Toggle button: `Show Crystal`
- Clear button: `Clear BZ`
- Status text 의미: BZ Plot mode와 Crystal mode 구분
- path 기본값과 `All`/`all`/`ALL` 경로 의미

Window state key `brillouin_zone_plot_window`, focus target `BrillouinZonePlot`, window title registry는 변경하지 않는다.

### 3.4 BZ mode 동작 계약

Phase 9은 아래 동작을 Phase 8과 동일하게 유지한다.

- Utilities menu 선택 시 `Brillouin Zone Plot` 창이 열리고 focus가 이동한다.
- `Show BZ Plot`은 현재 structure의 reciprocal cell로 BZ facet을 계산하고, BZ actor를 생성/표시한다.
- BZ mode 진입 시 crystal actor 표시, Data grid/charge density 표시, Measurement actor 표시가 기존 계약대로 suppress된다.
- BZ mode 진입 실패 시 suppress된 Data/Measurement visibility가 복원된다.
- `Show Crystal`과 `Clear BZ`는 BZ actor를 숨기거나 제거하고 crystal/Data/Measurement visibility를 복원한다.
- BZ mode 중 option 변경은 기존처럼 현재 path/npoints/options로 BZ plot을 재생성한다.
- special point table과 path parser는 기존 lattice type fallback 의미를 유지한다.
- BZ mode 중 Toolbar axis alignment는 기존처럼 reciprocal cell 방향을 사용하고, crystal mode에서는 real-space cell 방향을 사용한다.
- 구조 import, clear, structure deletion, visibility change 경로에서 BZ mode stale actor와 UI state가 남지 않는다.

### 3.5 Phase 5/6/7/8 기능 계약

- `FileActions`, `BuildActions`, `EditActions`, `MeasurementActions`, `DataActions` 경계를 Phase 9 편의상 되돌리지 않는다.
- Phase 8에서 생성한 `data/application`과 `ui/data` 호출 경로를 직접 깨뜨리지 않는다.
- Measurement suppression 정리 중 Measurement list, overlay actor, picking/drag selection, style control 계약을 변경하지 않는다.
- Builder window 안의 Brillouin Zone section을 정리할 때 Periodic Table, Crystal Templates, Add atoms/Bravais 최소 smoke를 포함한다.
- 직접 건드린 잔여부만 `docs/refactoring/transitional_residuals_tracking.md`에 상태, 현재 위치, 제거 방향, 마지막 검토일과 함께 갱신한다.

## 4. 코드 경계 목표

### 4.1 utilities/domain 또는 utilities/brillouin_zone domain

후보 파일:

- `src/utilities/domain/utilities_menu_request.h`
- `src/utilities/brillouin_zone/bz_plot.h`
- `src/utilities/brillouin_zone/bz_plot.cpp`
- `src/utilities/brillouin_zone/special_points.h`
- `src/utilities/brillouin_zone/brillouin_zone_options.h`
- `src/utilities/brillouin_zone/brillouin_zone_mode_state.h`

책임:

- Utilities menu request enum.
- BZ facet 계산 결과와 BZ calculator.
- special point database, default path, path parser.
- BZ plot option DTO: reciprocal vector, labels, path, interpolation count.
- BZ/crystal mode state DTO.

제약:

- `#include <imgui.h>` 금지.
- `VtkViewer::Instance()` 금지.
- `vtkActor`, `vtkActor2D`, `vtkRenderer`, `vtkSmartPointer` 직접 노출 금지.
- `AtomsTemplate*`를 새 domain public API에 직접 노출하지 않는다.
- `atoms::domain::CellInfo` 등 기존 atom domain 타입은 무리하게 이동하지 않는다. 필요하면 gateway DTO 또는 adapter 변환으로 둔다.

### 4.2 utilities/application

후보 파일:

- `src/utilities/application/utilities_actions.h/cpp`
- `src/utilities/application/utilities_window_controller.h/cpp`
- `src/utilities/application/brillouin_zone_service.h/cpp`
- `src/utilities/application/brillouin_zone_scene_gateway.h`
- `src/utilities/application/brillouin_zone_visibility_gateway.h`
- `src/utilities/application/utilities_gateway_factory.h`

책임:

- App, MainMenuBar, Toolbar가 호출할 Utilities facade 제공.
- `Brillouin Zone` menu request를 window open/focus와 BZ section request로 변환한다.
- BZ panel의 show/crystal/clear/option-change action을 service method로 제공한다.
- Data/Measurement visibility suppress/restore를 application port로 표현한다.
- BZ mode 여부 조회를 Toolbar에 제공한다.

제약:

- ImGui include 금지.
- VTK concrete header include 금지.
- `AtomsTemplate`, `BZPlotUI`, `VTKRenderer` concrete header include 금지. concrete 연결은 infrastructure gateway로 제한한다.
- 새 application public API에 VTK raw pointer를 추가하지 않는다. 불가피하면 Phase 10 잔여부로 기록한다.

### 4.3 utilities/infrastructure 또는 utilities/brillouin_zone infrastructure

후보 파일:

- `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.h/cpp`
- `src/utilities/infrastructure/legacy_bz_plot_renderer_gateway.h/cpp`
- `src/utilities/brillouin_zone/bz_plot_layer.h/cpp`
- `src/utilities/infrastructure/utilities_gateway_factory.cpp`

책임:

- legacy `AtomsTemplate`, `VTKRenderer`, `VtkViewer`, DataActions, MeasurementActions 연결.
- BZ mode enter/exit에 필요한 현재 structure/cell/renderer 접근.
- BZ actor 생성/삭제/visibility gateway.
- legacy builder section/window render wrapper target.

제약:

- `VTKRenderer`의 BZ actor 생성 세부를 전부 이동하는 작업은 Phase 10 범위로 넘길 수 있다.
- `AtomsTemplate` private state 접근을 위해 friend를 확장해야 하는 경우 먼저 adapter surface를 최소화하고, 결과서 잔여부로 기록한다.
- 기존 `BZPlotLayer` actor group lifetime 의미를 변경하지 않는다.

### 4.4 ui/utilities

후보 파일:

- `src/ui/utilities/brillouin_zone_panel.h/cpp`
- `src/ui/utilities/utilities_menu_mapper.h/cpp`

책임:

- ImGui Brillouin Zone Plot panel 렌더링.
- band path input, interpolation point input, reciprocal vector/label toggles, special point table, show/crystal/clear buttons.
- UI local state와 표시 문자열 보유.
- 사용자 입력을 `utilities/application` action/service 호출로 변환.

제약:

- UI 파일은 ImGui를 include할 수 있다.
- UI 파일이 `AtomsTemplate`, `VTKRenderer`, `DataActions`, `MeasurementActions` concrete를 직접 include하지 않는다.
- 기존 window title과 label을 유지한다.

## 5. 작업 순서

### P9-0. 착수 전 기준 확인

작업:

- `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`의 7.8, 8, 9 Phase 9, 11.6.8을 읽는다.
- `docs/refactoring/feature_based_solid_refactoring_plan_v2.md`의 host/build 계약을 읽는다.
- `docs/refactoring/phase8_detailed_work_result.md`의 Phase 9 인계와 P8-DATA-06을 읽는다.
- `docs/refactoring/transitional_residuals_tracking.md`에서 Phase 5/6/7/8 잔여부를 확인한다.
- `git status --short --untracked-files=all`을 기록하고 사용자 변경을 되돌리지 않는다.
- `docs/refactoring/phase9/inventories`, `docs/refactoring/phase9/logs`, `docs/refactoring/phase9/smoke_tests`를 만든다.

완료 기준:

- Phase 8 결과가 기준선임을 계획/로그에 남긴다.
- Phase 8 수동 테스트 특이사항 없음 상태를 Phase 9 기준선으로 기록한다.

### P9-1. Utilities/BZ 기준선 inventory 작성

작업:

- 현재 Utilities/BZ 책임 위치를 before inventory로 저장한다.
- BZ menu/window wiring, BZ domain/controller, BZ UI, BZ renderer, Data/Measurement suppression, Toolbar BZ mode 접근, CMake source list를 각각 스캔한다.
- File/Build/Edit/Measurement/Data 보호 계약 scan before를 저장한다.

권장 명령:

```powershell
New-Item -ItemType Directory -Force docs/refactoring/phase9/inventories, docs/refactoring/phase9/logs, docs/refactoring/phase9/smoke_tests

rg -n "Utilities|Brillouin|BZ|BZPlot|special_points|IsBZPlotMode|enterBZPlotMode|exitBZPlotMode|ChargeDensityGridDataSuppressedByBZ|MeasurementVisibilitySuppressedByBZ" src CMakeLists.txt |
  Out-File -Encoding utf8 docs/refactoring/phase9/inventories/utilities_responsibility_inventory_before_phase9.txt

rg -n "openUtilitiesBrillouinZone|Brillouin Zone|Brillouin Zone Plot|FocusTarget::BrillouinZonePlot|WindowId::BrillouinZonePlot|brillouinZonePlot" src/app.cpp src/ui/menu src/windows |
  Out-File -Encoding utf8 docs/refactoring/phase9/inventories/utilities_menu_window_wiring_before_phase9.txt

rg -n "BZPlotUI|renderBZplot|Show BZ Plot|Show Crystal|Clear BZ|renderSpecialPointsTable|SpecialPointsDatabase|parsePath|defaultPath" src/atoms/ui src/atoms/domain |
  Out-File -Encoding utf8 docs/refactoring/phase9/inventories/bz_ui_domain_inventory_before_phase9.txt

rg -n "createBZPlot|createCompleteBZPlot|clearBZPlot|setBZPlotVisible|isBZPlotVisible|BZPlotLayer|m_bzPlotActors|m_bzPlotActors2D|vtkActor|vtkActor2D|VtkViewer::Instance" src/atoms/infrastructure |
  Out-File -Encoding utf8 docs/refactoring/phase9/inventories/bz_renderer_inventory_before_phase9.txt

rg -n "setChargeDensityGridDataSuppressedForBZ|setMeasurementVisibilitySuppressedByBZ|ChargeDensityGridVisibilityCache|SyncChargeDensityViewTypeState|MeasurementVisibilitySuppressedByBZ|DataActions|MeasurementActions" src/atoms src/data src/measurement |
  Out-File -Encoding utf8 docs/refactoring/phase9/inventories/bz_suppression_inventory_before_phase9.txt

rg -n "handleStructureFile|handleXSFGridFile|loadChgcarFile|writeChunk|closeFile|download_text_file|exportFile|post_xsf_to_api|/api/integrate-xsf|BuildActions|EditActions|MeasurementActions|DataActions|createViewer|callMain|_onBrowserResize|window.vscodeApi" src app types CMakeLists.txt |
  Out-File -Encoding utf8 docs/refactoring/phase9/logs/file_build_edit_measurement_data_contract_scan_before_phase9.log
```

완료 기준:

- `docs/refactoring/phase9/inventories/*before_phase9*`가 생성되어 있다.
- P8-DATA-06의 현재 위치가 재스캔되어 있다.
- 현재 라인번호와 Phase 8 결과서 라인번호 차이가 있으면 Phase 9 결과서에서 최신 라인번호를 사용한다.

### P9-2. Utilities domain/request와 BZ DTO 도입

작업:

- `utilities/domain` 또는 `utilities/brillouin_zone`에 menu request, BZ option, BZ mode state DTO를 추가한다.
- 기존 `atoms::domain::BZCalculator`, `BZVerticesResult`, `SpecialPointsDatabase` 이동 전 호환 wrapper 또는 using strategy를 정한다.
- 무리한 rename보다 작은 DTO와 namespace 이동을 우선한다.

완료 기준:

- App/Menu/UI가 쓸 Utilities menu request 타입이 생긴다.
- domain 또는 BZ 계산 파일에 ImGui/VTK/AtomsTemplate concrete include가 없다.
- 신규 header에는 한글 Doxygen `@file`, enum/struct/API 계약 주석이 있다.

### P9-3. UtilitiesActions와 application gateway 도입

작업:

- `src/utilities/application/utilities_actions.h/cpp`를 추가한다.
- `OpenBrillouinZoneWindow(WindowState&, FocusRequester)` 또는 동등한 API를 제공한다.
- `RenderBrillouinZonePlotWindow(bool*)`, `RequestBrillouinZoneSection()`, `IsBrillouinZoneModeActive()` 같은 legacy-compatible entry를 facade로 감싼다.
- concrete legacy adapter는 `src/utilities/infrastructure`에 둔다.
- application은 gateway interface만 include하고, `AtomsTemplate`/`BZPlotUI`/`VTKRenderer` concrete include를 피한다.

완료 기준:

- `MainMenuBar`와 `App`가 Utilities/BZ concrete API를 직접 몰라도 된다.
- `utilities/application` code에 ImGui/VTK concrete token이 없다.

### P9-4. MainMenuBar/App Utilities wiring 전환

작업:

- `MainMenuBarActions`의 Utilities callback을 `utilities::domain::UtilitiesMenuRequest` 또는 단일 `openUtilitiesMenu` callback으로 바꿀지 결정한다.
- `src/app.cpp:440-443`의 direct `AtomsTemplate::RequestBuilderSection(BrillouinZone)` 호출을 `UtilitiesActions`로 대체한다.
- `src/app.cpp:550-551`의 direct `RenderBrillouinZonePlotWindow()` 호출을 `UtilitiesActions`로 대체한다.
- window open/focus는 기존 `WindowState`와 `FocusService` 계약을 유지한다.

완료 기준:

- App/Menu의 Utilities menu 진입점이 `UtilitiesActions`를 통한다.
- `Brillouin Zone`, `Brillouin Zone Plot` label과 focus 동작이 유지된다.
- Windows menu checkbox는 기존 `WindowState::brillouinZonePlot`와 window title registry를 유지한다.

### P9-5. Brillouin Zone panel을 ui/utilities로 이동

작업:

- `src/atoms/ui/bz_plot_ui.h/cpp`의 활성 UI path를 `src/ui/utilities/brillouin_zone_panel.h/cpp` 또는 동등한 파일로 이동한다.
- class 이름은 `BrillouinZonePanel` 또는 `BZPlotPanel`로 정하되, 기존 code churn이 크면 compatibility alias를 둔다.
- parent `AtomsTemplate*` 직접 의존을 `UtilitiesActions` 또는 `BrillouinZoneService` 호출로 줄인다.
- 기존 활성 render path인 `renderBandpathConfig`, `renderOptions`, `renderToggleAndClearButtons`, `renderStatus`, `renderSpecialPointsTable` 의미를 유지한다.
- legacy `renderBZplot()`는 사용되지 않는 dead path인지 확인한다. 삭제가 안전하면 삭제하고, 아니면 결과서 잔여부에 line number와 제거 예정 Phase를 기록한다.

완료 기준:

- BZ panel ImGui code는 `src/ui/utilities`에 위치한다.
- `ui/utilities`가 `AtomsTemplate` private member나 `VTKRenderer`를 직접 만지지 않는다.
- 기존 labels, button sizing 의미, `All` path 의미가 유지된다.

### P9-6. BZ 계산/controller와 special_points 소유권 이동

작업:

- `src/atoms/domain/bz_plot.h/cpp`와 `src/atoms/domain/special_points.h`를 `src/utilities/brillouin_zone`으로 이동한다.
- namespace를 `utilities::brillouin_zone` 또는 동등한 Utilities namespace로 바꾼다.
- `BZCalculator`와 special point database는 pure domain 성격을 유지한다.
- `BZPlotController`가 `AtomsTemplate*`를 직접 받는 경로를 application gateway 기반으로 줄인다.
- 완전 제거가 위험하면 controller relocation만 수행하고 `AtomsTemplate*` dependency를 Phase 11 잔여부로 기록한다.

완료 기준:

- BZ 계산과 special point ownership이 atoms/build가 아니라 Utilities에 있다.
- BZ domain 계산 코드는 ImGui/VTK concrete include가 없다.
- controller의 scene/renderer 작업은 application gateway 또는 infrastructure adapter 뒤로 이동했거나 residual로 기록된다.

### P9-7. BZPlotLayer와 renderer boundary 정리

작업:

- `src/atoms/infrastructure/bz_plot_layer.h/cpp`를 `src/utilities/brillouin_zone` 또는 `src/utilities/infrastructure`로 이동한다.
- `VTKRenderer` include path와 CMake source list를 갱신한다.
- `VTKRenderer::createCompleteBZPlot`, `clearBZPlot`, `setBZPlotVisible`, BZ actor vector ownership은 이동 위험이 크면 Phase 10 Viewer/Mesh 잔여부로 남긴다.
- BZ actor 생성/삭제를 부르는 service/gateway API 이름을 명확히 한다.

완료 기준:

- BZPlotLayer의 소유 위치가 Utilities로 이동한다.
- `VTKRenderer`의 BZ actor direct ownership 잔여가 있으면 현재 라인번호와 Phase 10 제거 예정으로 기록한다.
- actor visibility, clear, stale actor 제거 동작이 유지된다.

### P9-8. Data/Measurement suppression application contract 정리

작업:

- P8-DATA-06을 직접 다룬다.
- BZ mode 진입/종료 시 Data visibility snapshot/restore를 `BrillouinZoneVisibilityGateway` 또는 `BrillouinZoneSuppressionService`로 표현한다.
- Measurement actor visibility suppression도 같은 cross-feature suppression contract로 감싼다.
- 실제 state가 AtomsTemplate에 남아야 하면 `legacy_atoms_template_utilities_gateway`가 target이 되도록 하고, public surface를 최소화한다.
- failure path에서 Data/Measurement suppression이 반드시 복원되는 기존 순서를 유지한다.

완료 기준:

- BZ mode enter/exit body에서 cross-feature suppression 의도가 application contract로 드러난다.
- `P8-DATA-06`은 `Closed` 또는 `Carried`/새 `P9-UTIL-*`로 갱신된다.
- Data smoke matrix의 BZ suppression 회귀 항목이 PASS해야 한다.

### P9-9. AtomsTemplate Utilities compatibility facade 축소

작업:

- App/Menu/Toolbar/UI가 직접 쓰지 않는 `AtomsTemplate` Utilities public wrapper를 private 또는 infrastructure gateway target으로 축소한다.
- `RenderBrillouinZonePlotWindow`, `enterBZPlotMode`, `exitBZPlotMode`, `IsBZPlotMode`, `RequestBuilderSection(BrillouinZone)`의 외부 caller를 줄인다.
- 기존 Builder window 안의 BZ collapsed section을 유지할지, 단독 Utilities panel로만 렌더링할지 결정한다. 동작 변경 위험이 있으면 둘 다 유지하되 residual로 기록한다.
- `AtomsTemplate`에 남는 BZ state에는 한글 계약 보존 주석을 남긴다.

완료 기준:

- `AtomsTemplate`의 Utilities/BZ 책임이 Phase 8 기준보다 줄어든다.
- 남은 responsibility는 결과서와 residual tracking에 현재 라인번호와 제거 예정 Phase로 기록된다.
- Build/Edit/Data/Measurement wrapper를 되돌리지 않는다.

### P9-10. Toolbar BZ mode 접근 축소

작업:

- `src/toolbar.cpp:448-484`의 `AtomsTemplate::Instance().IsBZPlotMode()` 직접 호출을 `UtilitiesActions::IsBrillouinZoneModeActive()` 또는 viewer/application mode provider로 대체한다.
- camera align 명령 자체는 기존 `VtkViewer::Instance().AlignCameraToIcellAxis()`와 `AlignCameraToCellAxis()` 의미를 유지한다.
- Toolbar 전체 이동은 Phase 10으로 남긴다.

완료 기준:

- Toolbar가 BZ mode 판단을 Utilities facade로 위임한다.
- BZ mode/crystal mode camera axis label과 tooltip 의미가 유지된다.
- 남은 Toolbar/VtkViewer 직접 의존은 Phase 10 residual로만 기록한다.

### P9-11. CMake와 include path 정리

작업:

- 새 `src/utilities/*`, `src/ui/utilities/*` source를 `CMakeLists.txt`의 `webassembly/src/...` 경로 기준으로 추가한다.
- 이동한 `bz_plot`, `special_points`, `bz_plot_layer`, BZ UI source를 기존 source list에서 제거하고 새 위치로 추가한다.
- Phase 3/4/5/6/7/8에서 보호한 link/export option block은 변경하지 않는다.
- include path는 기존 repo style을 따르되, 새 파일은 가능한 feature-relative include를 사용한다.

완료 기준:

- web/vscode target 모두 새 source를 빌드한다.
- CMake export option, compile definition, build target branch 의미가 Phase 8과 동일하다.

### P9-12. 주석과 계약 보존 문구 점검

작업:

- 신규 C++ header에는 한글 `@file`, class/struct/enum, public API 주석을 남긴다.
- 신규 C++ cpp에는 파일 책임과 legacy adapter/계약 보존 이유를 설명한다.
- 수정된 기존 파일의 변경 지점에는 "Phase 9 책임 분리" 또는 "계약 보존" 주석을 짧게 남긴다.
- 단순 동작 반복 설명이나 막연한 TODO는 추가하지 않는다.

완료 기준:

- 신규/수정 코드가 `docs/doxygen_comment_guide.md` 원칙을 만족한다.

### P9-13. 정적 scan과 계약 scan

작업:

- Utilities boundary scan after를 작성한다.
- File/Build/Edit/Measurement/Data contract regression scan after를 작성한다.
- BZ direct call residual scan을 작성한다.
- old path include가 남았는지 확인한다.

권장 scan:

```powershell
$log = "docs/refactoring/phase9/logs/utilities_boundary_scan_after_phase9.log"
"=== utilities domain/application forbidden include refs ===" | Set-Content -Encoding utf8 $log
rg -n '^#include .*((imgui)|(vtk)|(vtk_viewer)|(atoms_template)|(bz_plot_ui)|(vtk_renderer)|(charge_density_ui))' src/utilities/domain src/utilities/application src/utilities/brillouin_zone |
  Add-Content -Encoding utf8 $log
"=== utilities application concrete legacy type refs ===" | Add-Content -Encoding utf8 $log
rg -n "AtomsTemplate|BZPlotUI|VTKRenderer|VtkViewer|ChargeDensityUI|Measurement" src/utilities/application |
  Add-Content -Encoding utf8 $log
"=== BZ residual direct refs ===" | Add-Content -Encoding utf8 $log
rg -n "RequestBuilderSection|RenderBrillouinZonePlotWindow|IsBZPlotMode|enterBZPlotMode|exitBZPlotMode|BZPlotUI|BZPlotController|createCompleteBZPlot|clearBZPlot|setBZPlotVisible|ChargeDensityGridDataSuppressedByBZ|MeasurementVisibilitySuppressedByBZ" src |
  Add-Content -Encoding utf8 $log

rg -n "handleStructureFile|handleXSFGridFile|loadChgcarFile|writeChunk|closeFile|download_text_file|exportFile|post_xsf_to_api|/api/integrate-xsf|BuildActions|EditActions|MeasurementActions|DataActions|createViewer|callMain|_onBrowserResize|window.vscodeApi" src app types CMakeLists.txt |
  Out-File -Encoding utf8 docs/refactoring/phase9/logs/file_build_edit_measurement_data_contract_scan_after_phase9.log

rg -n "atoms/domain/bz_plot|atoms/domain/special_points|atoms/ui/bz_plot_ui|atoms/infrastructure/bz_plot_layer" src CMakeLists.txt |
  Out-File -Encoding utf8 docs/refactoring/phase9/logs/old_bz_path_scan_after_phase9.log
```

완료 기준:

- Utilities domain/application에 ImGui/VTK concrete include가 없다.
- App/Menu/Toolbar의 Utilities direct legacy call이 Phase 8보다 줄었다.
- 남은 direct call은 결과서 잔여부에 기록된다.
- File/Build/Edit/Measurement/Data contract scan에서 의도치 않은 계약 변경이 없다.

### P9-14. About Phase 갱신

작업:

- `src/ui/dialogs/about_dialog.cpp`의 Phase 정보를 Phase 9 기준으로 갱신한다.
- 기존 popup title과 build target 표시 방식은 유지한다.

갱신 값:

- Phase: `Phase 9`
- Title: `Utilities Feature Separation`
- Status: `completed`
- Updated: 실제 완료일

확인 문자열:

```text
Phase 9
completed
Utilities Feature Separation
Build target
```

완료 기준:

- web/vscode WASM 산출물에서 Phase 9 About 문자열이 확인된다.
- About popup UI 구조와 표시 위치가 변경되지 않는다.

### P9-15. web build 및 Docker smoke

작업:

- `BUILD_TARGET=web` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `createViewer` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 9 About 문자열을 확인한다.
- Docker image를 빌드하고 `/workbench` HTTP 200을 확인한다.

권장 명령:

```powershell
$env:BUILD_TARGET='web'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase9\logs\build_web_phase9.log 2>&1"
rg -a --no-filename --no-line-number -o "createViewer" build-wasm-output\web\VTK-Workbench.js > docs/refactoring/phase9/logs/export_host_bridge_strings_phase9.log
rg -a --no-filename --no-line-number -o "Phase 9|completed|Utilities Feature Separation|Build target" build-wasm-output\web\VTK-Workbench.wasm > docs/refactoring/phase9/logs/about_strings_web_phase9.log
cmd /c "docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy . > docs\refactoring\phase9\logs\docker_workbench_phase9.log 2>&1"
```

Docker `/workbench` 확인은 기존 Phase 8 방식처럼 임의 포트를 사용해 HTTP 200을 확인하고 컨테이너를 중지한다. 권장 포트는 충돌이 없으면 `3009`이다.

완료 기준:

- web build가 성공한다.
- Docker `/workbench`가 HTTP 200을 반환한다.
- About popup이 Phase 9 completed와 Build target web을 표시한다.
- Utilities/BZ smoke가 Phase 8과 동일하다.

### P9-16. vscode build 및 extension smoke

작업:

- `BUILD_TARGET=vscode` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `callMain`, `_onBrowserResize`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 9 About 문자열을 확인한다.
- VSCode extension `media/`에 vscode 산출물을 복사한다.
- VSIX package를 생성하고 VS Code에 설치한다.
- 설치된 extension id와 version을 결과서에 기록한다.

권장 명령:

```powershell
$env:BUILD_TARGET='vscode'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase9\logs\build_vscode_phase9.log 2>&1"
rg -a --no-filename --no-line-number -o "callMain|_onBrowserResize|onBrowserResize|window.vscodeApi|exportFile" build-wasm-output\vscode\VTK-Workbench.js >> docs/refactoring/phase9/logs/export_host_bridge_strings_phase9.log
rg -a --no-filename --no-line-number -o "Phase 9|completed|Utilities Feature Separation|Build target" build-wasm-output\vscode\VTK-Workbench.wasm > docs/refactoring/phase9/logs/about_strings_vscode_phase9.log
```

VSCode extension packaging은 Phase 8과 동일한 방식으로 수행한다.

- extension root는 `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`를 우선 사용한다.
- vscode build 산출물 `VTK-Workbench.js`, `.wasm`, `.data`를 extension `media/`에 복사한다.
- VSIX package가 생성된다.
- `code.cmd --install-extension ... --force`가 성공한다.
- 기존 `undefined_publisher.crystal-viewer@0.0.1`가 설치 목록에 함께 보이더라도 Phase 9 작업에서는 제거하지 않는다.

완료 기준:

- vscode build가 성공한다.
- vscode build의 import menu 숨김, Small font default, resize callback이 유지된다.
- VSIX package/install이 성공한다.
- VSCode WebView에서 Utilities/BZ smoke가 Phase 8과 동일하다.

### P9-17. Utilities smoke matrix와 전체 수동 확인

작업:

- `docs/refactoring/phase9/smoke_tests/utilities_smoke_matrix_phase9.md`를 작성한다.
- Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영해 `phase1_manual_checklist_phase9.md`를 작성한다.
- `About`의 Phase 번호와 build target만 Phase 9 기준으로 갱신한다.
- web `/workbench`에서 Phase 1 기준 8.1~8.10 항목을 확인한다.
- VSCode Extension에서 Phase 1 기준 8.11 항목을 확인한다.
- 수행하지 못한 항목이 있으면 삭제하지 않고 결과를 `미수행`으로 남긴다.
- 특이사항이 없으면 결과 기록란에 `발견 이슈: 없음`, `Phase 9 회귀 판정: 없음`으로 기록한다.

필수 Utilities smoke matrix:

| 항목 | 기대 결과 |
| --- | --- |
| Utilities menu Brillouin Zone 진입 | `Brillouin Zone Plot` 창이 열리고 focus가 이동한다. |
| Windows menu Brillouin Zone Plot toggle | checkbox로 창 표시/숨김이 유지된다. |
| About 표시 | Phase 9 completed와 Build target이 표시된다. |
| BZ path 기본값 | 기본 path 또는 `All` path가 기존처럼 해석된다. |
| special point table | lattice type별 special point table이 기존처럼 표시된다. |
| Show BZ Plot | BZ actor가 생성되고 crystal/Data/Measurement 표시가 suppress된다. |
| option 변경 중 BZ 재생성 | reciprocal vector/label/path/npoints 변경이 BZ mode 중 plot에 반영된다. |
| Show Crystal | BZ actor가 숨겨지고 crystal/Data/Measurement 표시가 복원된다. |
| Clear BZ | BZ actor가 제거되고 stale actor가 남지 않는다. |
| import/clear lifecycle | 새 structure import 또는 clear 전후 BZ mode와 UI state가 정리된다. |
| Toolbar axis align | BZ mode에서는 reciprocal cell 기준, crystal mode에서는 cell 기준 align이 유지된다. |
| Data suppression 회귀 | BZ open/close 전후 charge density/grid visibility가 복원된다. |
| Measurement suppression 회귀 | BZ open/close 전후 measurement actor visibility가 복원된다. |

필수 회귀 smoke:

- File menu web/vscode 표시/숨김
- File import XSF/CIF/MOL/POSCAR/CHGCAR/FDF 대표 경로
- Export XSF/CIF/MOL web browser fallback
- Export XSF/CIF/MOL VSCode `exportFile` postMessage 우선 경로
- Build menu Add atoms/Bravais 최소 smoke
- Edit menu Atoms/Bonds/Cell 최소 smoke
- Measurement menu Distance/Angle/Dihedral/Center 최소 smoke
- Data menu Isosurface/Surface/Volumetric/Plane/Magnetization 최소 smoke
- Settings style/font/localStorage 최소 smoke
- Windows/Layout preset/focus 최소 smoke

완료 기준:

- Utilities 기능 변경 범위를 직접 겨냥한 smoke matrix가 작성되어 있다.
- Phase 1 기준 전체 수동 확인 체크리스트가 결과 평가서에 반영되어 있다.
- 실패 시 Phase 9 변경 책임인지 기존 오동작인지 분리 기록할 기준이 있다.

### P9-18. 결과 평가서 작성

작업:

- `docs/refactoring/phase9_detailed_work_result.md`를 작성한다.
- Phase 8 결과 평가서의 양식을 따른다.
- Phase 8 기준선, 제외 항목, 수동 확인 완료/특이사항 상태를 반영한다.
- 변경 파일, 신규 파일, CMake source list, build 결과, Utilities smoke matrix, 전체 수동 확인 결과를 기록한다.
- "전환기 잔여부 및 후속 Phase 제거 예정 항목" 표를 포함하고 현재 라인번호와 제거 예정 Phase를 기록한다.
- Phase 5 File, Phase 6 Build/Edit, Phase 7 Measurement, Phase 8 Data 잔여부는 변경 없음/개선/악화 여부를 별도 문장으로 판정한다.
- 새 Phase 9 Utilities 잔여부를 남기면 `docs/refactoring/transitional_residuals_tracking.md`에도 같은 ID로 등록한다.

권장 결과서 목차:

1. 결론
2. 기준선과 제외 항목
3. 수행 범위
4. 코드 변경 평가
5. 보호 계약 검증
6. 빌드 및 패키징 검증
7. Utilities smoke matrix 결과
8. 수동 확인 완료 및 참고 사항
9. Phase 9 이후 전체 기능 수동 확인 체크리스트
10. 전환기 잔여부 및 후속 Phase 제거 예정 항목
11. Phase 10 진입 조건 확인

완료 기준:

- Phase 9 완료 여부와 Phase 10 진입 조건이 명확히 기록된다.
- 수동 확인 체크리스트와 Utilities smoke matrix가 결과 평가서에 병합되어 있다.
- 전환기 잔여부가 라인번호와 제거 예정 Phase와 함께 기록되어 후속 Phase에서 이어받을 수 있다.

## 6. About Phase 갱신 기준

Phase 9 구현 마지막 단계에서 `src/ui/dialogs/about_dialog.cpp`의 Phase 정보를 아래 값으로 갱신한다.

- Phase: `Phase 9`
- Title: `Utilities Feature Separation`
- Status: `completed`
- Updated: 실제 완료일

주의:

- About popup title `About Crystal Viewer`는 변경하지 않는다.
- build target 표시 방식은 변경하지 않는다.
- Phase 9 완료 전에는 About 문자열을 먼저 바꾸지 않는다. build/smoke 직전 최종 단계에서 반영한다.

## 7. 검증 로그 기준

필수 자동/CLI 검증:

- `git diff --check`
- Utilities/BZ boundary scan before/after
- BZ UI/domain/renderer/suppression inventory before/after
- File/Build/Edit/Measurement/Data contract scan before/after
- old BZ path include scan after
- web WASM build
- web artifact `createViewer` 문자열 확인
- web wasm Phase 9 About 문자열 확인
- Docker `/workbench` HTTP 200
- `BUILD_TARGET=vscode` WASM build
- vscode artifact `callMain`, `_onBrowserResize`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열 확인
- vscode wasm Phase 9 About 문자열 확인
- VSIX package 생성 및 VS Code 설치

필수 수동 확인:

- web `/workbench`에서 Phase 1 기준 8.1~8.10 항목 확인
- VSCode Extension에서 Phase 1 기준 8.11 항목 확인
- Utilities smoke matrix 전체 확인
- Data/Measurement suppression 회귀 확인
- 수동 확인 결과 기록란 작성

## 8. 완료 정의

Phase 9는 다음 조건을 모두 만족해야 완료로 판정한다.

- Phase 9 기준선 inventory가 `docs/refactoring/phase9/inventories/`에 작성되어 있다.
- Utilities menu 진입이 `UtilitiesActions` 또는 동등한 facade를 통한다.
- App/Menu/Toolbar의 BZ 관련 direct `AtomsTemplate` 호출이 Phase 8보다 줄었다.
- Brillouin Zone panel UI가 `src/ui/utilities` 또는 동등한 UI 경계로 이동했거나, 이동하지 못한 위험 구간이 line number와 함께 기록되어 있다.
- BZ 계산/special point/controller/layer 소유권이 `src/utilities/brillouin_zone` 또는 동등한 Utilities 경계로 이동했거나, 이동하지 못한 이유가 결과서 잔여부에 기록되어 있다.
- Utilities domain/application 코드가 ImGui를 include하지 않는다.
- Utilities application public API가 새 VTK raw pointer 의존을 만들지 않았거나, 남은 의존이 Phase 10 제거 예정 잔여부로 기록되어 있다.
- BZ mode enter/exit, Show BZ Plot, Show Crystal, Clear BZ 동작이 Phase 8과 동일하다.
- BZ 진입 실패 path에서 Data/Measurement suppression이 복원된다.
- P8-DATA-06이 정리되었거나, Phase 9 결과 기준 현재 위치와 후속 제거 Phase로 갱신되어 있다.
- `main.cpp` bootstrap 실행 순서와 CMake export 계약이 Phase 8과 동일하다.
- web/vscode host/File/export/MemFS/progress/API 계약이 Phase 8과 동일하다.
- Build/Edit Phase 6 계약이 변경되지 않았다.
- Measurement Phase 7 계약이 변경되지 않았다.
- Data Phase 8 계약이 변경되지 않았다.
- About popup에 Phase 9 completed 정보가 반영되어 있다.
- `BUILD_TARGET=web` build와 Docker `/workbench` smoke가 성공한다.
- `BUILD_TARGET=vscode` build와 VSIX package/install이 성공한다.
- Utilities smoke matrix가 작성되어 있다.
- Phase 1 기준 전체 기능 수동 확인 체크리스트가 Phase 9 결과서에 반영되어 있다.
- 실제 web/vscode UI 수동 확인이 완료되고 특이사항이 없거나, 발견 이슈가 기존 오동작/Phase 9 신규 회귀/미수행으로 분리 기록되어 있다.

## 9. Phase 9 이후 전체 기능 수동 확인 체크리스트 기준

Phase 9 결과 평가서에는 Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영한다. `About`의 Phase 번호와 수행 결과 기록만 Phase 9 기준으로 갱신한다.

Phase 9에서 추가로 강조할 수동 확인:

- Utilities menu `Brillouin Zone` 진입과 focus
- `Brillouin Zone Plot` window toggle과 docking/focus
- special point table 표시
- path 입력과 `All` path
- interpolation point 입력
- reciprocal vector/label toggle
- `Show BZ Plot`, `Show Crystal`, `Clear BZ`
- BZ actor 생성, 갱신, 삭제
- BZ mode 중 Toolbar axis align
- BZ open/close 전후 Data grid/charge density visibility 복원
- BZ open/close 전후 Measurement actor visibility 복원
- import/clear/structure deletion 전후 stale BZ actor/UI state 제거
- File, Build, Edit, Measurement, Data 회귀 smoke

체크리스트 제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 기존 오동작이므로 Phase 9 회귀 체크리스트에서 제외한다.
- `/settings/window_visibility.ini` legacy key 호환성은 수동 UI 체크리스트에서는 제외하되, inventory와 Phase 9 변경 범위 밖임을 결과서에 기록한다.
- repo 내 고정 sample data가 없으면 sample file 추가는 하지 않는다. 사용자 준비 대표 파일로 수동 확인하고 파일명은 결과서에 적는다.

## 10. 전환기 잔여부 기록 기준

Phase 9에서 직접 줄이지 못한 Utilities/BZ legacy wrapper, BZ UI parent dependency, BZ controller AtomsTemplate dependency, VTKRenderer BZ actor direct ownership, Toolbar BZ mode direct path, Data/Measurement suppression cross-feature state는 결과 평가서와 `docs/refactoring/transitional_residuals_tracking.md`에 남긴다.

후보 ID 형식:

- `P9-UTIL-01`: AtomsTemplate public Utilities/BZ wrapper와 legacy gateway target
- `P9-UTIL-02`: Brillouin Zone panel legacy parent pointer 또는 legacy `renderBZplot()` 잔여부
- `P9-UTIL-03`: BZPlotController의 AtomsTemplate/renderer concrete dependency
- `P9-UTIL-04`: VTKRenderer BZ actor 생성/삭제/visibility direct ownership
- `P9-UTIL-05`: BZPlotLayer의 VTK actor group lifetime과 scene registration 잔여부
- `P9-UTIL-06`: Toolbar BZ mode/camera alignment direct viewer dependency
- `P9-UTIL-07`: Data/Measurement suppression cross-feature state의 legacy host 잔여부

기록 원칙:

- 실제로 남긴 항목만 등록한다.
- 현재 위치는 Phase 9 종료 시점의 실제 line number로 쓴다.
- 제거 방향은 `[예정 Phase: Phase 10 Viewer, Mesh, 공통 UI 정리]` 또는 `[예정 Phase: Phase 11 Legacy facade 축소 및 정리]`처럼 구체적으로 쓴다.
- `P8-DATA-06`을 직접 정리했다면 기존 항목은 `Closed` 또는 `Carried`로 갱신하고, 새 잔여가 Utilities ownership 문제라면 `P9-UTIL-*`로 이전한다.
- Phase 5/6/7/8 잔여부를 직접 건드리지 않았으면 "변경 없음, 악화 없음"으로 결과서에 기록한다.
- 직접 건드렸으면 상태, 현재 위치, 제거 방향, 마지막 검토일을 갱신한다.

## 11. Phase 10 진입 조건

Phase 10은 Viewer, Mesh, 공통 UI 정리 단계이다. Phase 10 진입 전에는 다음 조건을 확인한다.

- Phase 9 결과 평가서가 작성되어 있다.
- Utilities/BZ feature의 menu/action/service/UI/controller/layer 경계가 현재 가능한 범위에서 분리되어 있다.
- BZ actor 생성/삭제/visibility 중 Viewer/Mesh 공통화가 필요한 잔여부가 현재 라인번호와 함께 Phase 10 항목으로 기록되어 있다.
- BZ mode Data/Measurement suppression과 복원 계약이 문서화되어 있다.
- File/Build/Edit/Measurement/Data 계약이 보존되었다.
- web/vscode build, Docker `/workbench`, VSIX package/install이 완료되어 있다.
- 실제 브라우저와 VS Code WebView의 전체 기능 수동 클릭 검증이 완료되었다.
- Utilities smoke matrix에서 신규 회귀가 없거나, 발견 이슈가 기존 오동작/Phase 9 신규 회귀/미수행으로 분리 기록되어 있다.
