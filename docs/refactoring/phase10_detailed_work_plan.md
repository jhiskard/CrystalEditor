# Phase 10 세부 작업계획서 - Viewer, Mesh, 공통 UI 정리

작성일: 2026-08-26

상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`  
기준 결과 평가서: `docs/refactoring/phase9_detailed_work_result.md`  
전환기 잔여부 추적 문서: `docs/refactoring/transitional_residuals_tracking.md`  
대상 범위: Phase 10. Viewer, Mesh, 공통 UI 정리

Phase 번호 참고: 통합 계획서 기준 Phase 10은 `Viewer, Mesh, 공통 UI 정리` 단계이다. Phase 11은 `Legacy facade 축소 및 정리` 단계로 남겨 두되, Phase 10에서 직접 만진 잔여부는 다시 Phase 11로 밀어내지 않는 것을 원칙으로 한다.

## 0. 별도 대화창 실행 지시문

다음 대화창에서 Phase 10을 바로 수행할 때는 아래 문장을 사용한다.

```text
docs/refactoring/phase10_detailed_work_plan.md를 기준으로 Phase 10 작업을 실행한다.
Phase 9 결과 평가서와 docs/refactoring/transitional_residuals_tracking.md를 기준선으로 삼고,
기존 사용자 변경을 되돌리지 말며, 먼저 P10-0과 P10-1 기준선 inventory를 작성한 뒤
Viewer, Mesh, 공통 UI 책임을 작게 분리한다.

Phase 10의 직접 종료 목표는 전환기 잔여부 추적 문서에서 Phase 10 제거 예정으로 명시된
P6-BE-07, P7-MEAS-03, P7-MEAS-05, P7-MEAS-06, P7-MEAS-07,
P8-DATA-03, P8-DATA-04, P9-UTIL-02, P9-UTIL-03, P9-UTIL-04,
P9-UTIL-06, P9-UTIL-08의 Viewer/VTK/공통 UI 관련 부분이 남지 않게 하는 것이다.
가능하면 P9-UTIL-08의 folder/domain 정규화까지 완료해 `src/utilities/brillouin_zone`
임시 폴더를 남기지 않는다.

기능 추가가 아니라 책임 분리만 수행한다. main.cpp bootstrap 순서, web/vscode Emscripten
export 계약, embind public API 이름, web/vscode File menu 표시/숨김, progress popup,
MemFS 파일 전달, window.vscodeApi exportFile postMessage 우선 동작, browser download fallback,
/api/integrate-xsf 계약은 변경하지 않는다.

Phase 5 File, Phase 6 Build/Edit, Phase 7 Measurement, Phase 8 Data, Phase 9 Utilities 계약과
잔여부를 악화시키지 말고, Phase 10에서 직접 건드린 잔여부는 Closed 또는 Superseded로
정리한다. 불가피하게 남는 항목이 있으면 Phase 10 completed로 판정하지 말고 blocker와
현재 라인번호를 결과서에 기록한다.

신규/수정 C++ 코드에는 한글 Doxygen/계약 보존 주석을 남긴다. About Phase 정보를
Phase 10 completed로 갱신한 뒤 web/vscode build, Docker /workbench, VSCode extension
package/install, Viewer/Mesh/Common UI smoke matrix, Utilities/Data/Measurement regression
smoke, Phase 1 기준 전체 수동 확인 체크리스트, phase10_detailed_work_result.md 작성,
transitional_residuals_tracking.md 갱신까지 진행한다.
```

## 1. 목표

Phase 10의 목표는 Viewer engine, viewer-facing ImGui UI, Toolbar command, scene actor/volume gateway, Mesh volume display control, Measurement/Data/Utilities의 VTK 직접 의존을 공통 Viewer/Mesh 경계로 정리하는 것이다.

완료 후 기대 상태:

- `VtkViewer::Render()`의 ImGui viewer window 책임이 `src/ui/viewer` 또는 동등한 UI 경계로 이동한다.
- `Toolbar`는 `src/ui/viewer`에 위치하고, projection/reset/camera alignment/arrow step 명령은 `viewer/application` facade 또는 service를 통해 수행한다.
- Measurement application public API는 `vtkActor*`, `vtkRenderer*` 같은 VTK raw pointer를 노출하지 않는다.
- Data renderer는 `VtkViewer::Instance()`를 직접 호출하지 않고 viewer infrastructure gateway를 통해 actor/volume/capture/render request를 수행한다.
- BZ controller/layer/actor 생성은 `VTKRenderer` feature-specific method와 vector owner에서 분리된다.
- Mesh volume window/level/shared setting 접근은 Data feature가 아닌 Mesh 또는 Viewer/Mesh 공통 application service가 소유한다.
- `src/utilities/brillouin_zone` 임시 폴더는 가능한 경우 `utilities/domain`, `utilities/application`, `utilities/infrastructure` 구조로 정규화한다.
- Phase 10 완료 판정 전에 Phase 10 제거 예정 전환기 잔여부는 남기지 않는다.

## 2. 보호 계약

아래 계약은 Phase 10에서 변경하지 않는다.

- `src/main.cpp` bootstrap 순서.
- web build의 `createViewer(moduleConfig)` bootstrap.
- vscode build의 `callMain` bootstrap.
- `_onBrowserResize` C linkage, `EMSCRIPTEN_KEEPALIVE`, export symbol.
- CMake web/vscode Emscripten export option과 embind public API 이름.
- 보존할 embind public API 이름:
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
- web build에서 File menu의 `Open Structure File` 표시.
- vscode build에서 File menu의 `Open Structure File` 숨김.
- progress popup 표시와 text update.
- MemFS chunk/file 전달 경로.
- VSCode/WebView export 시 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })` 우선 동작.
- browser Blob download fallback.
- `/api/integrate-xsf` request/response 계약.
- About popup title `About Crystal Viewer`.
- 기존 menu label, window title, docking/window visibility key.

## 3. 기준선

Phase 10은 Phase 9 완료 상태를 기준선으로 삼는다.

