# Phase 8 세부 작업계획서 - Data 기능 분리

작성일: 2026-08-24

상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`

전환기 보조 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_v2.md`

기준 결과 평가서: `docs/refactoring/phase7_detailed_work_result.md`

전환기 잔여부 추적 문서: `docs/refactoring/transitional_residuals_tracking.md`

대상 범위: Phase 8. Data 기능 분리

## 0. 별도 대화창 실행 지시문

다음 대화창에서 Phase 8을 바로 실행할 때는 아래 문장을 사용한다.

```text
docs/refactoring/phase8_detailed_work_plan.md를 기준으로 Phase 8 작업을 실행한다.
Phase 7 결과 평가서를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며,
먼저 P8-0과 P8-1 기준선 inventory를 작성한 뒤 Data 기능 책임을 작게 분리한다.

현재 App, MainMenuBar, AtomsTemplate, ChargeDensityUI, MeshDetail, ModelTree, Toolbar,
ChargeDensityRenderer, MagnetizationArrowRenderer에 남아 있는 Data menu 진입,
DataMenuRequest, charge density/grid display state, CHGCAR/XSF grid 전달, isosurface/surface/
volumetric/plane/magnetization arrow workflow, 2D Slice Viewer, volume window/level sync,
MeshManager shared volume setting 접근, Data 관련 ModelTree visibility/tree action,
Toolbar simple charge density controls, renderer actor/volume 생성/삭제/visibility 흐름을
data/domain, data/application, data/infrastructure, ui/data 경계로 나눈다.

main.cpp bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름,
web/vscode File menu 표시/숨김, progress popup, MemFS 파일 전달, window.vscodeApi exportFile
postMessage 우선 동작, browser download fallback, /api/integrate-xsf 계약은 변경하지 않는다.

Phase 5 File 전환기 잔여부, Phase 6 Build/Edit 계약과 잔여부, Phase 7 Measurement 계약과
잔여부는 악화시키지 말고, Phase 8에서 직접 건드린 잔여부만 정리하거나
docs/refactoring/transitional_residuals_tracking.md와 phase8_detailed_work_result.md의
"전환기 잔여부 및 후속 Phase 제거 예정 항목"에 현재 라인번호와 제거 예정 Phase를 함께 갱신한다.

기능 추가가 아니라 책임 분리만 수행하고, 신규/수정 코드에는 한글 Doxygen/계약 보존 주석을 남긴다.
About Phase 정보를 Phase 8 completed로 갱신한 뒤 web/vscode build, Docker /workbench,
VSCode extension package/install, Data smoke matrix, Phase 1 기준 전체 수동 확인 체크리스트,
phase8_detailed_work_result.md 작성까지 진행한다.
```

## 1. 목적

Phase 8의 목적은 charge density, grid data, isosurface, surface, volumetric rendering, 2D slice, magnetization arrow, volume display setting 관련 책임을 Data 기능 경계로 분리하는 것이다.

Phase 8은 사용자-visible 기능 추가 단계가 아니다. 메뉴 label, window title, panel focus/open 동작, CHGCAR/XSF grid import 결과, isosurface/slice/magnetization arrow 표시 의미, ModelTree visibility 조작, Toolbar simple charge density 조작, build/host/export 계약은 Phase 7 기준과 동일해야 한다.

Phase 8 완료 후 기대 상태:

- Data menu의 `Isosurface`, `Surface`, `Volumetric`, `Plane`, `Magnetization Arrow` 실행은 `data/application/DataActions` 또는 동등한 facade를 통한다.
- Data menu UI와 App wiring은 `AtomsTemplate::DataMenuRequest`를 직접 알지 않는다.
- Data command/mode DTO, grid display DTO, slice display DTO, magnetization arrow list DTO는 `src/data/domain` 또는 동등한 경계에 위치한다.
- CHGCAR/grid load 이후 UI/render state orchestration은 `ChargeDensityService`, `SliceViewService`, `MagnetizationArrowService`, `VolumeDisplaySettingsService` 또는 동등한 application service를 통한다.
- `ChargeDensityRenderer`, `MagnetizationArrowRenderer`의 소유권은 `src/data/infrastructure`로 이동한다.
- Charge Density Viewer, 2D Slice Viewer, Magnetization Arrow Viewer panel drawing은 `src/ui/data`로 이동하거나, 위험한 잔여부는 line number와 제거 예정 Phase를 기록한다.
- `MeshDetail`의 volume/surface/plane 관련 shared setting 접근은 service facade를 통해 줄어든다. 전체 MeshDetail 분리는 Phase 10/11 범위로 남길 수 있다.
- data domain/application 코드는 ImGui를 include하지 않는다.
- web/vscode build, Docker `/workbench`, VSCode extension package/install, Phase 1 기준 전체 수동 확인이 완료된다.

## 2. 최신 기준선

Phase 8은 `docs/refactoring/phase7_detailed_work_result.md`의 최종 상태를 기준선으로 삼는다.

Phase 7 완료 상태:

- 평가 결론은 "Phase 7 완료"이다.
- Measurement 책임은 `src/measurement/domain`, `src/measurement/application`, `src/measurement/infrastructure`, `src/ui/measurement` 경계로 분리되었다.
- `BUILD_TARGET=web`, `BUILD_TARGET=vscode` WASM build가 완료되었다.
- Docker `/workbench` HTTP smoke가 완료되었다.
- VSIX package 생성과 VS Code extension 설치가 완료되었다.
- 2026-08-24 사용자 실제 브라우저와 VS Code WebView UI 클릭 기반 Phase 7 Measurement 및 Phase 1 baseline 수동 확인이 완료되었고 특이사항은 없었다.
- About Phase 정보는 `Phase 7`, `Measurement Feature Separation`, `completed`, `2026-08-24`로 갱신되어 있다.
- 기존 bootstrap/export/embind/File/Build/Edit 계약은 보존되었다.

Phase 8 시작 시 현재 Data 기준 상태:

- `src/ui/menu/main_menu_bar.h:71-75`는 Data menu callback 5개를 `MainMenuBarActions`에 노출한다.
- `src/ui/menu/main_menu_bar.cpp:166-190`은 Data menu label과 callback dispatch를 직접 렌더링한다.
- `src/ui/menu/main_menu_bar.cpp:288-290`은 `Charge Density Viewer`, `2D Slice Viewer`, `Magnetization Arrow Viewer` window toggle label을 보유한다.
- `src/app.cpp:433-461`은 Data menu callback에서 `requestFocus()`와 `AtomsTemplate::RequestDataMenu()`를 직접 호출한다.
- `src/app.cpp:586-592`는 `AtomsTemplate::RenderChargeDensityViewerWindow()`, `RenderSliceViewerWindow()`, `RenderMagnetizationArrowViewerWindow()`를 직접 호출한다.
- `src/atoms/atoms_template.h:364`, `:371-401`, `:454`, `:566-581`, `:622-628`은 ChargeDensityUI accessor, Data visibility API, DataMenuRequest, window render API를 public surface로 노출한다.
- `src/atoms/atoms_template.h:1219`, `:1251-1275`, `:1281-1335`는 Data UI 소유권, view type, grid visibility/suppression state, render/apply helper를 private state로 보유한다.
- `src/atoms/atoms_template.cpp:426-508`은 CHGCAR parser result를 `ChargeDensityUI::GridDataEntry`로 변환하는 helper를 보유한다.
- `src/atoms/atoms_template.cpp:1442-1675`는 advanced grid visibility, Mesh visibility sync, active grid sync, volume/surface render mode 연결을 보유한다.
- `src/atoms/atoms_template.cpp:1685-1716`은 `RequestDataMenu()` body에서 Data mode 전환, Slice Viewer, Magnetization Arrow 선택을 처리한다.
- `src/atoms/atoms_template.cpp:1868-2056`은 Charge Density Viewer, 2D Slice Viewer, Magnetization Arrow Viewer ImGui window body를 보유한다.
- `src/atoms/atoms_template.cpp:2319-2441`은 Data view type apply와 BZ Plot visibility suppression 연결을 보유한다.
- `src/atoms/atoms_template.cpp:5819-5931`은 CHGCAR/XSF grid dataset 변환, Mesh 생성, ChargeDensityUI grid entry 전달을 보유한다.
- `src/atoms/atoms_template.cpp:5939-6016`, `:6523-6527`, `:6624-6625`는 Data clear, visibility, structure visibility, magnetization sample refresh 연결을 보유한다.
- `src/atoms/ui/charge_density_ui.h:51-409`, `:466-574`는 UI rendering, grid DTO, renderer bridge, slice setting, magnetization arrow state를 한 클래스에 함께 보유한다.
- `src/atoms/ui/charge_density_ui.cpp:251-535`는 file load, clear, render entry를 보유한다.
- `src/atoms/ui/charge_density_ui.cpp:1015-1480`은 isosurface/slice controls와 preview UI를 보유한다.
- `src/atoms/ui/charge_density_ui.cpp:1759-1909`은 renderer visibility/update와 parse result load orchestration을 보유한다.
- `src/atoms/ui/charge_density_ui.cpp:1909-2649`은 grid entries, simple/slice visibility, magnetization arrow list/action, grid mesh visibility 변경을 보유한다.
- `src/atoms/ui/charge_density_ui.cpp:2844-3106`은 magnetization arrow data/sample/renderer update와 UI section을 보유한다.
- `src/atoms/ui/charge_density_ui.cpp:3308-4153`은 grid별 renderer, slice display settings, preview cache, isosurface/slice setter, volume display sync를 보유한다.
- `src/atoms/infrastructure/charge_density_renderer.*`는 VTK isosurface/slice actor 생성과 visibility/update를 보유하며 `charge_density_renderer.cpp:449`, `:467`, `:540`, `:547`, `:552`, `:997`, `:1101` 등에서 `VtkViewer::Instance()`를 직접 호출한다.
- `src/atoms/infrastructure/magnetization_arrow_renderer.*`는 magnetization arrow actor 생성/삭제를 보유하며 `magnetization_arrow_renderer.cpp:99`, `:129`, `:223`, `:229` 등에서 `VtkViewer::Instance()`를 직접 호출한다.
- `src/mesh_detail.h:52-64`, `:79-181`, `:253-320`, `:375-439`와 `src/mesh_detail.cpp:245-306`, `:314-327`, `:880-1459`는 Data/Slice viewer가 재사용하는 volume controls와 MeshManager shared volume setting 접근을 보유한다.
- `src/mesh_manager.h:58-70`, `:170-209`, `:283-302`와 `src/mesh_manager.cpp:46-63`, `:348-402`는 shared volume display setting state와 mesh 적용 body를 보유한다.
- `src/model_tree.cpp:248-274`, `:1235-1339`, `:1381-1459`, `:1573-1672`, `:1804-2085`, `:2117-2118`, `:2326`은 Data 관련 tree 표시, visibility toggle, menu open, magnetization arrow child visibility를 AtomsTemplate/ChargeDensityUI로 직접 연결한다.
- `src/toolbar.cpp:107-138`, `:203-273`은 simple charge density toolbar를 `AtomsTemplate::chargeDensityUI()`로 직접 연결한다.
- `CMakeLists.txt:222`, `:227`, `:274`, `:276-277`, `:287-288`은 MeshDetail, ChargeDensityUI, ChargeDensityRenderer, ChargeDensity domain, MagnetizationArrowRenderer source list를 보유한다.

라인번호는 2026-08-24 Phase 7 작업 직후 작업 트리 기준이다. Phase 8 실제 착수 시 P8-1 inventory에서 현재 라인번호를 다시 갱신한다.

Phase 5/6/7 전환기 잔여부 중 Phase 8에서 주의할 항목:

- Phase 5 File 잔여부 `P5-FILE-01`부터 `P5-FILE-08`은 Phase 8의 주 범위가 아니다. CHGCAR/XSF grid 전달을 보려면 계약 scan과 smoke만 수행하고 host/API 경로를 바꾸지 않는다.
- Phase 6 Build/Edit 잔여부 `P6-BE-01`부터 `P6-BE-07`은 Phase 8의 주 범위가 아니다. `MeshDetail` 또는 `Toolbar`를 건드리더라도 Build/Edit 동작과 UI scale 의존성을 악화시키지 않는다.
- Phase 7 Measurement 잔여부 `P7-MEAS-01`부터 `P7-MEAS-06`은 Phase 8의 주 범위가 아니다. `AtomsTemplate`, `VtkViewer`, scene actor gateway를 Data 작업 중 수정하면 Measurement smoke를 포함한다.
- Data와 Utilities/BZ Plot은 visibility suppression을 공유한다. BZ Plot 기능 분리는 Phase 9 범위이고, Phase 8은 suppression 계약을 보존한다.

Phase 8 제외 기준:

- File import/export host 계약, MemFS 전달, `/api/integrate-xsf` route, embind public API 이름을 변경하지 않는다.
- Utilities의 Brillouin Zone Plot, Settings, Windows, Viewer/Mesh 전체 분리는 Phase 9 이후 범위이다.
- `MeshDetail` 전체를 새 mesh feature로 재설계하지 않는다. Phase 8은 Data가 쓰는 volume/surface/plane control과 shared volume setting 접근을 작게 분리한다.
- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 기존 오동작은 Phase 8에서 기능 개선으로 고치지 않는다.
- repo 내부에 고정 sample data가 없으면 테스트 파일을 새로 추가하지 말고 Phase 1 수동 확인과 동일하게 사용자 준비 대표 파일을 사용한다.

## 3. Phase 8 보호 계약

### 3.1 bootstrap/export/embind 계약

Phase 8은 아래 항목을 변경하지 않는다.

- `src/main.cpp` bootstrap 실행 순서
- web build의 `createViewer(moduleConfig)` bootstrap
- vscode build의 `callMain` bootstrap
- `_onBrowserResize` C linkage, `EMSCRIPTEN_KEEPALIVE`, export symbol
- `RegisterVscodeResizeWindow(window)` 호출 위치
- CMake link/export option 값
- `src/bind_function.cpp`의 embind public 함수 이름

보존할 embind public API 이름:

- `handleStructureFile`
- `handleXSFGridFile`
- `loadChgcarFile`
- `setStructureFileContent`
- `setMultipleFileContent`
- `writeChunk`
- `closeFile`
- `processFileInBackground`
- `loadArrayBuffer`
- `download_text_file`
- `post_xsf_to_api`

### 3.2 web/vscode host와 File 계약

Phase 8은 Data 분리 단계이지만 CHGCAR/XSF grid가 File import 경로를 통해 들어오므로 File 계약을 특히 보호한다.

