# Phase 10-1 Utilities/Data/Measurement Regression Smoke

작성일: 2026-08-27

## 자동 회귀 확인

| 영역 | 확인 항목 | 결과 | 근거 |
| --- | --- | --- | --- |
| Measurement | actor factory/storage가 `AtomsTemplate`에서 제거되고 session으로 이동했다. | PASS | `docs/refactoring/phase10_1/inventories/p7_meas_03_atoms_forbidden_actor_scan_after_phase10_1.txt`, `docs/refactoring/phase10_1/inventories/responsibility_boundary_positive_scan_after_phase10_1.txt` |
| Measurement | picking/drag public DTO 및 Measurement application API에 VTK concrete type을 새로 노출하지 않았다. | PASS | `src/measurement/application/measurement_scene_gateway.h`, `src/viewer/domain/picking_result.h`, `src/viewer/domain/screen_rect.h` 변경 없음 |
| Viewer | Measurement 전용 overlay public API 이름을 제거하고 generic layer API로 대체했다. | PASS | `docs/refactoring/phase10_1/inventories/p7_meas_06_forbidden_api_scan_after_phase10_1.txt`, `docs/refactoring/phase10_1/inventories/viewer_overlay_boundary_after_phase10_1.txt` |
| Data | Phase 10에서 닫은 Data renderer scene gateway 경계를 악화시키지 않았다. | PASS | `docs/refactoring/phase10_1/logs/source_contract_scan_phase10_1.log`, web/vscode build PASS |
| Utilities | BZ mode enter/exit 및 Data/Measurement visibility restore orchestration 경로를 변경하지 않았다. | PASS | `src/utilities/application/brillouin_zone_service.cpp`, `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.cpp`, web/vscode build PASS |
| Host/File | progress popup, MemFS 전달, embind public API, export fallback 계약을 유지했다. | PASS | `docs/refactoring/phase10_1/logs/source_contract_scan_phase10_1.log`, `docs/refactoring/phase10_1/logs/artifact_contract_scan_web_all_phase10_1.log`, `docs/refactoring/phase10_1/logs/artifact_contract_scan_vscode_all_phase10_1.log` |
| Web runtime | Next deploy image `/workbench` route가 응답한다. | PASS | `docs/refactoring/phase10_1/logs/docker_workbench_http_phase10_1.log` |
| VSCode runtime package | VSCode extension package/install이 성공한다. | PASS | `docs/refactoring/phase10_1/logs/vscode_extension_package_phase10_1.log`, `docs/refactoring/phase10_1/logs/vscode_extension_install_phase10_1.log` |

## 실제 UI 확인 상태

| 영역 | 항목 | 상태 |
| --- | --- | --- |
| Measurement | distance/angle/dihedral/center 실제 pick, drag, remove, style 조작 | PASS: 사용자 확인, 특이사항 없음 |
| Data | isosurface/slice/volume/magnetization 실제 화면 조작 | PASS: 사용자 확인, 특이사항 없음 |
| Utilities | BZ Plot 실제 데이터 표시, Show Crystal/Clear BZ 버튼 조작 | PASS: 사용자 확인, 특이사항 없음 |
| Viewer | rotate/pan/zoom/reset/projection/toolbar camera align 실제 조작 | PASS: 사용자 확인, 특이사항 없음 |

실제 UI 클릭은 2026-08-28 사용자 확인으로 완료되었고 특이사항은 없다. Phase 10-1에서는 자동 build, artifact, source contract, Docker HTTP, VSIX package/install smoke와 수동 UI 확인을 완료했다.
