# 전환기 잔여부 추적 관리 문서

최종 갱신일: 2026-08-28

기준:
- Phase 11-5 최종 검증 이후 현재 작업 트리.
- `docs/refactoring/phase11/inventories/final_residual_closure_matrix_before_phase11.md`
- `docs/refactoring/phase11/logs/phase11_baseline_contract_scan.txt`
- `docs/refactoring/phase11/logs/phase11_legacy_boundary_scan_before.txt`
- `docs/refactoring/phase11/logs/phase11_2_file_boundary_scan.txt`
- `docs/refactoring/phase11/logs/phase11_2_file_import_export_smoke.txt`
- `docs/refactoring/phase11/logs/phase11_3_build_edit_measurement_boundary_scan.txt`
- `docs/refactoring/phase11/logs/phase11_3_measurement_overlay_smoke_matrix.txt`
- `docs/refactoring/phase11/logs/phase11_3_build_edit_regression_smoke.txt`
- `docs/refactoring/phase11/logs/phase11_3_artifact_contract_scan.txt`
- `docs/refactoring/phase11/logs/phase11_4_data_utilities_boundary_scan.txt`
- `docs/refactoring/phase11/logs/phase11_4_visibility_suppression_restore_scan.txt`
- `docs/refactoring/phase11/logs/phase11_4_data_utilities_measurement_regression_smoke.txt`
- `docs/refactoring/phase11/logs/phase11_4_artifact_contract_scan.txt`
- `docs/refactoring/phase11/logs/phase11_5_final_residual_scan.txt`
- `docs/refactoring/phase11/logs/phase11_5_legacy_boundary_scan.txt`
- `docs/refactoring/phase11/logs/phase11_5_web_wasm_smoke.txt`
- `docs/refactoring/phase11/logs/phase11_5_vscode_wasm_smoke.txt`
- `docs/refactoring/phase11/logs/phase11_5_web_wasm_smoke_after_about_update.txt`
- `docs/refactoring/phase11/logs/phase11_5_vscode_wasm_smoke_after_about_update.txt`
- `docs/refactoring/phase11/logs/phase11_5_artifact_contract_scan.txt`
- `docs/refactoring/phase11/logs/phase11_5_about_artifact_string_scan.txt`
- `docs/refactoring/phase11/logs/phase11_5_docker_build_workbench.txt`
- `docs/refactoring/phase11/logs/phase11_5_docker_workbench_smoke.txt`
- `docs/refactoring/phase11/logs/phase11_5_docker_build_workbench_after_about_update.txt`
- `docs/refactoring/phase11/logs/phase11_5_docker_workbench_smoke_after_about_update.txt`
- `docs/refactoring/phase11/logs/phase11_5_vscode_extension_media_copy.txt`
- `docs/refactoring/phase11/logs/phase11_5_vscode_extension_package.txt`
- `docs/refactoring/phase11/logs/phase11_5_vscode_extension_install.txt`
- `docs/refactoring/phase11/logs/phase11_5_vscode_extension_list.txt`
- `docs/refactoring/phase11/logs/phase11_5_vscode_extension_media_copy_after_about_update.txt`
- `docs/refactoring/phase11/logs/phase11_5_vscode_extension_package_after_about_update.txt`
- `docs/refactoring/phase11/logs/phase11_5_vscode_extension_install_after_about_update.txt`
- `docs/refactoring/phase11/logs/phase11_5_vscode_extension_list_after_about_update.txt`
- `docs/refactoring/phase11/logs/phase11_5_git_diff_check.txt`
- `docs/refactoring/phase11/logs/phase11_5_manual_blocker_followup_scan.txt`
- `docs/refactoring/phase11/smoke_tests/phase11_5_smoke_matrix.md`
- `docs/refactoring/phase11/smoke_tests/phase1_manual_checklist_phase11_5.md`
- `docs/refactoring/refactoring_midterm_progress_report_phase0_phase4.md`
- `docs/refactoring/phase10_detailed_work_result.md`
- `docs/refactoring/phase10_1_detailed_work_result.md`
- 현재 `src/`, `app/workbench/page.tsx`, Phase 10-1 검증 로그 소스 스캔.
- 사용자 수동테스트: 일반 XSF import 중 web worker error/progress 정지, BZ mode에서 Crystal Mode 복귀 시 Unit Cell 미표시.

이 문서는 사용자 동작과 공개 host/API 계약을 보존하기 위해 전환기 동안 의도적으로 남겨 둔 잔여부를 추적한다. 제품 백로그 자체가 아니며, 기준선 제품 결함과 외부 도구 경고는 리팩터링 차단 항목과 분리해 관리한다.

Phase 11-5 수동 검증 중 발견된 사용자 동작 회귀는 기준선 제품 결함으로 분리하지 않는다. Phase 11의 보호 계약을 깨는 코드상 blocker로 등록하고, Phase 11-5 연장 작업에서 직접 닫는다.

## 상태 규칙

| 상태 | 의미 |
| --- | --- |
| 열림 | 현재 코드에 후속 Phase에서 처리해야 할 책임 또는 의존성 잔여부가 남아 있다. |
| 종료 | 현재 소스 스캔 기준으로 해당 Phase가 담당한 잔여부가 제거됐거나 계획된 경계 뒤로 이동했다. |
| 인계 | 잔여부가 후속 Phase 또는 다른 ID로 명시적으로 넘어갔다. 인계 대상이 종료되기 전에는 원 항목을 임의로 종료하지 않는다. |
| 대체 | 다른 ID가 후속 작업을 완전히 소유하게 되어 독립 추적이 필요 없어졌다. |
| 기준선 제외 | 기존 기준선 동작 또는 수동 확인 제외 항목이다. 후속 Phase가 명시적으로 수정 대상으로 삼지 않는 한 리팩터링 완료 차단 항목으로 보지 않는다. |
| 외부 의존/수동 검증 대기 | 애플리케이션 코드 밖의 도구/환경 경고 또는 실제 GUI 수동 확인 제약이다. 코드 잔여부와 분리해 추적한다. |

## 요약