- web build에서는 File menu의 browser `Open Structure File` 항목이 표시된다.
- vscode build에서는 File menu의 browser `Open Structure File` 항목이 숨겨진다.
- `Export XSF`, `Export CIF`, `Export MOL` label과 submenu 구조를 유지한다.
- progress popup의 표시, text update, 닫힘 의미를 유지한다.
- MemFS root 파일 생성, `handleStructureFile(fileName)`, `handleXSFGridFile(fileName)`, `loadChgcarFile(fileName)`, `writeChunk`, `closeFile`, `processFileInBackground`, `loadArrayBuffer` 의미를 유지한다.
- VSCode/WebView export는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 우선 사용한다.
- browser fallback download는 `download_text_file` 흐름을 유지한다.
- `/api/integrate-xsf` route와 request/response 계약은 변경하지 않는다.

### 3.3 Data UI label/window title 계약

아래 문자열은 docking layout, 수동 테스트, 사용자 muscle memory를 위해 유지한다.

- Data menu: `Data`
- Data menu item: `Isosurface`
- Data menu item: `Surface`
- Data menu item: `Volumetric`
- Data menu item: `Plane`
- Data menu item: `Magnetization Arrow`
- Windows menu item: `Charge Density Viewer`
- Windows menu item: `2D Slice Viewer`
- Windows menu item: `Magnetization Arrow Viewer`
- ImGui window title: `Charge Density Viewer`
- ImGui window title: `2D Slice Viewer`
- ImGui window title: `Magnetization Arrow Viewer`
- Advanced collapsed/window title: `Advanced View`
- major panel labels: `Data Information`, `Isosurface`, `Plane`

### 3.4 Phase 6/7 기능 계약

Phase 8은 Build/Edit/Measurement 기능 분리 후 계약을 변경하지 않는다.

- `BuildActions`, `EditActions`, `MeasurementActions`와 관련 UI 경계를 Data 작업 편의상 되돌리지 않는다.
- Measurement mode 진입, picking, empty click, drag selection, overlay actor visibility/remove 동작을 변경하지 않는다.
- `src/measurement/*`, `src/ui/measurement/*`를 수정해야 하면 Measurement smoke matrix를 다시 수행하고 결과서에 이유를 기록한다.
- Build/Edit/File 잔여부를 직접 건드리면 `docs/refactoring/transitional_residuals_tracking.md`와 Phase 8 결과서에 현재 라인번호와 제거 예정 Phase를 갱신한다.

### 3.5 Data 동작 계약

Phase 8은 아래 Data 동작을 Phase 7과 동일하게 유지한다.

- Data menu 선택 시 해당 창이 열리고 focus가 이동한다.
- `Isosurface`는 simple charge density view로 진입한다.
- `Surface`는 advanced view에서 grid surface mode로 진입한다.
- `Volumetric`은 advanced view에서 grid volume mode로 진입한다.
- `Plane`은 advanced view와 `2D Slice Viewer`를 열고 slice 표시를 켠다.
- `Magnetization Arrow`는 simple view와 `Magnetization Arrow Viewer`를 열고 arrow source가 있으면 선택/표시한다.
- CHGCAR 또는 XSF grid import 후 grid mesh, ChargeDensityUI data entry, ModelTree grid nodes, Viewer actor/volume 표시가 동기화된다.
- ModelTree에서 charge density/simple grid/surface/volume/slice/magnetization arrow visibility toggle 의미가 유지된다.
- Toolbar의 simple charge density play/pause/level/isovalue 조작 의미가 유지된다.
- BZ Plot 진입/해제 시 charge density/grid data suppression과 복원 의미가 유지된다.
- volume window/level, color preset, color curve, sample distance, quality 조작이 Mesh, MeshManager shared setting, Slice Viewer preview에 반영된다.

## 4. 코드 경계 목표

### 4.1 data/domain

후보 파일:

- `src/data/domain/data_menu_request.h`
- `src/data/domain/charge_density_grid.h`
- `src/data/domain/grid_data_entry.h`
- `src/data/domain/grid_display_settings.h`
- `src/data/domain/slice_display_settings.h`
- `src/data/domain/magnetization_arrow_item.h`
- `src/data/domain/volume_display_settings.h`

책임:

- Data menu request enum과 view type DTO.
- grid data entry, simple/slice grid visibility DTO.
- slice plane, window/level, color curve, iso value, colormap DTO.
- magnetization arrow tree/list DTO.
- MeshManager의 shared volume setting을 application boundary로 옮기기 위한 DTO.

제약:

- `#include <imgui.h>` 금지.
- `VtkViewer::Instance()` 금지.
- `vtkActor`, `vtkVolume`, `vtkRenderer`, `vtkSmartPointer` 직접 노출 금지.
- 기존 `atoms::domain::ChargeDensity`는 무리하게 이름을 바꾸지 않는다. 이동이 위험하면 `data/domain` alias 또는 adapter DTO부터 둔다.

### 4.2 data/application

후보 파일:

- `src/data/application/data_actions.h/cpp`
- `src/data/application/data_menu_mapper.h/cpp`
- `src/data/application/charge_density_service.h/cpp`
- `src/data/application/slice_view_service.h/cpp`
- `src/data/application/magnetization_arrow_service.h/cpp`
- `src/data/application/volume_display_settings_service.h/cpp`
- `src/data/application/data_scene_gateway.h`
- `src/data/application/data_window_gateway.h`
- `src/data/application/data_mesh_gateway.h`

책임:

- App, ModelTree, Toolbar가 호출할 Data facade 제공.
- Data menu request를 legacy owner 또는 새 service 호출로 변환.
- Charge density visibility/list/action과 slice/magnetization action을 UI에서 분리.
- MeshManager shared volume setting 접근을 작은 service로 감싼다.
- window open/focus는 Windows application boundary를 보존해 gateway로 호출한다.

제약:

- ImGui include 금지.
- renderer 구현 세부 include 금지.
- 가능하면 VTK raw pointer를 application public API로 새로 노출하지 않는다.
- 필요한 경우 legacy gateway는 `src/data/infrastructure`에 두고, 남은 raw pointer/direct call은 결과서 잔여부로 기록한다.

### 4.3 data/infrastructure

후보 파일:

- `src/data/infrastructure/charge_density_renderer.h/cpp`
- `src/data/infrastructure/magnetization_arrow_renderer.h/cpp`
- `src/data/infrastructure/legacy_atoms_template_data_gateway.h/cpp`
- `src/data/infrastructure/legacy_mesh_volume_settings_gateway.h/cpp`
- `src/data/infrastructure/legacy_data_scene_gateway.h/cpp`

책임:

- VTK actor/volume 생성, 갱신, 삭제.
- legacy `AtomsTemplate`, `MeshManager`, `VtkViewer` 연결.
- `ChargeDensityRenderer`, `MagnetizationArrowRenderer`의 namespace와 include path 이동.
- scene actor/volume registration은 가능한 경우 기존 `viewer/application/scene_actor_gateway.h` 또는 작은 data scene gateway로 연결한다.

제약:

- renderer 파일 이동은 CMake source list와 include path를 함께 갱신한다.
- `VtkViewer::Instance()` 직접 호출을 제거할 수 있으면 제거한다.
- 제거가 위험하면 Phase 10 Viewer/Mesh 정리 잔여부로 line number를 기록한다.

### 4.4 ui/data

후보 파일:

- `src/ui/data/data_menu_mapper.h/cpp`
- `src/ui/data/charge_density_panel.h/cpp`
- `src/ui/data/slice_viewer_panel.h/cpp`
- `src/ui/data/magnetization_arrow_panel.h/cpp`
- `src/ui/data/volume_controls_panel.h/cpp`
- `src/ui/data/data_tree_presenter.h/cpp`
- `src/ui/data/charge_density_toolbar_panel.h/cpp`

책임:

- Charge Density Viewer content와 simple/advanced view UI.
- 2D Slice Viewer content와 preview UI.
- Magnetization Arrow Viewer content.
- MeshDetail에서 Data/Slice viewer가 쓰는 volume controls UI.
- ModelTree/Toolbar Data UI를 완전히 옮기기 어렵다면 action 호출만 `DataActions`로 먼저 전환한다.

제약:

- UI는 `DataActions`/service DTO를 통해 동작을 요청한다.
- UI가 `AtomsTemplate::DataMenuRequest` 또는 legacy owner private state를 새로 직접 알지 않도록 한다.
- window title 문자열은 변경하지 않는다.

## 5. 수정 가능 파일과 주의 파일

Phase 8에서 수정할 수 있는 기존 파일:

- `CMakeLists.txt`
- `src/app.cpp`
- `src/app.h` 단, bootstrap/export 의미 변경 금지
- `src/ui/menu/main_menu_bar.h`
- `src/ui/menu/main_menu_bar.cpp`
- `src/atoms/atoms_template.h`
- `src/atoms/atoms_template.cpp`
- `src/atoms/ui/charge_density_ui.h`
- `src/atoms/ui/charge_density_ui.cpp`
- `src/atoms/infrastructure/charge_density_renderer.h`
- `src/atoms/infrastructure/charge_density_renderer.cpp`
- `src/atoms/infrastructure/magnetization_arrow_renderer.h`
- `src/atoms/infrastructure/magnetization_arrow_renderer.cpp`
- `src/atoms/domain/charge_density.h`
- `src/atoms/domain/charge_density.cpp`
- `src/mesh_detail.h`
- `src/mesh_detail.cpp`
- `src/mesh_manager.h`
- `src/mesh_manager.cpp`
- `src/model_tree.h`
- `src/model_tree.cpp`
- `src/toolbar.h`
- `src/toolbar.cpp`
- `src/ui/dialogs/about_dialog.cpp`

수정은 가능하지만 특별히 주의할 파일:

- `src/file_loader.*`: CHGCAR/XSF grid 전달 계약 scan 외 코드는 피한다.
- `src/file/application/*`, `src/file/infrastructure/*`, `src/ui/file/*`: Phase 8 주 범위가 아니다.
- `src/build/*`, `src/edit/*`, `src/ui/build/*`, `src/ui/edit/*`: Data 분리 중 compile 영향이 있을 때만 최소 수정한다.
- `src/measurement/*`, `src/ui/measurement/*`: Phase 7 계약 보존 대상이다.
- `src/atoms/ui/bz_plot_ui.*`, `src/atoms/domain/bz_plot.*`, `src/special_points.h`: Utilities 분리는 Phase 9 범위이다.
- `src/main.cpp`, `src/bind_function.cpp`, `src/platform/vscode_webview_bridge.*`, host export bridge, API route는 수정하지 않는 것을 기본으로 한다.

Phase 8에서 추가할 수 있는 후보 파일:

```text
src/data/domain/data_menu_request.h
src/data/domain/charge_density_grid.h
src/data/domain/grid_data_entry.h
src/data/domain/grid_display_settings.h
src/data/domain/slice_display_settings.h
src/data/domain/magnetization_arrow_item.h
src/data/domain/volume_display_settings.h
src/data/application/data_actions.h
src/data/application/data_actions.cpp
src/data/application/charge_density_service.h
src/data/application/charge_density_service.cpp
src/data/application/slice_view_service.h
src/data/application/slice_view_service.cpp
src/data/application/magnetization_arrow_service.h
src/data/application/magnetization_arrow_service.cpp
src/data/application/volume_display_settings_service.h
src/data/application/volume_display_settings_service.cpp
src/data/application/data_scene_gateway.h
src/data/application/data_window_gateway.h
src/data/application/data_mesh_gateway.h
src/data/infrastructure/legacy_atoms_template_data_gateway.h
src/data/infrastructure/legacy_atoms_template_data_gateway.cpp
src/data/infrastructure/legacy_mesh_volume_settings_gateway.h
src/data/infrastructure/legacy_mesh_volume_settings_gateway.cpp
src/data/infrastructure/charge_density_renderer.h
src/data/infrastructure/charge_density_renderer.cpp
src/data/infrastructure/magnetization_arrow_renderer.h
src/data/infrastructure/magnetization_arrow_renderer.cpp
src/ui/data/data_menu_mapper.h
src/ui/data/data_menu_mapper.cpp
src/ui/data/charge_density_panel.h
src/ui/data/charge_density_panel.cpp
src/ui/data/slice_viewer_panel.h
src/ui/data/slice_viewer_panel.cpp
src/ui/data/magnetization_arrow_panel.h
src/ui/data/magnetization_arrow_panel.cpp
src/ui/data/volume_controls_panel.h
src/ui/data/volume_controls_panel.cpp
src/ui/data/charge_density_toolbar_panel.h
src/ui/data/charge_density_toolbar_panel.cpp
```

후보 파일은 필요 최소한으로 선택한다. Phase 8에서 모든 후보를 반드시 만들 필요는 없다.

## 6. 산출물 구조

Phase 8 실행 중 생성할 산출물:

```text
docs/refactoring/phase8/
  README.md
  inventories/
    data_responsibility_before_phase8.md
    data_menu_wiring_before_phase8.md
    atomstemplate_data_lifecycle_before_phase8.md
    charge_density_ui_before_phase8.md
    data_renderer_contract_before_phase8.md
    mesh_volume_settings_before_phase8.md
    model_tree_toolbar_data_before_phase8.md
    cmake_source_list_before_phase8.txt
    data_responsibility_after_phase8.md
    data_menu_wiring_after_phase8.md
    atomstemplate_data_lifecycle_after_phase8.md
    charge_density_ui_after_phase8.md
    data_renderer_contract_after_phase8.md
    mesh_volume_settings_after_phase8.md
    model_tree_toolbar_data_after_phase8.md
    cmake_source_list_after_phase8.txt
  logs/
    git_status_phase8.log
    git_diff_stat_phase8.log
    git_diff_check_phase8.log
    data_boundary_scan_before_phase8.log
    data_boundary_scan_after_phase8.log
    data_contract_scan_before_phase8.log
    data_contract_scan_after_phase8.log
    file_build_edit_measurement_contract_scan_after_phase8.log
    about_source_phase8.log
    about_strings_web_phase8.log
    about_strings_vscode_phase8.log
    build_web_phase8.log
    build_vscode_phase8.log
    docker_workbench_phase8.log
    vscode_extension_package_phase8.log
  smoke_tests/
    data_smoke_matrix_phase8.md
    phase1_manual_checklist_phase8.md
```

최종 결과서:

```text
docs/refactoring/phase8_detailed_work_result.md
```

## 7. 작업 순서

### P8-0. 착수 준비와 기준 문서 확인

작업:

- `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`의 Phase 8 범위를 읽는다.
- `docs/refactoring/phase7_detailed_work_result.md`를 읽는다.
- `docs/refactoring/transitional_residuals_tracking.md`를 읽는다.
- `docs/refactoring/phase8/README.md` 초안을 작성한다.
- 현재 `git status --short`를 `docs/refactoring/phase8/logs/git_status_phase8.log`에 저장한다.
- `docs/`가 `.gitignore`로 ignored이면 결과서에 그 사실을 기록한다.

완료 기준:

- Phase 8 기준선 문서 디렉터리가 준비되어 있다.
- Phase 7 완료 조건과 Phase 5/6/7 잔여부가 Phase 8 작업 범위에 반영되어 있다.
- 기존 사용자 변경을 되돌리지 않는다는 원칙이 결과서 작성 기준에 포함되어 있다.

