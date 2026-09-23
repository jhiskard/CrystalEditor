# Phase 10 상세 작업 결과서 - Viewer, Mesh, Common UI 정리

작성일: 2026-08-27  
상태: incomplete / blocked (historical; Phase 10-1 후속 작업에서 blocker closure 완료)

## 1. 결론

Phase 10의 Viewer, Mesh, Common UI 책임 분리는 대부분 적용했지만, Phase 10 completed로 판정하지 않는다.

직접 종료 목표 12개 중 10개는 Closed로 정리했다. `P7-MEAS-03`과 `P7-MEAS-06`은 Viewer/VTK 관련 잔여부가 남아 있어 blocker로 유지했다. 또한 Docker daemon 부재로 web/vscode build, Docker `/workbench`, VSCode package/install, runtime smoke를 완료하지 못했다.

About source string은 요청에 따라 `Phase 10`, `Viewer, Mesh, Common UI Cleanup`, `completed`로 갱신했다. 다만 결과서의 Phase 10 판정은 blocker 때문에 incomplete이다.

## 2. 기준선 및 inventory

P10-0/P10-1 기준선 inventory를 먼저 작성했다.

- `docs/refactoring/phase10/inventories/viewer_mesh_common_ui_baseline_inventory_phase10.md`
- `docs/refactoring/phase10/inventories/viewer_vtk_coupling_before_phase10.txt`
- `docs/refactoring/phase10/inventories/mesh_volume_settings_before_phase10.txt`
- `docs/refactoring/phase10/inventories/measurement_viewer_boundary_before_phase10.txt`
- `docs/refactoring/phase10/inventories/data_renderer_scene_boundary_before_phase10.txt`
- `docs/refactoring/phase10/inventories/utilities_bz_viewer_boundary_before_phase10.txt`
- `docs/refactoring/phase10/inventories/host_contract_before_phase10.txt`

## 3. 적용 범위

- Toolbar를 `src/ui/viewer/toolbar.*`로 이동하고 camera/projection/reset/arrow-step 명령을 `viewer/application`으로 분리했다.
- Viewer camera/action gateway와 input dispatcher를 추가했다.
- Viewer window ImGui shell을 `src/ui/viewer/viewer_window.*`로 분리했다.
- UI sizing helper를 `src/ui/common/ui_metrics.*`로 분리했다.
- Data renderer scene add/remove/capture/render 요청을 `viewer/infrastructure/vtk_scene_gateway.*`로 이동했다.
- Volume display settings service/gateway를 Data 경계에서 Mesh 경계로 이동했다.
- BZ domain/application/infrastructure를 정규화하고 old `src/utilities/brillouin_zone` 임시 폴더를 제거했다.
- `VTKRenderer`의 BZ actor lifecycle 책임을 `VtkBrillouinZonePlotSession`으로 이동했다.
- Measurement application API의 VTK raw pointer를 viewer DTO로 대체했다.

## 4. 잔여부 closure 결과

| ID | 결과 | 근거 |
| --- | --- | --- |
| P6-BE-07 | Closed | `src/ui/common/ui_metrics.*`, `src/ui/build/bravais_lattice_ui.cpp:37-38`, `:259` |
| P7-MEAS-03 | Open / blocker | `src/atoms/atoms_template.cpp:546-951`, `:4874-5093`, `:5184-5245` |
| P7-MEAS-05 | Closed | `src/viewer/domain/picking_result.h`, `src/viewer/domain/screen_rect.h`, `src/measurement/application/*` |
| P7-MEAS-06 | Open / blocker | `src/vtk_viewer.h:218`, `:288`, `:349`, `src/vtk_viewer.cpp:2416`, `:2651`, `src/viewer/infrastructure/vtk_scene_gateway.h:31`, `:39` |
| P7-MEAS-07 | Closed | `src/viewer/application/viewer_input_dispatcher.*`, `src/vtk_viewer.cpp` uses feature-neutral dispatcher calls and has no direct `MeasurementActions` calls |
| P8-DATA-03 | Closed | Data renderers use `DefaultVtkSceneGateway()` |
| P8-DATA-04 | Closed | Mesh-owned `VolumeDisplaySettingsService` and gateway |
| P9-UTIL-02 | Closed | `BrillouinZoneController` no longer owns concrete legacy viewer/renderer calls |
| P9-UTIL-03 | Closed | old `BZPlotLayer` removed, VTK lifecycle moved to session |
| P9-UTIL-04 | Closed | `VTKRenderer` BZ public API/vector removed |
| P9-UTIL-06 | Closed | Toolbar camera commands call `ViewerActions` |
| P9-UTIL-08 | Closed | `src/utilities/brillouin_zone` folder removed |

`docs/refactoring/transitional_residuals_tracking.md` was updated with these statuses.

## 5. Blockers

`P7-MEAS-03` remains open because measurement actor factories and lifecycle still live in `AtomsTemplate`.

- `src/atoms/atoms_template.cpp:546-951`
- `src/atoms/atoms_template.cpp:4874-5093`
- `src/atoms/atoms_template.cpp:5184-5245`
- Additional lifecycle paths remain around `:5279-5324`, `:5337-5403`, `:5622-5688`

