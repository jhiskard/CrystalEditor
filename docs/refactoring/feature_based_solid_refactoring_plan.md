# CrystalViewer 기능 기반 구조 및 SOLID 리팩터링 작업계획서 - Version 1

작성일: 2026-08-03
문서 버전: Version 1
후속 문서: `feature_based_solid_refactoring_plan_v2.md`

## 1. 목적

`src` 아래의 C++ 코드 파일을 대상으로 ImGui UI 코드와 메뉴 기능 코드를 분리하고, 현재 메뉴 구조인 File, Edit, Build, Measurement, Data, Utilities, Settings, Windows에 맞춘 기능 기반 구조로 재배치한다. 리팩터링은 SOLID 원칙을 적용하되, 기존 WebAssembly 빌드와 JavaScript embind API, VTK 렌더링 동작을 깨뜨리지 않는 점진적 방식으로 진행한다.

참조 문서:

- WikiDocs 6.2. 프로젝트 구조와 코드 조직화: https://wikidocs.net/275509
- WikiDocs 6.3. SOLID 원칙: https://wikidocs.net/347333

## 2. 적용 기준

### 2.1 기능 기반 구조 기준

기능 기반 구조는 관련 파일을 기능 단위로 모아 배치하는 방식이다. 이 프로젝트에서는 사용자가 실제로 접근하는 상위 기능이 메뉴 구조에 이미 드러나 있으므로, 메뉴 항목을 기능 경계의 1차 기준으로 삼는다.

적용 규칙:

- ImGui 직접 호출은 `src/ui` 아래에 둔다.
- 메뉴 항목이 호출하는 기능 로직은 메뉴명과 같은 디렉터리에 둔다.
- 기능 모듈은 외부에 명확한 public API 또는 command/service facade를 제공한다.
- 기능 모듈 간 직접 참조를 줄이고, 공통 타입과 얇은 인터페이스는 `src/common`, `src/core`, `src/atoms/domain` 같은 shared 영역에 둔다.
- 구조 변경은 한 번에 전체 이동하지 않고, 호환 wrapper를 둔 상태에서 메뉴별로 이동한다.

### 2.2 SOLID 적용 기준

- SRP: UI 렌더링, 사용자 명령 해석, 도메인 상태 변경, VTK actor 갱신, 파일 시스템 접근을 각각 다른 변경 이유로 보고 분리한다.
- OCP: 파일 포맷, measurement mode, data visualization mode, window layout preset은 switch 문 확장보다 전략 또는 command 등록 방식으로 확장한다.
- LSP: 공통 인터페이스를 구현하는 객체는 no-op 또는 예외로 계약을 깨지 않도록 한다. 필요한 동작만 가진 작은 인터페이스로 나눈다.
- ISP: `AtomsTemplate* parent`, `App::Instance()`, `VtkViewer::Instance()`처럼 너무 많은 권한을 주는 의존성을 `IProgressReporter`, `IRenderInvalidator`, `ISceneActorGateway`, `IWindowController`, `ISettingsStore` 등으로 쪼갠다.
- DIP: 메뉴 기능과 도메인 서비스는 ImGui, Emscripten, VTK 구체 구현에 직접 의존하지 않고, composition root에서 concrete adapter를 주입한다.

## 3. 현재 구조 진단

### 3.1 주요 결합 지점

- `src/app.cpp`
  - DockSpace 구성, 메뉴 렌더링, window visibility flag, layout preset, focus request, progress popup, 설정 저장/복원이 한 파일에 집중되어 있다.
  - File, Edit, Build, Measurement, Data, Utilities, Settings, Windows 메뉴의 ImGui 코드와 기능 호출이 같은 함수에 섞여 있다.

- `src/file_loader.cpp`
  - 브라우저 파일 선택, WASM FS chunk write, import routing, background thread, parser apply callback, export, warning popup 렌더링이 한 클래스에 섞여 있다.
  - `App`, `MeshManager`, `VtkViewer`, `AtomsTemplate`, `ChargeDensityUI`에 직접 연결되어 있다.

- `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h`
  - atom/bond/cell 편집, builder, BZ plot, measurement, charge density bridge, renderer bridge, ModelTree 동기화, ImGui window wrapper가 한 facade에 많이 모여 있다.
  - 이미 `atoms/domain`, `atoms/infrastructure`, `atoms/ui`가 일부 분리되어 있으나, UI 폴더가 `src/ui`가 아니라 `src/atoms/ui`에 있고 상위 facade의 책임이 크다.

- `src/vtk_viewer.cpp`, `src/vtk_viewer.h`
  - VTK 렌더링 엔진, ImGui viewer window, toolbar 호출, mouse input bridge, measurement picking이 섞여 있다.