| 영역 | 열림 | 종료 | 인계 | 대체 | 기준선 제외 | 외부 의존/수동 검증 대기 | 비고 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Phase 11-5 수동 검증 blocker | 2 | 0 | 0 | 0 | 0 | 0 | 일반 XSF import worker/progress 실패와 BZ->Crystal Unit Cell restore 실패를 Phase 11-5 연장 blocker로 등록했다. |
| Phase 0-4 기준선/App/Windows | 0 | 4 | 0 | 2 | 1 | 1 | Phase 11-1에서 App/Window/Web shell 직접 대상은 종료 또는 대체됐고, VSCode CLI 경고는 외부 도구 이슈로 분리했다. |
| Phase 5 File | 0 | 6 | 0 | 4 | 0 | 0 | Phase 11-2에서 File action, import transaction/popup, parser detection/worker, export scene/host port 경계를 종료 또는 대체했다. |
| Phase 6 Build/Edit | 0 | 3 | 0 | 5 | 0 | 0 | Phase 11-3에서 Build/Edit gateway, UI parent pointer, selection/delete/restore/bond mutation 경계를 종료 또는 대체했다. |
| Phase 7 Measurement | 0 | 4 | 0 | 3 | 0 | 0 | Phase 11-3에서 Measurement state/presenter/adapter 경계를 대체했고 `P7-MEAS-03`, `P7-MEAS-06` 재발은 없었다. |
| Phase 8 Data | 0 | 3 | 0 | 3 | 0 | 0 | Phase 11-4에서 Data UI owner/state/session과 ModelTree provider/action helper 경계를 종료 또는 대체했다. |
| 교차 Phase 인계 | 0 | 2 | 0 | 0 | 0 | 0 | File 인계와 BZ/Data/Measurement visibility 인계 모두 종료됐다. |
| Phase 9 Utilities | 0 | 6 | 0 | 2 | 0 | 0 | Phase 11-4에서 BZ UI host와 cross-feature visibility service/gateway 경계를 종료 또는 대체했다. |

## Phase 0-4 기준선/App/Windows 잔여부

