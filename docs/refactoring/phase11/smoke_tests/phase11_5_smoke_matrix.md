# Phase 11-5 Smoke Matrix

작성일: 2026-08-28

기준:

- `docs/refactoring/phase11_detailed_work_plan.md`
- `docs/refactoring/phase11/inventories/final_residual_closure_matrix_before_phase11.md`
- `docs/refactoring/transitional_residuals_tracking.md`
- Phase 11-1~11-4 산출물

## 자동/계약 검증

| 영역 | 확인 항목 | 결과 | 근거 |
| --- | --- | --- | --- |
| Residual | `transitional_residuals_tracking.md`에 실제 `열림`/`인계` 상태 행이 없다. | PASS | `docs/refactoring/phase11/logs/phase11_5_final_residual_scan.txt` |
| Legacy boundary | Phase 11에서 제거한 legacy-named App/File/Build/Edit/Measurement/Data/Utilities gateway/controller가 재발하지 않았다. | PASS | `docs/refactoring/phase11/logs/phase11_5_legacy_boundary_scan.txt` |
| Phase 10/10-1 recurrence | `P7-MEAS-03`, `P7-MEAS-06` 및 Phase 10 종료 항목의 금지 문자열이 재발하지 않았다. | PASS | `docs/refactoring/phase11/logs/phase11_5_legacy_boundary_scan.txt` |
| web WASM build | `BUILD_TARGET=web` 산출물이 생성된다. | PASS | `docs/refactoring/phase11/logs/phase11_5_web_wasm_smoke_after_about_update.txt` |
| vscode WASM build | `BUILD_TARGET=vscode` 산출물이 생성된다. | PASS | `docs/refactoring/phase11/logs/phase11_5_vscode_wasm_smoke_after_about_update.txt` |
| WASM artifact contract | web/vscode JS와 WASM artifact에 host bridge 및 embind public API 이름이 유지된다. | PASS | `docs/refactoring/phase11/logs/phase11_5_artifact_contract_scan.txt` |
| Docker `/workbench` | 최신 web artifact를 포함한 deploy image에서 `/workbench`와 `/wasm/*` 파일이 HTTP 200을 반환한다. | PASS | `docs/refactoring/phase11/logs/phase11_5_docker_build_workbench_after_about_update.txt`, `docs/refactoring/phase11/logs/phase11_5_docker_workbench_smoke_after_about_update.txt` |
| VSCode media copy | 최신 vscode artifact를 외부 extension `media/`에 복사했다. | PASS | `docs/refactoring/phase11/logs/phase11_5_vscode_extension_media_copy_after_about_update.txt` |
| VSIX package | `crystal-viewer-0.0.4.vsix` package가 생성됐다. | PASS | `docs/refactoring/phase11/logs/phase11_5_vscode_extension_package_after_about_update.txt` |
| VSCode install | VSIX install과 extension list 확인이 완료됐다. | PASS with external warning | `docs/refactoring/phase11/logs/phase11_5_vscode_extension_install_after_about_update.txt`, `docs/refactoring/phase11/logs/phase11_5_vscode_extension_list_after_about_update.txt` |
| About artifact | About source/artifact가 `Phase 11-5`, `not completed; manual UI pending`을 포함하고 `Phase 11 completed`를 포함하지 않는다. | PASS | `docs/refactoring/phase11/logs/phase11_5_about_artifact_string_scan.txt` |

## 기능별 회귀 Smoke

| 영역 | 자동 확인 | 실제 GUI 클릭 |
| --- | --- | --- |
| Viewer/Mesh/Common UI | PASS: build, legacy boundary scan, Docker `/workbench` HTTP smoke 통과 | 미수행: 브라우저/VSCode WebView 실제 조작 필요 |
| File import/export | PASS: host bridge/embind artifact contract scan 통과, VSCode package/install 통과 | FAIL: 일반 XSF import 중 web worker error(`Uncaught 37209904`)와 progress popup 정지 확인. `P11-BLOCKER-FILE-XSF-01` |
| Build/Edit | PASS: Phase 11-3 boundary scan과 Phase 11-5 build 통과 | 미수행: Add atoms, Bravais lattice, Created Atoms/Bonds/Cell UI 실제 조작 필요 |
| Measurement | PASS: Phase 10-1 금지 API 재발 없음, Phase 11-3/11-5 build 통과 | 미수행: distance/angle/dihedral/center picking/drag/style 실제 조작 필요 |
| Data | PASS: Phase 11-4 Data boundary scan과 Phase 11-5 build/artifact 통과 | 미수행: CHGCAR/XSF grid, slice, magnetization UI 실제 조작 필요 |
| Utilities/BZ | PASS: BZ visibility service/gateway scan과 Phase 11-5 build 통과 | FAIL: BZ mode에서 Crystal Mode 복귀 시 Unit Cell 미표시 확인. `P11-BLOCKER-BZ-01` |

## 판정

코드상 legacy-named residual scan과 build/package/Docker 자동 검증은 PASS다. About Phase 정보는 `Phase 11 completed`가 아니라 `Phase 11-5` 수행 및 수동 UI 검증 대기 상태로 표시한다. 다만 실제 Browser 수동 확인에서 `P11-BLOCKER-FILE-XSF-01`, `P11-BLOCKER-BZ-01`이 발견됐으므로 Phase 11 completed 판정은 유지하지 않는다. 두 blocker는 Phase 11-6으로 이월하지 않고 Phase 11-5 연장 작업에서 닫는다.