### P8-1. 기준선 inventory 작성

작업:

- Data responsibility before inventory를 작성한다.
- Data menu wiring before inventory를 작성한다.
- AtomsTemplate Data lifecycle before inventory를 작성한다.
- ChargeDensityUI before inventory를 작성한다.
- renderer contract before inventory를 작성한다.
- MeshDetail/MeshManager volume settings before inventory를 작성한다.
- ModelTree/Toolbar Data before inventory를 작성한다.
- CMake source list before inventory를 작성한다.

권장 scan:

```powershell
rg -n "ChargeDensityUI|DataMenuRequest|RequestDataMenu|RenderChargeDensityViewerWindow|RenderSliceViewerWindow|RenderMagnetizationArrowViewerWindow|SetChargeDensity|IsChargeDensity|chargeDensityUI\\(|renderChargeDensityControls|VolumeDisplaySettings|RenderVolumeControls|ChargeDensityRenderer|MagnetizationArrowRenderer|MagnetizationArrow" src CMakeLists.txt > docs/refactoring/phase8/logs/data_boundary_scan_before_phase8.log
rg -n "handleStructureFile|handleXSFGridFile|loadChgcarFile|writeChunk|closeFile|download_text_file|exportFile|post_xsf_to_api|/api/integrate-xsf|BuildActions|EditActions|MeasurementActions" src app types > docs/refactoring/phase8/logs/data_contract_scan_before_phase8.log
rg -n "src/atoms/ui/charge_density_ui|src/atoms/infrastructure/charge_density_renderer|src/atoms/infrastructure/magnetization_arrow_renderer|src/mesh_detail|src/mesh_group_detail" CMakeLists.txt > docs/refactoring/phase8/inventories/cmake_source_list_before_phase8.txt
```

완료 기준:

- 현재 라인번호가 inventory에 기록되어 있다.
- Phase 8에서 줄일 책임과 남길 compatibility surface가 구분되어 있다.
- Data/BZ suppression, MeshManager shared volume setting, ModelTree/Toolbar direct call이 별도 항목으로 보인다.

### P8-2. Data domain DTO와 request enum 분리

작업:

- `AtomsTemplate::DataMenuRequest`와 동일한 의미의 `data::domain::DataMenuRequest`를 도입한다.
- 필요한 경우 `DataViewType`, `GridDisplayMode`, `GridVisibilityState`, `SliceDisplaySettings`, `MagnetizationArrowEntry` DTO를 domain에 둔다.
- 기존 `atoms::ui::ChargeDensityUI::GridDataEntry`, `SimpleGridEntry`, `SliceGridEntry`, `MagnetizationArrowEntry`는 바로 이동이 위험하면 domain DTO와 변환 helper를 먼저 둔다.
- `atoms::domain::ChargeDensity`는 현재 구현/미구현 API 경고가 있으므로 무리한 rename/move를 하지 않는다. 이동이 필요하면 `data/domain`에 alias 또는 thin wrapper부터 둔다.

완료 기준:

- Data request와 state DTO가 ImGui/VTK를 include하지 않는 파일에 존재한다.
- App/Menu/ModelTree가 새 enum을 쓸 준비가 된다.
- 기존 Data menu label과 command 의미가 바뀌지 않는다.

### P8-3. Data application facade와 legacy gateway 도입

작업:

- `data/application/DataActions`를 추가한다.
- `data/application/DataSceneGateway`, `DataWindowGateway`, `DataMeshGateway` 중 필요한 port를 추가한다.
- `data/infrastructure/LegacyAtomsTemplateDataGateway`를 추가해 기존 `AtomsTemplate` public Data API를 호출하게 한다.
- `data/infrastructure/LegacyMeshVolumeSettingsGateway`를 추가해 `MeshManager::VolumeDisplaySettings` 접근을 감싼다.
- App에서 Data menu callback이 `DataActions`를 통하도록 전환한다.

완료 기준:

- `src/app.cpp` Data menu callback은 `AtomsTemplate::DataMenuRequest`를 직접 참조하지 않는다.
- DataActions는 window open/focus와 data request를 기존 순서대로 수행한다.
- legacy gateway target으로 남긴 `AtomsTemplate` public API는 잔여부 후보로 기록된다.

### P8-4. MainMenuBar Data mapping 정리

작업:

- `src/ui/data/data_menu_mapper.*` 또는 동등한 mapper를 추가해 menu command와 domain request를 매핑한다.
- `MainMenuBarActions`의 Data callback이 필요하면 그대로 유지하되 payload는 `data::domain` 기준으로 좁힌다.
- menu label과 checked/disabled state가 있다면 Phase 7과 동일하게 유지한다.

완료 기준:

- Main menu UI가 legacy `AtomsTemplate` enum/API를 직접 알지 않는다.
- `Data` menu label 5개가 그대로 유지된다.

### P8-5. renderer 소유권을 data/infrastructure로 이동

작업:

- `src/atoms/infrastructure/charge_density_renderer.*`를 `src/data/infrastructure/charge_density_renderer.*`로 이동한다.
- `src/atoms/infrastructure/magnetization_arrow_renderer.*`를 `src/data/infrastructure/magnetization_arrow_renderer.*`로 이동한다.
- namespace를 `data::infrastructure` 또는 기존 style에 맞는 namespace로 갱신한다.
- include path와 CMake source list를 갱신한다.
- `ChargeDensityUI` 또는 새 service에서 renderer include 경로를 갱신한다.
- `VtkViewer::Instance()` 직접 호출을 scene gateway로 줄일 수 있으면 줄인다.

완료 기준:

- renderer 파일이 Data infrastructure 경계에 있다.
- renderer가 `src/atoms/ui`에 남아 있는 UI code에 의해 소유되더라도 include path는 Data infrastructure를 가리킨다.
- actor/volume 등록/삭제 순서와 visibility 의미가 Phase 7과 동일하다.
- 남은 `VtkViewer::Instance()` 호출은 Phase 10 Viewer/Mesh 정리 잔여부로 기록한다.

### P8-6. ChargeDensityUI를 panel과 service로 작게 분리

작업:

- `ChargeDensityService` 또는 동등한 service를 도입해 file/grid load orchestration, renderer visibility update, grid visibility update 중 UI가 아닌 부분을 옮긴다.
- `src/ui/data/charge_density_panel.*`을 도입해 `render()`, `renderDataInformation()`, `renderIsosurfaceSection()` 계열 ImGui drawing을 감싼다.
- 위험도가 큰 경우 첫 단계는 `ChargeDensityUI` 내부 render section을 새 panel class로 위임하고, service 이동은 grid/visibility DTO부터 시작한다.
- `ChargeDensityUI`에 남는 state는 legacy state host로 축소하고 잔여부를 기록한다.

완료 기준:

- 새 data application/domain 파일은 ImGui include가 없다.
- `ChargeDensityUI`의 renderer/service/state 책임이 Phase 7보다 줄어든다.
- 기능 label과 histogram/iso/animation 동작은 보존된다.

### P8-7. Slice Viewer와 Magnetization Arrow panel 분리

작업:

- `src/ui/data/slice_viewer_panel.*`을 도입해 `renderSliceViewer()`, slice control, preview rendering을 이동하거나 wrapper로 감싼다.
- `src/ui/data/magnetization_arrow_panel.*`을 도입해 `renderMagnetizationArrowViewer()`와 arrow style/list controls를 이동하거나 wrapper로 감싼다.
- `SliceViewService`와 `MagnetizationArrowService`가 visibility/action DTO를 제공하도록 한다.
- ModelTree가 직접 쓰는 magnetization entry/list DTO는 data domain DTO로 변환한다.