- Phase 9는 Utilities/BZ menu, action/service, UI, controller/layer를 `utilities/application`, `utilities/brillouin_zone`, `utilities/infrastructure`, `ui/utilities` 경계로 분리했다.
- Phase 9 결과에서 web/vscode WASM build, Docker `/workbench` HTTP smoke, VSCode extension package/install, artifact contract scan은 PASS였다.
- Browser/VSCode WebView 실제 클릭 기반 수동 확인은 Phase 9 세션에서 수행하지 못해 checklist에 `미수행`으로 남아 있다.
- Phase 9가 남긴 직접 Phase 10 인계 대상은 BZPlotController, BZPlotLayer, VTKRenderer, Toolbar camera alignment의 VTK/VtkViewer coupling이다.
- `transitional_residuals_tracking.md`는 Phase 10 우선 인계 대상을 다음과 같이 지정한다.

Phase 10 필수 closure 대상:

| ID | 현재 성격 | Phase 10 완료 조건 |
| --- | --- | --- |
| P6-BE-07 | Build UI가 `App::UiScale()`/`TextBaseWidth()`에 직접 의존 | UI metrics provider 또는 common UI helper로 이동하고 Build/Edit UI 직접 `App::` sizing 호출 제거 |
| P7-MEAS-03 | Measurement actor factory와 lifecycle이 `AtomsTemplate`에 남음 | actor factory/session을 Measurement infrastructure 또는 viewer infrastructure port 뒤로 이동 |
| P7-MEAS-05 | Measurement application port가 VTK raw pointer를 노출 | picking result/screen rect DTO로 대체하고 application public API에서 VTK raw pointer 제거 |
| P7-MEAS-06 | Measurement overlay actor layer가 `VtkViewer` public method에 묶임 | feature-neutral scene/overlay gateway로 정리하고 Measurement 전용 `VtkViewer` public surface 축소 |
| P7-MEAS-07 | `VtkViewer` event loop가 Measurement routing을 직접 앎 | viewer input dispatcher 또는 handler registry로 이동해 `vtk_viewer.cpp`의 Measurement 직접 호출 제거 |
| P8-DATA-03 | Data renderer가 `VtkViewer::Instance()` 직접 호출 | viewer infrastructure scene/capture/render gateway 주입으로 singleton 직접 호출 제거 |
| P8-DATA-04 | Data volume control이 `MeshDetail` singleton state에 의존 | Mesh volume setting service/store를 Mesh 경계로 승격하고 Data는 DTO/port만 사용 |
| P9-UTIL-02 | BZ controller가 `AtomsTemplate`, `VTKRenderer`, `VtkViewer`, `vtkCamera`에 직접 닿음 | BZ controller가 application/domain DTO와 scene/camera gateway만 사용 |
| P9-UTIL-03 | BZPlotLayer가 VTK actor 등록/제거 side effect 수행 | actor group lifecycle을 viewer infrastructure gateway 또는 BZ render session으로 이동 |
| P9-UTIL-04 | `VTKRenderer`가 BZ actor 생성/삭제/visibility vector owner | BZ actor factory/session을 분리하고 `VTKRenderer`의 feature-specific BZ API/vector 제거 |
| P9-UTIL-06 | Toolbar camera alignment가 `VtkViewer` 직접 호출 | Toolbar는 viewer application action/port만 호출 |
| P9-UTIL-08 | `src/utilities/brillouin_zone`에 domain/application/infrastructure가 혼재 | BZ VTK 경로를 viewer/infrastructure로 분리하고 가능하면 Utilities 하위 폴더를 정규화 |

감시 대상:

- P5-FILE-*는 Phase 10 주 범위가 아니다. host/export/import 계약을 악화시키지 않는다.
- P6-BE-01~06, P6-BE-08은 Phase 10 주 범위가 아니지만 UI metrics, Toolbar, Viewer 변경이 Build/Edit smoke에 영향을 주지 않아야 한다.
- P7-MEAS-01, P7-MEAS-02, P7-MEAS-04는 Phase 11 성격이지만 P7-MEAS-03/05/06/07을 고치는 과정에서 직접 건드리면 함께 축소한다.
- P8-DATA-01, P8-DATA-02, P8-DATA-05, P8-DATA-06은 Phase 11 성격이지만 Data renderer/volume setting 변경으로 악화시키지 않는다.
- P9-UTIL-01, P9-UTIL-05, P9-UTIL-07은 Phase 11 성격이지만 BZ controller/session 변경 시 남은 wrapper 의존이 줄어들면 같이 정리한다.

## 4. 산출물

문서 산출물:

- `docs/refactoring/phase10/inventories/viewer_mesh_common_ui_baseline_inventory_phase10.md`
- `docs/refactoring/phase10/inventories/viewer_vtk_coupling_before_phase10.txt`
- `docs/refactoring/phase10/inventories/mesh_volume_settings_before_phase10.txt`
- `docs/refactoring/phase10/inventories/measurement_viewer_boundary_before_phase10.txt`
- `docs/refactoring/phase10/inventories/data_renderer_scene_boundary_before_phase10.txt`
- `docs/refactoring/phase10/inventories/utilities_bz_viewer_boundary_before_phase10.txt`
- `docs/refactoring/phase10/logs/viewer_mesh_common_ui_boundary_scan_after_phase10.log`
- `docs/refactoring/phase10/logs/residual_closure_scan_after_phase10.log`
- `docs/refactoring/phase10/logs/host_contract_scan_after_phase10.log`
- `docs/refactoring/phase10/logs/build_web_phase10.log`
- `docs/refactoring/phase10/logs/build_vscode_phase10.log`
- `docs/refactoring/phase10/logs/docker_workbench_phase10.log`
- `docs/refactoring/phase10/logs/vscode_extension_package_phase10.log`
- `docs/refactoring/phase10/smoke_tests/viewer_mesh_common_ui_smoke_matrix_phase10.md`
- `docs/refactoring/phase10/smoke_tests/phase1_manual_checklist_phase10.md`
- `docs/refactoring/phase10_detailed_work_result.md`
- 갱신: `docs/refactoring/transitional_residuals_tracking.md`

코드 산출물 후보:

- `src/viewer/domain/picking_result.h`
- `src/viewer/domain/screen_rect.h`
- `src/viewer/domain/camera_state.h`
- `src/viewer/domain/camera_command.h`
- `src/viewer/application/viewer_actions.h/.cpp`
- `src/viewer/application/viewer_input_dispatcher.h/.cpp`
- `src/viewer/application/viewer_camera_service.h/.cpp`
- `src/viewer/application/viewer_gateway_factory.h`
- `src/viewer/infrastructure/legacy_vtk_viewer_adapter.h/.cpp` 확장 또는 대체
- `src/viewer/infrastructure/vtk_scene_gateway.h/.cpp`
- `src/ui/viewer/viewer_window.h/.cpp`
- `src/ui/viewer/toolbar.h/.cpp`
- `src/ui/common/ui_metrics.h/.cpp` 또는 동등한 common UI metrics helper
- `src/mesh/domain/volume_display_settings.h`
- `src/mesh/application/volume_display_settings_service.h/.cpp`
- `src/mesh/application/mesh_detail_actions.h/.cpp`
- `src/mesh/infrastructure/legacy_mesh_detail_gateway.h/.cpp`
- `src/ui/windows/model_tree_window.h/.cpp`
- `src/ui/windows/mesh_detail_panel.h/.cpp`
- `src/ui/windows/mesh_group_detail_panel.h/.cpp`
- `src/measurement/domain/measurement_pick_input.h`
- `src/measurement/infrastructure/vtk_measurement_actor_factory.h/.cpp`
- `src/measurement/infrastructure/vtk_measurement_scene_adapter.h/.cpp`
- `src/utilities/domain/brillouin_zone_options.h`
- `src/utilities/domain/brillouin_zone_mode_state.h`
- `src/utilities/domain/brillouin_zone_calculator.h/.cpp`
- `src/utilities/domain/special_points.h`
- `src/utilities/domain/bz_path_parser.h/.cpp`
- `src/utilities/application/brillouin_zone_controller.h/.cpp`
- `src/utilities/infrastructure/vtk_brillouin_zone_plot_session.h/.cpp`
- `src/utilities/infrastructure/vtk_brillouin_zone_actor_factory.h/.cpp`

후보 파일명은 기존 코드와 충돌하면 조정한다. 새 파일을 만들 때는 CMake source list의 `webassembly/src/...` 경로도 함께 갱신한다.

## 5. 작업 단계

### P10-0. 준비와 작업트리 확인

작업:

- `git status --short`로 기존 사용자 변경을 확인한다.
- Phase 9 결과서와 잔여부 문서를 다시 읽고, Phase 10 closure 대상 ID를 별도 inventory에 복사한다.
- `docs/refactoring/phase10/inventories`, `docs/refactoring/phase10/logs`, `docs/refactoring/phase10/smoke_tests` 디렉터리를 만든다.
- 기존 build/output/log 파일을 삭제하거나 덮어쓸 때는 Phase 10 로그 파일만 대상으로 한다.

권장 명령:

```powershell
git status --short
New-Item -ItemType Directory -Force docs/refactoring/phase10/inventories
New-Item -ItemType Directory -Force docs/refactoring/phase10/logs
New-Item -ItemType Directory -Force docs/refactoring/phase10/smoke_tests
```

완료 기준:

- 기준선 문서와 작업트리 상태를 파악했다.
- 사용자 변경을 되돌리지 않는 작업 범위를 확인했다.

### P10-1. 기준선 inventory 작성

작업:

- Viewer, Toolbar, MeshDetail, MeshGroupDetail, ModelTree, Measurement, Data renderer, Utilities/BZ의 현재 coupling을 저장한다.
- Phase 10 closure 대상이 되는 잔여부별 현재 라인 번호를 inventory에 기록한다.
- 보호 계약 scan을 먼저 저장해 후속 변경 전후 비교 기준으로 삼는다.

권장 scan:

```powershell
rg -n "VtkViewer::Instance|GetActiveCamera|FitViewToVisibleProps|RequestRender|AddActor|RemoveActor|AddVolume|RemoveVolume|CaptureActorImage|AlignCameraToCellAxis|AlignCameraToIcellAxis|SetProjectionMode|ResetView" src/vtk_viewer.* src/toolbar.* src/viewer src/data src/measurement src/utilities src/atoms/infrastructure > docs/refactoring/phase10/inventories/viewer_vtk_coupling_before_phase10.txt

rg -n "MeshDetail::Instance|RenderVolumeControls|SetUiVolumeMeshVisibility|VolumeDisplaySettingsService|m_UiVolume|m_VolumeUseSharedSettings|VolumeDisplaySettings" src/mesh_detail.* src/data src/atoms src/model_tree.cpp > docs/refactoring/phase10/inventories/mesh_volume_settings_before_phase10.txt

rg -n "vtkActor|vtkRenderer|MeasurementActions|HandleClickByPicker|HandleDragSelectionInScreenRect|RenderModeOverlay|AddMeasurementOverlayActor|RemoveMeasurementOverlayActor" src/vtk_viewer.* src/measurement src/viewer > docs/refactoring/phase10/inventories/measurement_viewer_boundary_before_phase10.txt

rg -n "VtkViewer::Instance|ChargeDensityRenderer|MagnetizationArrowRenderer|CaptureActorImage|AddActor|RemoveActor|RequestRender" src/data src/atoms/ui/charge_density_ui.* > docs/refactoring/phase10/inventories/data_renderer_scene_boundary_before_phase10.txt

rg -n "src/utilities/brillouin_zone|utilities/brillouin_zone|BZPlotController|BZPlotLayer|createCompleteBZPlot|clearBZPlot|setBZPlotVisible|m_bzPlotActors|SpecialPointsDatabase|PathParser|vtkCamera|VTKRenderer" src CMakeLists.txt > docs/refactoring/phase10/inventories/utilities_bz_viewer_boundary_before_phase10.txt

rg -n "handleStructureFile|handleXSFGridFile|loadChgcarFile|writeChunk|closeFile|download_text_file|exportFile|post_xsf_to_api|/api/integrate-xsf|createViewer|callMain|_onBrowserResize|window.vscodeApi|showProgressPopup|setProgressPopupText" src app types CMakeLists.txt > docs/refactoring/phase10/inventories/host_contract_before_phase10.txt
```