- `src/model_tree.cpp`, `src/mesh_detail.cpp`, `src/mesh_group_detail.cpp`, `src/toolbar.cpp`
  - ImGui UI와 MeshManager/VtkViewer/AtomsTemplate 기능 호출이 직접 결합되어 있다.

- `src/font_manager.cpp`
  - font atlas 관리와 icon preview ImGui 대량 렌더링 코드가 함께 있다. preview 코드는 개발용 UI로 분리 후보이다.

### 3.2 빌드 구조 주의점

루트 `CMakeLists.txt`는 컨테이너 내부 경로인 `webassembly/src/...`를 기준으로 source file을 나열한다. `build-wasm-windows.bat`는 기본 `SRC_DIR=src`를 `/work/webassembly/src`로 마운트한다. 따라서 실제 파일 이동은 로컬 `src`에서 수행하되, CMake source list는 컨테이너 내부의 `webassembly/src/...` 경로 기준으로 함께 갱신해야 한다.

## 4. 목표 디렉터리 구조

1차 목표 구조:

```text
src/
  ui/
    app_shell/
    menu/
    dialogs/
    windows/
    widgets/
    file/
    edit/
    build/
    measurement/
    data/
    utilities/
    settings/
    viewer/
    icons/

  file/
    application/
    domain/
    infrastructure/

  edit/
    application/
    domain/

  build/
    application/
    domain/

  measurement/
    application/
    domain/
    infrastructure/

  data/
    application/
    domain/
    infrastructure/

  utilities/
    application/
    brillouin_zone/

  settings/
    application/
    domain/
    infrastructure/

  windows/
    application/
    domain/

  viewer/
    application/
    infrastructure/

  mesh/
    application/
    domain/
    infrastructure/

  atoms/
    domain/
    infrastructure/

  common/
  config/
  enum/
  macro/
```

설계 의도:

- `src/ui`는 ImGui를 알고, 기능 command/service를 호출한다.
- `src/file`, `src/edit`, `src/build`, `src/measurement`, `src/data`, `src/utilities`, `src/settings`, `src/windows`는 메뉴에 대응되는 기능 모듈이다.
- `src/viewer`, `src/mesh`, `src/atoms`는 여러 메뉴 기능이 공유하는 하위 도메인과 인프라 모듈이다.
- `src/common`, `src/config`, `src/enum`, `src/macro`는 기존 공통 영역으로 유지하되, enum은 가능한 한 각 기능 내부 enum으로 점진 이동한다.

## 5. 의존성 규칙

허용 방향:

```text
ui -> feature/application -> feature/domain
ui -> windows/application
feature/application -> shared domain interfaces
feature/infrastructure -> feature/application interfaces
viewer/infrastructure -> viewer/application interfaces
```

금지 방향:

```text
feature/domain -> ui
feature/domain -> ImGui
feature/domain -> App singleton
feature/application -> ImGui
file/application -> concrete VtkViewer
measurement/domain -> concrete VtkViewer
data/domain -> concrete VtkViewer
```

전환기 예외:

- 기존 singleton은 한 번에 제거하지 않는다.
- 초기에는 `LegacyAtomsTemplateAdapter`, `LegacyFileLoaderAdapter`, `LegacyVtkViewerAdapter`처럼 기존 singleton 호출을 감싸는 adapter를 둔다.
- 새 UI는 adapter의 작은 인터페이스만 의존하고, adapter 내부에서만 기존 singleton을 호출한다.

## 6. 기능별 목표 설계

### 6.1 UI 계층

대상:

- `src/app.cpp`의 `renderDockSpaceAndMenu()`, `renderImGuiWindows()`
- `src/atoms/ui/*`
- `src/model_tree.cpp`
- `src/mesh_detail.cpp`
- `src/mesh_group_detail.cpp`
- `src/toolbar.cpp`
- `src/test_window.cpp`
- `src/custom_ui.*`
- `src/vtk_viewer.cpp`의 ImGui window wrapper와 popup 코드
- `src/file_loader.cpp`의 modal popup 코드
- `src/font_manager.cpp`의 icon preview 코드

목표:

- ImGui 호출을 `src/ui` 아래로 모은다.
- 각 UI component는 상태를 직접 소유하기보다 view model 또는 feature service를 통해 읽고 쓴다.
- 메뉴 렌더링은 `src/ui/menu`에 두고, 메뉴 항목은 command 객체나 action facade만 호출한다.

주요 산출물:

- `src/ui/app_shell/app_shell.h/cpp`
- `src/ui/app_shell/dockspace_host.h/cpp`
- `src/ui/menu/main_menu_bar.h/cpp`
- `src/ui/dialogs/about_dialog.h/cpp`
- `src/ui/dialogs/progress_dialog.h/cpp`
- `src/ui/windows/window_renderer.h/cpp`
- `src/ui/viewer/viewer_window.h/cpp`
- `src/ui/viewer/background_color_dialog.h/cpp`
- `src/ui/file/structure_import_dialogs.h/cpp`
- `src/ui/file/export_warning_dialog.h/cpp`

### 6.2 File 기능

현재 메뉴 항목:

- Open Structure File
- Export Structure: XSF, CIF, MOL
- Integrate XSF는 주석 처리되어 있으나 향후 File 기능으로 유지

목표:

- browser file dialog, WASM FS, parser routing, import transaction, export를 분리한다.
- format별 parser와 exporter를 registry 방식으로 관리해 포맷 추가 시 기존 switch 변경을 최소화한다.
- UI popup은 `src/ui/file`, 파일 기능은 `src/file`에 둔다.

주요 산출물:

- `src/file/application/file_actions.h/cpp`
- `src/file/application/structure_import_service.h/cpp`
- `src/file/application/structure_export_service.h/cpp`
- `src/file/application/import_transaction.h/cpp`
- `src/file/application/file_format_registry.h/cpp`
- `src/file/infrastructure/emscripten_file_dialog.h/cpp`
- `src/file/infrastructure/wasm_file_system.h/cpp`
- `src/file/infrastructure/mesh_file_loader.h/cpp`
- `src/file/infrastructure/structure_parsers/*`
- `src/file/domain/structure_file_format.h`
- `src/file/domain/export_format.h`

초기 adapter:

- `FileActions`는 기존 `FileLoader::RequestOpenStructureImport()`와 `FileLoader::ExportStructure()`를 호출한다.
- 이후 `FileLoader` 내부 책임을 service와 infrastructure adapter로 이동한다.

### 6.3 Edit 기능

현재 메뉴 항목:

- Atoms
- Bonds
- Cell

목표:

- atom/bond/cell 편집 command를 `src/edit`에 둔다.
- edit UI는 `src/ui/edit`에 두고, domain mutation은 `EditService`를 통해 수행한다.
- `AtomsTemplate::RequestEditorSection()`은 전환기 wrapper로 유지하고, 최종적으로 `EditActions`가 section focus와 edit service를 분리한다.

주요 산출물:

- `src/edit/application/edit_actions.h/cpp`
- `src/edit/application/atom_edit_service.h/cpp`
- `src/edit/application/bond_edit_service.h/cpp`
- `src/edit/application/cell_edit_service.h/cpp`
- `src/edit/domain/atom_selection.h`
- `src/edit/domain/edit_result.h`
- `src/ui/edit/atom_editor_panel.h/cpp`
- `src/ui/edit/bond_editor_panel.h/cpp`
- `src/ui/edit/cell_info_panel.h/cpp`

### 6.4 Build 기능

현재 메뉴 항목:

- Add atoms
- Bravais Lattice Templates

목표:

- 원자 추가와 Bravais lattice template 생성을 `src/build`에 둔다.
- Periodic Table과 Bravais Lattice ImGui panel은 `src/ui/build`로 이동한다.
- element database, crystal system, crystal structure 같은 공통 atomistic domain은 `src/atoms/domain`에 유지하거나 `src/build/domain`으로 이동할지 파일별로 판단한다.

주요 산출물:

- `src/build/application/build_actions.h/cpp`
- `src/build/application/atom_creation_service.h/cpp`
- `src/build/application/bravais_lattice_service.h/cpp`
- `src/build/domain/bravais_lattice_template.h`
- `src/ui/build/periodic_table_panel.h/cpp`
- `src/ui/build/bravais_lattice_panel.h/cpp`

### 6.5 Measurement 기능

현재 메뉴 항목:

- Distance
- Angle
- Dihedral
- Geometric Center
- Center of Mass

목표:

- measurement mode 상태, atom picking workflow, 계산 로직, overlay actor spec을 `src/measurement`로 이동한다.
- ImGui overlay는 `src/ui/measurement`에 둔다.
- VTK actor 생성과 표시 갱신은 `IMeasurementOverlayRenderer` 같은 작은 인터페이스 뒤로 숨긴다.

주요 산출물:

- `src/measurement/domain/measurement_mode.h`
- `src/measurement/domain/measurement_item.h`
- `src/measurement/domain/measurement_calculator.h/cpp`
- `src/measurement/application/measurement_service.h/cpp`
- `src/measurement/application/measurement_actions.h/cpp`
- `src/measurement/infrastructure/vtk_measurement_overlay_renderer.h/cpp`
- `src/ui/measurement/measurement_menu_state.h`
- `src/ui/measurement/measurement_overlay_panel.h/cpp`

전환기 adapter:

- `MeasurementActions`는 초기에는 `AtomsTemplate::EnterMeasurementMode()`를 호출한다.
- 계산 로직이 옮겨진 뒤에는 `AtomsTemplate`이 `MeasurementService`를 소유하거나 주입받는다.

### 6.6 Data 기능

현재 메뉴 항목:

- Isosurface
- Surface
- Volumetric
- Plane
- Magnetization Arrow

목표:

- charge density, grid data, isosurface/surface/volume/slice/magnetization arrow 기능을 `src/data`로 모은다.
- `ChargeDensityUI`의 ImGui panel은 `src/ui/data`로 이동한다.
- renderer는 `data/infrastructure`에 두고, UI는 renderer 구현을 직접 알지 않게 한다.

주요 산출물:

- `src/data/application/data_actions.h/cpp`
- `src/data/application/charge_density_service.h/cpp`
- `src/data/application/slice_view_service.h/cpp`
- `src/data/application/magnetization_arrow_service.h/cpp`
- `src/data/domain/charge_density_grid.h`
- `src/data/domain/grid_display_settings.h`
- `src/data/infrastructure/charge_density_renderer.h/cpp`
- `src/data/infrastructure/magnetization_arrow_renderer.h/cpp`
- `src/ui/data/charge_density_panel.h/cpp`
- `src/ui/data/slice_viewer_panel.h/cpp`
- `src/ui/data/magnetization_arrow_panel.h/cpp`

### 6.7 Utilities 기능

현재 메뉴 항목:

- Brillouin Zone

목표:

- BZ plot 관련 action과 controller를 `src/utilities/brillouin_zone`에 둔다.
- UI panel은 `src/ui/utilities`로 이동한다.
- `special_points`, `BZPlotController`, `BZPlotLayer`는 Build와 분리해 Utilities 기능으로 소유권을 명확히 한다.

주요 산출물:

- `src/utilities/application/utilities_actions.h/cpp`
- `src/utilities/brillouin_zone/bz_plot_service.h/cpp`
- `src/utilities/brillouin_zone/special_points.h`
- `src/utilities/brillouin_zone/bz_plot_layer.h/cpp`
- `src/ui/utilities/brillouin_zone_panel.h/cpp`

### 6.8 Settings 기능

현재 메뉴 항목:

- Node Tooltip
- Viewer FPS Overlay
- Style: Dark, Light, Classic
- Background Color
- Font Size: small, medium, large
- Full Screen

목표:

- UI style, font size, node tooltip, FPS overlay, background color, full screen command를 `src/settings`에 둔다.
- ImGui style 적용 코드와 browser localStorage/IDBFS 접근을 분리한다.
- `SettingsActions`가 필요한 작은 인터페이스만 사용하도록 한다.

주요 산출물:

- `src/settings/application/settings_actions.h/cpp`
- `src/settings/application/ui_style_service.h/cpp`
- `src/settings/application/viewer_settings_service.h/cpp`
- `src/settings/domain/color_style.h`
- `src/settings/domain/font_size_preset.h`
- `src/settings/infrastructure/browser_settings_store.h/cpp`
- `src/settings/infrastructure/idbfs_imgui_settings_store.h/cpp`
- `src/ui/settings/settings_menu.h/cpp`
- `src/ui/settings/background_color_dialog.h/cpp`

### 6.9 Windows 기능

현재 메뉴 항목:

- Viewer
- Model Tree
- Created Atoms
- Bonds Management
- Cell Information
- Periodic Table
- Crystal Templates
- Brillouin Zone Plot
- Charge Density Viewer
- 2D Slice Viewer
- Magnetization Arrow Viewer
- Full Dockspace
- Layout 1, Layout 2, Layout 3, Reset

목표:

- window visibility, focus request, layout preset, persisted window state를 `src/windows`에 둔다.
- `App`의 `m_bShow...` flag를 `WindowState` 또는 `WindowRegistry`로 이동한다.
- `src/ui/windows/window_menu.h/cpp`는 registry를 읽어 checkbox와 layout button만 그린다.

주요 산출물:

- `src/windows/domain/window_id.h`
- `src/windows/domain/window_state.h/cpp`
- `src/windows/application/window_registry.h/cpp`
- `src/windows/application/window_actions.h/cpp`
- `src/windows/application/layout_preset_service.h/cpp`
- `src/windows/application/focus_service.h/cpp`
- `src/ui/windows/window_menu.h/cpp`
- `src/ui/windows/window_host.h/cpp`

