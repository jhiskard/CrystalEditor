# Build/Edit smoke matrix Phase 6

작성일: 2026-08-21

## 공통 조건

- 기준선: `docs/refactoring/phase5_detailed_work_result.md`
- 변경 목적: 기능 추가 없이 Build/Edit 책임 분리.
- 자동/CLI 검증 로그: `docs/refactoring/phase6/logs/*phase6.log`
- 실제 UI 클릭 기반 확인: 2026-08-24 사용자 수동 확인 완료, 특이사항 없음.

## Smoke matrix

| Case | 기대 결과 | 확인 방법 | 결과 |
| --- | --- | --- | --- |
| Build menu `Add atoms` | Periodic Table window flag/focus와 section request가 Phase 5와 동일하다. | `src/app.cpp:431`, `src/build/application/build_actions.cpp:14-23`, web/vscode build | 자동 확인 및 사용자 UI 확인 통과 |
| Build menu `Bravais Lattice Templates` | Crystal Templates window flag/focus와 section request가 Phase 5와 동일하다. | `src/app.cpp:436`, `src/build/application/build_actions.cpp:26-35`, web/vscode build | 자동 확인 및 사용자 UI 확인 통과 |
| Periodic Table atom 생성 | fractional/cartesian 입력 후 atom 생성 side effect가 legacy `createAtomSphere()`로 전달된다. | `src/ui/build/periodic_table_ui.cpp:393-412`, `src/build/infrastructure/legacy_atoms_template_build_gateway.cpp:42-47` | 자동 확인 및 사용자 UI 확인 통과 |
| Bravais lattice 적용 | 선택/overlap warning 후 lattice command가 legacy `setBravaisLattice()`로 전달된다. | `src/ui/build/bravais_lattice_ui.cpp:469-529`, `src/build/infrastructure/legacy_atoms_template_build_gateway.cpp:50-53` | 자동 확인 및 사용자 UI 확인 통과 |
| Edit menu `Atoms` | Created Atoms window flag/focus와 section request가 Phase 5와 동일하다. | `src/app.cpp:416`, `src/edit/application/edit_actions.cpp:19-28`, web/vscode build | 자동 확인 및 사용자 UI 확인 통과 |
| Edit menu `Bonds` | Bonds Management window flag/focus와 section request가 Phase 5와 동일하다. | `src/app.cpp:421`, `src/edit/application/edit_actions.cpp:31-40`, web/vscode build | 자동 확인 및 사용자 UI 확인 통과 |
| Edit menu `Cell` | Cell Information window flag/focus와 section request가 Phase 5와 동일하다. | `src/app.cpp:426`, `src/edit/application/edit_actions.cpp:43-52`, web/vscode build | 자동 확인 및 사용자 UI 확인 통과 |
| Atom edit apply | Created Atoms apply path가 `AtomEditService`와 edit gateway를 통해 legacy apply로 전달된다. | `src/ui/edit/atom_editor_ui.cpp:90-91`, `:837-838`, `:886-887` | 자동 확인 및 사용자 UI 확인 통과 |
| Bond edit operations | Bonds UI가 render되고 기존 bond operation API가 유지된다. | `src/ui/edit/bond_ui.cpp:54-233`, web/vscode build | 자동 확인 및 사용자 UI 확인 통과, 상세 service 분리는 잔여부 |
| Cell edit apply | Cell edit end apply path가 `CellEditService`와 edit gateway를 통해 legacy apply로 전달된다. | `src/ui/edit/cell_info_ui.cpp:36-37` | 자동 확인 및 사용자 UI 확인 통과 |
| Web artifact bootstrap | web build는 `createViewer` bootstrap을 유지한다. | `build_web_phase6.log`, `export_host_bridge_strings_phase6.log` | 통과 |
| VSCode artifact bootstrap | vscode build는 `callMain`, `_onBrowserResize`, `exportFile` 계약을 유지한다. | `build_vscode_phase6.log`, `export_host_bridge_strings_phase6.log` | 통과 |
| Docker `/workbench` | deployed Next.js container에서 `/workbench`가 200을 반환한다. | `docker_workbench_phase6.log` | 통과: HTTP 200 |
| VSIX package/install | VSCode extension package/install이 성공하고 extension list에 표시된다. | `vscode_extension_package_phase6.log` | 통과 |
| About Phase | About popup artifact 문자열이 Phase 6 completed를 포함한다. | `about_strings_web_phase6.log`, `about_strings_vscode_phase6.log` | 통과 |
| File regression contract | File/export/progress/embind 계약 문자열이 유지된다. | `file_contract_regression_scan_after_phase6.log`, `embind_public_api_phase6.log` | 통과 |

## 발견 이슈

- 신규 회귀: 없음.
- 기존 오동작: `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 등록 문제는 Phase 4/5 결과서의 기존 오동작이며 Phase 6 기능 개선 범위가 아니다.
- 수동 확인: 2026-08-24 실제 브라우저와 VS Code WebView 클릭 기반 확인 완료, 특이사항 없음.
