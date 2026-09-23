# Phase 10-1 Phase 1 Baseline Manual Checklist

작성일: 2026-08-27

기준: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md` 11.6 전체 기능 수동 확인 체크리스트. 2026-08-28 사용자 실제 Browser/VSCode WebView 클릭 조작을 완료했고 특이사항은 없다.

| 영역 | 체크 항목 | Phase 10-1 상태 | 근거/메모 |
| --- | --- | --- | --- |
| Bootstrap | `main.cpp` bootstrap 순서 유지 | PASS(소스/빌드) | web/vscode build PASS |
| Host export | web/vscode Emscripten export 및 embind public API 이름 유지 | PASS(artifact/source) | `artifact_contract_scan_*_phase10_1.log`, `source_contract_scan_phase10_1.log` |
| File menu | web/vscode File menu 표시/숨김, progress popup, MemFS 전달 유지 | PASS(소스/빌드/UI) | `source_contract_scan_phase10_1.log`, 사용자 수동 확인 완료 |
| Export | `window.vscodeApi exportFile` postMessage 우선, browser download fallback 유지 | PASS(artifact/source) | `integrate_xsf_contract_scan_phase10_1.log` |
| API | `/api/integrate-xsf` 계약 유지 | PASS(소스) | `integrate_xsf_contract_scan_phase10_1.log` |
| Build/Edit | Phase 6 Build/Edit 잔여부 악화 없음 | PASS(빌드/범위) | 직접 수정 없음, web/vscode build PASS |
| Measurement | distance/angle/dihedral/center create/remove/visibility/style 경로 유지 | PASS(자동 smoke/UI) | `measurement_overlay_smoke_matrix_phase10_1.md`, 사용자 수동 확인 완료 |
| Data | CHGCAR/XSF grid, slice/volume/magnetization 경로 악화 없음 | PASS(자동 smoke/UI) | `utilities_data_measurement_regression_smoke_phase10_1.md`, 사용자 수동 확인 완료 |
| Utilities | BZ mode enter/exit, Data/Measurement visibility restore 경로 유지 | PASS(자동 smoke/UI) | `utilities_data_measurement_regression_smoke_phase10_1.md`, 사용자 수동 확인 완료 |
| Viewer | rotate/pan/zoom/reset/projection/toolbar camera align 유지 | PASS(빌드/소스/UI) | `measurement_overlay_smoke_matrix_phase10_1.md`, 사용자 수동 확인 완료 |
| Web package | web target 산출물 생성 및 `/workbench` HTTP 200 | PASS | `web_build_phase10_1.log`, `docker_workbench_http_phase10_1.log` |
| VSCode package | vscode target 산출물, VSIX package/install | PASS | `vscode_build_phase10_1.log`, `vscode_extension_package_phase10_1.log`, `vscode_extension_install_phase10_1.log` |

## 수동 확인 완료 항목

- Browser: structure import/export, progress popup, Measurement pick/create/remove/style, Data slice/volume/magnetization, Utilities BZ Plot, Viewer toolbar/camera 조작 완료. 특이사항 없음.
- VSCode WebView: file open/export bridge, `window.vscodeApi` exportFile 우선 경로, Measurement/Data/Utilities/Viewer 조작 완료. 특이사항 없음.
- 공통: BZ mode 진입/종료 중 crystal/Data/Measurement visibility suppress/restore 실제 화면 확인 완료. 특이사항 없음.