완료 기준:

- P10 작업 전 inventory가 모두 생성되어 있다.
- Phase 10 완료 후 비교할 수 있는 direct dependency 목록이 있다.

### P10-2. Viewer 공통 DTO와 gateway 경계 정의

작업:

- VTK를 모르는 Viewer domain DTO를 추가한다.
  - picking result: hit 여부, world position, opaque actor handle, modifier key 정보.
  - screen rect: x0/y0/x1/y1, screen height, selection mode.
  - camera command/state: projection, reset, align target, saved camera snapshot.
- `viewer/application`에는 command facade와 dispatcher만 둔다.
- VTK actor/volume/camera/capture처럼 concrete VTK 타입이 필요한 계약은 `viewer/infrastructure`에 둔다.
- 기존 `viewer/application/scene_actor_gateway.h`가 VTK smart pointer를 노출하는 상태라면 `viewer/infrastructure/vtk_scene_gateway.h`로 이동하거나, application 이름에서 제거해 VTK 허용 경계를 분명히 한다.
- `legacy_vtk_viewer_adapter`는 `VtkViewer::Instance()` 호출을 감싸는 최종 adapter로 남기되, 호출자가 직접 singleton을 보지 않게 한다.

완료 기준:

- `viewer/domain`과 `viewer/application` public header가 `<vtk...>`를 include하지 않는다.
- VTK 타입은 `viewer/infrastructure`, feature infrastructure, legacy adapter에만 남는다.
- 새 DTO와 gateway에는 한글 Doxygen으로 경계와 host/renderer 계약 보존 이유가 적혀 있다.

### P10-3. Toolbar를 UI와 Viewer command로 분리

작업:

- `src/toolbar.h/.cpp`를 `src/ui/viewer/toolbar.h/.cpp` 또는 기존 구조와 맞는 UI 경계로 이동한다.
- projection mode, reset view, axis alignment, arrow rotation step 변경을 `viewer/application/ViewerActions` 또는 `ViewerCameraService` 호출로 바꾼다.
- BZ mode 중 reciprocal/cell alignment 선택은 `UtilitiesActions::IsBrillouinZoneModeActive()` 계약을 유지하되, 최종 camera align 호출은 Viewer action을 통한다.
- `App::UiScale()`와 `App::TextBaseWidth()` sizing 호출은 `src/ui/common/ui_metrics.h/.cpp` 같은 common UI helper로 감싼다.
- `src/ui/build/bravais_lattice_ui.cpp`의 `App::UiScale()`/`TextBaseWidth()` 직접 호출도 같은 helper로 바꿔 `P6-BE-07`을 닫는다.
- CMake source list와 include 경로를 갱신한다.

완료 기준:

- `toolbar.cpp` 또는 이동된 Toolbar UI 파일에서 `VtkViewer::Instance()` 직접 호출이 없다.
- `P9-UTIL-06`이 Closed 또는 Superseded로 갱신 가능하다.
- `src/ui/build/bravais_lattice_ui.cpp`에서 `App::UiScale()`/`App::TextBaseWidth()` 직접 호출이 없다.
- `P6-BE-07`이 Closed 또는 Superseded로 갱신 가능하다.

### P10-4. Viewer input dispatcher와 Measurement picking DTO 도입

작업:

- `VtkViewer` event loop에서 Measurement-specific 분기와 `MeasurementActions` 직접 호출을 제거한다.
- VTK picker 결과는 viewer infrastructure에서 `viewer::domain::PickingResult` 또는 Measurement용 DTO로 변환한다.
- Measurement application API는 `vtkActor*`, `vtkRenderer*` 대신 DTO를 받는다.
- actor pointer가 legacy `AtomsTemplate` 식별에 필요하면 application 밖의 infrastructure adapter에서 opaque handle을 VTK pointer로 복원한다.
- drag selection은 `viewer::domain::ScreenRect` 또는 `measurement::domain::MeasurementDragSelection` DTO로 전달한다.
- `VtkViewer`는 feature-neutral `ViewerInputDispatcher` 또는 등록된 input handler만 호출한다.

주의:

- pick hit/empty click 동작, same-element selection, 일반 atom selection, measurement drag selection의 우선순위를 바꾸지 않는다.
- center 계열 Measurement drag selection은 기존 허용 조건을 유지한다.
- 일반 viewer rotate/pan/zoom과 drag rectangle selection의 threshold를 바꾸지 않는다.

완료 기준:

- `src/vtk_viewer.cpp`에서 `MeasurementActions::` 직접 호출이 없다.
- `src/measurement/application` public header에서 `vtkActor`, `vtkRenderer`가 사라진다.
- `P7-MEAS-05`와 `P7-MEAS-07`이 Closed 또는 Superseded로 갱신 가능하다.

### P10-5. Measurement actor factory/session 분리

작업:

- `AtomsTemplate` 내부의 distance/angle/dihedral/center actor factory helper를 `measurement/infrastructure`로 이동한다.
- Measurement item/list state가 Phase 11까지 `AtomsTemplate`에 남아야 하더라도, actor 생성/삭제/visibility 반영은 Measurement infrastructure session 또는 viewer scene gateway를 통해 수행한다.
- `VtkMeasurementOverlayRenderer`가 사용하는 scene access는 feature-neutral `VtkSceneGateway`로 통합한다.
- `VtkViewer` public API 중 Measurement 전용 actor add/remove method는 제거하거나 private/internal path로 축소한다.
- 기존 measurement style, label, visibility toggle, remove 동작은 유지한다.

완료 기준:

- `AtomsTemplate`에는 Measurement actor geometry/VTK factory body가 남지 않고 service/session 호출만 남는다.
- Measurement overlay actor 등록/삭제는 feature-neutral scene gateway를 통한다.
- `P7-MEAS-03`과 `P7-MEAS-06`이 Closed 또는 Superseded로 갱신 가능하다.

### P10-6. Data renderer scene gateway 적용

작업:

- `ChargeDensityRenderer`와 `MagnetizationArrowRenderer` 생성자 또는 setter에 viewer scene gateway를 주입한다.
- actor/volume 등록, 제거, render request, actor capture는 `VtkViewer::Instance()` 대신 gateway를 사용한다.
- `ChargeDensityUI`가 renderer를 만들 때 default viewer gateway를 전달한다.
- offscreen/capture fallback, slice preview, animation update, magnetization arrow rebuild 순서는 바꾸지 않는다.
- data application/domain에는 VTK concrete include를 추가하지 않는다.

완료 기준:

- `src/data/infrastructure/charge_density_renderer.cpp`와 `src/data/infrastructure/magnetization_arrow_renderer.cpp`에서 `VtkViewer::Instance()` 직접 호출이 없다.
- `P8-DATA-03`이 Closed 또는 Superseded로 갱신 가능하다.
- CHGCAR/grid load, isosurface, slice capture, magnetization arrow render smoke가 유지된다.

### P10-7. Mesh volume setting service를 Mesh 경계로 승격

작업:

- `VolumeDisplaySettingsService`가 Data application에 있는 상태를 정리한다.
- Mesh volume display DTO와 command service를 `src/mesh/domain`, `src/mesh/application`으로 이동한다.
- 기존 `data/application/VolumeDisplaySettingsService`는 제거하거나 compatibility wrapper로 짧게 축소하되, Data feature가 MeshDetail singleton을 알지 않게 한다.
- `MeshDetail`의 shared volume UI state와 static change flag를 Mesh application state/store로 옮긴다.
- `AtomsTemplate`, `ChargeDensityUI`, `ModelTree`에서 volume control을 호출하는 경로는 Mesh application service나 gateway를 통한다.
- UI rendering은 `src/ui/windows/mesh_detail_panel.*` 또는 `src/ui/data` 중 기존 계획과 가장 가까운 위치로 이동한다. 일반 Mesh Detail 창 성격이 강하면 `src/ui/windows`를 우선한다.

완료 기준:

- Data feature가 `MeshDetail::Instance()` 또는 MeshDetail concrete UI state를 직접 알지 않는다.
- `src/data/application`에 MeshDetail-specific volume service가 남지 않는다.
- `P8-DATA-04`가 Closed 또는 Superseded로 갱신 가능하다.

### P10-8. BZ controller, actor session, Utilities folder 정규화

작업:

- `src/utilities/brillouin_zone` 안의 역할을 나눈다.
  - domain: BZ options, mode state, special point DB, path parser, BZ calculator result.
  - application: BZ controller/service, mode enter/exit orchestration, scene/camera gateway contract.
  - infrastructure: VTK actor factory/session, BZ actor group lifecycle, viewer scene gateway adapter.
- `BZPlotController`가 `AtomsTemplate*`, `VTKRenderer*`, `VtkViewer`, `vtkCamera*`를 직접 사용하지 않게 한다.
- BZ actor 생성/삭제/visibility vector를 `VTKRenderer`에서 제거하고, BZ render session 또는 actor factory로 이동한다.
- `BZPlotLayer`는 VTK actor group container 역할만 하거나 BZ render session에 흡수한다. 어느 쪽이든 `VtkViewer::Instance()` 호출은 제거한다.
- `VTKRenderer`가 BZ-specific public method를 계속 제공해야 하면 Phase 10 완료로 보지 않는다. 필요한 호출자는 BZ infrastructure gateway로 바꾼다.
- `src/utilities/brillouin_zone` 폴더는 가능한 경우 제거하고 CMake/source include를 정규화한다. 불가피하게 폴더가 남으면 `P9-UTIL-08`을 닫을 수 없으므로 blocker로 기록한다.

보존 동작:

- Utilities menu `Brillouin Zone` open/focus.
- `Brillouin Zone Plot` window title과 window visibility key.
- path 기본값, `All` path, interpolation point 수, reciprocal vector/label toggle.
- `Show BZ Plot`, `Show Crystal`, `Clear BZ`.
- BZ mode 진입 실패 시 Data/Measurement visibility restore.
- BZ mode 중 Toolbar axis alignment가 reciprocal cell 기준으로 동작.

완료 기준:

- `src/atoms/infrastructure/vtk_renderer.h/.cpp`에서 BZ actor create/clear/visibility method와 BZ actor vector가 제거된다.
- `src/utilities/application`과 `src/utilities/domain`이 VTK concrete header를 include하지 않는다.
- `BZPlotController`가 legacy concrete owner를 직접 알지 않는다.
- `BZPlotLayer` 또는 대체 session에서 `VtkViewer::Instance()` 직접 호출이 없다.
- `src/utilities/brillouin_zone` 임시 폴더가 제거되거나, 남지 않는 방향으로 완료된다.
- `P9-UTIL-02`, `P9-UTIL-03`, `P9-UTIL-04`, `P9-UTIL-08`이 Closed 또는 Superseded로 갱신 가능하다.

### P10-9. Viewer window와 common UI shell 정리

작업:

- `VtkViewer::Render()`의 ImGui window wrapper, toolbar placement, viewer texture draw, optional overlays를 `src/ui/viewer/viewer_window.*`로 이동한다.
- `VtkViewer`는 render engine, framebuffer, VTK scene, camera/input primitive만 담당한다.
- `ModelTree`, `MeshDetail`, `MeshGroupDetail`의 ImGui shell은 가능하면 `src/ui/windows`로 이동한다.
- Data-specific tree node rendering은 Phase 11 잔여부로 남아 있지만, Phase 10에서 ModelTree 파일을 직접 크게 옮긴다면 `P8-DATA-05`가 악화되지 않도록 node provider 경계를 함께 마련한다.
- `FontManager`의 icon preview window와 `src/icon` 이동은 Viewer/common UI 변경이 안정화된 뒤 수행한다. 수행 시 CMake/resource 경로와 icon texture loading contract를 보존한다.

완료 기준:

- `VtkViewer`의 UI 책임이 줄고, viewer UI는 `src/ui/viewer` 경계에서 렌더링된다.
- `Toolbar`와 viewer window가 UI 경계에 있다.
- UI 외 계층의 `ImGui::` 호출은 명시된 legacy adapter 또는 후속 Phase 대상만 남는다.
- ModelTree/MeshDetail/MeshGroupDetail 이동을 수행했다면 결과서에 이동 범위와 남은 Phase 11 잔여부 영향을 명확히 기록한다.

### P10-10. CMake, include, namespace 정리

작업:

- 파일 이동/추가/삭제마다 root `CMakeLists.txt`의 `webassembly/src/...` source list를 갱신한다.
- old include path scan을 수행한다.
- 삭제한 파일의 include와 forward declaration이 남지 않는지 확인한다.
- namespace는 기존 feature 기준을 따른다.
  - `viewer::domain`, `viewer::application`, `viewer::infrastructure`
  - `mesh::domain`, `mesh::application`, `mesh::infrastructure`
  - `ui::viewer`, `ui::windows`, `ui::common`
  - `utilities::domain`, `utilities::application`, `utilities::infrastructure`

완료 기준:

- CMake configure/build에서 누락 파일이 없다.
- `rg "utilities/brillouin_zone|src/toolbar|atoms/infrastructure/bz_plot_layer|atoms/domain/bz_plot|atoms/domain/special_points"` 결과가 의도한 compatibility reference 외에는 없다.
- 의도한 compatibility reference도 Phase 10 closure 대상이면 제거되어 있다.

### P10-11. 신규/수정 코드 주석 확인

작업:

- 신규 C++ header에는 `@file`, class/struct/enum, public API, 주요 state에 한글 Doxygen 주석을 남긴다.
- 신규 C++ cpp에는 파일 책임, legacy adapter 역할, contract 보존 이유를 적는다.
- 기존 파일 수정 지점에는 Phase 10 책임 분리 의도나 host/renderer 계약 보존 이유를 필요한 만큼만 주석으로 남긴다.
- 동작 설명만 반복하는 빈 주석이나 막연한 TODO를 추가하지 않는다.

완료 기준:

- 신규/수정 코드가 `docs/doxygen_comment_guide.md` 원칙에 맞는다.
- `Phase 10` 관련 경계/계약 주석이 과하지 않지만 후속 작업자가 이해할 수 있을 만큼 남아 있다.

### P10-12. 전환기 잔여부 zero sweep

작업:

- Phase 10 closure 대상 ID별 scan을 다시 돌린다.
- `transitional_residuals_tracking.md`에서 다음 항목을 `Closed` 또는 `Superseded`로 갱신한다.
  - `P6-BE-07`
  - `P7-MEAS-03`
  - `P7-MEAS-05`
  - `P7-MEAS-06`
  - `P7-MEAS-07`
  - `P8-DATA-03`
  - `P8-DATA-04`
  - `P9-UTIL-02`
  - `P9-UTIL-03`
  - `P9-UTIL-04`
  - `P9-UTIL-06`
  - `P9-UTIL-08`
- Phase 10에서 직접 건드린 Phase 11 대상 잔여부는 악화 여부를 확인하고, 닫을 수 있으면 닫는다.
- 새 `P10-*` Open residual은 원칙적으로 만들지 않는다. 남는 항목이 있으면 Phase 10은 completed가 아니라 blocked 또는 incomplete로 기록한다.

권장 closure scan:

```powershell
rg -n "App::UiScale|App::TextBaseWidth" src/ui/build src/ui/edit src/ui/viewer > docs/refactoring/phase10/logs/residual_closure_scan_after_phase10.log
rg -n "vtkActor|vtkRenderer|vtkSmartPointer|vtkCamera" src/measurement/application src/viewer/application src/utilities/application src/utilities/domain >> docs/refactoring/phase10/logs/residual_closure_scan_after_phase10.log
rg -n "MeasurementActions::|HandleClickByPicker|HandleDragSelectionInScreenRect|RenderModeOverlay" src/vtk_viewer.cpp >> docs/refactoring/phase10/logs/residual_closure_scan_after_phase10.log
rg -n "VtkViewer::Instance" src/data/infrastructure src/utilities src/ui/viewer src/toolbar.cpp >> docs/refactoring/phase10/logs/residual_closure_scan_after_phase10.log
rg -n "createCompleteBZPlot|createBZPlot|clearBZPlot|setBZPlotVisible|isBZPlotVisible|m_bzPlotActors|m_bzPlotActors2D|SpecialPointsDatabase|PathParser" src/atoms/infrastructure/vtk_renderer.* >> docs/refactoring/phase10/logs/residual_closure_scan_after_phase10.log
rg -n "src/utilities/brillouin_zone|utilities/brillouin_zone" src CMakeLists.txt >> docs/refactoring/phase10/logs/residual_closure_scan_after_phase10.log
```

완료 기준:

- Phase 10 closure 대상 direct evidence가 사라졌거나 새 위치가 Phase 10 목표 경계에 맞는다.
- 전환기 잔여부 문서가 current line number와 상태로 갱신되어 있다.
- 명시된 Phase 10 잔여부가 남아 있으면 Phase 10 completed로 판정하지 않는다.

### P10-13. 보호 계약 및 boundary scan

작업:

- host/bootstrap/export 계약 scan을 Phase 9와 같은 방식으로 수행한다.
- UI boundary와 singleton 직접 호출 scan을 수행한다.
- File/Build/Edit/Measurement/Data/Utilities action facade 계약이 악화되지 않았는지 scan한다.

권장 scan:

```powershell
rg -n "WB_VSCODE_EXTENSION|WB_USE_PTHREADS|EMSCRIPTEN_KEEPALIVE|onBrowserResize|_onBrowserResize|createViewer|callMain|EXPORTED_RUNTIME_METHODS|EXPORTED_FUNCTIONS" src CMakeLists.txt app types > docs/refactoring/phase10/logs/host_contract_scan_after_phase10.log
rg -n "initIdbfs|handleStructureFile|handleXSFGridFile|loadChgcarFile|writeChunk|closeFile|processFileInBackground|showProgressPopup|setProgressPopupText|download_text_file|exportFile|post_xsf_to_api|/api/integrate-xsf|window.vscodeApi" src app types CMakeLists.txt >> docs/refactoring/phase10/logs/host_contract_scan_after_phase10.log

rg -n "#include <imgui.h>|#include \"imgui|ImGui::" src > docs/refactoring/phase10/logs/imgui_boundary_scan_after_phase10.log
rg -n "::Instance\\(" src > docs/refactoring/phase10/logs/singleton_boundary_scan_after_phase10.log
rg -n "FileActions|BuildActions|EditActions|MeasurementActions|DataActions|UtilitiesActions|ViewerActions" src/ui src/app.cpp src/vtk_viewer.cpp src/toolbar.cpp > docs/refactoring/phase10/logs/action_facade_scan_after_phase10.log
```

