# Phase 8 상세 작업 결과서

작성일: 2026-08-25

## 1. 결론

Phase 8 Data Feature Separation 작업을 완료했다. Phase 7 결과 평가서를 기준선으로 삼아 Data menu 진입, DataMenuRequest, charge density/grid display state DTO, CHGCAR/XSF grid 전달 DTO, isosurface/surface/volumetric/plane/magnetization arrow workflow entry, 2D Slice Viewer entry, volume window/level sync gateway, ModelTree/Toolbar Data action entry, renderer actor/volume lifecycle 위치를 `data/domain`, `data/application`, `data/infrastructure`, `ui/data` 경계로 작게 분리했다.

자동 검증 기준으로 web/vscode WASM build, Docker `/workbench` HTTP smoke, VSCode extension package/install, boundary scan, host/export 문자열 scan은 PASS다. 후속 사용자 수동 테스트에서 실제 브라우저와 VSCode WebView Data smoke matrix 및 Phase 1 기준 전체 수동 확인 체크리스트도 특이사항 없음으로 PASS 확인했다.

## 2. 기준선 및 inventory

- Phase 7 기준선: `docs/refactoring/phase7_detailed_work_result.md`
- P8-0/P8-1 before inventory: `docs/refactoring/phase8/inventories/data_baseline_inventory_phase8.md`
- before scan:
  - `docs/refactoring/phase8/inventories/data_responsibility_inventory_before_phase8.txt`
  - `docs/refactoring/phase8/inventories/data_menu_wiring_before_phase8.txt`
  - `docs/refactoring/phase8/inventories/data_callers_before_phase8.txt`
  - `docs/refactoring/phase8/inventories/data_renderer_inventory_before_phase8.txt`
- after scan:
  - `docs/refactoring/phase8/inventories/data_responsibility_inventory_after_phase8.txt`
  - `docs/refactoring/phase8/inventories/data_menu_wiring_after_phase8.txt`
  - `docs/refactoring/phase8/inventories/data_callers_after_phase8.txt`
  - `docs/refactoring/phase8/inventories/data_renderer_inventory_after_phase8.txt`
  - `docs/refactoring/phase8/inventories/data_responsibility_cross_boundary_after_phase8.txt`

## 3. 수행 내용

### Data domain

다음 DTO/계약을 추가해 App/Menu/ModelTree/Toolbar가 legacy `AtomsTemplate::DataMenuRequest`, `ChargeDensityUI` 내부 state, renderer type을 직접 알지 않도록 했다.

- `src/data/domain/data_menu_request.h`
- `src/data/domain/grid_display_settings.h`
- `src/data/domain/grid_data_entry.h`
- `src/data/domain/charge_density_grid.h`
- `src/data/domain/slice_display_settings.h`
- `src/data/domain/volume_display_settings.h`
- `src/data/domain/magnetization_arrow_item.h`

### Data application

Data workflow entry와 visibility/tree/toolbar 동작을 application facade/service로 묶었다.

- `src/data/application/data_actions.h/.cpp`
- `src/data/application/data_atoms_gateway.h`
- `src/data/application/data_gateway_factory.h`
- `src/data/application/data_mesh_gateway.h`
- `src/data/application/data_window_controller.h/.cpp`
- `src/data/application/charge_density_service.h/.cpp`
- `src/data/application/slice_view_service.h/.cpp`
- `src/data/application/magnetization_arrow_service.h/.cpp`
- `src/data/application/volume_display_settings_service.h/.cpp`

### Data infrastructure

기존 renderer와 legacy owner 접근을 Data infrastructure 경계로 이동했다.

- `src/data/infrastructure/charge_density_renderer.h/.cpp`
- `src/data/infrastructure/magnetization_arrow_renderer.h/.cpp`
- `src/data/infrastructure/data_gateway_factory.cpp`
- `src/data/infrastructure/legacy_atoms_template_data_gateway.h/.cpp`
- `src/data/infrastructure/legacy_mesh_volume_settings_gateway.h/.cpp`

`ChargeDensityRenderer`와 `MagnetizationArrowRenderer`는 `atoms/infrastructure`에서 `data/infrastructure`로 이동했다. renderer 내부 VTK actor/volume 생성과 `VtkViewer::Instance()` scene 등록은 동작 보존을 위해 남기고 잔여부로 등록했다.
`DataActions`는 application port factory만 알고, concrete `LegacyAtomsTemplateDataGateway` 생성은 infrastructure 구현으로 제한했다.

### ui/data

