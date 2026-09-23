# Phase 7 Measurement Smoke Matrix

작성일: 2026-08-24

## 자동/CLI 검증

| 항목 | 결과 | 근거 |
| --- | --- | --- |
| web WASM build | PASS | `docs/refactoring/phase7/logs/build_web_phase7.log` |
| vscode WASM build | PASS | `docs/refactoring/phase7/logs/build_vscode_phase7.log` |
| Docker `/workbench` HTTP 200 | PASS | `docs/refactoring/phase7/logs/docker_workbench_phase7.log`, status 200 length 5787 |
| VSCode extension package/install | PASS | `docs/refactoring/phase7/logs/vscode_extension_package_phase7.log` |
| About Phase 7 strings | PASS | `about_strings_web_phase7.log`, `about_strings_vscode_phase7.log` |
| web/vscode export/embind contract strings | PASS | `web_export_embind_contract_phase7.log`, `vscode_export_embind_contract_phase7.log` |
| Measurement domain/application boundary scan | PASS | `measurement_boundary_scan_after_phase7.log` |
| File/Build/Edit contract regression scan | PASS | `file_build_edit_contract_regression_scan_after_phase7.log` |
| diff whitespace check | PASS | `git_diff_check_phase7.log`; line-ending warning only |

## Measurement 기능 smoke matrix

| 시나리오 | 기대 동작 | Phase 7 검증 상태 |
| --- | --- | --- |
| Measurement menu Distance 진입 | mode overlay 표시, 2 pick 후 distance 생성 | PASS, 수동 UI 확인 완료, 특이사항 없음 |
| Measurement menu Angle 진입 | 3 pick 후 angle arc/value 생성 | PASS, 수동 UI 확인 완료, 특이사항 없음 |
| Measurement menu Dihedral 진입 | 4 pick 후 helper plane/arc/value 생성 | PASS, 수동 UI 확인 완료, 특이사항 없음 |
| Geometric Center 진입 | 다중 선택, Apply/Enter 후 center marker 생성 | PASS, 수동 UI 확인 완료, 특이사항 없음 |
| Center of Mass 진입 | atomic mass 기반 center marker 생성, mass fallback 유지 | PASS, 수동 UI 확인 완료, 특이사항 없음 |
| 빈 공간 click | pending picked atom visual clear | PASS, 수동 UI 확인 완료, 특이사항 없음 |
| center 계열 drag selection | screen rect selection이 MeasurementActions facade 경유 | PASS, 수동 UI 확인 완료, 특이사항 없음 |
| ModelTree Measurement list | type group, visibility toggle, remove 동작 | PASS, 수동 UI 확인 완료, 특이사항 없음 |
| Preference style control | style sliders/color controls와 reset 동작 유지 | PASS, 수동 UI 확인 완료, 특이사항 없음 |
| overlay actor visibility/remove | existing overlay renderer layer 계약 유지 | PASS, 수동 UI 확인 완료, 특이사항 없음 |

## UI 수동 확인 결과

2026-08-24 사용자 수동 테스트 기준, web canvas와 VSCode WebView의 Phase 7 Measurement 확인에서 특이사항이 없음을 확인했다. build/contract/static smoke와 사용자 수동 확인을 함께 완료 근거로 기록한다.
