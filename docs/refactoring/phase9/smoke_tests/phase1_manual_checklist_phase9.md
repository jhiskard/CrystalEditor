# Phase 9 Phase 1 Baseline Manual Checklist

작성일: 2026-08-25

기준: Phase 1 이후 유지해야 하는 전체 사용자-visible 계약을 Phase 9 변경 뒤 다시 확인하기 위한 체크리스트다. 자동 확인은 수행했고, 실제 GUI 클릭은 현재 세션에서 수행하지 않았다.

| 영역 | 체크 항목 | Phase 9 상태 | 근거/메모 |
| --- | --- | --- | --- |
| Bootstrap | `main.cpp` 초기화 순서 유지 | PASS | `src/main.cpp` 미수정 |
| Host export | web/vscode Emscripten export와 embind public API 이름 유지 | PASS | `docs/refactoring/phase9/logs/export_host_bridge_strings_phase9.log` |
| File menu | web/vscode File menu 표시/숨김, progress popup, MemFS 전달 유지 | PASS(계약 scan) | `docs/refactoring/phase9/logs/file_build_edit_measurement_data_contract_scan_after_phase9.log`; 실제 UI 클릭은 미수행 |
| Export | `window.vscodeApi exportFile` postMessage 우선, browser download fallback 유지 | PASS(artifact scan) | `docs/refactoring/phase9/logs/export_host_bridge_strings_phase9.log` |
| API | `/api/integrate-xsf` 계약 유지 | PASS(소스 미수정/scan) | Phase 9 직접 수정 없음 |
| Build/Edit | Builder/Edit 기존 메뉴와 public wrapper 잔여부 악화 없음 | PASS(계약 scan) | `docs/refactoring/phase9/logs/file_build_edit_measurement_data_contract_scan_after_phase9.log`; 실제 UI 클릭은 미수행 |
| Measurement | Measurement mode/list/actor visibility 계약 악화 없음 | PASS(계약 scan) | suppression 진입점만 Utilities service로 이동, actor state는 기존 owner 유지 |
| Data | Data menu/grid/slice/volume/magnetization 계약 악화 없음 | PASS(계약 scan) | P8-DATA-06만 Phase 9 인계, 나머지 Data 잔여부 직접 수정 없음 |
| Utilities | `Utilities > Brillouin Zone` 진입과 window open/focus 유지 | PASS(자동/소스) | `docs/refactoring/phase9/smoke_tests/utilities_smoke_matrix_phase9.md` |
| BZ Plot | path/special point 입력, `Show BZ Plot`, `Show Crystal`, `Clear BZ` 유지 | PASS(자동/소스) | `src/ui/utilities/bz_plot_ui.cpp:132-179`, `:209`; 실제 실데이터 화면 확인은 미수행 |
| Toolbar | BZ mode에서 reciprocal/cell camera alignment 접근 유지 | PASS(자동/소스) | `src/toolbar.cpp:450-483`; 실제 버튼 클릭은 미수행 |
| Web package | web target build 산출물 생성 | PASS | `docs/refactoring/phase9/logs/build_web_phase9.log` |
| VSCode package | vscode target build, VSIX package/install | PASS | `docs/refactoring/phase9/logs/build_vscode_phase9.log`, `docs/refactoring/phase9/logs/vscode_extension_package_phase9.log`, `docs/refactoring/phase9/logs/vscode_extension_install_phase9.log` |

## 수동 확인 필요 항목

아래 항목은 실제 사용자 GUI 세션에서 한 번 더 확인해야 한다.

- Browser: XSF/CIF/POSCAR import, File export, progress popup, Utilities BZ Plot toggle/clear.
- VSCode WebView: File open/export bridge, `window.vscodeApi` exportFile 우선 경로, Utilities BZ Plot toggle/clear.
- 공통: BZ mode 진입 중 crystal/Data/Measurement visibility suppress/restore, Toolbar BZ camera alignment.
