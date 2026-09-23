# Phase 9 상세 작업 결과서

작성일: 2026-08-25

## 1. 결론

Phase 9 Utilities Feature Separation 작업을 완료했다. Phase 8 결과 평가서를 기준선으로 삼아 P9-0/P9-1 inventory를 먼저 작성했고, Utilities menu 진입, Brillouin Zone Plot window open/focus, BZ Plot UI, BZ action/service, BZ domain/controller/layer, legacy AtomsTemplate gateway를 `utilities/application`, `utilities/brillouin_zone`, `utilities/infrastructure`, `ui/utilities` 경계로 작게 분리했다.

web/vscode WASM build, Docker `/workbench` HTTP smoke, VSCode extension package/install, artifact contract scan, About Phase 문자열 scan은 PASS다. 실제 Browser/VSCode WebView 클릭 기반 수동 확인은 현재 작업 세션에서 수행하지 못했으며, 별도 checklist에 `미수행`으로 남겼다.

## 2. 기준선 및 inventory

- 기준선 결과서: `docs/refactoring/phase8_detailed_work_result.md`
- P9-0/P9-1 inventory: `docs/refactoring/phase9/inventories/utilities_baseline_inventory_phase9.md`
- before scan:
  - `docs/refactoring/phase9/inventories/utilities_bz_responsibility_inventory_before_phase9.txt`
  - `docs/refactoring/phase9/inventories/utilities_boundary_scan_before_phase9.txt`
  - `docs/refactoring/phase9/inventories/file_build_edit_measurement_data_contract_scan_before_phase9.txt`
  - `docs/refactoring/phase9/inventories/old_bz_path_scan_before_phase9.txt`
- after scan:
  - `docs/refactoring/phase9/logs/utilities_boundary_scan_after_phase9.log`
  - `docs/refactoring/phase9/logs/file_build_edit_measurement_data_contract_scan_after_phase9.log`
  - `docs/refactoring/phase9/logs/old_bz_path_scan_after_phase9.log`

## 3. 수행 내용

### Utilities domain/application

다음 계약과 service/facade를 추가해 App/Menu/UI가 legacy AtomsTemplate concrete API를 직접 알지 않도록 했다.

- `src/utilities/domain/utilities_menu_request.h`
- `src/utilities/application/utilities_actions.h/.cpp`
- `src/utilities/application/utilities_window_controller.h/.cpp`
- `src/utilities/application/brillouin_zone_service.h/.cpp`
- `src/utilities/application/brillouin_zone_scene_gateway.h`
- `src/utilities/application/brillouin_zone_visibility_gateway.h`
- `src/utilities/application/utilities_gateway_factory.h`

`BrillouinZoneService`는 P8-DATA-06의 첫 인계 항목으로서 BZ mode enter/exit와 Data/Measurement suppression/restore 순서를 조율한다. 실제 state storage는 Phase 9에서 사용자-visible 동작을 흔들지 않기 위해 legacy AtomsTemplate에 남겼고, P9-UTIL-07로 추적한다.

### Utilities infrastructure

legacy owner 접근은 infrastructure adapter로 감쌌다.

- `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.h/.cpp`
- `src/utilities/infrastructure/utilities_gateway_factory.cpp`

adapter는 `AtomsTemplate::RequestBuilderSection`, `RenderBrillouinZonePlotWindow`, BZ scene enter/exit, Data/Measurement suppression flag, view reset을 port 뒤로 숨긴다.

### Utilities Brillouin Zone

기존 BZ 계산, special point DB/path parser, actor layer 파일을 Utilities feature 경계로 이동했다.

- `src/utilities/brillouin_zone/bz_plot.h/.cpp`
- `src/utilities/brillouin_zone/special_points.h`
- `src/utilities/brillouin_zone/bz_plot_layer.h/.cpp`
- `src/utilities/brillouin_zone/brillouin_zone_options.h`
- `src/utilities/brillouin_zone/brillouin_zone_mode_state.h`

`BZPlotController`는 아직 AtomsTemplate/VTKRenderer/VtkViewer에 닿지만, 계산과 mode action의 호출 경계는 Utilities 쪽으로 옮겼다. 남은 renderer coupling은 Phase 10/11 잔여부로 등록했다.

### UI Utilities

`BZPlotUI`와 Utilities menu label mapper를 UI Utilities 경계로 이동했다.

- `src/ui/utilities/bz_plot_ui.h/.cpp`
- `src/ui/utilities/utilities_menu_mapper.h/.cpp`

`BZPlotUI`는 parent `AtomsTemplate*`를 보관하지 않고 `UtilitiesActions`를 통해 BZ enter/exit, clear, special point table 조회를 수행한다. `Show BZ Plot`, `Show Crystal`, `Clear BZ`, `Brillouin Zone Plot` 표시는 유지했다.

