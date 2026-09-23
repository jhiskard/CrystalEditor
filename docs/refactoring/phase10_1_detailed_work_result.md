# Phase 10-1 상세 작업 결과서 - Measurement Overlay Blocker Cleanup

작성일: 2026-08-27  
수동 확인 반영일: 2026-08-28  
상태: completed (자동/계약/수동 UI 검증 기준)

## 1. 결론

Phase 10 결과서의 blocker였던 `P7-MEAS-03`, `P7-MEAS-06`을 Phase 10-1 범위에서 닫았다.

- `P7-MEAS-03`: measurement VTK actor factory와 actor resource lifecycle을 `AtomsTemplate`에서 `measurement/infrastructure`의 factory/session으로 이동했다.
- `P7-MEAS-06`: Measurement 전용 `VtkViewer` public overlay API와 viewer scene gateway method를 제거하고 generic `VtkSceneLayer` 기반 overlay API로 일반화했다.

web/vscode WASM build, artifact/About scan, Docker `/workbench` HTTP smoke, VSCode extension package/install은 모두 PASS다. 2026-08-28 사용자 실제 Browser/VSCode WebView 클릭 기반 수동 확인도 완료되었고 특이사항 및 신규 회귀는 없다.

## 2. 기준선 및 inventory

P10.1-0 baseline inventory를 먼저 작성한 뒤 작업했다.

- `docs/refactoring/phase10_1/inventories/measurement_overlay_blocker_baseline_phase10_1.txt`
- `docs/refactoring/phase10_1/inventories/measurement_actor_boundary_before_phase10_1.txt`
- `docs/refactoring/phase10_1/inventories/viewer_overlay_boundary_before_phase10_1.txt`
- `docs/refactoring/phase10_1/inventories/measurement_input_boundary_before_phase10_1.txt`

작업 후 scan:

- `docs/refactoring/phase10_1/inventories/p7_meas_03_atoms_forbidden_actor_scan_after_phase10_1.txt`
- `docs/refactoring/phase10_1/inventories/p7_meas_06_forbidden_api_scan_after_phase10_1.txt`
- `docs/refactoring/phase10_1/inventories/responsibility_boundary_positive_scan_after_phase10_1.txt`
- `docs/refactoring/phase10_1/inventories/viewer_overlay_boundary_after_phase10_1.txt`
- `docs/refactoring/phase10_1/inventories/measurement_actor_boundary_after_phase10_1.txt`

## 3. 적용 범위

- `src/measurement/infrastructure/vtk_measurement_actor_factory.*` 추가
  - distance/angle/dihedral/center/pending pick visual의 VTK actor 생성 helper를 Measurement infrastructure로 이동했다.
  - 기존 visual 생성값을 보존한다는 한글 Doxygen/계약 주석을 추가했다.
- `src/measurement/infrastructure/vtk_measurement_overlay_session.*` 추가
  - id별 measurement overlay resource bundle과 create/update/remove/visibility/style lifecycle을 소유한다.
  - `AtomsTemplate`은 logical measurement state와 legacy wrapper를 유지하고, VTK resource lifecycle은 session에 위임한다.
- `src/atoms/atoms_template.*` 갱신
  - measurement struct 안의 VTK actor field와 pending pick visual actor storage를 제거했다.
  - `m_measurementSceneSession`을 통해 `Upsert*`, `Set*Visible`, `Remove*`, `SyncPickVisuals`만 호출한다.
- `src/viewer/infrastructure/vtk_scene_gateway.h`, `legacy_vtk_viewer_adapter.*`, `src/vtk_viewer.*` 갱신
  - `AddMeasurementOverlayActor`, `RemoveMeasurementOverlayActor`, `measurementOverlay`, `m_MeasurementOverlayRenderer`를 제거했다.
  - `VtkSceneLayer::{Main3D, Overlay3D, Main2D, Overlay2D}` 기반 generic add/remove API로 바꿨다.
- `CMakeLists.txt` 갱신
  - 신규 measurement factory/session source/header를 WASM build source list에 포함했다.
- `src/atoms/infrastructure/vtk_renderer.h` 보강
  - 기존 cpp에 있던 `hasUnitCell(int32_t)`, `isUnitCellVisible(int32_t)` 정의와 헤더 선언을 맞춰 Phase 10 build blocker를 제거했다. 동작 변경은 없다.

## 4. Residual closure