## 7. 파일 이동 및 분리 후보

| 현재 파일 | 목표 위치 | 작업 방식 |
| --- | --- | --- |
| `src/app.h/cpp` | `src/ui/app_shell`, `src/windows`, `src/settings`, 얇은 `src/app.*` | App은 composition root와 lifecycle만 남긴다. |
| `src/file_loader.h/cpp` | `src/file/application`, `src/file/infrastructure`, `src/ui/file` | popup, dialog, import/export service, WASM FS adapter를 분리한다. |
| `src/atoms/ui/periodic_table_ui.*` | `src/ui/build/periodic_table_panel.*` | ImGui code만 이동하고 service 호출로 변경한다. |
| `src/atoms/ui/bravais_lattice_ui.*` | `src/ui/build/bravais_lattice_panel.*` | Bravais domain/service와 UI를 분리한다. |
| `src/atoms/ui/atom_editor_ui.*` | `src/ui/edit/atom_editor_panel.*` | atom edit command 호출 방식으로 변경한다. |
| `src/atoms/ui/bond_ui.*` | `src/ui/edit/bond_editor_panel.*` | bond edit service와 연결한다. |
| `src/atoms/ui/cell_info_ui.*` | `src/ui/edit/cell_info_panel.*` | cell edit service와 연결한다. |
| `src/atoms/ui/charge_density_ui.*` | `src/ui/data/*`, `src/data/application/*` | UI state와 data service를 분리한다. |
| `src/atoms/ui/bz_plot_ui.*` | `src/ui/utilities/brillouin_zone_panel.*` | BZ service를 `src/utilities`로 분리한다. |
| `src/atoms/atoms_template.h/cpp` | `src/atoms/domain`, `src/build`, `src/edit`, `src/measurement`, `src/data`, `src/utilities` | 전환기 facade를 유지하며 기능별로 책임을 추출한다. |
| `src/vtk_viewer.h/cpp` | `src/viewer/infrastructure`, `src/ui/viewer` | VTK engine과 ImGui viewer window를 분리한다. |
| `src/toolbar.h/cpp` | `src/ui/viewer/toolbar.*`, 관련 command는 `src/viewer/application` | toolbar는 UI, 실제 명령은 service로 이동한다. |
| `src/model_tree.h/cpp` | `src/ui/windows/model_tree_window.*`, domain은 `src/mesh` 또는 `src/windows` | tree UI와 model mutation을 분리한다. |
| `src/mesh_detail.h/cpp` | `src/ui/data/mesh_detail_panel.*`, `src/mesh/application` | mesh property edit service로 변경한다. |
| `src/mesh_group_detail.h/cpp` | `src/ui/data/mesh_group_detail_panel.*` | MeshGroup 조회/수정 service를 도입한다. |
| `src/font_manager.h/cpp` | `src/ui/fonts`, `src/ui/icons`, `src/settings/application` | font loading과 icon preview window를 분리한다. |
| `src/icon/*` | `src/ui/icons/*` | include 경로를 일괄 갱신한다. |
| `src/atoms/infrastructure/file_io_manager.*`, parser류 | `src/file/infrastructure/structure_parsers` 또는 `src/atoms/infrastructure` 유지 | parser가 atom domain에 강하게 묶인 부분을 확인한 뒤 이동한다. |
| `src/atoms/infrastructure/charge_density_renderer.*` | `src/data/infrastructure` | Data 기능 renderer로 소유권을 이동한다. |
| `src/atoms/infrastructure/magnetization_arrow_renderer.*` | `src/data/infrastructure` | Magnetization Arrow 기능으로 이동한다. |
| `src/atoms/domain/bz_plot.*`, `special_points.h` | `src/utilities/brillouin_zone` | Utilities 기능으로 이동한다. |

## 8. 단계별 실행 계획

### Phase 0. 기준선 확보

작업:

- `src`의 현재 파일 목록, ImGui 사용 위치, singleton 직접 참조 위치를 inventory로 저장한다.
- `build-wasm-windows.bat` 기본 빌드가 성공하는지 확인한다.
- 주요 수동 smoke test 시나리오를 정리한다.

검증:

- Release WASM build 성공
- 앱 기동
- 기본 Viewer 표시
- File 메뉴에서 구조 파일 import
- Edit, Build, Measurement, Data, Utilities, Settings, Windows 메뉴 클릭 smoke test

완료 기준:

- 기준선 빌드 로그와 smoke test 결과가 문서화되어 있다.
- 이후 phase에서 비교할 수 있는 변경 전 동작 목록이 있다.

### Phase 1. 아키텍처 골격 추가

작업:

- 목표 디렉터리를 생성한다.
- 기능별 `application`, `domain`, `infrastructure` 하위 폴더를 준비한다.
- 작은 인터페이스를 먼저 추가한다.
  - `IRenderInvalidator`
  - `IProgressReporter`
  - `IWindowController`
  - `ISettingsStore`
  - `ISceneActorGateway`
  - `IFileDialog`
  - `IStructureImportService`
  - `IStructureExportService`
- 기존 singleton 호출을 감싸는 legacy adapter를 만든다.
- CMake source list를 새 파일 추가만 반영한다.

검증:

- 새 interface와 adapter 추가 후 기존 동작 변경 없이 빌드된다.
- 기존 public embind 함수 이름이 유지된다.

완료 기준:

- 새 구조를 사용해도 기존 `App`, `FileLoader`, `AtomsTemplate`, `VtkViewer`는 그대로 동작한다.

### Phase 2. App UI shell 분리

작업:

- `App::renderDockSpaceAndMenu()`에서 메뉴 렌더링을 `src/ui/menu/main_menu_bar`로 추출한다.
- About dialog와 progress popup을 `src/ui/dialogs`로 이동한다.
- DockSpace와 layout button UI를 `src/ui/app_shell`로 분리한다.
- `App`은 frame lifecycle과 dependency composition만 담당하도록 줄인다.

검증:

- 메뉴 항목 표시 순서와 label이 기존과 동일하다.
- Layout 1, Layout 2, Layout 3, Reset 동작이 유지된다.
- progress popup 표시 중 Viewer render pause 동작이 유지된다.

완료 기준:

- `src/app.cpp`에서 직접 `ImGui::BeginMenu`, `ImGui::MenuItem` 호출이 제거되거나 최소화되어 있다.

### Phase 3. Windows와 Settings 기능 분리

작업:

- `m_bShow...` window flag를 `WindowState`로 이동한다.
- layout preset, focus request, reset window geometry를 `LayoutPresetService`와 `FocusService`로 이동한다.
- `SaveImGuiIniFile()`와 `LoadImGuiIniFile()`의 window visibility 저장/복원을 `windows`와 `settings` 책임으로 나눈다.
- style, font size, node tooltip, FPS overlay, background color, full screen command를 `SettingsActions`로 이동한다.

검증:

- 저장된 window visibility key와 legacy group key 호환성이 유지된다.
- Style, Font Size 변경이 localStorage에 유지된다.
- Node Tooltip, Viewer FPS Overlay toggle이 기존과 동일하게 작동한다.

완료 기준:

- Window menu UI는 `WindowActions`만 호출한다.
- Settings menu UI는 `SettingsActions`만 호출한다.

### Phase 4. File 기능 분리

작업:

- `FileLoader`의 UI popup 렌더링을 `src/ui/file`로 이동한다.
- `RequestOpenStructureImport`, `OpenStructureFileBrowser`, `HandleStructureFile` 계열을 `StructureImportService`와 `EmscriptenFileDialog`로 분리한다.
- `ExportStructure`, `IntegrateXSF`를 `StructureExportService`로 이동한다.
- format별 parser routing을 `FileFormatRegistry`로 분리한다.
- embind entry는 기존 이름을 유지하고 새 service로 위임한다.

검증:

- `.xsf`, `.cif`, `.mol`, `.chgcar`, `POSCAR`, `CONTCAR`, `.fdf` import smoke test
- XSF grid import confirm popup 동작
- import 실패 popup과 replace scene rollback 동작
- XSF/CIF/MOL export download 동작

완료 기준:

- `FileLoader`는 legacy facade 또는 embind bridge 수준으로 축소되어 있다.
- File menu UI가 `FileActions`를 통해서만 기능을 호출한다.

### Phase 5. Build와 Edit 기능 분리

작업:

- `PeriodicTableUI`, `BravaisLatticeUI`를 `src/ui/build`로 이동한다.
- `AtomEditorUI`, `BondUI`, `CellInfoUI`를 `src/ui/edit`로 이동한다.
- `AtomsTemplate::RequestBuilderSection()`과 `RequestEditorSection()`을 `BuildActions`, `EditActions`로 감싼다.
- atom 생성, bond 생성/갱신, cell 편집 로직을 service로 이동한다.
- UI panel은 service의 view model을 받고 command를 호출하도록 변경한다.

검증:

- Add atoms panel에서 원자 추가/선택/삭제
- Bravais lattice template 생성
- Atom/Bond/Cell 편집 변경 사항 적용
- ModelTree와 VTK actor visibility 동기화

완료 기준:

- `src/atoms/ui` 디렉터리의 Build/Edit UI 파일이 `src/ui`로 이동되어 있다.
- Build/Edit menu UI가 `AtomsTemplate` 직접 호출 대신 feature actions를 호출한다.

### Phase 6. Measurement 기능 분리

작업:

- `MeasurementMode`, `MeasurementType`, measurement item, picked atom state를 `src/measurement/domain`으로 이동한다.
- 거리/각도/이면각/geometric center/center of mass 계산을 `MeasurementCalculator`로 분리한다.
- picking workflow를 `MeasurementService`로 이동한다.
- overlay actor 생성은 `VTKMeasurementOverlayRenderer` adapter로 분리한다.
- measurement overlay ImGui 코드는 `src/ui/measurement`로 이동한다.

검증:

- 각 measurement mode 진입/해제
- atom picking 및 빈 공간 클릭 처리
- overlay label 표시/삭제/visibility toggle
- drag selection mode 동작

완료 기준:

- measurement domain/application 코드가 ImGui를 include하지 않는다.
- measurement service가 `VtkViewer::Instance()`를 직접 호출하지 않는다.

### Phase 7. Data 기능 분리

작업:

- `ChargeDensityUI`를 UI panel과 data service로 분리한다.
- `ChargeDensityRenderer`, `MagnetizationArrowRenderer`, grid display state를 `src/data`로 이동한다.
- Data menu request를 `DataActions`로 대체한다.
- MeshDetail의 volume/surface/plane 관련 UI와 MeshManager shared setting 접근을 service로 분리한다.

검증:

- Isosurface, Surface, Volumetric, Plane panel focus/open
- CHGCAR grid load 후 charge density viewer 표시
- 2D Slice Viewer 표시
- Magnetization Arrow Viewer 표시
- volume window/level sync

완료 기준:

- Data menu UI가 `DataActions`만 호출한다.
- data domain/application 코드가 ImGui를 include하지 않는다.

### Phase 8. Utilities 기능 분리

작업:

- BZ plot UI를 `src/ui/utilities`로 이동한다.
- `BZPlotController`, `special_points`, `BZPlotLayer`의 소유 위치를 `src/utilities/brillouin_zone`으로 이동한다.
- Utilities menu request를 `UtilitiesActions`로 대체한다.

검증:

- Brillouin Zone menu open/focus
- path parser와 special point 선택
- BZ actor 생성/삭제

완료 기준:

- Utilities menu UI가 `UtilitiesActions`만 호출한다.
- BZ plot 기능이 Build/Edit/AtomsTemplate에 불필요하게 묶여 있지 않다.

### Phase 9. Viewer, Mesh, 공통 UI 정리

작업:

- `VtkViewer::Render()`의 ImGui window code를 `ViewerWindow`로 이동하고, VTK render engine은 `src/viewer/infrastructure`에 둔다.
- `Toolbar`를 `src/ui/viewer`로 이동하고 command 호출을 service로 바꾼다.
- `ModelTree`, `MeshDetail`, `MeshGroupDetail`의 ImGui code를 `src/ui/windows` 또는 `src/ui/data`로 이동한다.
- `FontManager`에서 icon preview window를 `src/ui/icons`로 분리한다.
- `src/icon`은 `src/ui/icons`로 이동한다.

검증:

- Viewer render texture 표시
- mouse/keyboard interaction
- toolbar display/projection mode
- ModelTree selection/delete/visibility
- MeshDetail property edit
- font loading 및 icon preview debug build

완료 기준:

- Viewer engine과 ImGui viewer window가 분리되어 있다.
- UI 계층 외 파일의 `#include <imgui.h>`가 합리적인 예외만 남는다.

### Phase 10. Legacy facade 축소 및 정리

작업:

- `AtomsTemplate`, `FileLoader`, `App`, `VtkViewer`에 남은 legacy wrapper를 제거하거나 compatibility facade로 명확히 이름 붙인다.
- public API와 embind API를 문서화한다.
- include path, namespace, CMake source list를 정리한다.
- 불필요한 friend 선언과 broad parent pointer를 제거한다.

검증:

- 전체 WASM build
- smoke test 전체 재실행
- `rg "#include <imgui.h>" src`로 UI boundary 확인
- `rg "::Instance\\(\\)" src`로 singleton 의존 감소 확인

완료 기준:

- 메뉴 기능별 디렉터리와 `src/ui` 경계가 코드상 강제된다.
- 새 기능 추가 시 메뉴 action, feature service, UI panel 위치가 예측 가능하다.