완료 기준:

- 보호 계약 scan에서 Phase 9 대비 의도하지 않은 symbol/label/API 변경이 없다.
- UI 외 `ImGui::` 호출은 결과서에 합리적 예외로 설명되어 있다.
- singleton 직접 호출은 Phase 10 대상 경로에서 줄었다.

### P10-14. About Phase 갱신

작업:

- 구현 마지막 단계에서 `src/ui/dialogs/about_dialog.cpp`의 Phase 정보를 갱신한다.
- About popup title은 변경하지 않는다.
- build target 표시 방식은 변경하지 않는다.

갱신 값:

- Phase: `Phase 10`
- Title: `Viewer, Mesh, Common UI Cleanup`
- Status: `completed`
- Updated: 실제 완료일

완료 기준:

- web/vscode WASM 산출물에서 Phase 10 About 문자열이 확인된다.
- About popup UI 구조와 title은 기존과 동일하다.

### P10-15. web build와 Docker smoke

작업:

- `BUILD_TARGET=web` WASM build를 수행하고 로그를 저장한다.
- web artifact에서 `createViewer`와 Phase 10 About 문자열을 확인한다.
- Docker image를 빌드하고 `/workbench` HTTP 200을 확인한다.

권장 명령:

```powershell
$env:BUILD_TARGET='web'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase10\logs\build_web_phase10.log 2>&1"
rg -a --no-filename --no-line-number -o "createViewer" build-wasm-output\web\VTK-Workbench.js > docs/refactoring/phase10/logs/export_host_bridge_strings_phase10.log
rg -a --no-filename --no-line-number -o "Phase 10|completed|Viewer, Mesh, Common UI Cleanup|Build target" build-wasm-output\web\VTK-Workbench.wasm > docs/refactoring/phase10/logs/about_strings_web_phase10.log
cmd /c "docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy . > docs\refactoring\phase10\logs\docker_workbench_phase10.log 2>&1"
```

Docker `/workbench` 확인은 사용 가능한 포트를 골라 수행하고, 사용한 포트와 HTTP status를 결과서에 기록한다.

완료 기준:

- web build가 성공한다.
- Docker `/workbench`가 HTTP 200을 반환한다.
- web artifact의 host/bootstrap/About 계약이 보존된다.

### P10-16. vscode build와 extension smoke

작업:

- `BUILD_TARGET=vscode` WASM build를 수행하고 로그를 저장한다.
- vscode artifact에서 `callMain`, `_onBrowserResize`, `window.vscodeApi`, `exportFile`, Phase 10 About 문자열을 확인한다.
- VSCode extension `media/`에 vscode 산출물을 복사한다.
- VSIX package를 생성하고 VS Code에 install한다.
- 기존 `undefined_publisher.crystal-viewer@0.0.1`이 설치 목록에 같이 남아 있더라도 Phase 10 작업 범위에서 삭제하지 않는다.

권장 명령:

```powershell
$env:BUILD_TARGET='vscode'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase10\logs\build_vscode_phase10.log 2>&1"
rg -a --no-filename --no-line-number -o "callMain|_onBrowserResize|onBrowserResize|window.vscodeApi|exportFile" build-wasm-output\vscode\VTK-Workbench.js >> docs/refactoring/phase10/logs/export_host_bridge_strings_phase10.log
rg -a --no-filename --no-line-number -o "Phase 10|completed|Viewer, Mesh, Common UI Cleanup|Build target" build-wasm-output\vscode\VTK-Workbench.wasm > docs/refactoring/phase10/logs/about_strings_vscode_phase10.log
```

완료 기준:

- vscode build가 성공한다.
- VSIX package/install이 성공한다.
- vscode build에서 File menu `Open Structure File` 숨김, Small font default, resize callback이 유지된다.

### P10-17. smoke matrix와 Phase 1 기준 전체 수동 확인

작업:

- `docs/refactoring/phase10/smoke_tests/viewer_mesh_common_ui_smoke_matrix_phase10.md`를 작성한다.
- `docs/refactoring/phase10/smoke_tests/phase1_manual_checklist_phase10.md`를 작성한다.
- 실제 web `/workbench`와 VSCode WebView에서 가능한 수동 확인을 수행한다.
- 수행하지 못한 항목은 삭제하지 않고 `미수행`으로 표시한다.

Phase 10 필수 smoke matrix:

| 항목 | 기대 결과 |
| --- | --- |
| Viewer window render | Viewer canvas가 표시되고 resize 후 framebuffer/viewport가 깨지지 않는다. |
| Viewer interaction | rotate, pan, zoom, reset view가 기존처럼 동작한다. |
| Projection mode | perspective/parallel 전환이 toolbar에서 동작한다. |
| Toolbar 위치와 아이콘 | viewer content 영역 위에 toolbar가 기존 위치와 크기로 표시된다. |
| Toolbar camera align | crystal mode에서는 cell axis, BZ mode에서는 reciprocal axis 기준 align이 동작한다. |
| Arrow rotation step | step degree 입력이 기존처럼 arrow 회전에 반영된다. |
| Measurement click | Distance/Angle/Dihedral picking이 기존처럼 동작한다. |
| Measurement drag | Geometric Center/Center of Mass drag selection이 기존처럼 동작한다. |
| Measurement overlay | label, helper actor, visibility toggle, remove가 유지된다. |
| Data renderer | isosurface/slice/magnetization arrow actor가 생성/삭제/visibility 전환된다. |
| Slice capture | 2D Slice Viewer preview와 download buffer가 기존처럼 동작한다. |
| Mesh volume setting | Surface/Volumetric window/level, opacity, colormap, shared setting sync가 유지된다. |
| BZ plot | Show BZ Plot, Show Crystal, Clear BZ, option change가 기존처럼 동작한다. |
| BZ stale actor | import/clear/structure delete 후 stale BZ actor와 UI state가 남지 않는다. |
| Boundary regression | File, Build, Edit, Data, Utilities menu smoke가 Phase 9 대비 후퇴하지 않는다. |