### 기존 진입점 연결

- `src/app.cpp`: Utilities menu callback과 Brillouin Zone Plot window render를 `UtilitiesActions`로 연결했다.
- `src/ui/menu/main_menu_bar.h/.cpp`: `UtilitiesMenuRequest` 기반 단일 callback으로 변경했다.
- `src/atoms/atoms_template.h/.cpp`: public-compatible `enterBZPlotMode`/`exitBZPlotMode` 이름은 유지하고 내부에서 Utilities service로 위임한다.
- `src/toolbar.cpp`: BZ mode 여부 조회를 `UtilitiesActions::IsBrillouinZoneModeActive()`로 변경했다.
- `src/atoms/infrastructure/vtk_renderer.h/.cpp`: BZ DTO namespace만 Utilities 경계로 조정하고 renderer actor 생성/삭제 동작은 보존했다.
- `CMakeLists.txt`: 이동한 Utilities/UI Utilities source를 build target에 등록했다.
- `src/ui/dialogs/about_dialog.cpp`: About Phase 정보를 `Phase 9`, `Utilities Feature Separation`, `completed`, `2026-08-25`로 갱신했다.

## 4. 보존 계약 확인

요청된 변경 금지 계약은 바꾸지 않았다.

- `src/main.cpp` bootstrap 순서: 미수정.
- web/vscode Emscripten export 및 embind public API 이름: source 계약 미수정, artifact 문자열 scan PASS.
- web/vscode File menu 표시/숨김, progress popup, MemFS 파일 전달: Phase 9 직접 수정 없음, contract scan PASS.
- `window.vscodeApi exportFile` postMessage 우선 동작, browser download fallback: artifact 문자열 scan PASS.
- `/api/integrate-xsf`: Phase 9 직접 수정 없음.
- Phase 5 File, Phase 6 Build/Edit, Phase 7 Measurement, Phase 8 Data 계약: 직접 범위가 아닌 잔여부는 수정하지 않았고, P8-DATA-06만 Utilities service로 인계했다.

## 5. 검증 결과

| 항목 | 결과 | 근거 |
| --- | --- | --- |
| whitespace/diff check | PASS, CRLF 경고만 존재 | `docs/refactoring/phase9/logs/git_diff_check_phase9.log` |
| Phase 9 새 소스/문서 trailing whitespace scan | PASS | `docs/refactoring/phase9/logs/phase9_new_files_whitespace_scan.log` |
| web WASM build | PASS | `docs/refactoring/phase9/logs/build_web_phase9.log` |
| vscode WASM build | PASS | `docs/refactoring/phase9/logs/build_vscode_phase9.log` |
| Docker image build 및 `/workbench` HTTP smoke | PASS, `status=200 length=5787` | `docs/refactoring/phase9/logs/docker_workbench_phase9.log`, `docs/refactoring/phase9/logs/docker_workbench_http_phase9.log` |
| VSCode extension media copy | PASS | `docs/refactoring/phase9/logs/vscode_extension_media_copy_phase9.log` |
| VSIX package | PASS, `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main\crystal-viewer-0.0.4.vsix` | `docs/refactoring/phase9/logs/vscode_extension_package_phase9.log` |
| VSCode extension install | PASS, `kisti-edison.crystal-viewer@0.0.4` 확인 | `docs/refactoring/phase9/logs/vscode_extension_install_phase9.log`, `docs/refactoring/phase9/logs/vscode_extension_list_phase9.log` |
| About Phase 문자열 | PASS | `docs/refactoring/phase9/logs/about_strings_web_phase9.log`, `docs/refactoring/phase9/logs/about_strings_vscode_phase9.log` |
| old atoms BZ path scan | PASS | `docs/refactoring/phase9/logs/old_bz_path_scan_after_phase9.log` |

VSCode extension install 중 Node `DEP0169 url.parse()` deprecation warning이 출력되었지만 exit code는 0이었다. 설치 목록에는 기존 `undefined_publisher.crystal-viewer@0.0.1`도 남아 있으며, Phase 9에서 제거하지 않았다.

## 6. Utilities smoke matrix 및 Phase 1 checklist

- Utilities smoke matrix: `docs/refactoring/phase9/smoke_tests/utilities_smoke_matrix_phase9.md`
- Phase 1 기준 전체 수동 확인 체크리스트: `docs/refactoring/phase9/smoke_tests/phase1_manual_checklist_phase9.md`

자동/CLI 확인은 PASS다. Browser와 VSCode WebView 실제 클릭 기반 확인은 현재 세션에서 수행하지 않았으므로 checklist에 `미수행`으로 기록했다.

## 7. 전환기 잔여부 및 후속 Phase 제거 예정 항목

아래 항목은 `docs/refactoring/transitional_residuals_tracking.md`에도 등록했다.