## 9. 우선순위

1. `App` 메뉴와 window/settings state 분리
2. `FileLoader` UI popup과 file 기능 분리
3. `src/atoms/ui`를 `src/ui` 아래로 이동
4. `AtomsTemplate`에서 Build/Edit/Measurement/Data/Utilities service 추출
5. `VtkViewer`, `Toolbar`, `ModelTree`, `MeshDetail` UI와 기능 분리
6. legacy singleton facade 제거

이 순서가 적합한 이유는 메뉴와 UI 경계를 먼저 세워야 이후 기능 분리 작업의 목표 호출 지점이 흔들리지 않기 때문이다.

## 10. 리스크와 대응

| 리스크 | 영향 | 대응 |
| --- | --- | --- |
| 대량 파일 이동으로 include path와 CMake list 누락 | 빌드 실패 | phase별로 이동 파일 수를 제한하고 각 phase마다 빌드한다. |
| singleton 직접 호출 제거 중 초기화 순서 변경 | 런타임 오류 | composition root를 먼저 만들고 legacy adapter로 초기화 순서를 보존한다. |
| ImGui window title 변경 | 저장된 docking layout 깨짐 | window title string은 별도 `WindowId`/title registry로 관리하고 기존 title을 유지한다. |
| File import background thread와 main runtime callback 변경 | import 실패 또는 race | Phase 4에서 thread/apply callback 경로를 가장 작게 쪼개고 smoke test를 format별로 수행한다. |
| AtomsTemplate 분리 중 renderer/domain 동기화 누락 | actor visibility, selection 불일치 | `IRenderInvalidator`, `ISceneActorGateway`, batch update adapter를 먼저 도입한다. |
| Measurement picking과 Viewer input 경계 변경 | picking regression | Measurement phase 전후에 클릭/drag/manual pick smoke test를 고정한다. |
| Data feature와 MeshManager shared volume setting 결합 | volume UI sync regression | Mesh display setting service를 먼저 도입하고 UI cache와 shared state sync 테스트를 둔다. |

## 11. 검증 체크리스트

빌드:

- `build-wasm-windows.bat`
- 필요 시 `BUILD_TARGET=vscode build-wasm-windows.bat`
- Linux 환경에서는 `SRC_DIR=src BUILD_TARGET=web ./build-wasm-linux.sh`

정적 점검:

- `rg "#include <imgui.h>|#include \"imgui" src`
- `rg "ImGui::" src`
- `rg "::Instance\\(\\)" src`
- `rg "webassembly/src" CMakeLists.txt`

수동 smoke test:

- 앱 기동 후 Viewer 표시
- File: structure import, grid import, export warning, export download
- Edit: Atoms/Bonds/Cell window open, edit apply
- Build: Add atoms, Bravais template
- Measurement: Distance, Angle, Dihedral, Geometric Center, Center of Mass
- Data: Isosurface, Surface, Volumetric, Plane, Magnetization Arrow
- Utilities: Brillouin Zone
- Settings: style, font size, node tooltip, FPS overlay, background color, full screen
- Windows: visibility toggle, layout presets, reset docking, focus

## 12. 완료 정의

리팩터링 완료 조건:

- ImGui 직접 호출이 `src/ui` 아래 또는 명시된 transitional adapter에만 남아 있다.
- File, Edit, Build, Measurement, Data, Utilities, Settings, Windows 기능 호출 진입점이 각각 `src/<menu>/application/*Actions` 또는 동등한 facade로 정리되어 있다.
- 각 기능 모듈의 domain/application 코드는 ImGui를 include하지 않는다.
- VTK/Emscripten 구체 구현은 infrastructure 또는 adapter에 갇혀 있다.
- 기존 embind API와 주요 메뉴 동작이 유지된다.
- 새 파일 추가 위치와 의존성 규칙이 문서화되어 있다.

## 13. 첫 번째 실제 작업 제안

가장 작은 첫 PR 또는 첫 커밋 범위:

1. `src/windows/domain/window_id.h`, `src/windows/domain/window_state.h/cpp` 추가
2. `src/ui/menu/main_menu_bar.h/cpp` 추가
3. `App::renderDockSpaceAndMenu()`에서 menu bar 부분만 `MainMenuBar`로 추출
4. 기존 `m_bShow...` flag는 아직 `App`에 두고, `MainMenuBarContext`로 참조 전달
5. CMake source list 갱신
6. build 및 메뉴 smoke test

이 범위는 화면 동작을 거의 바꾸지 않으면서 UI와 메뉴 action 분리의 첫 경계를 만든다.