Data menu label mapping과 toolbar simple charge density control 렌더링을 UI Data 경계로 이동했다.

- `src/ui/data/data_menu_mapper.h/.cpp`
- `src/ui/data/charge_density_toolbar_panel.h/.cpp`

`MainMenuBar`는 `data::domain::DataMenuRequest`와 단일 `openDataMenu` callback만 사용한다. `Toolbar`는 simple charge density control 본문을 `ui/data` panel과 `DataActions`에 위임한다.

### 기존 진입점 정리

- `src/app.cpp`: Data window/menu 호출을 `data::application::DataActions`로 전환했다.
- `src/model_tree.cpp`: Data 관련 grid/slice/surface/volume/magnetization tree action을 `DataActions`로 전환했다.
- `src/atoms/atoms_template.*`: legacy Data wrapper와 window body는 유지하되, Phase 8 gateway target/후속 제거 예정 주석을 남겼다.
- `src/atoms/ui/charge_density_ui.*`: renderer include/type을 `data/infrastructure`로 전환하고, MeshDetail volume setting 접근은 `VolumeDisplaySettingsService` gateway로 감쌌다.
- `src/ui/dialogs/about_dialog.cpp`: About Phase 정보를 `Phase 8`, `Data Feature Separation`, `completed`, `2026-08-25`로 갱신했다.
- `CMakeLists.txt`: 새 Data/UI Data source와 이동된 renderer source를 build target에 등록했다.

## 4. 보존 계약 확인

요청된 변경 금지 계약은 변경하지 않았다.

- `src/main.cpp` bootstrap 순서: 수정 없음.
- web/vscode Emscripten export 계약 및 embind public API 이름: source 수정 없음, artifact 문자열 scan PASS.
- web/vscode File menu 표시/숨김, progress popup, MemFS 파일 전달, `window.vscodeApi exportFile` postMessage 우선 동작, browser download fallback, `/api/integrate-xsf` 계약: 직접 수정 없음, contract scan PASS.
- Phase 5 File, Phase 6 Build/Edit, Phase 7 Measurement 잔여부: 직접 정리 대상이 아닌 항목은 되돌리거나 악화시키지 않았다.

검증 근거:

- `docs/refactoring/phase8/logs/file_build_edit_measurement_contract_scan_before_phase8.log`
- `docs/refactoring/phase8/logs/file_build_edit_measurement_contract_scan_after_phase8.log`
- `docs/refactoring/phase8/logs/export_host_bridge_strings_phase8.log`

## 5. 검증 결과

| 항목 | 결과 | 근거 |
| --- | --- | --- |
| Data domain/application boundary scan | PASS | `docs/refactoring/phase8/logs/data_boundary_scan_after_phase8.log` |
| whitespace check | PASS | `docs/refactoring/phase8/logs/git_diff_check_phase8.log`; CRLF 경고만 존재 |
| web WASM build | PASS | `docs/refactoring/phase8/logs/build_web_phase8.log` |
| Docker image build 및 `/workbench` HTTP smoke | PASS | `docs/refactoring/phase8/logs/docker_workbench_phase8.log`, `docs/refactoring/phase8/logs/docker_workbench_http_phase8.log` (`status=200 length=5787`) |
| vscode WASM build | PASS | `docs/refactoring/phase8/logs/build_vscode_phase8.log` |
| VSCode extension media copy | PASS | `docs/refactoring/phase8/logs/vscode_extension_media_copy_phase8.log` |
| VSIX package | PASS | `docs/refactoring/phase8/logs/vscode_extension_package_phase8.log` |
| VSCode extension install | PASS | `docs/refactoring/phase8/logs/vscode_extension_install_phase8.log`, `docs/refactoring/phase8/logs/vscode_extension_list_phase8.log` |
| About Phase 문자열 | PASS | `docs/refactoring/phase8/logs/about_strings_web_phase8.log`, `docs/refactoring/phase8/logs/about_strings_vscode_phase8.log` |

VSIX 경로: `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main\crystal-viewer-0.0.4.vsix`

참고: VS Code CLI 설치 중 Node `DEP0169 url.parse()` deprecation warning이 출력됐지만 exit code는 0이었다. 설치 목록에는 기존 `undefined_publisher.crystal-viewer@0.0.1`도 함께 남아 있어 Phase 8에서는 제거하지 않았다.

## 6. Data smoke matrix 및 Phase 1 체크리스트

- Data smoke matrix: `docs/refactoring/phase8/smoke_tests/data_smoke_matrix_phase8.md`
- Phase 1 기준 전체 수동 확인 체크리스트: `docs/refactoring/phase8/smoke_tests/phase1_manual_checklist_phase8.md`