완료 기준:

- `Charge Density Viewer`, `2D Slice Viewer`, `Magnetization Arrow Viewer` window title은 유지된다.
- Slice preview texture/cache lifecycle이 clear/load/window close에서 누락되지 않는다.
- Magnetization arrow actor 생성/삭제/visibility가 Phase 7과 동일하다.

### P8-8. MeshDetail volume controls와 shared setting service 분리

작업:

- `VolumeDisplaySettingsService` 또는 `LegacyMeshVolumeSettingsGateway`를 통해 `MeshManager::VolumeDisplaySettings` 접근을 감싼다.
- `MeshDetail::RenderVolumeControls()`에서 Data/Slice viewer 전용 경로가 service/DTO를 통하도록 줄인다.
- `src/ui/data/volume_controls_panel.*`을 도입해 Data viewer 내부 volume controls를 분리한다.
- 일반 Mesh Detail 창의 edge/face/volume 전체 편집은 과하게 재작성하지 않는다.

완료 기준:

- Data viewer가 사용하는 volume/surface/plane control이 service facade를 통한다.
- shared volume setting, direct apply, window/level, color curve, sample distance, quality 의미가 보존된다.
- 일반 Mesh Detail 창 회귀가 없도록 smoke matrix에 포함된다.

### P8-9. ModelTree와 Toolbar Data 호출 경로 축소

작업:

- ModelTree의 charge density grid/simple/slice/magnetization visibility action이 `DataActions` 또는 data application service를 통하도록 가능한 범위에서 전환한다.
- Toolbar의 simple charge density controls가 `AtomsTemplate::chargeDensityUI()`를 직접 호출하지 않도록 가능한 범위에서 `DataActions` 또는 `ChargeDensityService` facade를 통한다.
- 한 번에 옮기기 위험한 tree rendering DTO/list access는 residual로 남긴다.

완료 기준:

- ModelTree/Toolbar의 Data direct call이 Phase 7보다 줄어든다.
- 남은 direct call은 line number, 남은 이유, 제거 예정 Phase와 함께 결과서에 기록된다.
- tree visibility 변경 후 `SyncChargeDensityViewTypeState()` 의미가 보존된다.

### P8-10. AtomsTemplate Data compatibility facade 축소

작업:

- App/Menu/ModelTree/Toolbar가 더 이상 직접 쓰지 않는 `AtomsTemplate` Data public wrapper를 private 또는 legacy gateway 전용으로 축소한다.
- `AtomsTemplate`에 남는 Data state는 legacy state host로 명시하고 한글 Doxygen/계약 보존 주석을 남긴다.
- BZ Plot suppression 경로는 Phase 9 Utilities 분리 전까지 보존한다.

완료 기준:

- `AtomsTemplate`의 Data 책임이 Phase 7 기준보다 줄어든다.
- 남은 책임은 line number, 남은 이유, 제거 예정 Phase와 함께 문서화되어 있다.
- Measurement/Build/Edit/File public surface를 되돌리지 않는다.

### P8-11. CMake와 include path 정리

작업:

- 새 `src/data/*`, `src/ui/data/*` source를 `CMakeLists.txt`에 추가한다.
- 이동한 renderer source path를 기존 source list에서 제거하고 새 위치로 추가한다.
- Phase 3/4/5/6/7에서 보호한 link/export option block은 변경하지 않는다.
- include path는 상대 include 난립보다 기존 repo style을 따른다.

완료 기준:

- web/vscode target 모두 새 source를 빌드한다.
- export option, compile definition, build target branch 의미가 Phase 7과 동일하다.

### P8-12. 정적 scan과 계약 scan

작업:

- Data boundary scan after를 작성한다.
- File/Build/Edit/Measurement contract regression scan을 작성한다.
- ImGui/VTK include boundary를 확인한다.

권장 scan:

```powershell
rg -n "#include <imgui.h>|ImGui::" src/data/domain src/data/application > docs/refactoring/phase8/logs/data_boundary_scan_after_phase8.log
rg -n "VtkViewer::Instance|vtkActor|vtkActor2D|vtkVolume|vtkRenderer|vtkSmartPointer" src/data/domain src/data/application >> docs/refactoring/phase8/logs/data_boundary_scan_after_phase8.log
rg -n "AtomsTemplate::DataMenuRequest|RequestDataMenu|chargeDensityUI\\(|RenderChargeDensityViewerWindow|RenderSliceViewerWindow|RenderMagnetizationArrowViewerWindow|ChargeDensityRenderer|MagnetizationArrowRenderer|RenderVolumeControls" src/app.cpp src/model_tree.cpp src/toolbar.cpp src/atoms src/ui src/data src/mesh_detail.* >> docs/refactoring/phase8/logs/data_boundary_scan_after_phase8.log
rg -n "handleStructureFile|handleXSFGridFile|loadChgcarFile|writeChunk|closeFile|download_text_file|exportFile|post_xsf_to_api|/api/integrate-xsf|BuildActions|EditActions|MeasurementActions|createViewer|callMain|_onBrowserResize|window.vscodeApi" src app types CMakeLists.txt > docs/refactoring/phase8/logs/file_build_edit_measurement_contract_scan_after_phase8.log
```

완료 기준:

- domain/application boundary에 ImGui include가 없다.
- Data menu 상위 호출에서 legacy Data enum/API 직접 호출이 줄었다.
- File/Build/Edit/Measurement 계약 변경이 없음을 기록한다.

### P8-13. About Phase 갱신

작업:

- `src/ui/dialogs/about_dialog.cpp`의 Phase 정보를 Phase 8 기준으로 갱신한다.
- 기존 popup title과 build target 표시 방식은 유지한다.

갱신 값:

- Phase: `Phase 8`
- Title: `Data Feature Separation`
- Status: `completed`
- Updated: 실제 완료일

확인 문자열:

```text
Phase 8
completed
Data Feature Separation
Build target
```

완료 기준:

- web/vscode WASM 산출물에서 Phase 8 About 문자열이 확인된다.
- About popup UI 구조와 표시 위치가 변경되지 않는다.

### P8-14. web build 및 Docker smoke

작업:

- `BUILD_TARGET=web` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `createViewer` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 8 About 문자열을 확인한다.
- Docker image를 빌드하고 `/workbench` HTTP 200을 확인한다.

권장 명령:

```powershell
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase8\logs\build_web_phase8.log 2>&1"
rg -a --no-filename --no-line-number -o "createViewer" build-wasm-output/web/VTK-Workbench.js > docs/refactoring/phase8/logs/export_host_bridge_strings_phase8.log
rg -a --no-filename --no-line-number -o "Phase 8|completed|Data Feature Separation|Build target" build-wasm-output/web/VTK-Workbench.wasm > docs/refactoring/phase8/logs/about_strings_web_phase8.log
cmd /c "docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy . > docs\refactoring\phase8\logs\docker_workbench_phase8.log 2>&1"
```

Docker `/workbench` 확인은 기존 Phase 7 방식처럼 임의 포트를 사용해 HTTP 200을 확인하고 컨테이너를 중지한다. 권장 포트는 충돌이 없으면 `3008`이다.

완료 기준:

- web build가 성공한다.
- Docker `/workbench`가 HTTP 200을 반환한다.
- About popup이 Phase 8 completed와 Build target web을 표시한다.
- Data menu와 Data window smoke가 Phase 7과 동일하다.