전체 수동 확인 checklist:

- Phase 1 결과 평가서의 8.1~8.12 항목 구성을 유지한다.
- About Phase만 Phase 10 기준으로 갱신한다.
- File, Build, Edit, Measurement, Data, Utilities, Settings, Windows/Layout, VSCode Extension 확인 항목을 모두 포함한다.

완료 기준:

- Viewer/Mesh/Common UI smoke matrix가 작성되어 있다.
- Phase 1 기준 전체 수동 확인 checklist가 작성되어 있다.
- 미수행 항목과 수행 항목이 명확히 구분된다.

### P10-18. 결과 평가서 작성

작업:

- `docs/refactoring/phase10_detailed_work_result.md`를 작성한다.
- Phase 9 결과서 형식을 따른다.
- 다음 내용을 반드시 포함한다.
  - 결론.
  - 기준선과 inventory.
  - 수행 범위.
  - 코드 변경 평가.
  - 보호 계약 검증.
  - 빌드 및 패키지 검증.
  - Viewer/Mesh/Common UI smoke matrix 결과.
  - Phase 1 기준 전체 수동 확인 결과.
  - 전환기 잔여부 closure 결과.
  - Phase 11 진입 조건.

전환기 잔여부 표 작성 원칙:

- Phase 10 closure 대상은 `Closed` 또는 `Superseded`로 기록한다.
- 직접 만졌지만 닫지 못한 항목이 있으면 Phase 10 결과를 `completed`가 아니라 `incomplete` 또는 `blocked`로 기록한다.
- 새 Open residual을 만들지 않는 것이 목표다. 불가피하면 "새 잔여부"가 아니라 "Phase 10 미완료 blocker"로 기록하고 작업을 중단한다.
- Phase 11 대상 중 직접 건드리지 않은 항목은 "변경 없음, 악화 없음"으로 요약한다.

완료 기준:

- Phase 10 완료 여부가 결과서에서 명확하다.
- Phase 10 대상 전환기 잔여부가 실제로 남아 있지 않다.
- Phase 11이 이어받을 범위가 축소되어 있다.

## 6. 금지 및 주의사항

- 기능 추가를 하지 않는다.
- UI label, window title, docking/window visibility key를 변경하지 않는다.
- `main.cpp`, embind API 이름, host bridge 계약을 리팩토링 목적으로 건드리지 않는다.
- File import/export 경로를 구조 변경의 부수 효과로 변경하지 않는다.
- 기존 사용자 변경을 되돌리지 않는다.
- `git reset --hard`, `git checkout --` 같은 destructive command를 사용하지 않는다.
- VTK raw pointer를 새 application/domain public API에 추가하지 않는다.
- `src/utilities/brillouin_zone`을 남기는 것을 정상 완료로 간주하지 않는다. 남으면 blocker로 판단한다.
- 새 `P10-*` Open residual을 만들어 Phase 11로 넘기는 방식으로 완료 처리하지 않는다.

## 7. Phase 10 완료 정의

Phase 10은 다음 조건을 모두 만족해야 completed로 판정한다.

- P10-0/P10-1 기준선 inventory가 작성되어 있다.
- Phase 10 closure 대상 잔여부가 `Closed` 또는 `Superseded`로 갱신되어 있다.
- `VtkViewer::Render()` UI 책임, Toolbar command, Measurement input, Data renderer scene access, BZ actor lifecycle, Mesh volume setting 책임이 목표 경계로 이동했다.
- `viewer/domain`, `viewer/application`, `measurement/application`, `utilities/application`, `utilities/domain` public header에 새 VTK concrete include가 없다.
- Data renderer와 BZ layer/session은 `VtkViewer::Instance()`를 직접 호출하지 않는다.
- `VTKRenderer`에 BZ feature-specific actor vector와 create/clear/visibility API가 남아 있지 않다.
- Toolbar camera command가 viewer application action/port를 통한다.
- `src/ui/build/bravais_lattice_ui.cpp`가 `App::UiScale()`/`TextBaseWidth()`를 직접 호출하지 않는다.
- `src/utilities/brillouin_zone` 임시 폴더가 제거되었거나, 제거 실패가 blocker로 기록되어 completed 판정을 하지 않는다.
- 보호 계약 scan에서 host/bootstrap/export/API 변경이 없다.
- web/vscode WASM build가 성공한다.
- Docker `/workbench` HTTP smoke가 성공한다.
- VSCode extension package/install이 성공한다.
- Viewer/Mesh/Common UI smoke matrix가 작성되어 있다.
- Phase 1 기준 전체 수동 확인 checklist가 작성되어 있다.
- `phase10_detailed_work_result.md`와 `transitional_residuals_tracking.md`가 현재 라인번호와 상태로 갱신되어 있다.

## 8. Phase 11 진입 조건

Phase 10 완료 후 Phase 11에 넘길 수 있는 것은 legacy facade 축소 성격의 잔여부뿐이어야 한다.

Phase 11에 남길 수 있는 범위:

- FileLoader import/export host compatibility facade.
- AtomsTemplate public wrapper와 legacy gateway target.
- Measurement/Data state owner 축소.
- App window state owner 축소.
- ModelTree의 Data-specific node renderer가 Phase 10에서 직접 정리되지 않은 경우의 feature tree provider 정리.

Phase 11에 남기면 안 되는 범위:

- Phase 10 제거 예정으로 명시된 Viewer/VTK/Toolbar/BZ actor/Data renderer/Mesh volume setting direct coupling.
- 새로 만든 viewer application/domain의 VTK concrete dependency.
- 새 `P10-*` Open residual.