| ID | 상태 | 현재 위치 | 남은 이유 | 제거 예정 Phase |
| --- | --- | --- | --- | --- |
| P8-DATA-06 | Carried | `src/utilities/application/brillouin_zone_service.cpp:24-58`, `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.cpp:71-79`, `src/atoms/atoms_template.h:1289`, `:1351`, `:1509`, `src/atoms/atoms_template.cpp:2441-2443`, `:5180-5184` | BZ enter/exit suppression 순서는 Utilities service로 인계했지만 실제 Data/Measurement suppression flag owner는 legacy AtomsTemplate에 남아 있다. | P9-UTIL-07로 인계, Phase 11 Legacy facade 축소 및 정리 |
| P9-UTIL-01 | Open | `src/atoms/atoms_template.h:587`, `:623`, `:749`, `:1605`, `:1614`, `:1622`, `:1631`, `:1661`, `:1664`, `src/atoms/atoms_template.cpp:1811-1812`, `:2118-2119`, `:2787`, `:2804`, `:2808`, `:2831` | legacy public-compatible BZ wrapper와 window body host가 AtomsTemplate에 남아 있다. | Phase 11 Legacy facade 축소 및 정리 |
| P9-UTIL-02 | Open | `src/utilities/brillouin_zone/bz_plot.h:14`, `:214-215`, `:227`, `:236-237`, `:248`, `:251`, `src/utilities/brillouin_zone/bz_plot.cpp:352-353`, `:400`, `:409`, `:459`, `:471`, `:475`, `:478`, `:491`, `:519` | BZPlotController가 아직 AtomsTemplate, VTKRenderer, VtkViewer, vtkCamera에 직접 닿는다. | Phase 10 Viewer, Mesh, 공통 UI 정리 |
| P9-UTIL-03 | Open | `src/utilities/brillouin_zone/bz_plot_layer.h:14-15`, `:30`, `:39`, `:78`, `:158-178`, `src/utilities/brillouin_zone/bz_plot_layer.cpp:30`, `:121`, `:133`, `:142`, `:151`, `:160` | BZPlotLayer가 Utilities 경계로 이동했지만 VTK actor와 VtkViewer 등록/제거 side effect를 직접 수행한다. | Phase 10 Viewer, Mesh, 공통 UI 정리 |
| P9-UTIL-04 | Open | `src/atoms/infrastructure/vtk_renderer.h:295`, `:316`, `:441-443`, `src/atoms/infrastructure/vtk_renderer.cpp:934-1005`, `:1011-1027`, `:1041`, `:1100`, `:1272`, `:1304`, `:1319`, `:1376`, `:1424`, `:1459` | BZ actor 생성/삭제/visibility vector owner가 VTKRenderer에 남아 있다. | Phase 10 Viewer, Mesh, 공통 UI 정리 |
| P9-UTIL-05 | Open | `src/app.cpp:441-443`, `:552-553`, `src/utilities/application/utilities_window_controller.cpp`, `src/utilities/application/utilities_actions.cpp:24-39` | App window key와 focus request는 UtilitiesActions로 감쌌지만 최종 window state owner는 App에 남아 있다. | Phase 11 Legacy facade 축소 및 정리 |
| P9-UTIL-06 | Open | `src/toolbar.cpp:450`, `:458`, `:461`, `:469`, `:472`, `:480`, `:483` | BZ mode 조회는 Utilities action으로 옮겼지만 실제 camera alignment는 Toolbar가 VtkViewer를 직접 호출한다. | Phase 10 Viewer, Mesh, 공통 UI 정리 |
| P9-UTIL-07 | Open | `src/utilities/application/brillouin_zone_service.cpp:24-58`, `src/utilities/application/brillouin_zone_visibility_gateway.h:12-41`, `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.cpp:53-79`, `src/atoms/atoms_template.h:1216`, `:1289`, `:1351`, `:1509`, `src/atoms/atoms_template.cpp:2336`, `:2441-2443`, `:4071`, `:5099`, `:5111`, `:5129`, `:5156`, `:5180-5184` | P8-DATA-06 orchestration은 Utilities service로 옮겼지만 suppression state와 실제 actor/grid 반영은 AtomsTemplate legacy owner에 남아 있다. | Phase 11 Legacy facade 축소 및 정리 |

## 8. 다음 Phase 인계

- Phase 10은 BZPlotController, BZPlotLayer, VTKRenderer, Toolbar camera alignment에 남은 VTK/VtkViewer coupling을 viewer/mesh/common UI 경계로 줄인다.
- Phase 11은 AtomsTemplate legacy public wrapper, window state host, Data/Measurement suppression state owner를 축소한다.
- Phase 9는 host/export/bootstrap/File/Data/Measurement 계약을 바꾸지 않았으므로 다음 Phase도 같은 artifact scan을 먼저 수행해야 한다.