| ID | 상태 | 현재 근거 | 현재 판정 | 후속 인계 |
| --- | --- | --- | --- | --- |
| P1-BASE-01 | 기준선 제외 | `docs/refactoring/phase1_detailed_work_result.md:147`, `:273-274`, `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md:1267` | `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 Phase 1 기준본 비교에서 기존 오동작으로 분리됐다. 이후 Phase 회귀 판정에서는 제외 기준으로 유지한다. | 제품 버그로 고칠 때만 별도 이슈로 다룬다. 리팩터링 Phase 완료 판정 조건에는 넣지 않는다. |
| P1-VAL-01 | 대체 | `src/windows/application/window_visibility_store.h:7`, `:18`, `:28`, `src/windows/application/window_visibility_store.cpp:21`, `:39`, `:59`, `:83`, `:98`, `:106`, `:109-111`, `:117`, `:139-143`, `:149`; `docs/refactoring/phase11/logs/phase11_5_final_residual_scan.txt` | Phase 11-1에서 `/settings/window_visibility.ini` key 계약을 `kDirectVisibilityKeys`, `WriteLegacyGroupKeys`, `ApplyLegacyGroupKey`, `ApplyDirectWindowKey` 기반으로 고정했다. legacy group key를 먼저 해석하고 split-window key가 뒤에서 덮어쓰는 기존 계약을 코드와 주석으로 보존했다. | 별도 key 주입 수동 fixture 대신 source-level key registry와 web/vscode WASM build smoke로 대체했다. Phase 11-5에서도 코드 잔여부로 재분류되지 않았다. |
| P1-TOOL-01 | 외부 의존/수동 검증 대기 | `docs/refactoring/phase11/logs/phase11_5_vscode_extension_install_after_about_update.txt:3`, `docs/refactoring/phase11/logs/phase11_5_vscode_extension_list_after_about_update.txt:4`, `:17` | VS Code CLI `DEP0169 url.parse()` 경고와 기존 `undefined_publisher.crystal-viewer@0.0.1` 설치 항목이 계속 관찰된다. VSIX package/install 자체는 성공했고 `kisti-edison.crystal-viewer@0.0.4`가 extension list에 남았다. | 외부 VSCode/Node 도구 체인 경고다. 앱 코드 리팩터링 차단 항목으로 보지 않는다. |
| P2-WIN-01 | 종료 | `src/windows/infrastructure/app_window_shell_controller.h:16-23`, `src/windows/infrastructure/app_window_shell_controller.cpp:12-17`, `src/windows/application/window_shell_service.h:18`, `src/windows/application/window_shell_service.cpp:10-25`, `src/app.h:300`, `:307`, `src/app.cpp:692-701`; `rg -n "LegacyAppWindowController|legacy_app_window_controller" src CMakeLists.txt` 결과 없음 | Phase 11-1에서 partial `LegacyAppWindowController` source를 제거하고 `AppWindowShellController` compatibility adapter가 `App::ShowWindow()`/`App::FocusWindow()`로 위임하도록 대체했다. | 종료했다. |
| P3-WEB-01 | 종료 | `app/workbench/page.tsx:38`, `:40`, `:402-404`, `:410`, `:496`; `rg -n "new Date\(\)\.getTime|VTK-Workbench\.js\?v=" app/workbench/page.tsx` 결과 없음; `docs/refactoring/phase11/logs/phase11_5_docker_build_workbench_after_about_update.txt`, `docs/refactoring/phase11/logs/phase11_5_docker_workbench_smoke_after_about_update.txt` | `VTK-Workbench.js`와 `.wasm` URL query가 render마다 바뀌지 않도록 `WASM_ASSET_VERSION`/`wasmAssetUrl()`로 고정했다. `createViewer(moduleConfig)` bootstrap은 유지했다. | 종료했다. Docker 기반 Next build와 `/workbench` HTTP smoke가 Phase 11-5 About 갱신 후에도 통과했다. |
| P3-UTIL-LOG-01 | 종료 | `src/ui/utilities/bz_plot_ui.cpp:209`, `src/utilities/application/utilities_actions.cpp:66-67`, `src/utilities/application/brillouin_zone_service.cpp:18`, `:24-25`, `:39`, `:51-58`, `:118`, `:128-136`, `src/utilities/domain/special_points.h:242`, `:280` | BZ special point table render는 `UtilitiesActions::GetSpecialPointTable()`을 계속 사용하되, `BrillouinZoneService`가 current cell matrix 기반 cache를 소유하게 했다. `detectLatticeType()`의 진단 로그는 cell 변경 또는 BZ mode 생성 경로에서만 다시 발생한다. | 종료했다. |
| P4-WIN-01 | 종료 | `src/windows/application/focus_service.h:79`, `src/windows/application/focus_service.cpp:82`, `src/windows/application/layout_preset_service.h:58-82`, `src/windows/application/layout_preset_service.cpp:66-99`, `src/ui/app_shell/focus_shell.cpp:12-52`, `src/ui/app_shell/layout_preset_shell.cpp:18-166`; `rg -n "#include <imgui.h>|ImGui::|DockBuilder|SetWindowFocus" src/windows` 결과 없음 | `windows/application`의 ImGui focus와 dock concrete 적용부를 `ui/app_shell`의 `FocusShell`, `LayoutPresetShell`로 이동했다. application layer는 focus/layout state와 DTO 계산만 담당한다. | 종료했다. |
| P4-APP-01 | 대체 | `src/app.cpp:368`, `:613-616`, `:692-701`, `src/app.h:253`, `:262`, `:271`, `:280`, `:289`, `:300`, `:307`, `:337`, `src/windows/application/window_shell_service.cpp:10-25`, `src/ui/app_shell/focus_shell.cpp:12-52`, `src/ui/app_shell/layout_preset_shell.cpp:129-166` | Phase 11-1에서 App의 legacy window wrapper 직접 flag mutation을 `WindowShellService`로 모으고, focus/layout concrete는 UI shell adapter로 옮겼다. App에는 composition root, top-level menu callback, progress/About popup coordinator 역할만 남긴다. | 직접 App/Window/Web shell 잔여부는 대체됐다. File/Build/Edit/Data/Measurement/Utilities feature facade 잔여는 각 Phase 11-2~11-4 ID가 계속 소유한다. |

## Phase 5 File 잔여부

| ID | 상태 | 현재 근거 | 현재 판정 | 후속 인계 |
| --- | --- | --- | --- | --- |
| P5-FILE-01 | 종료 | `src/file/application/file_actions.cpp:16-17`, `:27-43`, `src/file/application/file_action_service.h:19-49`, `src/file/application/file_action_service.cpp:18-31`, `src/file/infrastructure/file_loader_application_adapter.cpp:44-51` | `FileActions`는 `DefaultFileActionService()`만 해석하고, import/export/dialog 호출은 `FileActionService`가 application port로 위임한다. `FileActions` 직접 `FileLoader` 호출은 제거됐다. | 종료했다. |
| P5-FILE-02 | 대체 | `src/file/infrastructure/file_loader_application_adapter.h:16-32`, `src/file/infrastructure/file_loader_application_adapter.cpp:21-41`, `:44-51`, `CMakeLists.txt:94-95`; `rg -n "legacy_file_loader_adapter|LegacyFileLoaderAdapter" src CMakeLists.txt` 결과 없음 | `LegacyFileLoaderAdapter` source/CMake 항목을 제거하고, embind/static compatibility가 필요한 `FileLoader::Instance()` 접근만 `FileLoaderApplicationAdapter` 뒤에 격리했다. | 독립 legacy adapter 잔여부는 대체됐다. `FileLoader` public host facade 자체는 embind 계약 보존 범위로 남긴다. |
| P5-FILE-03 | 대체 | `src/file/application/structure_import_state.h:19-45`, `src/file/application/structure_import_transaction_service.h:48-79`, `src/file/application/structure_import_transaction_service.cpp:9-54`, `src/file/infrastructure/structure_import_scene_gateway.cpp:55-143`, `src/file_loader.cpp:414-432`, `:547-568` | replace popup/deferred MemFS filename/replace transaction snapshot은 application DTO와 transaction service로 묶고, scene concrete 접근은 infrastructure gateway로 이동했다. | runtime callback order는 `FileLoader` compatibility facade가 보존한다. 별도 열림 항목으로 남기지 않는다. |
| P5-FILE-04 | 종료 | `src/file/application/structure_import_state.h:19-52`, `src/ui/file/structure_import_dialogs.h:18-43`, `src/ui/file/structure_import_dialogs.cpp:12-17`, `src/ui/file/export_warning_dialog.h:18-25`, `src/ui/file/export_warning_dialog.cpp:11-14`, `src/file_loader.h:223`, `:461-463`, `src/file_loader.cpp:1841-1900`, `:1915-1919`; `rg -n "RenderXsfGridImportPopups|RenderExportWarningPopup|m_ShowStructureReplacePopup|m_DeferredStructureFileName" src/file_loader.cpp src/file_loader.h src/file` 결과 없음 | popup draw는 `ui/file`에 유지하고 popup/deferred/warning 상태는 File application DTO로 이동했다. public App/Menu 경계는 `RenderFileDialogs()` 하나로 축소됐다. | 종료했다. |
| P5-FILE-05 | 대체 | `src/bind_function.cpp:18`, `:24-26`, `src/file/infrastructure/structure_parser_worker.cpp:24-63`, `src/file_loader.cpp:516`, `:742-743`, `:847-1077`, `:1110-1787`, `docs/refactoring/phase11/logs/phase11_2_file_import_export_smoke.txt` | embind public API 이름과 main-runtime apply callback 이름은 계약으로 보존하고, concrete parser 실행은 `StructureParserWorker`로 이동했다. static wrapper는 host entry compatibility만 담당한다. | 공개 API 보존용 facade로 대체됐다. 제거 대상이 아니라 artifact contract scan 대상으로 유지한다. |
| P5-FILE-06 | 대체 | `src/file/application/structure_import_transaction_service.cpp:9-54`, `src/file/infrastructure/structure_import_scene_gateway.cpp:65-143`, `src/file_loader.cpp:452-482`, `:1114-1165`, `:1369-1378`, `:1453-1462`, `:1530-1539`, `:1608-1617`, `:1685-1694`, `:1762-1771` | scene replace rollback/finalize body는 transaction service와 scene gateway가 소유한다. `FileLoader` apply callbacks는 결과 적용 순서와 popup/progress 계약을 보존하기 위한 얇은 위임만 수행한다. | callback compatibility path로 대체됐다. 독립 열림 항목으로 남기지 않는다. |
| P5-FILE-07 | 종료 | `src/file/infrastructure/host_import_bridge.cpp:33-50`, `:82-99`, `:140-166`, `:192-252`, `:275-294`, `src/file/infrastructure/host_export_bridge.cpp:81-87`, `:175-176`, `src/file/infrastructure/host_export_port.h:17-20`, `src/file/infrastructure/host_export_port.cpp:11-16`, `app/workbench/page.tsx:19-30`, `:111`, `:166-177`, `docs/refactoring/phase11/logs/phase11_2_file_import_export_smoke.txt` | progress popup, MemFS 전달, embind callback 이름, VSCode `exportFile` postMessage 우선 동작, browser download fallback, `/api/integrate-xsf` 계약은 source/artifact scan에서 유지됐다. 내부 export target만 host port 뒤로 이동했다. | 종료했다. Browser/VSCode 실제 클릭은 이 자동 smoke 범위 밖으로 기록한다. |
| P5-FILE-08 | 종료 | `src/file_loader.h:302-303`, `:429`, `:434`, `src/file_loader.cpp:995-1051`, `:1623-1771` | CIF/MOL이 더 이상 POSCAR 공통 apply callback으로 흘러가지 않고 `CifParseTask`/`MolParseTask`와 `ApplyCIFParseResult`/`ApplyMOLParseResult` 전용 경로를 사용한다. | 종료했다. |
| P5-FILE-09 | 종료 | `src/file/application/file_format_registry.h:19-37`, `src/file/application/file_format_registry.cpp:12-43`, `src/file/infrastructure/structure_file_format_detector.cpp:105`, `:152-171`, `src/file_loader.cpp:836` | application format registry는 `StructureFileFormatProbe` 분류만 담당하고 concrete parser probe/read는 infrastructure detector로 이동했다. | 종료했다. |
| P5-FILE-10 | 종료 | `src/file/application/structure_export_coordinator.h:28-76`, `src/file/application/structure_export_coordinator.cpp:28-79`, `src/file/infrastructure/structure_export_scene_gateway.cpp:16-50`, `src/file/infrastructure/host_export_port.cpp:11-16`, `src/file_loader.cpp:1942-1967` | export coordinator는 scene snapshot port와 host export port를 통해 orchestration/formatting만 수행한다. scene concrete access와 host bridge delivery는 infrastructure로 분리됐다. | 종료했다. |

## Phase 6 Build/Edit 잔여부

| ID | 상태 | 현재 근거 | 현재 판정 | 후속 인계 |
| --- | --- | --- | --- | --- |
| P6-BE-01 | 대체 | `src/build/infrastructure/atoms_template_build_adapter.h:20`, `:44`, `src/build/infrastructure/atoms_template_build_adapter.cpp:18-56`, `src/edit/infrastructure/atoms_template_edit_adapter.h:20`, `:63`, `src/edit/infrastructure/atoms_template_edit_adapter.cpp:22-257`, `src/build/application/build_actions.cpp:22-48`, `src/edit/application/edit_actions.cpp:27-66`; `rg -n "legacy_atoms_template_build_gateway|legacy_atoms_template_edit_gateway" src CMakeLists.txt` 결과 없음 | legacy-named Build/Edit gateway source와 CMake 항목을 제거하고, public compatibility wrapper 접근은 `AtomsTemplateBuildAdapter`/`AtomsTemplateEditAdapter` 뒤로 격리했다. | wrapper 자체는 host/API 호환 경로로 남기되 legacy target 항목은 대체됐다. |
| P6-BE-02 | 대체 | `src/atoms/atoms_template.h:1577-1581`, `src/ui/build/build_windows.cpp:40-49`, `src/ui/edit/edit_windows.cpp:52-67`; `rg -n "LegacyAtomsTemplateBuildGateway|LegacyAtomsTemplateEditGateway|parent.*AtomsTemplate|AtomsTemplate.*parent" src/build src/edit src/ui/build src/ui/edit` 결과 없음 | Build/Edit UI의 `AtomsTemplate* parent` 보관과 legacy UI/gateway friend 의존을 제거했다. private apply 호환이 필요한 Edit adapter friend만 명시적으로 남겼다. | broad friend/parent pointer 잔여부는 explicit adapter 경계로 대체됐다. |
| P6-BE-03 | 대체 | `src/build/application/build_actions.cpp:22-48`, `src/build/infrastructure/atoms_template_build_adapter.cpp:18-56`, `src/ui/build/periodic_table_ui.cpp:391`, `:409`, `src/ui/build/bravais_lattice_ui.cpp:469`, `:506`, `:523`, `src/edit/application/edit_atoms_gateway.h:58`, `:63`, `:108`, `:113`, `:118`, `src/edit/infrastructure/atoms_template_edit_adapter.cpp:48-52`, `:107-194`, `src/atoms/atoms_template.h:1577-1581` | Build 생성/Bravais 적용과 Edit atom/cell/bond mutation 호출 지점은 feature service/gateway를 지나가게 했다. renderer/domain state를 직접 만지는 본문은 호환 adapter가 소유하는 `AtomsTemplate` bridge 안에 제한했다. | 실제 scene mutation body 제거는 기능 계약을 흔드는 대형 변경이므로 Phase 11-3에서는 adapter boundary로 대체했다. |
| P6-BE-04 | 대체 | `src/edit/application/edit_atoms_gateway.h:118-143`, `src/edit/infrastructure/atoms_template_edit_adapter.cpp:194-252`, `src/ui/edit/bond_ui.cpp:44`, `:61`, `:159`, `:186-190`; `rg -n "LegacyAtomsTemplateEditGateway|m_parent" src/ui/edit src/edit` 결과 없음 | Bond UI의 recreate/clear/style/performance side effect를 `EditAtomsGateway` port 뒤로 이동했다. UI는 사용자 입력을 유지하고 실제 bond mutation은 adapter/application 경계로 위임한다. | 독립 UI-legacy coupling 잔여부는 대체됐다. |
| P6-BE-05 | 대체 | `src/edit/application/edit_atoms_gateway.h:88-113`, `src/edit/infrastructure/atoms_template_edit_adapter.cpp:72-194`, `src/ui/edit/atom_editor_ui.cpp:208`, `:567`, `:577`, `:663`, `:667`, `:671`, `:686`; `rg -n "LegacyAtomsTemplateEditGateway|m_parent" src/ui/edit src/edit` 결과 없음 | atom selection, bulk delete/restore, symbol selection side effect를 `EditAtomsGateway` port와 `AtomsTemplateEditAdapter`로 이동했다. 주변 원자 숨김/복원, batch guard, bond rebuild 순서는 adapter에서 기존 순서로 보존한다. | UI bulk mutation 잔여부는 adapter boundary로 대체됐다. |
| P6-BE-06 | 종료 | `src/edit/application/edit_atoms_gateway.h:80-103`, `src/edit/infrastructure/atoms_template_edit_adapter.cpp:62-104`, `src/ui/edit/atom_editor_ui.cpp:208`, `:663-686`, `src/ui/edit/edit_windows.cpp:52-57`; `rg -n "parent.*AtomsTemplate|AtomsTemplate.*parent|m_parent" src/ui/edit src/edit` 결과 없음 | UI table selection과 viewer selection visual sync 호출을 gateway port 뒤로 이동했고, edit window render마다 explicit adapter를 주입한다. | 종료했다. |
| P6-BE-07 | 종료 | `src/ui/common/ui_metrics.h:24-30`, `src/ui/common/ui_metrics.cpp:15-20`, `src/ui/build/bravais_lattice_ui.cpp:37-38`, `:259` | Build UI의 direct `App::UiScale()`/`App::TextBaseWidth()` 호출을 common UI metrics helper 뒤로 이동했다. | Phase 10에서 종료했다. common UI metrics 계약만 유지한다. |
| P6-BE-08 | 종료 | `src/ui/build/build_windows.cpp:40-49`, `src/ui/build/periodic_table_ui.h:55`, `src/ui/build/bravais_lattice_ui.h:50`, `src/ui/edit/edit_windows.cpp:52-67`, `src/ui/edit/atom_editor_ui.h:48`, `src/ui/edit/bond_ui.h:46`, `src/ui/edit/cell_info_ui.h:42`; `rg -n "LegacyAtomsTemplateBuildGateway|LegacyAtomsTemplateEditGateway|m_parent" src/ui/build src/ui/edit` 결과 없음 | Build/Edit UI 객체가 legacy infrastructure gateway나 parent pointer를 직접 보관하지 않고, window host가 feature gateway를 명시 주입한다. | 종료했다. |

## Phase 7 Measurement 잔여부

| ID | 상태 | 현재 근거 | 현재 판정 | 후속 인계 |
| --- | --- | --- | --- | --- |
| P7-MEAS-01 | 대체 | `src/measurement/infrastructure/atoms_template_measurement_adapter.h:20-37`, `src/measurement/infrastructure/atoms_template_measurement_adapter.cpp:11-86`, `src/measurement/application/measurement_actions.cpp:13-77`; `rg -n "legacy_atoms_template_measurement_gateway|LegacyAtomsTemplateMeasurementGateway" src CMakeLists.txt` 결과 없음 | legacy-named Measurement gateway를 제거하고 `MeasurementActions`의 `AtomsTemplate` 호환 접근을 `AtomsTemplateMeasurementAdapter`로 대체했다. public Measurement API 이름은 host/UI 호환 계약으로 보존한다. | legacy gateway target은 대체됐다. |
| P7-MEAS-02 | 대체 | `src/measurement/application/measurement_state.h:26`, `:39`, `:53`, `:68`, `:86-103`, `src/atoms/atoms_template.h:262`, `:266`, `:1132`, `:1290`, `src/atoms/atoms_template.cpp:3264-3315`, `:3451-3715`, `:4130-4396`, `:4481-4899`; `rg -n "m_MeasurementMode|m_MeasurementPickedAtomIds|m_DistanceMeasurements|m_AngleMeasurements|m_DihedralMeasurements|m_CenterMeasurements" src/atoms src/measurement src/ui` 결과 없음 | mode, picked ids, measurement logical lists, counters, style snapshot을 `measurement::application::MeasurementState`로 모았다. `AtomsTemplate`은 호환 shell로 해당 state 객체를 보관하고 기존 picking/drag/list 동작을 위임 경계에서 유지한다. | scattered `AtomsTemplate` member 잔여부는 Measurement application state로 대체됐다. |
| P7-MEAS-03 | 종료 | `src/measurement/infrastructure/vtk_measurement_actor_factory.h:29`, `src/measurement/infrastructure/vtk_measurement_actor_factory.cpp:63-445`, `src/measurement/infrastructure/vtk_measurement_overlay_session.h:61-153`, `src/measurement/infrastructure/vtk_measurement_overlay_session.cpp:28-605`, `docs/refactoring/phase11/logs/phase11_3_build_edit_measurement_boundary_scan.txt`, `docs/refactoring/phase11/logs/phase11_3_measurement_overlay_smoke_matrix.txt` | Phase 10-1에서 measurement VTK actor factory/session으로 옮긴 actor lifecycle이 유지됐다. Phase 11-3 scan에서도 legacy gateway/forbidden actor owner 재발은 없다. | 종료 유지. |
| P7-MEAS-04 | 대체 | `src/measurement/application/measurement_overlay_presenter.h:22`, `:30`, `:35`, `:40`, `:45`, `src/measurement/application/measurement_overlay_presenter.cpp:48-65`, `src/atoms/atoms_template.cpp:3721-3751`, `:3760-3958`, `src/ui/measurement/measurement_overlay_panel.cpp:13-93` | overlay mode/picked-count/style-panel state assembly와 clear/toggle action은 `MeasurementOverlayPresenter`로 이동했다. style clamp/apply와 existing renderer refresh 순서는 `AtomsTemplate` compatibility shell에서 보존한다. | overlay presenter/state assembly 잔여부는 대체됐다. |
| P7-MEAS-05 | 종료 | `src/viewer/domain/picking_result.h:18-22`, `src/viewer/domain/screen_rect.h:24-30`, `src/measurement/application/measurement_scene_gateway.h:32-40`, `src/measurement/application/measurement_actions.h:29-31`, `src/measurement/application/measurement_service.h:20-29` | Measurement application port에서 `vtkActor*`/`vtkRenderer*`를 제거하고 viewer DTO 기반 picking/drag 계약으로 대체했다. | Phase 10에서 종료했다. VTK pointer 복원은 legacy infrastructure adapter 내부로 제한한다. |
| P7-MEAS-06 | 종료 | `src/viewer/infrastructure/vtk_scene_gateway.h:29-60`, `src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp:12-53`, `src/vtk_viewer.h:209-320`, `src/vtk_viewer.cpp:2416-2459`, `:2667-2699`, `src/measurement/infrastructure/vtk_measurement_overlay_renderer.cpp:22-50`, `docs/refactoring/phase11/logs/phase11_3_build_edit_measurement_boundary_scan.txt`, `docs/refactoring/phase11/logs/phase11_3_measurement_overlay_smoke_matrix.txt` | Phase 10-1에서 Measurement 전용 `VtkViewer` public overlay API와 measurement-named scene gateway method를 제거하고 `VtkSceneLayer` 기반 generic overlay API로 일반화한 상태가 유지됐다. Phase 11-3 scan에서도 재발 없음. | 종료 유지. |
| P7-MEAS-07 | 종료 | `src/viewer/application/viewer_input_dispatcher.h:18-34`, `src/viewer/application/viewer_input_dispatcher.cpp:11-34`, `src/vtk_viewer.cpp:1327-1330`, `:1434-1464`, `:1512-1515`, `src/ui/viewer/viewer_window.cpp:67` | `VtkViewer` event loop의 MeasurementActions 직접 호출을 feature-neutral viewer input dispatcher로 이동했다. | Phase 10에서 종료했다. |

## Phase 8 Data 잔여부

| ID | 상태 | 현재 근거 | 현재 판정 | 후속 인계 |
| --- | --- | --- | --- | --- |
| P8-DATA-01 | 대체 | `src/atoms/atoms_template.h:362-365`, `:1144`, `:1174`, `src/atoms/atoms_template.cpp:658`, `:1423-1564`, `src/data/infrastructure/charge_density_ui_host.h:23-46`, `src/data/infrastructure/charge_density_ui_host.cpp:16-29`, `src/data/infrastructure/atoms_template_data_adapter.h:17-61`; `rg -n "LegacyAtomsTemplateDataGateway|legacy_atoms_template_data_gateway|m_chargeDensityUI" src CMakeLists.txt` 결과 없음 | `ChargeDensityUI` concrete ownership을 `ChargeDensityUiHost`로 옮기고, AtomsTemplate은 Data viewer public wrapper와 structure/grid bridge pointer만 유지한다. legacy-named Data gateway는 `AtomsTemplateDataAdapter`로 대체됐다. | Data window body wrapper는 공개 메뉴/window 계약 보존용 compatibility shell로 남으며 독립 열림 잔여부는 대체됐다. |
| P8-DATA-02 | 대체 | `src/data/application/charge_density_panel_state.h:18-90`, `src/data/infrastructure/charge_density_render_session.h:23-27`, `src/atoms/ui/charge_density_ui.h:476`, `:518`, `src/atoms/ui/charge_density_ui.cpp:256-281`, `:1918-1935`, `:3078-3107`, `:3717-3805`, `:3984-3998`; `rg -n "m_renderer|m_auxRenderers|m_magnetizationArrowRenderer|m_simpleGridVisibility|m_sliceGridVisibility|m_slicePreviewCaches" src/atoms/ui/charge_density_ui.h src/atoms/ui/charge_density_ui.cpp` 결과 없음 | grid visibility, iso value/color, slice preview/display cache, magnetization arrow sample/visibility state를 `ChargeDensityPanelState`로 묶고 renderer pointer 묶음을 `ChargeDensityRenderSession`으로 분리했다. 기존 UI rendering/update 순서는 유지한다. | `ChargeDensityUI`는 ImGui 조작과 기존 renderer 호출 순서를 보존하는 panel shell로 남고, scattered owner 잔여부는 Data state/session으로 대체됐다. |
| P8-DATA-03 | 종료 | `src/viewer/infrastructure/vtk_scene_gateway.h:39-76`, `src/viewer/infrastructure/vtk_scene_gateway_factory.cpp:11`, `src/data/infrastructure/charge_density_renderer.cpp:42-43`, `:453`, `:471`, `:487`, `:544`, `:551`, `:556`, `:977`, `:1001`, `:1105`, `src/data/infrastructure/magnetization_arrow_renderer.cpp:34-35`, `:103`, `:133`, `:227`, `:233` | Data renderer의 scene 등록/삭제/capture/render request가 viewer infrastructure scene gateway 뒤로 이동했다. | Phase 10에서 종료했다. Data renderer는 `VtkViewer::Instance()`를 직접 호출하지 않는다. |
| P8-DATA-04 | 종료 | `src/mesh/application/mesh_volume_settings_gateway.h:17-22`, `src/mesh/application/volume_display_settings_service.h:14-22`, `src/mesh/infrastructure/legacy_mesh_volume_settings_gateway.cpp:11-18`, `src/atoms/atoms_template.cpp:1053-1054`, `:1523`, `:1837`, `src/atoms/ui/charge_density_ui.cpp:3508-3509`, `src/model_tree.cpp:351-352`, `:2314-2315` | Volume display settings service/gateway가 Mesh 경계로 이동했다. Data/UI caller는 Mesh-owned service를 통해 기존 동작만 호출한다. | Phase 10에서 종료했다. |
| P8-DATA-05 | 대체 | `src/model_tree.cpp:41-45`, `:237`, `:256-275`, `:1227-1256`, `:1358-1417`, `:1519-1644`, `:1692-1755`, `:1804-2083`, `:2294`, `src/ui/data/model_tree_data_nodes.h:31-68`, `src/ui/data/model_tree_data_nodes.cpp:15-185`; `rg -n "DataActions::|data/application/data_actions|data/domain/data_menu_request" src/model_tree.cpp` 결과 없음 | ModelTree의 Data provider/action dispatch 직접 의존을 `ui::data::ModelTreeDataNodes`로 이동했다. ModelTree는 row/table/icon 표시와 click wiring을 유지하고, Data-specific structure context, viewer open/focus, grid/slice/magnetization action은 helper가 application API로 위임한다. | Data node render 완전 분리는 큰 UI 재배치이므로 Phase 11-4에서는 provider/action helper 경계로 대체했다. |
| P8-DATA-06 | 종료 | `src/utilities/application/brillouin_zone_visibility_service.h:17-45`, `src/utilities/application/brillouin_zone_visibility_service.cpp:17-42`, `src/utilities/application/brillouin_zone_service.cpp:81-103`, `src/utilities/application/brillouin_zone_visibility_gateway.h:24-41`, `src/utilities/infrastructure/atoms_template_utilities_adapter.cpp:187-207`, `src/data/application/charge_density_view_state.h:47-55`, `src/measurement/application/measurement_state.h:95`, `src/atoms/atoms_template.cpp:1988-2000`, `:4431-4435` | BZ 진입/종료 시 Data/Measurement suppression session과 restore 순서를 `BrillouinZoneVisibilityService`가 소유한다. Data grid suppression flag는 `ChargeDensityViewState`, Measurement overlay suppression flag는 `MeasurementState`에 남고, AtomsTemplate은 gateway가 호출하는 concrete actor/grid 반영 함수만 수행한다. | 종료했다. `CARRY-02`로 더 이상 이월하지 않는다. |

## 교차 Phase 인계

| ID | 상태 | 원 항목 | 현재 판정 |
| --- | --- | --- | --- |
| CARRY-01 | 종료 | `P5-FILE-01`~`P5-FILE-10`, `docs/refactoring/phase11/logs/phase11_2_file_boundary_scan.txt`, `docs/refactoring/phase11/logs/phase11_2_file_import_export_smoke.txt` | Phase 11-2에서 File 잔여부 전체를 종료 또는 대체로 정리했다. 더 이상 별도 인계 상태로 남기지 않는다. |
| CARRY-02 | 종료 | `P8-DATA-06` -> `P9-UTIL-07`, `docs/refactoring/phase11/logs/phase11_4_visibility_suppression_restore_scan.txt`, `docs/refactoring/phase11/logs/phase11_4_data_utilities_measurement_regression_smoke.txt` | Phase 11-4에서 BZ/Data/Measurement visibility suppression/restore 소유권을 Utilities application service와 명시 gateway, Data/Measurement state host로 정리했다. 더 이상 별도 인계 상태로 남기지 않는다. |

## Phase 9 Utilities 잔여부

| ID | 상태 | 현재 근거 | 현재 판정 | 후속 인계 |
| --- | --- | --- | --- | --- |
| P9-UTIL-01 | 대체 | `src/utilities/infrastructure/bz_plot_ui_host.h:21-46`, `src/utilities/infrastructure/bz_plot_ui_host.cpp:15-35`, `src/atoms/atoms_template.h:1547`, `src/atoms/atoms_template.cpp:651`, `:1362`, `:1667`, `:2210`, `src/utilities/infrastructure/atoms_template_utilities_adapter.h:23-64`, `src/utilities/infrastructure/atoms_template_utilities_adapter.cpp:42-58`; `rg -n "LegacyAtomsTemplateUtilitiesGateway|legacy_atoms_template_utilities_gateway|m_bzPlotUI|std::unique_ptr<.*BZPlotUI|#include .*bz_plot_ui\\.h" src CMakeLists.txt` 결과 없음 | BZPlotUI concrete ownership을 `BZPlotUiHost`로 이동하고 legacy-named Utilities gateway를 `AtomsTemplateUtilitiesAdapter` compatibility adapter로 대체했다. AtomsTemplate public BZ wrapper 이름과 window title/render 순서는 host 계약 보존용으로 남긴다. | legacy wrapper/window body host 잔여부는 Utilities-owned host/adapter 경계로 대체됐다. |
| P9-UTIL-02 | 종료 | `src/utilities/application/brillouin_zone_controller.h:5-70`, `src/utilities/application/brillouin_zone_controller.cpp:12-68`, `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.cpp:46-54`, `:80-184` | BZ controller를 Utilities application으로 옮기고 legacy concrete owner 접근은 infrastructure gateway/session 뒤에 격리했다. | Phase 10에서 종료했다. |
| P9-UTIL-03 | 종료 | `src/utilities/infrastructure/vtk_brillouin_zone_plot_session.h:5-64`, `src/utilities/infrastructure/vtk_brillouin_zone_plot_session.cpp:42-364` | old BZ plot layer의 VTK actor group lifecycle을 BZ render session으로 이동했다. | Phase 10에서 종료했다. |
| P9-UTIL-04 | 종료 | `src/atoms/infrastructure/vtk_renderer.h`, `src/atoms/infrastructure/vtk_renderer.cpp`, `src/utilities/infrastructure/vtk_brillouin_zone_plot_session.cpp:42-364` | `VTKRenderer`의 BZ actor 생성/삭제/visibility vector ownership을 제거하고 BZ session이 actor lifecycle을 소유하게 했다. | Phase 10에서 종료했다. old BZ actor/vector scan 결과 없음. |
| P9-UTIL-05 | 대체 | `src/utilities/application/utilities_actions.cpp:32-66`, `src/windows/application/window_shell_service.cpp:10-25`, `src/app.cpp:692-701`, `src/app.h:300`, `:307`, `src/utilities/application/utilities_window_controller.cpp:11-14`, `src/utilities/infrastructure/bz_plot_ui_host.h:21-46`, `src/utilities/application/brillouin_zone_visibility_service.h:17-45` | Phase 11-1에서 App/Window shell 부분을 대체했고, Phase 11-4에서 Utilities/Data/BZ visibility 부분은 `P9-UTIL-01`, `P9-UTIL-07`, `CARRY-02` closure로 흡수했다. | 독립 잔여부는 대체 상태를 유지한다. 남은 BZ/Data/Measurement 인계 항목은 없다. |
| P9-UTIL-06 | 종료 | `src/ui/viewer/toolbar.cpp:451-488`, `src/viewer/application/viewer_actions.cpp:19-48`, `src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp:85-107` | Toolbar camera/projection/reset/arrow-step command를 viewer application actions와 camera gateway 뒤로 이동했다. | Phase 10에서 종료했다. Toolbar UI에는 `VtkViewer::Instance()` 직접 호출이 남지 않는다. |
| P9-UTIL-07 | 종료 | `src/utilities/application/brillouin_zone_visibility_service.h:17-45`, `src/utilities/application/brillouin_zone_visibility_service.cpp:17-42`, `src/utilities/application/brillouin_zone_service.cpp:81-103`, `src/utilities/application/brillouin_zone_visibility_gateway.h:24-41`, `src/utilities/infrastructure/atoms_template_utilities_adapter.cpp:187-207`, `src/data/application/charge_density_view_state.h:55`, `src/measurement/application/measurement_state.h:95`, `src/atoms/atoms_template.cpp:1988-2000`, `:4431-4435` | cross-feature suppression session과 restore 순서는 Utilities application service가 소유하고, Data/Measurement visibility flag는 각 feature state host가 소유한다. AtomsTemplate private helper는 concrete actor/grid 반영 compatibility 지점으로 축소됐다. | 종료했다. `P8-DATA-06`, `CARRY-02`로 되돌려 이월하지 않는다. |
| P9-UTIL-08 | 종료 | `src/utilities/domain/brillouin_zone_options.h`, `src/utilities/domain/brillouin_zone_mode_state.h`, `src/utilities/domain/brillouin_zone_calculator.h`, `src/utilities/domain/special_points.h`, `src/utilities/application/brillouin_zone_controller.h`, `src/utilities/infrastructure/vtk_brillouin_zone_plot_session.h`; `Test-Path src/utilities/brillouin_zone` -> `False` | `src/utilities/brillouin_zone` 임시 폴더를 제거하고 BZ domain/application/infrastructure 파일을 Utilities 표준 하위 폴더로 정규화했다. | Phase 10에서 종료했다. |

## Phase 11-5 수동 검증 Blocker

| ID | 상태 | 현재 근거 | 현재 판정 | 후속 인계 |
| --- | --- | --- | --- | --- |
| P11-BLOCKER-FILE-XSF-01 | 열림 | 사용자 수동테스트 콘솔: `worker sent an error`, `Uncaught 37209904`, `___pthread_create_js`, `handleStructureFile`; `app/workbench/page.tsx:38-40`, `src/file/infrastructure/host_import_bridge.cpp:33-54`, `src/file_loader.cpp:780-872`, `src/file_loader.cpp:1098-1168`, `src/file_loader.cpp:1779-1795`, `src/file/infrastructure/structure_parser_worker.cpp:24-29` | 일반 XSF import가 web pthread worker 경계에서 실패하고 progress popup cleanup까지 도달하지 못한다. `P5-FILE-05`/`P5-FILE-07`의 artifact 계약은 유지됐지만 실제 Browser File import 수동 계약은 닫히지 않았다. | Phase 11-5 연장 작업에서 닫는다. 해결은 File application/service/port 방향을 유지하며, parser concrete와 pthread/EM_JS 세부는 File infrastructure 또는 `FileLoader` compatibility facade 내부에 둔다. embind public API 이름, MemFS 전달, progress popup 표시/숨김, `/api/integrate-xsf` 계약은 변경하지 않는다. |
| P11-BLOCKER-BZ-01 | 열림 | 사용자 수동테스트: BZ mode에서 Crystal Mode 복귀 시 Cell 미표시; `src/utilities/application/brillouin_zone_controller.cpp:39-41`, `:70-71`, `src/utilities/infrastructure/atoms_template_utilities_adapter.cpp:95-110`, `src/atoms/atoms_template.cpp:699-708`, `src/atoms/infrastructure/vtk_renderer.cpp:812-829` | BZ 진입 전 Unit Cell 표시 의도는 controller가 저장하지만 adapter의 `SetUnitCellVisible()`이 renderer만 숨겨 domain `cellVisible`과 actor visibility가 어긋날 수 있다. 따라서 Crystal 복귀 시 restore 조건이 실제 actor 상태를 복구하지 못한다. | Phase 11-5 연장 작업에서 닫는다. 해결은 Utilities application controller가 정책을 유지하고, AtomsTemplate/VTK 동기화는 Utilities infrastructure adapter 뒤에서 수행한다. Data/Measurement suppression service의 소유권을 되돌리거나 application/domain에 VTK concrete 의존을 추가하지 않는다. |

## Phase 10 / Phase 10-1 종료 메모

- Phase 10에서 종료 처리한 항목: `P6-BE-07`, `P7-MEAS-05`, `P7-MEAS-07`, `P8-DATA-03`, `P8-DATA-04`, `P9-UTIL-02`, `P9-UTIL-03`, `P9-UTIL-04`, `P9-UTIL-06`, `P9-UTIL-08`.
- Phase 10-1에서 Phase 10 차단 항목이었던 `P7-MEAS-03`, `P7-MEAS-06`을 종료로 갱신했다.
- Phase 10-1 검증 근거:
  - `docs/refactoring/phase10_1_detailed_work_result.md:55-56`
  - `docs/refactoring/phase10_1/inventories/p7_meas_03_atoms_forbidden_actor_scan_after_phase10_1.txt`
  - `docs/refactoring/phase10_1/inventories/p7_meas_06_forbidden_api_scan_after_phase10_1.txt`
  - `docs/refactoring/phase10_1/logs/build_web_phase10_1.log`
  - `docs/refactoring/phase10_1/logs/vscode_build_phase10_1.log`

## Phase 11 최종 정리 대상

전체 리팩터링 계획상 Phase 11은 최종 단계이므로, 이 문서의 모든 `열림` 상태 잔여부는 Phase 11에서 직접 처리해야 한다. Phase 11 결과서에서는 각 항목을 `종료`, `대체`, `기준선 제외`, `외부 의존/수동 검증 대기` 중 하나로 현재 소스 라인 근거와 함께 정리해야 하며, `열림` 상태가 하나라도 남으면 Phase 11을 completed로 판정하지 않는다.

Phase 11 직접 처리 대상은 다음과 같다.

1. 기준선 검증/Web/App/Windows 정리: `P1-VAL-01`, `P2-WIN-01`, `P3-WEB-01`, `P3-UTIL-LOG-01`, `P4-WIN-01`, `P4-APP-01`은 Phase 11-1에서 종료 또는 대체됐다.
2. File legacy facade 축소: `P5-FILE-01`~`P5-FILE-10`은 Phase 11-2에서 종료 또는 대체됐다.
3. Build/Edit legacy owner 축소: `P6-BE-01`~`P6-BE-06`, `P6-BE-08`은 Phase 11-3에서 종료 또는 대체됐다.
4. Measurement state/presenter 잔여부 정리: `P7-MEAS-01`, `P7-MEAS-02`, `P7-MEAS-04`는 Phase 11-3에서 대체됐다.
5. Data owner/tree renderer 잔여부 정리: `P8-DATA-01`, `P8-DATA-02`, `P8-DATA-05`는 Phase 11-4에서 대체됐다.
6. Utilities/App window/cross-feature visibility 정리: `P9-UTIL-01`은 Phase 11-4에서 대체됐고, `P9-UTIL-07`은 Phase 11-4에서 종료됐다. `P9-UTIL-05`의 Utilities/Data/BZ 관련 잔여도 더 이상 별도 인계 상태가 아니다.
7. 인계 상태 최종 정리: `CARRY-01`은 Phase 11-2에서 종료됐고, `P8-DATA-06`과 `CARRY-02`는 Phase 11-4에서 종료됐다.
8. Phase 11-5 수동 검증 blocker: `P11-BLOCKER-FILE-XSF-01`, `P11-BLOCKER-BZ-01`은 Phase 11-6으로 인계하지 않고 Phase 11-5 연장 작업에서 직접 종료해야 한다.

Phase 11-5 최종 완료 판정 보호 조건:
- 직접 종료 대상으로 삼은 열림 잔여부가 현재 소스 근거와 함께 남아 있는데 차단 사유와 현재 라인번호가 없다면 해당 Phase를 완료로 판정하지 않는다.
- 계획서가 계약 이관을 명시적으로 허용하지 않는 한 다음 공개 계약을 변경하지 않는다: `main.cpp` bootstrap 순서, web/vscode Emscripten export 이름, embind public API 이름, File menu 표시/숨김, progress popup, MemFS 파일 전달, VSCode `window.vscodeApi` `exportFile` postMessage 우선 동작, browser download fallback, `/api/integrate-xsf`.
- Phase 11-5 이후 Browser/Web 실제 클릭 확인에서 `P11-BLOCKER-FILE-XSF-01`, `P11-BLOCKER-BZ-01`이 발견됐다. Phase 11 결과서는 자동 smoke와 실제 UI 확인 상태를 분리하되, 실제 사용자 동작 회귀는 코드상 blocker로 기록한다.

## 변경 이력

| 날짜 | 변경 |
| --- | --- |
| 2026-08-25 | 기존 문서에 없던 `P5-FILE-09`, `P5-FILE-10`, `P6-BE-08`, `P7-MEAS-07`, `P9-UTIL-08`을 추가했다. |
| 2026-08-27 | Phase 10 Viewer/Mesh/Common UI 정리 결과를 반영했다. |
| 2026-08-27 | Phase 10-1 Measurement Overlay 차단 항목 정리 결과를 반영해 `P7-MEAS-03`, `P7-MEAS-06`을 종료했다. |
| 2026-08-27 | 추적 범위를 Phase 0-4 기준선/App/Windows 잔여부까지 확장하고, 현재 소스 라인 근거와 후속 Phase 인계 메모를 갱신했다. |
| 2026-08-27 | 문서 제목, 상태값, 표 머리글, 설명, 종료/인계 메모를 한글 표기로 통일했다. |
| 2026-08-27 | Phase 11이 최종 단계임을 반영해 모든 `열림` 상태 잔여부를 Phase 11 직접 처리 대상으로 명시했다. |
| 2026-08-28 | Phase 11-1 App/Window/Web shell 정리 결과를 반영해 `P1-VAL-01`, `P4-APP-01`, `P9-UTIL-05`를 `대체`, `P2-WIN-01`, `P3-WEB-01`, `P3-UTIL-LOG-01`, `P4-WIN-01`을 `종료`로 갱신했다. |
| 2026-08-28 | Phase 11-2 File feature legacy facade 정리 결과를 반영해 `P5-FILE-01`, `P5-FILE-04`, `P5-FILE-07`, `P5-FILE-08`, `P5-FILE-09`, `P5-FILE-10`, `CARRY-01`을 `종료`, `P5-FILE-02`, `P5-FILE-03`, `P5-FILE-05`, `P5-FILE-06`을 `대체`로 갱신했다. |
| 2026-08-28 | Phase 11-3 Build/Edit/Measurement AtomsTemplate 잔여 정리 결과를 반영해 `P6-BE-06`, `P6-BE-08`을 `종료`, `P6-BE-01`~`P6-BE-05`, `P7-MEAS-01`, `P7-MEAS-02`, `P7-MEAS-04`를 `대체`로 갱신하고 `P7-MEAS-03`, `P7-MEAS-06` 재발 없음 scan을 기록했다. |
| 2026-08-28 | Phase 11-4 Data/Utilities/ModelTree/cross-feature visibility 정리 결과를 반영해 `P8-DATA-06`, `P9-UTIL-07`, `CARRY-02`를 `종료`, `P8-DATA-01`, `P8-DATA-02`, `P8-DATA-05`, `P9-UTIL-01`, `P9-UTIL-05`를 `대체`로 갱신했다. |
| 2026-08-28 | Phase 11-5 최종 residual scan, web/vscode WASM build, artifact contract scan, Docker `/workbench`, VSCode extension package/install 결과를 반영했다. 코드상 `열림`/`인계` 잔여부는 없고, 실제 Browser/VSCode WebView 클릭 확인은 수동 검증 대기로 분리했다. |
| 2026-08-28 | 사용자 요청에 따라 About 정보를 `Phase 11 completed`가 아니라 `Phase 11-5`, `not completed; manual UI pending` 상태로 표시하도록 갱신하고 web/vscode WASM, Docker `/workbench`, VSCode extension package/install을 재검증했다. |
| 2026-08-28 | 사용자 수동테스트에서 발견된 일반 XSF import worker/progress 실패와 BZ->Crystal Unit Cell restore 실패를 Phase 11-5 연장 blocker로 등록했다. Phase 11-6으로 인계하지 않는다. |