### P8-15. vscode build 및 extension smoke

작업:

- `BUILD_TARGET=vscode` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `callMain`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 8 About 문자열을 확인한다.
- VSCode extension `media/`에 vscode 산출물을 복사한다.
- VSIX package를 생성하고 VS Code에 설치한다.
- 설치된 extension id와 version을 결과서에 기록한다.

권장 명령:

```powershell
$env:BUILD_TARGET='vscode'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase8\logs\build_vscode_phase8.log 2>&1"
rg -a --no-filename --no-line-number -o "callMain|_onBrowserResize|onBrowserResize|window.vscodeApi|exportFile" build-wasm-output/vscode/VTK-Workbench.js >> docs/refactoring/phase8/logs/export_host_bridge_strings_phase8.log
rg -a --no-filename --no-line-number -o "Phase 8|completed|Data Feature Separation|Build target" build-wasm-output/vscode/VTK-Workbench.wasm > docs/refactoring/phase8/logs/about_strings_vscode_phase8.log
```

VSCode extension packaging은 Phase 7과 동일한 방식으로 수행한다.

- extension root는 `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`를 우선 사용한다.
- vscode build 산출물 `VTK-Workbench.js`, `.wasm`, `.data`를 extension `media/`에 복사한다.
- VSIX package가 생성된다.
- `code.cmd --install-extension ... --force`가 성공한다.
- 기존 `undefined_publisher.crystal-viewer@0.0.1`가 설치 목록에 함께 보이더라도 Phase 8 작업에서는 제거하지 않는다.

완료 기준:

- vscode build가 성공한다.
- vscode build의 import menu 숨김, Small font default, resize callback이 유지된다.
- VSIX package/install이 성공한다.
- VSCode WebView에서 Data menu/window smoke가 Phase 7과 동일하다.

### P8-16. Data smoke matrix와 전체 수동 확인

작업:

- `docs/refactoring/phase8/smoke_tests/data_smoke_matrix_phase8.md`를 작성한다.
- Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영해 `phase1_manual_checklist_phase8.md`를 작성한다.
- `About`의 Phase 번호와 build target만 Phase 8 기준으로 갱신한다.
- web `/workbench`에서 8.1~8.10 항목을 확인한다.
- VSCode Extension에서 8.11 항목을 확인한다.
- 수행하지 못한 항목이 있으면 삭제하지 않고 `[ ]`와 `미수행`으로 남긴다.
- 특이사항이 없으면 결과 기록란에 `발견 이슈: 없음`, `Phase 8 회귀 판정: 없음`으로 기록한다.

필수 Data smoke matrix:

| 항목 | 기대 결과 |
| --- | --- |
| Data menu Isosurface 진입 | Charge Density Viewer가 열리고 simple isosurface view가 선택된다. |
| Data menu Surface 진입 | Charge Density Viewer 또는 Advanced View가 열리고 surface mode가 선택된다. |
| Data menu Volumetric 진입 | volume mode가 선택되고 volume actor 표시/quality/opacity control이 유지된다. |
| Data menu Plane 진입 | 2D Slice Viewer가 열리고 slice 표시가 켜진다. |
| Data menu Magnetization Arrow 진입 | Magnetization Arrow Viewer가 열리고 arrow data가 있으면 선택/표시된다. |
| CHGCAR load | grid shape, value range, isosurface 표시, histogram/iso slider가 유지된다. |
| XSF grid load | grid mesh, ModelTree grid node, simple/slice/advanced visibility가 유지된다. |
| 2D Slice Viewer | plane/position/Miller mode, preview, popup/download cache가 유지된다. |
| volume window/level sync | MeshDetail volume window/level 변경이 Slice Viewer preview에 반영된다. |
| color preset/curve sync | volume colormap과 slice display range/curve 동기화가 유지된다. |
| ModelTree simple grid toggle | Isosurface visibility와 tree icon state가 유지된다. |
| ModelTree surface/volume toggle | advanced grid surface/volume visibility가 유지된다. |
| ModelTree magnetization arrow toggle | group/entry visibility가 renderer actor에 반영된다. |
| Toolbar simple charge density controls | play/pause/level/isovalue 조작이 기존처럼 동작한다. |
| BZ Plot suppression 회귀 | BZ Plot open/close 전후 charge density/grid visibility가 복원된다. |
| Clear/import lifecycle | 새 structure import, clear, structure 삭제 후 stale actor/cache가 남지 않는다. |

필수 회귀 smoke:

- File menu web/vscode 표시/숨김
- File import XSF/CIF/MOL/POSCAR/CHGCAR/FDF 대표 경로
- Export XSF/CIF/MOL web browser fallback
- Export XSF/CIF/MOL VSCode `exportFile` postMessage 우선 경로
- Build menu Add atoms/Bravais 최소 smoke
- Edit menu Atoms/Bonds/Cell 최소 smoke
- Measurement menu Distance/Angle/Dihedral/Center 최소 smoke
- Utilities Brillouin Zone window open/close와 Data suppression smoke
- Settings style/font/localStorage 최소 smoke
- Windows/Layout preset/focus 최소 smoke

완료 기준:

- Data 기능 변경 범위를 직접 겨냥한 smoke matrix가 작성되어 있다.
- Phase 1 기준 전체 수동 확인 체크리스트가 결과 평가서에 반영되어 있다.
- 실패 시 Phase 8 변경 책임인지 기존 오동작인지 분리 기록할 기준이 있다.

### P8-17. 결과 평가서 작성

작업:

- `docs/refactoring/phase8_detailed_work_result.md`를 작성한다.
- Phase 7 결과 평가서의 양식을 따른다.
- Phase 7 기준선, 제외 항목, 수동 확인 완료/특이사항 상태를 반영한다.
- 변경 파일, 신규 파일, CMake source list, build 결과, Data smoke matrix, 전체 수동 확인 결과를 기록한다.
- "전환기 잔여부 및 후속 Phase 제거 예정 항목" 표를 포함하고 현재 라인번호와 제거 예정 Phase를 기록한다.
- Phase 5 File, Phase 6 Build/Edit, Phase 7 Measurement 잔여부는 변경 없음/개선/악화 여부를 별도 문장으로 판정한다.
- 새 Phase 8 Data 잔여부를 남기면 `docs/refactoring/transitional_residuals_tracking.md`에도 같은 ID로 등록한다.

권장 결과서 목차:

1. 결론
2. 기준선과 제외 항목
3. 수행 범위
4. 코드 변경 평가
5. 보호 계약 검증
6. 빌드 및 패키징 검증
7. Data smoke matrix 결과
8. 수동 확인 완료 및 참고 사항
9. Phase 8 이후 전체 기능 수동 확인 체크리스트
10. 전환기 잔여부 및 후속 Phase 제거 예정 항목
11. Phase 9 진입 조건 확인

완료 기준:

- Phase 8 완료 여부와 Phase 9 진입 조건이 명확히 기록된다.
- 수동 확인 체크리스트와 Data smoke matrix가 결과 평가서에 병합되어 있다.
- 전환기 잔여부가 라인번호와 제거 예정 Phase와 함께 기록되어 후속 Phase에서 이어받을 수 있다.

## 8. About Phase 갱신 기준

Phase 8 구현 마지막 단계에서 `src/ui/dialogs/about_dialog.cpp`의 Phase 정보를 아래 값으로 갱신한다.

- Phase: `Phase 8`
- Title: `Data Feature Separation`
- Status: `completed`
- Updated: 실제 완료일