`P7-MEAS-06` remains open because Measurement overlay-specific VtkViewer public surface still exists.

- `src/viewer/infrastructure/vtk_scene_gateway.h:31`, `:39`
- `src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp:16-38`
- `src/vtk_viewer.h:218`, `:288`, `:349`
- `src/vtk_viewer.cpp:2416`, `:2651`

Validation is also blocked because Docker daemon is unavailable.

- `docs/refactoring/phase10/logs/build_web_phase10.log`
- `docs/refactoring/phase10/logs/build_vscode_phase10.log`
- `docs/refactoring/phase10/logs/docker_context_phase10.log`

## 6. 계약 보존

Phase 10 did not intentionally change these protected contracts:

- `main.cpp` bootstrap order
- web/vscode Emscripten export contract
- embind public API names
- web/vscode File menu show/hide behavior
- progress popup
- MemFS file delivery
- `window.vscodeApi` `exportFile` postMessage priority
- browser download fallback
- `/api/integrate-xsf`

Source-level host contract scan was recorded in `docs/refactoring/phase10/logs/host_contract_scan_after_phase10.log`. Artifact-level confirmation could not run because builds failed.

## 7. 검증 결과

| 검증 | 결과 | 로그 |
| --- | --- | --- |
| CMake source/header existence | PASS | `docs/refactoring/phase10/logs/cmake_source_entries_phase10.log` |
| residual closure scan | PARTIAL: blockers remain | `docs/refactoring/phase10/logs/residual_closure_scan_after_phase10.log` |
| viewer/mesh/common UI boundary scan | PASS for completed scopes | `docs/refactoring/phase10/logs/viewer_mesh_common_ui_boundary_scan_after_phase10.log` |
| host contract source scan | PASS source-level | `docs/refactoring/phase10/logs/host_contract_scan_after_phase10.log` |
| git diff whitespace check | Only CRLF warnings observed | `docs/refactoring/phase10/logs/git_diff_check_phase10.log` |
| web WASM build | BLOCKED | `docs/refactoring/phase10/logs/build_web_phase10.log` |
| vscode WASM build | BLOCKED | `docs/refactoring/phase10/logs/build_vscode_phase10.log` |
| Docker `/workbench` | BLOCKED | `docs/refactoring/phase10/logs/docker_workbench_phase10.log` |
| VSCode package/install | BLOCKED | `docs/refactoring/phase10/logs/vscode_extension_package_phase10.log`, `docs/refactoring/phase10/logs/vscode_extension_install_phase10.log` |

## 8. Smoke 문서

- `docs/refactoring/phase10/smoke_tests/viewer_mesh_common_ui_smoke_matrix_phase10.md`
- `docs/refactoring/phase10/smoke_tests/utilities_data_measurement_regression_smoke_phase10.md`
- `docs/refactoring/phase10/smoke_tests/phase1_manual_checklist_phase10.md`

Runtime smoke는 not run 상태로 유지했다.

## 9. Phase 11 진입 조건

Phase 11로 넘어가기 전에 최소한 다음 두 Phase 10 blocker를 먼저 닫아야 한다.

- Measurement actor factory/session을 `AtomsTemplate` 밖으로 이동한다.
- Measurement overlay-specific `VtkViewer` public API를 feature-neutral overlay/scene gateway로 일반화한다.

Docker Desktop daemon이 복구되면 web/vscode build, `/workbench`, VSCode package/install, manual smoke matrix를 다시 실행해야 한다.

## 10. Phase 10-1 Addendum

작성일: 2026-08-27

Phase 10 결과서의 blocker였던 `P7-MEAS-03`, `P7-MEAS-06`은 `docs/refactoring/phase10_1_detailed_work_result.md`에서 Closed로 정리했다.

- `P7-MEAS-03`: measurement VTK actor factory와 actor resource lifecycle을 `src/measurement/infrastructure/vtk_measurement_actor_factory.*`, `src/measurement/infrastructure/vtk_measurement_overlay_session.*`로 이동했다. `AtomsTemplate`에는 session 위임 호출만 남고 actor field/helper/storage 금지 scan은 no match다.
- `P7-MEAS-06`: Measurement 전용 `VtkViewer`/viewer scene gateway overlay API 이름을 제거하고 `VtkSceneLayer` 기반 generic overlay add/remove API로 일반화했다. 금지 scan은 no match다.
- Phase 10 당시 Docker daemon 문제로 막혔던 web/vscode build, Docker `/workbench`, VSCode package/install도 Phase 10-1에서 PASS로 재검증했다.

근거:

- `docs/refactoring/phase10_1/inventories/p7_meas_03_atoms_forbidden_actor_scan_after_phase10_1.txt`
- `docs/refactoring/phase10_1/inventories/p7_meas_06_forbidden_api_scan_after_phase10_1.txt`
- `docs/refactoring/phase10_1/logs/web_build_phase10_1.log`
- `docs/refactoring/phase10_1/logs/vscode_build_phase10_1.log`
- `docs/refactoring/phase10_1/logs/docker_workbench_http_phase10_1.log`
- `docs/refactoring/phase10_1/logs/vscode_extension_package_phase10_1.log`
- `docs/refactoring/phase10_1/logs/vscode_extension_install_phase10_1.log`
