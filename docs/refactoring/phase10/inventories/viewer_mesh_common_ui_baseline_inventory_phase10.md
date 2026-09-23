# Phase 10 Viewer/Mesh/Common UI Baseline Inventory

작성일: 2026-08-27

## 1. 기준선

- 작업 계획: `docs/refactoring/phase10_detailed_work_plan.md`
- 기준 결과서: `docs/refactoring/phase9_detailed_work_result.md`
- 전환기 잔여부 기준선: `docs/refactoring/transitional_residuals_tracking.md`
- 작업 시작 전 워크트리: `git status --short` 결과 없음

Phase 10은 기능 추가가 아니라 Viewer, Mesh, 공통 UI 책임 분리만 수행한다. `src/main.cpp` bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름, File menu 표시/숨김, progress popup, MemFS 전달, VSCode exportFile postMessage 우선 동작, browser download fallback, `/api/integrate-xsf` 계약은 보호 대상으로 유지한다.

## 2. Phase 10 직접 closure 대상

| ID | 시작 상태 | 기준 위치 | Phase 10 처리 방향 |
| --- | --- | --- | --- |
| P6-BE-07 | Open | `src/ui/build/bravais_lattice_ui.cpp:37-38`, `:257` | Build UI sizing의 `App::UiScale()`/`TextBaseWidth()` 직접 의존 제거 |
| P7-MEAS-03 | Open | `src/atoms/atoms_template.cpp:547-951`, `:4891-5094`, `:5203-5287` | actor factory/lifecycle를 measurement/viewer infrastructure 경계로 축소 |
| P7-MEAS-05 | Open | `src/measurement/application/measurement_scene_gateway.h`, `measurement_actions.h`, `measurement_service.*` | measurement application public API에서 VTK raw pointer 제거 |
| P7-MEAS-06 | Open | `src/measurement/infrastructure/vtk_measurement_overlay_renderer.*`, `src/viewer/application/scene_actor_gateway.h`, `src/vtk_viewer.cpp:2393-2640` | overlay actor layer를 feature-neutral viewer scene gateway 뒤로 정리 |
| P7-MEAS-07 | Open | `src/vtk_viewer.cpp:1291-1479`, `:1826`, `:1866-1868` | Viewer input dispatcher로 Measurement routing 직접 의존 축소 |
| P8-DATA-03 | Open | `src/data/infrastructure/charge_density_renderer.cpp`, `magnetization_arrow_renderer.cpp` | Data renderer의 `VtkViewer::Instance()` 직접 호출 제거 |
| P8-DATA-04 | Open | `src/mesh_detail.*`, `legacy_mesh_volume_settings_gateway.*`, Data/ModelTree 호출부 | Mesh volume setting service를 Mesh 경계로 승격 |
| P9-UTIL-02 | Open | `src/utilities/brillouin_zone/bz_plot.*` | BZ controller의 concrete viewer/renderer/camera 의존 축소 |
| P9-UTIL-03 | Open | `src/utilities/brillouin_zone/bz_plot_layer.*` | BZ actor 등록/제거 side effect를 infrastructure session/gateway로 이동 |
| P9-UTIL-04 | Open | `src/atoms/infrastructure/vtk_renderer.*` | `VTKRenderer`의 BZ actor vector/create/clear/visibility API 제거 |
| P9-UTIL-06 | Open | `src/toolbar.cpp:450-483` | Toolbar camera command를 viewer application action으로 위임 |
| P9-UTIL-08 | Open | `src/utilities/brillouin_zone/*`, `CMakeLists.txt:221-227` | BZ domain/application/infrastructure folder 정규화 및 임시 폴더 제거 |

## 3. Before Scan 산출물

| Scan | File | 비고 |
| --- | --- | --- |
| Viewer/VTK coupling | `viewer_vtk_coupling_before_phase10.txt` | Viewer singleton, scene actor, camera command, render request 기준선 |
| Mesh volume settings | `mesh_volume_settings_before_phase10.txt` | Data/ModelTree/MeshDetail volume setting 기준선 |
| Measurement viewer boundary | `measurement_viewer_boundary_before_phase10.txt` | Measurement API와 VTK raw pointer 기준선 |
| Data renderer scene boundary | `data_renderer_scene_boundary_before_phase10.txt` | Data renderer의 scene 등록/캡처 기준선 |
| Utilities BZ viewer boundary | `utilities_bz_viewer_boundary_before_phase10.txt` | BZ controller/layer/VTKRenderer coupling 기준선 |
| Host contract | `host_contract_before_phase10.txt` | host/bootstrap/export/API 보호 계약 기준선 |

## 4. 초기 관찰

- `viewer/application/scene_actor_gateway.h`가 application 경계에 있으면서 VTK smart pointer type을 노출한다.
- `measurement/application` public header가 `vtkActor*`, `vtkRenderer*`를 forward declaration으로 통과시킨다.
- `src/data/infrastructure/charge_density_renderer.cpp`와 `magnetization_arrow_renderer.cpp`가 `VtkViewer::Instance()`를 직접 호출한다.
- `src/toolbar.cpp`가 BZ mode 여부는 Utilities action으로 확인하지만 camera align은 `VtkViewer`에 직접 위임한다.
- `src/utilities/brillouin_zone` 임시 폴더에 domain DTO, controller, special point DB, VTK layer가 함께 남아 있다.
- `VTKRenderer`가 BZ actor 생성/삭제/visibility vector를 직접 소유한다.

## 5. 작업 원칙

- 기존 사용자 변경을 되돌리지 않는다.
- 보호 계약 scan 결과가 Phase 9 대비 악화되지 않도록 한다.
- Phase 10에서 직접 닫은 잔여부만 `Closed` 또는 `Superseded`로 갱신한다.
- 닫을 수 없는 항목은 Phase 10 결과서를 completed로 쓰지 않고 blocker와 현재 라인번호를 기록한다.