주의:

- About popup title `About Crystal Viewer`는 변경하지 않는다.
- build target 표시 방식은 변경하지 않는다.
- Phase 8 완료 전에는 About 문자열을 먼저 바꾸지 않는다. build/smoke 직전 최종 단계에서 반영한다.

## 9. 검증 로그 기준

필수 자동/CLI 검증:

- `git diff --check`
- Data boundary scan before/after
- File/Build/Edit/Measurement contract scan after
- web WASM build
- web artifact `createViewer` 문자열 확인
- web wasm Phase 8 About 문자열 확인
- Docker `/workbench` HTTP 200
- `BUILD_TARGET=vscode` WASM build
- vscode artifact `callMain`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열 확인
- vscode wasm Phase 8 About 문자열 확인
- VSIX package 생성 및 VS Code 설치

필수 수동 확인:

- web `/workbench`에서 Phase 1 기준 8.1~8.10 항목 확인
- VSCode Extension에서 Phase 1 기준 8.11 항목 확인
- Data smoke matrix 전체 확인
- 수동 확인 결과 기록란 작성

## 10. 완료 정의

Phase 8은 다음 조건을 모두 만족해야 완료로 판정한다.

- Phase 8 기준선 inventory가 `docs/refactoring/phase8/inventories/`에 작성되어 있다.
- Data menu request와 주요 Data DTO가 `src/data/domain` 또는 동등한 경계에 분리되어 있다.
- Data menu 상위 호출이 `DataActions` 또는 동등한 facade를 통한다.
- `ChargeDensityRenderer`, `MagnetizationArrowRenderer` 소유권이 `src/data/infrastructure`로 이동했거나, 이동하지 못한 이유가 결과서 잔여부에 기록되어 있다.
- Charge Density Viewer, 2D Slice Viewer, Magnetization Arrow Viewer UI 책임이 `src/ui/data`로 이동했거나, 이동하지 못한 위험 구간이 line number와 함께 기록되어 있다.
- Data domain/application 코드가 ImGui를 include하지 않는다.
- Data application public API가 새 VTK raw pointer 의존을 만들지 않았거나, 남은 의존이 Phase 10 제거 예정 잔여부로 기록되어 있다.
- CHGCAR/XSF grid load, isosurface, surface, volumetric, plane, magnetization arrow 동작이 Phase 7과 동일하다.
- ModelTree와 Toolbar Data 조작 경로가 Phase 7보다 줄었거나, 남은 경로가 Phase 10/11 제거 예정 잔여부로 기록되어 있다.
- `main.cpp` bootstrap 실행 순서와 CMake export 계약이 Phase 7과 동일하다.
- web/vscode host/File/export/MemFS/progress/API 계약이 Phase 7과 동일하다.
- Build/Edit Phase 6 계약이 변경되지 않았다.
- Measurement Phase 7 계약이 변경되지 않았다.
- About popup에 Phase 8 completed 정보가 반영되어 있다.
- `BUILD_TARGET=web` build와 Docker `/workbench` smoke가 성공한다.
- `BUILD_TARGET=vscode` build와 VSIX package/install이 성공한다.
- Data smoke matrix가 작성되어 있다.
- Phase 1 기준 전체 기능 수동 확인 체크리스트가 Phase 8 결과서에 반영되어 있다.
- 실제 web/vscode UI 수동 확인이 완료되고 특이사항이 없거나, 발견 이슈가 기존 오동작/Phase 8 신규 회귀/미수행으로 분리 기록되어 있다.

## 11. Phase 8 이후 전체 기능 수동 확인 체크리스트 기준

Phase 8 결과 평가서에는 Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영한다. `About`의 Phase 번호와 수행 결과 기록만 Phase 8 기준으로 갱신한다.

Phase 8에서 추가로 강조할 수동 확인:

- Data menu 5개 entry
- Charge Density Viewer simple/advanced view
- CHGCAR grid load 후 isosurface/histogram/animation
- XSF grid load 후 grid mesh와 ModelTree visibility
- Surface/Volumetric mode 전환
- volume window/level, color preset, color curve, sample distance, quality
- 2D Slice Viewer plane/position/Miller/preview
- Magnetization Arrow Viewer와 ModelTree entry visibility
- Toolbar simple charge density controls
- BZ Plot open/close 전후 Data suppression 복원
- File, Build, Edit, Measurement 회귀 smoke

체크리스트 제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 기존 오동작이므로 Phase 8 회귀 체크리스트에서 제외한다.
- `/settings/window_visibility.ini` legacy key 호환성은 수동 UI 체크리스트에서는 제외하되, inventory와 Phase 8 변경 범위 밖임을 결과서에 기록한다.
- repo 내 고정 sample data가 없으면 sample file 추가는 하지 않는다. 사용자 준비 대표 파일로 수동 확인하고 파일명은 결과서에 적는다.

## 12. 전환기 잔여부 기록 기준

Phase 8에서 직접 줄이지 못한 Data legacy wrapper, renderer direct call, MeshDetail shared setting path, ModelTree/Toolbar direct call은 결과 평가서와 `docs/refactoring/transitional_residuals_tracking.md`에 남긴다.

후보 ID 형식:

- `P8-DATA-01`: AtomsTemplate public Data wrapper와 legacy gateway target
- `P8-DATA-02`: ChargeDensityUI legacy state host와 renderer cache ownership
- `P8-DATA-03`: Data renderer의 VtkViewer direct actor/volume registration
- `P8-DATA-04`: MeshDetail volume controls와 MeshManager shared setting 잔여 결합
- `P8-DATA-05`: ModelTree Data tree rendering/list DTO direct dependency
- `P8-DATA-06`: Toolbar simple charge density controls direct dependency
- `P8-DATA-07`: Data/BZ suppression state의 AtomsTemplate 잔여 결합

기록 원칙:

- 실제로 남긴 항목만 등록한다.
- 현재 위치는 Phase 8 종료 시점의 실제 line number로 쓴다.
- 제거 방향은 `[예정 Phase: Phase 10 Viewer, Mesh, 공통 UI 정리]`, `[예정 Phase: Phase 11 Legacy facade 축소 및 정리]`, `[예정 Phase: Phase 9 Utilities 기능 분리]`처럼 구체적으로 쓴다.
- Phase 5/6/7 잔여부를 직접 건드리지 않았으면 "변경 없음, 악화 없음"으로 결과서에 기록한다.
- 직접 건드렸으면 상태, 현재 위치, 제거 방향, 마지막 검토일을 갱신한다.

## 13. Phase 9 진입 조건

Phase 9는 Utilities 기능 분리 단계이다. Phase 9 진입 전에는 다음 조건을 확인한다.

- Phase 8 결과 평가서가 작성되어 있다.
- Data feature의 menu/action/service/UI/renderer 경계가 현재 가능한 범위에서 분리되어 있다.
- BZ Plot suppression과 Data visibility 복원 계약이 문서화되어 있다.
- Utilities/BZ Plot 직접 분리를 Phase 8에서 수행하지 않았다면 Phase 9 시작 inventory에 넘길 위치가 기록되어 있다.
- File/Build/Edit/Measurement 계약이 보존되었다.
- web/vscode build, Docker `/workbench`, VSIX package/install이 완료되어 있다.
- 실제 브라우저와 VS Code WebView의 전체 기능 수동 클릭 검증이 완료되었다.
- Data smoke matrix에서 신규 회귀가 없거나, 발견 이슈가 기존 오동작/Phase 8 신규 회귀/미수행으로 분리 기록되어 있다.
