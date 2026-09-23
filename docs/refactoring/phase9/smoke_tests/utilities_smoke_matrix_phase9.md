# Phase 9 Utilities Smoke Matrix

작성일: 2026-08-25

기준선: `docs/refactoring/phase8_detailed_work_result.md`

범위: Phase 9는 기능 추가가 아니라 Utilities/BZ Plot 책임 분리만 수행했다. 실제 GUI 클릭은 현재 자동화 환경에서 수행하지 않았으므로 `수동 UI 확인` 열에 별도로 표시한다.

## 1. 자동/계약 smoke matrix

| 항목 | 기대 동작 | Phase 9 확인 | 근거 |
| --- | --- | --- | --- |
| Utilities menu 진입 | `Utilities > Brillouin Zone` label과 진입 동작 유지 | PASS | `src/ui/menu/main_menu_bar.cpp:189-192`, `src/ui/utilities/utilities_menu_mapper.cpp:9-13`, `src/app.cpp:441-443` |
| BZ Plot window open/focus | 메뉴 요청 시 Brillouin Zone Plot window가 열리고 focus request가 유지됨 | PASS | `src/utilities/application/utilities_window_controller.cpp`, `src/utilities/application/utilities_actions.cpp:24-39`, `src/app.cpp:552-553` |
| BZ path/special point 입력 | path text, special point table, `Show BZ Plot`/`Show Crystal`/`Clear BZ` label 유지 | PASS | `src/ui/utilities/bz_plot_ui.cpp:132-179`, `:209` |
| BZ mode enter/exit | UI는 Utilities action만 호출하고, 기존 embind/public wrapper 이름은 유지 | PASS | `src/ui/utilities/bz_plot_ui.cpp:132`, `:161`, `:168`, `:179`, `src/atoms/atoms_template.h:1605-1614` |
| Data/Measurement suppress/restore | BZ enter/exit 전후 suppression 순서가 Utilities service에서 조율됨 | PASS | `src/utilities/application/brillouin_zone_service.cpp:24-58`, `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.cpp:71-79` |
| Toolbar BZ camera mode 접근 | BZ mode 여부 조회가 AtomsTemplate 직접 호출에서 Utilities action으로 이동 | PASS | `src/toolbar.cpp:450` |
| old atoms BZ path 제거 | old `atoms/domain/bz_plot`, `atoms/domain/special_points`, `atoms/ui/bz_plot_ui`, `atoms/infrastructure/bz_plot_layer` source path 제거 | PASS | `docs/refactoring/phase9/logs/old_bz_path_scan_after_phase9.log`, `CMakeLists.txt:221-243` |
| host/export 계약 | `createViewer`, resize, VSCode bridge/exportFile, `callMain` 문자열 보존 | PASS | `docs/refactoring/phase9/logs/export_host_bridge_strings_phase9.log` |
| About Phase | About dialog가 `Phase 9`, `Utilities Feature Separation`, `completed` 표시 | PASS | `src/ui/dialogs/about_dialog.cpp:65-70`, `docs/refactoring/phase9/logs/about_strings_web_phase9.log`, `docs/refactoring/phase9/logs/about_strings_vscode_phase9.log` |

## 2. 빌드/패키지 smoke matrix

| 항목 | 결과 | 근거 |
| --- | --- | --- |
| whitespace/diff check | PASS, CRLF 경고만 존재 | `docs/refactoring/phase9/logs/git_diff_check_phase9.log` |
| Phase 9 새 소스/문서 trailing whitespace scan | PASS | `docs/refactoring/phase9/logs/phase9_new_files_whitespace_scan.log` |
| web WASM build | PASS | `docs/refactoring/phase9/logs/build_web_phase9.log` |
| vscode WASM build | PASS | `docs/refactoring/phase9/logs/build_vscode_phase9.log` |
| Docker `/workbench` HTTP smoke | PASS, `status=200 length=5787` | `docs/refactoring/phase9/logs/docker_workbench_phase9.log`, `docs/refactoring/phase9/logs/docker_workbench_http_phase9.log` |
| VSCode extension media copy | PASS | `docs/refactoring/phase9/logs/vscode_extension_media_copy_phase9.log` |
| VSIX package | PASS, `crystal-viewer-0.0.4.vsix` 생성 | `docs/refactoring/phase9/logs/vscode_extension_package_phase9.log` |
| VSCode extension install | PASS, `kisti-edison.crystal-viewer@0.0.4` 확인 | `docs/refactoring/phase9/logs/vscode_extension_install_phase9.log`, `docs/refactoring/phase9/logs/vscode_extension_list_phase9.log` |

## 3. 수동 UI 확인 상태

| 항목 | 상태 | 메모 |
| --- | --- | --- |
| Browser 실제 메뉴 클릭 | 미수행 | 현재 작업 환경에서 실제 브라우저 UI 클릭 세션을 열지 않았다. web build와 artifact contract scan으로 자동 확인했다. |
| VSCode WebView 실제 메뉴 클릭 | 미수행 | extension package/install은 완료했으나 실제 WebView 조작은 수행하지 않았다. |
| Utilities BZ Plot 실데이터 시각 확인 | 미수행 | `Show BZ Plot`, `Show Crystal`, `Clear BZ`, special point table 경로는 source/build smoke로 확인했다. |
