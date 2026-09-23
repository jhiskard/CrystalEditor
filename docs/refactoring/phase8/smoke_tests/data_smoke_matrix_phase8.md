# Phase 8 Data Smoke Matrix

작성일: 2026-08-25

수동 확인일: 2026-08-25

수동 테스트 결과: 특이사항 없음.

## 자동/CLI 검증

| 항목 | 결과 | 근거 |
| --- | --- | --- |
| web WASM build | PASS | `docs/refactoring/phase8/logs/build_web_phase8.log` |
| web `createViewer` 문자열 | PASS | `docs/refactoring/phase8/logs/export_host_bridge_strings_phase8.log` |
| web About Phase 8 문자열 | PASS | `docs/refactoring/phase8/logs/about_strings_web_phase8.log` |
| Docker `/workbench` HTTP 200 | PASS | `docs/refactoring/phase8/logs/docker_workbench_http_phase8.log`, `status=200 length=5787` |
| vscode WASM build | PASS | `docs/refactoring/phase8/logs/build_vscode_phase8.log` |
| vscode host bridge 문자열 | PASS | `callMain`, `_onBrowserResize`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 확인 |
| vscode About Phase 8 문자열 | PASS | `docs/refactoring/phase8/logs/about_strings_vscode_phase8.log` |
| VSCode extension package/install | PASS | `docs/refactoring/phase8/logs/vscode_extension_package_phase8.log`, `vscode_extension_install_phase8.log` |
| Data domain/application boundary scan | PASS | ImGui/VTK 직접 참조 없음. `docs/refactoring/phase8/logs/data_boundary_scan_after_phase8.log` |
| File/Build/Edit/Measurement 계약 scan | PASS | `docs/refactoring/phase8/logs/file_build_edit_measurement_contract_scan_after_phase8.log` |
| diff whitespace check | PASS | `docs/refactoring/phase8/logs/git_diff_check_phase8.log`; CRLF 경고만 존재 |

## Data 기능 smoke matrix

| 항목 | 기대 결과 | Phase 8 검증 상태 | 비고 |
| --- | --- | --- | --- |
| Data menu Isosurface 진입 | Charge Density Viewer가 열리고 simple isosurface view가 선택된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Data menu Surface 진입 | Charge Density Viewer 또는 Advanced View가 열리고 surface mode가 선택된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Data menu Volumetric 진입 | volume mode가 선택되고 volume actor 표시/quality/opacity control이 유지된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Data menu Plane 진입 | 2D Slice Viewer가 열리고 slice 표시가 켜진다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Data menu Magnetization Arrow 진입 | Magnetization Arrow Viewer가 열리고 arrow data가 있으면 선택/표시된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| CHGCAR load | grid shape, value range, isosurface 표시, histogram/iso slider가 유지된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| XSF grid load | grid mesh, ModelTree grid node, simple/slice/advanced visibility가 유지된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| 2D Slice Viewer | plane/position/Miller mode, preview, popup/download cache가 유지된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| volume window/level sync | MeshDetail volume window/level 변경이 Slice Viewer preview에 반영된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| color preset/curve sync | volume colormap과 slice display range/curve 동기화가 유지된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| ModelTree simple grid toggle | Isosurface visibility와 tree icon state가 유지된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| ModelTree surface/volume toggle | advanced grid surface/volume visibility가 유지된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| ModelTree magnetization arrow toggle | group/entry visibility가 renderer actor에 반영된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Toolbar simple charge density controls | play/pause/level/isovalue 조작이 기존처럼 동작한다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| BZ Plot suppression 회귀 | BZ Plot open/close 전후 charge density/grid visibility가 복원된다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Clear/import lifecycle | 새 structure import, clear, structure 삭제 후 stale actor/cache가 남지 않는다. | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |

## 회귀 smoke

| 항목 | 기대 결과 | Phase 8 검증 상태 | 비고 |
| --- | --- | --- | --- |
| File menu web/vscode 표시/숨김 | web browser import 표시, vscode browser import 숨김 | PASS | source/contract scan PASS, 사용자 수동 테스트 완료 |
| File import XSF/CIF/MOL/POSCAR/CHGCAR/FDF 대표 경로 | 기존 import 경로 유지 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Export XSF/CIF/MOL web browser fallback | browser download fallback 유지 | PASS | source/contract scan PASS, 사용자 수동 테스트 완료 |
| Export XSF/CIF/MOL VSCode `exportFile` 우선 경로 | VSCode postMessage 우선 | PASS | artifact/source scan PASS, 사용자 수동 테스트 완료 |
| Build menu Add atoms/Bravais | 기존 최소 smoke 유지 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Edit menu Atoms/Bonds/Cell | 기존 최소 smoke 유지 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Measurement menu Distance/Angle/Dihedral/Center | Phase 7 Measurement 계약 유지 | PASS | source/contract scan PASS, 사용자 수동 테스트 완료 |
| Utilities Brillouin Zone open/close와 Data suppression | BZ Plot suppression/복원 유지 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Settings style/font/localStorage | 기존 설정 저장/복원 유지 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Windows/Layout preset/focus | 기존 focus/window title 계약 유지 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |

## 판정

- 자동 build, artifact, Docker, VSIX, boundary, contract 검증: PASS.
- 수동 Data smoke 및 회귀 smoke: PASS.
- 발견 이슈: 없음.
- Phase 8 회귀 판정: PASS.
- 실제 브라우저/VSCode WebView 클릭 검증: 사용자 수동 테스트 완료, 특이사항 없음.