자동/CLI 검증 항목은 PASS다. 실제 CHGCAR/XSF 대표 파일 import, Data menu 5개 entry, 2D Slice Viewer, volume window/level sync, ModelTree/Toolbar 조작, browser/VSCode WebView click flow는 후속 사용자 수동 테스트에서 특이사항 없음으로 PASS 확인했다.

## 7. 전환기 잔여부 및 후속 Phase 제거 예정 항목

아래 항목은 `docs/refactoring/transitional_residuals_tracking.md`에도 같은 ID로 등록했다.

| ID | 현재 위치 | 남은 이유 | 제거 예정 Phase |
| --- | --- | --- | --- |
| P8-DATA-01 | `src/atoms/atoms_template.h:364`, `:585`, `:626-632`, `src/atoms/atoms_template.cpp:1687`, `:2019`, `:2041`, `:2054`, `src/data/infrastructure/legacy_atoms_template_data_gateway.cpp:76-89`, `:152-314` | Data window body와 `chargeDensityUI()` legacy owner 보존 | Phase 11 Legacy facade 축소 및 정리 |
| P8-DATA-02 | `src/atoms/ui/charge_density_ui.h:475-477`, `:627`, `:724`, `:827`, `:847`, `:863`, `src/atoms/ui/charge_density_ui.cpp:257`, `:321`, `:1770`, `:1810`, `:1853`, `:2675`, `:3076-3088`, `:3346`, `:3476`, `:3533`, `:3608`, `:3694`, `:3824`, `:4078` | grid display state, renderer cache, slice cache, magnetization update 순서 보존 | Phase 11 Legacy facade 축소 및 정리 |
| P8-DATA-03 | `src/data/infrastructure/charge_density_renderer.cpp:443`, `:464`, `:532`, `:545`, `:868`, `:989`, `:1097`, `src/data/infrastructure/magnetization_arrow_renderer.cpp:99`, `:129`, `:223`, `:229` | renderer의 VTK actor/volume 생성과 `VtkViewer::Instance()` scene 등록/삭제 직접 호출 보존 | Phase 10 Viewer, Mesh, 공통 UI 정리 |
| P8-DATA-04 | `src/mesh_detail.h:64`, `src/mesh_detail.cpp:245`, `src/data/infrastructure/legacy_mesh_volume_settings_gateway.cpp:11-19`, `src/atoms/atoms_template.cpp:1971-1972`, `:2285-2286`, `src/atoms/ui/charge_density_ui.cpp:1126-1127`, `:3508-3509`, `src/model_tree.cpp:351-352`, `:2314-2315` | Data volume setting gateway는 생겼지만 실제 shared MeshDetail owner와 control UI 보존 | Phase 10 Viewer, Mesh, 공통 UI 정리 |
| P8-DATA-05 | `src/model_tree.cpp:262-286`, `:1240-1252`, `:1391-1443`, `:1545-1669`, `:1772-1780`, `:1829-2007`, `:2048-2072`, `:2108` | Data tree action은 facade화했지만 node rendering/icon decision은 ModelTree에 남음 | Phase 11 Legacy facade 축소 및 정리 |
| P8-DATA-06 | `src/atoms/atoms_template.h:1280`, `:1330-1342`, `src/atoms/atoms_template.cpp:2329-2353`, `:2439-2444`, `:2805`, `:2816`, `:2832`, `:5941`, `:6016`, `:6028` | BZ Plot과 Data grid/volume suppression 복원 계약 보존 | Phase 9 Utilities 전환 |

Toolbar simple charge density control의 기존 직접 `ChargeDensityUI` 의존은 `ui/data/ChargeDensityToolbarPanel`과 `DataActions` 경유로 제거했으므로 별도 Open 잔여부로 등록하지 않았다.

## 8. 다음 Phase 인계

- Phase 9는 Utilities/BZ Plot 전환 시 P8-DATA-06부터 정리한다.
- Phase 10은 renderer scene 등록과 MeshDetail shared volume setting gateway(P8-DATA-03, P8-DATA-04)를 viewer/mesh common boundary로 이동한다.
- Phase 11은 `AtomsTemplate` legacy Data wrapper, `ChargeDensityUI` state owner, ModelTree Data node renderer(P8-DATA-01, P8-DATA-02, P8-DATA-05)를 축소한다.
- Phase 8 수동 smoke는 2026-08-25 사용자 확인 기준 특이사항 없음으로 완료됐다.
