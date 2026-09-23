# Phase 10 Utilities/Data/Measurement Regression Smoke

작성일: 2026-08-27

## 판정 요약

Source-level regression smoke는 수행했다. Runtime regression smoke는 Docker daemon 부재로 fresh web/vscode artifacts가 없어 실행하지 못했다.

| 영역 | 확인 항목 | 결과 |
| --- | --- | --- |
| Utilities/BZ | old `src/utilities/brillouin_zone` 경로 제거 | PASS |
| Utilities/BZ | old `BZPlotController`, `BZPlotLayer`, `bz_plot_layer` scan | PASS |
| Utilities/BZ | `VTKRenderer` BZ create/clear/visible API/vector 제거 scan | PASS |
| Utilities/BZ | BZ mode enter/exit runtime, Show BZ Plot, Show Crystal, Clear BZ | BLOCKED by build |
| Utilities/BZ | BZ mode 중 Toolbar reciprocal align | BLOCKED by build |
| Data | charge density renderer `VtkViewer::Instance()` 제거 | PASS |
| Data | magnetization arrow renderer `VtkViewer::Instance()` 제거 | PASS |
| Data | scene add/remove/capture/render request gateway 경유 | PASS |
| Data | isosurface/slice/magnetization actor runtime | BLOCKED by build |
| Mesh/Data | volume display setting service가 Mesh 경계로 이동 | PASS |
| Mesh/Data | window/level/shared setting runtime | BLOCKED by build |
| Measurement | application public API에서 VTK raw pointer 제거 | PASS |
| Measurement | viewer input dispatcher 도입 및 `VtkViewer` direct `MeasurementActions` 제거 | PASS |
| Measurement | actor factory/lifecycle 제거 | BLOCKER: `AtomsTemplate`에 남음 |
| Measurement | overlay public VtkViewer surface 제거 | BLOCKER: `VtkViewer`/viewer scene gateway에 남음 |
| Measurement | click/drag/overlay runtime | BLOCKED by build |

## Blocker line evidence

- `P7-MEAS-03`: `src/atoms/atoms_template.cpp:546-951`, `:4874-5093`, `:5184-5245`, `:5279-5324`, `:5337-5403`, `:5622-5688`
- `P7-MEAS-06`: `src/viewer/infrastructure/vtk_scene_gateway.h:31`, `:39`, `src/vtk_viewer.h:218`, `:288`, `:349`, `src/vtk_viewer.cpp:2416`, `:2651`

## 관련 로그

- `docs/refactoring/phase10/logs/residual_closure_scan_after_phase10.log`
- `docs/refactoring/phase10/logs/viewer_mesh_common_ui_boundary_scan_after_phase10.log`
- `docs/refactoring/phase10/logs/build_web_phase10.log`
- `docs/refactoring/phase10/logs/build_vscode_phase10.log`
