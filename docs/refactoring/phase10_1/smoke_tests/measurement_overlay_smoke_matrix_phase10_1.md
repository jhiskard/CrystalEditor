# Phase 10-1 Measurement Overlay Smoke Matrix

작성일: 2026-08-27

기준선: `docs/refactoring/phase10_detailed_work_result.md`, `docs/refactoring/transitional_residuals_tracking.md`

범위: Phase 10-1은 기능 추가가 아니라 Measurement actor factory/session 및 Viewer overlay gateway 책임 분리이다. 2026-08-28 사용자 실제 GUI 클릭 기반 visual 확인을 완료했고 특이사항은 없다. 자동 build/source/artifact/Docker/VSIX smoke 결과와 별도로 표시한다.

## 자동/계약 smoke

| 항목 | 기대 동작 | Phase 10-1 결과 | 근거 |
| --- | --- | --- | --- |
| P7-MEAS-03 금지 scan | `AtomsTemplate`에 measurement actor factory/helper/storage 이름이 남지 않는다. | PASS | `docs/refactoring/phase10_1/inventories/p7_meas_03_atoms_forbidden_actor_scan_after_phase10_1.txt` |
| P7-MEAS-03 positive boundary | actor 생성/삭제/style 적용은 `measurement/infrastructure` factory/session에 있다. | PASS | `docs/refactoring/phase10_1/inventories/responsibility_boundary_positive_scan_after_phase10_1.txt` |
| P7-MEAS-06 금지 scan | Measurement 전용 viewer overlay public API 이름이 남지 않는다. | PASS | `docs/refactoring/phase10_1/inventories/p7_meas_06_forbidden_api_scan_after_phase10_1.txt` |
| Viewer overlay gateway | overlay 선택은 generic `VtkSceneLayer`로 표현된다. | PASS | `docs/refactoring/phase10_1/inventories/viewer_overlay_boundary_after_phase10_1.txt` |
| web WASM build | 최종 소스 상태가 web target에서 컴파일된다. | PASS | `docs/refactoring/phase10_1/logs/web_build_phase10_1.log` |
| vscode WASM build | 최종 소스 상태가 vscode target에서 컴파일된다. | PASS | `docs/refactoring/phase10_1/logs/vscode_build_phase10_1.log` |
| About artifact | web/vscode WASM에 `Phase 10-1`, `Measurement Overlay Blocker Cleanup`, `completed`가 포함된다. | PASS | `docs/refactoring/phase10_1/logs/about_strings_web_phase10_1.log`, `docs/refactoring/phase10_1/logs/about_strings_vscode_phase10_1.log` |
| Docker `/workbench` | deploy image의 `/workbench`가 HTTP 200을 반환한다. | PASS, `status=200 length=5787` | `docs/refactoring/phase10_1/logs/docker_workbench_http_phase10_1.log` |
| VSCode extension package/install | vscode 산출물을 media에 복사하고 VSIX package/install이 성공한다. | PASS, `kisti-edison.crystal-viewer@0.0.4` | `docs/refactoring/phase10_1/logs/vscode_extension_media_copy_phase10_1.log`, `docs/refactoring/phase10_1/logs/vscode_extension_package_phase10_1.log`, `docs/refactoring/phase10_1/logs/vscode_extension_install_phase10_1.log`, `docs/refactoring/phase10_1/logs/vscode_extension_list_phase10_1.log` |

## Measurement 동작별 회귀 smoke

| 항목 | 자동 확인 | 실제 GUI 클릭 |
| --- | --- | --- |
| Distance pick/create/remove | PASS: `UpsertDistance`, `SetDistanceVisible`, `RemoveDistance`가 session으로 위임되고 build 통과 | PASS: 사용자 확인, 특이사항 없음 |
| Angle pick/create/remove | PASS: `UpsertAngle`, `RebuildAngleArcAndText`, `SetAngleVisible`, `RemoveAngle`가 session으로 위임되고 build 통과 | PASS: 사용자 확인, 특이사항 없음 |
| Dihedral pick/create/remove | PASS: `UpsertDihedral`, `SetDihedralVisible`, `RemoveDihedral`가 session으로 위임되고 build 통과 | PASS: 사용자 확인, 특이사항 없음 |
| Geometric center picking/drag/create/remove | PASS: `UpsertCenter`, center marker spec, visibility/remove가 session으로 위임되고 build 통과 | PASS: 사용자 확인, 특이사항 없음 |
| Center of mass picking/drag/create/remove | PASS: center 계열 공통 spec/session 경로가 build 통과 | PASS: 사용자 확인, 특이사항 없음 |
| Pending pick order shell/text visual | PASS: `SyncPickVisuals()`/`ClearPickVisuals()`가 session으로 위임되고 build 통과 | PASS: 사용자 확인, 특이사항 없음 |
| Visibility toggle | PASS: type별 `Set*Visible()` session 호출과 BZ suppression flag 경로가 build 통과 | PASS: 사용자 확인, 특이사항 없음 |
| Style/color/opacity/text scale 반영 | PASS: type별 `Apply*Style()` session 호출과 factory style helper 경로가 build 통과 | PASS: 사용자 확인, 특이사항 없음 |
| Structure 삭제/import 후 stale overlay 제거 | PASS: structure별 remove/prune 경로가 session remove 호출로 build 통과 | PASS: 사용자 확인, 특이사항 없음 |
| BZ mode 진입/종료 Measurement visibility restore | PASS: 기존 Utilities service/gateway 경로를 변경하지 않았고 build/source scan 통과 | PASS: 사용자 확인, 특이사항 없음 |

## 비고

- 실제 Browser/VSCode WebView 조작은 2026-08-28 사용자 확인으로 완료되었고 특이사항은 없다.
- Phase 10-1 결과 판정은 blocker closure, build, artifact, Docker, VSIX 자동 smoke PASS와 수동 UI 확인 PASS를 기준으로 한다.
