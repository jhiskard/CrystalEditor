# Phase 10 Viewer/Mesh/Common UI Smoke Matrix

작성일: 2026-08-27

## 판정 요약

Runtime smoke는 Docker daemon 부재로 web/vscode WASM build가 막혀 실행하지 못했다. 이 문서는 Phase 10 source/boundary smoke와 실행 차단 상태를 분리해서 기록한다.

| 항목 | Source/boundary 확인 | Runtime 확인 |
| --- | --- | --- |
| Viewer window render | PASS. viewer shell가 `src/ui/viewer/viewer_window.*`로 분리됨 | BLOCKED. fresh web/vscode build 없음 |
| Viewer resize/texture/overlay | PASS. `VtkViewer::Render()`가 window begin/draw/end를 UI wrapper에 위임 | BLOCKED |
| Projection mode | PASS. Toolbar가 `ViewerActions::SetProjectionMode()` 호출 | BLOCKED |
| Reset view | PASS. Toolbar가 `ViewerActions::ResetView()` 호출 | BLOCKED |
| Toolbar camera align | PASS. Toolbar가 cell/icell align을 viewer action으로 호출 | BLOCKED |
| Arrow rotation step | PASS. Toolbar가 viewer action getter/setter 사용 | BLOCKED |
| Common UI metrics | PASS. Bravais UI가 `ui::common::UiMetrics` 사용 | BLOCKED |
| Mesh volume setting | PASS. service/gateway가 `src/mesh/application`, `src/mesh/infrastructure`로 이동 | BLOCKED |
| Data renderer scene access | PASS. Data renderer가 `DefaultVtkSceneGateway()` 사용 | BLOCKED |
| BZ plot actor lifecycle | PASS. old BZ layer/controller 제거, VTK session으로 이동 | BLOCKED |
| BZ temp folder | PASS. `src/utilities/brillouin_zone` does not exist | BLOCKED |
| Measurement picking DTO | PASS. Measurement application API는 viewer DTO를 받음 | BLOCKED |
| Measurement actor lifecycle | BLOCKER. actor factory/lifecycle이 `AtomsTemplate`에 남음 | BLOCKED |
| Measurement overlay public surface | BLOCKER. Measurement overlay public methods가 `VtkViewer`/scene gateway에 남음 | BLOCKED |
| About phase source | PASS. source string is Phase 10 / completed | Artifact check BLOCKED |

## 관련 로그

- `docs/refactoring/phase10/logs/viewer_mesh_common_ui_boundary_scan_after_phase10.log`
- `docs/refactoring/phase10/logs/residual_closure_scan_after_phase10.log`
- `docs/refactoring/phase10/logs/build_web_phase10.log`
- `docs/refactoring/phase10/logs/build_vscode_phase10.log`
- `docs/refactoring/phase10/logs/docker_workbench_phase10.log`