| ID | 결과 | 현재 근거 |
| --- | --- | --- |
| P7-MEAS-03 | Closed | 금지 scan no match: `p7_meas_03_atoms_forbidden_actor_scan_after_phase10_1.txt`. Factory/session 위치: `src/measurement/infrastructure/vtk_measurement_actor_factory.h:29`, `.cpp:63-445`, `vtk_measurement_overlay_session.h:61-153`, `.cpp:28-605`. AtomsTemplate는 `m_measurementSceneSession` 위임만 유지: `src/atoms/atoms_template.h:1188`, `src/atoms/atoms_template.cpp:647-648`, `:3565-3605`, `:3844-4494`. |
| P7-MEAS-06 | Closed | 금지 scan no match: `p7_meas_06_forbidden_api_scan_after_phase10_1.txt`. Generic overlay gateway: `src/viewer/infrastructure/vtk_scene_gateway.h:29-60`, `src/vtk_viewer.h:209-320`, `src/vtk_viewer.cpp:2416-2459`, `:2667-2699`. Measurement overlay renderer는 generic layer만 사용: `src/measurement/infrastructure/vtk_measurement_overlay_renderer.cpp:22-50`. |

Phase 10에서 Closed 처리한 `P6-BE-07`, `P7-MEAS-05`, `P7-MEAS-07`, `P8-DATA-03`, `P8-DATA-04`, `P9-UTIL-02`, `P9-UTIL-03`, `P9-UTIL-04`, `P9-UTIL-06`, `P9-UTIL-08`은 변경 범위와 smoke 기준에서 악화시키지 않았다.

## 5. 보호 계약

변경하지 않은 계약:

- `main.cpp` bootstrap 순서
- web/vscode Emscripten export 계약
- embind public API 이름
- web/vscode File menu 표시/숨김
- progress popup
- MemFS 파일 전달
- `window.vscodeApi` `exportFile` postMessage 우선 동작
- browser download fallback
- `/api/integrate-xsf`

근거:

- `docs/refactoring/phase10_1/logs/source_contract_scan_phase10_1.log`
- `docs/refactoring/phase10_1/logs/artifact_contract_scan_web_all_phase10_1.log`
- `docs/refactoring/phase10_1/logs/artifact_contract_scan_vscode_all_phase10_1.log`
- `docs/refactoring/phase10_1/logs/integrate_xsf_contract_scan_phase10_1.log`

## 6. 검증 결과

| 검증 | 결과 | 로그 |
| --- | --- | --- |
| web WASM build | PASS | `docs/refactoring/phase10_1/logs/web_build_phase10_1.log` |
| vscode WASM build | PASS | `docs/refactoring/phase10_1/logs/vscode_build_phase10_1.log` |
| artifact contract scan | PASS | `artifact_contract_scan_web_all_phase10_1.log`, `artifact_contract_scan_vscode_all_phase10_1.log` |
| About artifact string scan | PASS | `about_strings_web_phase10_1.log`, `about_strings_vscode_phase10_1.log` |
| Docker image build | PASS | `docker_workbench_phase10_1.log` |
| Docker `/workbench` HTTP smoke | PASS, `status=200 length=5787` | `docker_workbench_http_phase10_1.log` |
| VSCode extension media copy | PASS | `vscode_extension_media_copy_phase10_1.log` |
| VSIX package | PASS, `crystal-viewer-0.0.4.vsix` 생성 | `vscode_extension_package_phase10_1.log` |
| VSCode extension install | PASS, `kisti-edison.crystal-viewer@0.0.4` 확인 | `vscode_extension_install_phase10_1.log`, `vscode_extension_list_phase10_1.log` |
| Browser/VSCode WebView UI 클릭 수동 확인 | PASS, 특이사항 없음 | 2026-08-28 사용자 확인. `measurement_overlay_smoke_matrix_phase10_1.md`, `utilities_data_measurement_regression_smoke_phase10_1.md`, `phase1_manual_checklist_phase10_1.md` |

## 7. Smoke 문서

- `docs/refactoring/phase10_1/smoke_tests/measurement_overlay_smoke_matrix_phase10_1.md`
- `docs/refactoring/phase10_1/smoke_tests/utilities_data_measurement_regression_smoke_phase10_1.md`
- `docs/refactoring/phase10_1/smoke_tests/phase1_manual_checklist_phase10_1.md`

실제 UI 클릭 기반 수동 확인은 2026-08-28 사용자 확인으로 완료되었고 특이사항은 없다. 자동 smoke와 수동 확인 결과를 분리해 기록했다.

## 8. Blockers

Phase 10-1 직접 종료 목표 기준 blocker는 없다.

후속 Phase 11로 남는 항목은 기존 legacy facade/state owner 축소 범위이다.

- `P7-MEAS-01`: AtomsTemplate public Measurement compatibility wrapper
- `P7-MEAS-02`: Measurement state repository owner
- `P7-MEAS-04`: overlay presenter/state assembly
- `P9-UTIL-07`: BZ/Data/Measurement suppression state owner

이 항목들은 Phase 10-1에서 악화시키지 않았고 `transitional_residuals_tracking.md`에 Open/Carried 상태로 유지했다.
