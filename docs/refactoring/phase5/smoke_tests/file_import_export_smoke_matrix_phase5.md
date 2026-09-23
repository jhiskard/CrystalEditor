# Phase 5 File Import/Export Smoke Matrix

작성일: 2026-08-21
수동 확인 완료일: 2026-08-21

목적은 Phase 5 책임 분리 후 File 기능 회귀를 분리 판정하기 위한 기준을 남기는 것이다. 자동/CLI로 확인 가능한 항목은 build, static scan, generated string scan으로 확인했고, 실제 browser/VSCode UI 클릭 항목은 2026-08-21 사용자 수동 확인으로 완료했다.

## Matrix

| Case | 기대 routing/동작 | 자동/계약 확인 | 실제 UI 확인 |
| --- | --- | --- | --- |
| `.xsf` structure | `StructureFileKind::Xsf` -> XSF structure import, Viewer/Model Tree 갱신 | 완료. detector/dispatch 위치와 build 확인 | 수행. 특이사항 없음 |
| XSF `DATAGRID_3D` | `StructureFileKind::XsfGrid` -> XSF grid import, Charge Density/Volume entry 갱신, ATOMS/cell popup 유지 | 완료. `DATAGRID_3D` 우선순위 inventory와 build 확인 | 수행. 특이사항 없음 |
| `.cif` | `StructureFileKind::Cif` -> CIF parser, atom/cell 표시 | 완료. detector/dispatch 위치와 build 확인 | 수행. 특이사항 없음 |
| `.mol` | `StructureFileKind::Mol` -> MOL parser | 완료. detector/dispatch 위치와 build 확인 | 수행. 특이사항 없음 |
| `POSCAR`/`CONTCAR` | filename/content detector -> POSCAR parser | 완료. detector/dispatch 위치와 build 확인 | 수행. 특이사항 없음 |
| `.fdf` | `StructureFileKind::Fdf` -> FDF parser | 완료. detector/dispatch 위치와 build 확인 | 수행. 특이사항 없음 |
| `CHGCAR` | VASP structure + grid shape detector -> CHGCAR parser, grid confirm/popup 흐름 유지 | 완료. detector/dispatch 위치와 build 확인 | 수행. 특이사항 없음 |
| unknown/invalid | `Import Structure Failed` popup, temp file cleanup, progress popup close | 완료. error payload/cleanup 경로 inventory와 build 확인 | 수행. 특이사항 없음 |
| export XSF/CIF/MOL web | 단일 structure text 생성 후 browser Blob download fallback | 완료. `download_text_file`/fallback source scan과 web build 확인 | 수행. Chrome profile별 저장 위치 동작은 리팩토링 이전 버전과 동일 |
| export XSF/CIF/MOL vscode | `window.vscodeApi.postMessage({ type: 'exportFile', ... })` 우선 | 완료. vscode generated JS/source string scan, VSIX package/install 확인 | 수행. 특이사항 없음 |
| replace import `Yes` | deferred file import 또는 dialog 재개, replace transaction snapshot 시작 | 완료. `StructureImportCoordinator`와 legacy callback build 확인 | 수행. 특이사항 없음 |
| replace import `No` | deferred MemFS file cleanup, progress popup close | 완료. callback 위치와 build 확인 | 수행. 특이사항 없음 |

## 자동 확인 근거

- `docs/refactoring/phase5/logs/static_scan_after_phase5.log`
- `docs/refactoring/phase5/logs/file_contract_scan_after_phase5.log`
- `docs/refactoring/phase5/logs/export_host_bridge_strings_phase5.log`
- `docs/refactoring/phase5/logs/build_web_phase5.log`
- `docs/refactoring/phase5/logs/build_vscode_phase5.log`
- `docs/refactoring/phase5/logs/docker_workbench_phase5.log`
- `docs/refactoring/phase5/logs/vscode_extension_package_phase5.log`

## 판정 기준

- 자동/계약 확인 기준 신규 회귀: 없음.
- 실제 파일 import/export UI 동작 판정: 사용자 수동 확인 완료, 특이사항 없음.
- web export 저장 위치 동작: Chrome 시크릿 모드의 저장 위치 선택 popup과 기본 Chrome profile의 Downloads 자동 저장은 리팩토링 이전 버전에서도 동일하게 확인되었으므로 Phase 5 회귀가 아니다.
