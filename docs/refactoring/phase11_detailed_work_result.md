# Phase 11 상세 작업 결과서 - Redefined Final Structure Cleanup

작성일: 2026-08-28  
최종 갱신일: 2026-09-11  
상태: completed

## 1. 결론

Phase 11은 복원 전 기존 `phase11_detailed_work_plan.md` / `phase11_detailed_work_result.md`의 blocked 수행분을 승계하지 않고, Phase 10-1 완료 상태를 기준선으로 재정의하여 수행했다.

최종 판정:

- Phase 11 Redefined P11-0부터 P11-6까지 완료.
- P11-0~P11-4 1단계 자동 검증 완료, 사용자 수동 검증 특이사항 없음.
- P11-5 2단계 자동 검증 완료, 사용자 수동 검증 특이사항 없음.
- P11-6 3단계 자동 검증 완료.
- 2026-09-11 사용자 요청에 따라 Phase 11 완료 결과를 이 문서에 반영하고 completed 상태로 확정.
- web/vscode WASM build는 P11-4, P11-5, P11-6 각 완료 지점에서 PASS.
- Build Target 및 Host 계약 scan은 P11-4, P11-5, P11-6 각 완료 지점에서 PASS.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 삭제하거나 이동하지 않았다.
- 남은 대형 root legacy file과 `src/atoms/ui/charge_density_ui.*`는 Phase 11 blocker가 아니라 Phase 12 no-handoff 직접 해체 대상으로 확정했다.

Phase 12는 Phase 11 미완료분의 막연한 이관이 아니다. Phase 11의 계약 보호와 단계별 목표는 완료됐고, Phase 12는 목표 디렉터리 구조 밖 잔여 active source를 Phase 13 없이 모두 닫기 위한 후속 Phase로 도입됐다.

## 2. 유효 기준 문서

현재 Phase 11 완료 판정의 기준 문서는 다음이다.

- `docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md`
- `docs/refactoring/phase11_redefined/results/stage1_p11_0_to_p11_4_result.md`
- `docs/refactoring/phase11_redefined/results/stage2_p11_5_result.md`
- `docs/refactoring/phase11_redefined/results/stage3_p11_6_result.md`
- `docs/refactoring/phase11_redefined/inventories/atoms_facade_responsibility_matrix_after_p11_6.md`
- `docs/refactoring/phase12/phase12_no_handoff_final_structure_teardown_plan.md`
- `docs/refactoring/phase12_code_modification_detailed_work_plan.md`

Historical reference:

- `docs/refactoring/phase11_detailed_work_plan.md`
- 이 파일의 2026-08-28 blocked 내용

복원 전 blocked 내용에 있던 `P11-BLOCKER-FILE-XSF-01`, `P11-BLOCKER-BZ-01`은 새 Phase 11의 유효 blocker로 승계하지 않는다. 새 Phase 11에서는 Phase 10-1 기준선과 실제 source scan을 기준으로 다시 분류했다.

## 3. 단계별 수행 결과

| 단계 | 범위 | 결과 |
| --- | --- | --- |
| 1단계 | P11-0 기준선 및 보호 계약 고정, P11-1 의존성 방향 위반 직접 제거, P11-2 비활성 파일 삭제, P11-3 작은 active non-target 경로 이동, P11-4 Utilities/BZ 경로 재배치 | completed |
| 2단계 | P11-5 Build/Edit/Windows infrastructure 해체 | completed |
| 3단계 | P11-6 `atoms_template.*` facade 책임 분류, 1차 저위험 분리, `src/atoms/ui` 잔여 책임 분류 | completed |

## 4. 1단계 결과 - P11-0 to P11-4

P11-0 기준선 및 보호 계약 고정:

- `docs/refactoring/phase11_redefined/inventories/`에 source tree, CMake source list, host contract, dependency boundary, non-target source, transitional residual 재분류 inventory를 작성했다.
- `docs/refactoring/phase11_redefined/logs/`에 baseline scan log를 작성했다.

P11-1 의존성 방향 위반 직접 제거:

- `src/windows/application/focus_service.*`, `layout_preset_service.*`에서 ImGui/DockBuilder 적용 책임을 제거하고 DTO/service 책임만 남겼다.
- ImGui 적용 책임을 `src/ui/app_shell/focus_shell.*`, `layout_preset_shell.*`로 이동했다.
- `src/file/application/file_actions.*`가 `FileLoader::Instance()`를 직접 호출하지 않도록 callback handler wiring으로 변경했다.
- `src/file/infrastructure/legacy_file_action_handlers.*`, `legacy_structure_export_scene_gateway.*`를 추가해 legacy singleton 접근을 infrastructure adapter로 이동했다.
- `src/file/application/structure_export_coordinator.*`에서 `AtomsTemplate::Instance()` 접근을 `StructureExportSceneGateway` port 뒤로 이동했다.
- Build/Edit UI의 concrete legacy gateway 직접 include를 제거하고 Build/Edit application facade를 통해 호출하도록 조정했다.
- `src/ui/viewer/toolbar.*`의 boundary atoms 직접 singleton 접근을 `src/viewer/application/viewer_actions.*` facade로 이동했다.

P11-2 비활성 파일 삭제:

- `src/atoms_template_periodic_table.cpp`
- `src/atoms_template_bravais_lattice.cpp`
- `src/atoms/ui/atoms_template_main_window_ui.cpp`
- `src/atoms/ui/atoms_template_main_window_ui.h`
- `src/atoms/infrastructure/rho_file_parser.h`
- `src/atoms/infrastructure/slice_renderer.h`

P11-3 작은 active non-target 경로 이동:

- `src/custom_ui.*`, `src/image.*`, `src/texture.*` -> `src/ui/widgets/`
- `src/ui/common/ui_metrics.*` -> `src/ui/widgets/`
- `src/icon/*.h` -> `src/ui/icons/`
- `src/mouse_interactor_style.*` -> `src/viewer/infrastructure/`
- `src/unv_reader.*` -> `src/mesh/infrastructure/`
- `src/viewer/domain/camera_command.h`, `camera_state.h` -> `src/viewer/application/`
- `src/viewer/domain/picking_result.h`, `screen_rect.h` -> `src/common/`
- old directories `src/ui/common`, `src/icon`, `src/viewer/domain` 제거

P11-4 Utilities/BZ 경로 재배치:

- `src/utilities/domain/brillouin_zone_*`, `special_points.h` -> `src/utilities/brillouin_zone/`
- `src/utilities/domain/utilities_menu_request.h` -> `src/utilities/application/utilities_menu_request.h`
- `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.*`, `utilities_gateway_factory.cpp`, `vtk_brillouin_zone_plot_session.*` -> `src/utilities/brillouin_zone/`
- old directories `src/utilities/domain`, `src/utilities/infrastructure` 제거

1단계 검증:

- target completion checks: PASS
- CMake source/header existence scan: PASS
- host contract scan: PASS
- dependency boundary scan: PASS
- `git diff --check`: PASS
- web WASM build: PASS
- vscode WASM build: PASS
- 사용자 수동 검증: 특이사항 없음

주요 로그:

- `docs/refactoring/phase11_redefined/logs/target_completion_checks_final_stage1.log`
- `docs/refactoring/phase11_redefined/logs/cmake_source_existence_final_stage1.log`
- `docs/refactoring/phase11_redefined/logs/host_contract_scan_final_stage1.log`
- `docs/refactoring/phase11_redefined/logs/dependency_boundary_scan_final_stage1.log`
- `docs/refactoring/phase11_redefined/logs/git_diff_check_final_stage1.log`
- `docs/refactoring/phase11_redefined/logs/wasm_build_web_after_p11_4.log`
- `docs/refactoring/phase11_redefined/logs/wasm_build_vscode_after_p11_4.log`

## 5. 2단계 결과 - P11-5

P11-5에서는 `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure` 해체를 수행했다.

Build infrastructure:

- Build legacy adapter 책임을 `src/build/infrastructure`에서 `src/atoms/infrastructure`로 이동했다.
- `src/build/application/build_gateway_factory.h`를 추가했다.
- `src/atoms/infrastructure/build_gateway_factory.cpp`를 추가했다.
- `src/atoms/infrastructure/legacy_atoms_template_build_gateway.*`를 추가했다.
- `src/build/application/build_actions.cpp`가 concrete infrastructure adapter를 직접 include하지 않고 `DefaultBuildAtomsGateway()` / `MakeBuildAtomsGateway()`를 사용하도록 변경했다.
- old `src/build/infrastructure/legacy_atoms_template_build_gateway.*`와 빈 directory를 제거했다.

Edit infrastructure:

- Edit legacy adapter 책임을 `src/edit/infrastructure`에서 `src/atoms/infrastructure`로 이동했다.
- `src/edit/application/edit_gateway_factory.h`를 추가했다.
- `src/atoms/infrastructure/edit_gateway_factory.cpp`를 추가했다.
- `src/atoms/infrastructure/legacy_atoms_template_edit_gateway.*`를 추가했다.
- `src/edit/application/edit_actions.cpp`가 concrete infrastructure adapter를 직접 include하지 않고 `DefaultEditAtomsGateway()` / `MakeEditAtomsGateway()`를 사용하도록 변경했다.
- old `src/edit/infrastructure/legacy_atoms_template_edit_gateway.*`와 빈 directory를 제거했다.

Windows infrastructure:

- `LegacyAppWindowController`의 runtime call path가 없음을 확인했다.
- `src/windows/infrastructure/legacy_app_window_controller.*`를 삭제했다.
- 미사용 abstraction `src/windows/application/window_controller.h`, `src/windows/application/progress_reporter.h`를 삭제했다.
- 빈 `src/windows/infrastructure` directory를 제거했다.

공통 변경:

- `src/atoms/atoms_template.h`의 forward declaration과 friend declaration을 새 `atoms::infrastructure` adapter namespace에 맞게 갱신했다.
- `CMakeLists.txt`를 moved/deleted Build/Edit/Windows files에 맞게 갱신했다.
- About dialog를 `Phase 11 Redefined Stage 2`, `Final Structure Cleanup P11-5`, `manual test pending` 상태로 갱신했다.

2단계 검증:

- CMake source entries: PASS
- include path scan: PASS
- dependency boundary scan: PASS
- host contract scan: PASS
- artifact host contract scan: PASS
- `git diff --check`: PASS
- web WASM build: PASS
- vscode WASM build: PASS
- 사용자 수동 검증: 특이사항 없음

주요 로그:

- `docs/refactoring/phase11_redefined/logs/cmake_source_entries_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/include_path_scan_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/dependency_boundary_scan_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/host_contract_scan_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/artifact_host_contract_scan_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/git_diff_check_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/wasm_build_web_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/wasm_build_vscode_after_p11_5.log`

## 6. 3단계 결과 - P11-6

P11-6에서는 `src/atoms/atoms_template.*`와 `src/atoms/ui/charge_density_ui.*`를 무리하게 대량 이동하지 않고, facade 책임을 분류하고 가능한 저위험 분리를 먼저 수행했다.

수행 변경:

- UI-only color conversion helper를 `src/atoms/ui/ui_color_utils.h`에서 `src/ui/widgets/ui_color_utils.h`로 이동했다.
- helper namespace를 `atoms::ui`에서 `ui::widgets`로 변경했다.
- caller를 갱신했다.
  - `src/ui/build/periodic_table_ui.cpp`
  - `src/ui/edit/atom_editor_ui.cpp`
- old helper path를 가리키던 domain comment를 갱신했다.
  - `src/atoms/domain/color.h`
  - `src/atoms/domain/element_database.h`
- `CMakeLists.txt`에서 `webassembly/src/atoms/ui/ui_color_utils.h`를 `webassembly/src/ui/widgets/ui_color_utils.h`로 변경했다.
- About dialog를 `Phase 11 Redefined Stage 3`, `Final Structure Cleanup P11-6`, `manual test pending`, `2026-09-10` 상태로 갱신했다.
- `docs/refactoring/phase11_redefined/inventories/atoms_facade_responsibility_matrix_after_p11_6.md`를 추가했다.

P11-6 책임 분류 결과:

- `P12-ATOMS-DOMAIN-PORT-01`: `atom_manager`, `bond_manager`, `cell_manager`, `surrounding_atom_manager`에서 `AtomsTemplate*`, VTK transform/actor 타입, renderer/batch callback 의존 제거.
- `P12-ATOMS-STRUCTURE-REGISTRY-01`: `AtomsTemplate`의 structure registry, unit cell visibility, atom/bond visibility map 분리.
- `P12-ATOMS-RENDERER-SESSION-01`: atom/bond/unit-cell VTK bridge와 refresh/sync 함수의 renderer session adapter 분리.
- `P12-DATA-CHARGE-UI-01`: `src/atoms/ui/charge_density_ui.*`를 render-only UI, Data application state, renderer/session, Emscripten PNG bridge로 분리.
- `P12-DATA-GRID-DTO-01`: `ChargeDensityUI::GridDataEntry`를 data domain DTO 또는 명시 converter 기반 DTO로 대체.
- `P12-MEAS-ATOMS-FACADE-01`: measurement workflow/state를 measurement application facade와 overlay session adapter로 이동.
- `P12-UI-ATOMS-WINDOW-01`: `AtomsTemplate::Render*Window` wrapper를 UI/application controller로 이동.
- `P12-DATA-CHARGE-UI-02`: `src/atoms/ui` 최종 제거.

3단계 검증:

- CMake source entries: PASS
- include path scan: PASS
- dependency boundary scan: PASS
- host contract scan: PASS
- artifact host contract scan: PASS
- `git diff --check`: PASS
- web WASM build: PASS
- vscode WASM build: PASS

주요 로그:

- `docs/refactoring/phase11_redefined/logs/cmake_source_entries_after_p11_6.log`
- `docs/refactoring/phase11_redefined/logs/include_path_scan_after_p11_6.log`
- `docs/refactoring/phase11_redefined/logs/dependency_boundary_scan_after_p11_6.log`
- `docs/refactoring/phase11_redefined/logs/host_contract_scan_after_p11_6.log`
- `docs/refactoring/phase11_redefined/logs/artifact_host_contract_scan_after_p11_6.log`
- `docs/refactoring/phase11_redefined/logs/git_diff_check_after_p11_6.log`
- `docs/refactoring/phase11_redefined/logs/wasm_build_web_after_p11_6.log`
- `docs/refactoring/phase11_redefined/logs/wasm_build_vscode_after_p11_6.log`

## 7. Build Target 및 Host 계약 보존 결과

Phase 11의 모든 단계는 다음 계약을 유지했다.

| 계약 | 결과 |
| --- | --- |
| web `BUILD_TARGET=web`, pthread/shared-memory, modular `createViewer(config)` | PASS |
| vscode `BUILD_TARGET=vscode`, non-modular `callMain`, `_onBrowserResize`, `g_window` resize bridge | PASS |
| `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8` runtime bridge | PASS |
| `window.VtkModule`, `initIdbfs` bootstrap 순서 | PASS |
| embind public API 이름 | PASS |
| File import bridge: MemFS/chunk, `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground` | PASS by source/artifact scan |
| progress popup: `showProgressPopup`, `setProgressPopupText` | PASS by source/artifact scan |
| File export bridge: `exportFile`, `window.vscodeApi`, browser `Blob` fallback | PASS by source/artifact scan |
| `/api/integrate-xsf`, parent/opener `postMessage` | PASS by source/artifact scan |

Phase 11에서 host-facing public name, build target별 차이, embind API 이름은 변경하지 않았다.

## 8. 최종 source 상태와 Phase 12 분리

Phase 11 종료 시점에 다음 경로는 제거 완료 또는 재생성 방지 대상으로 닫혔다.

- `src/build/infrastructure`
- `src/edit/infrastructure`
- `src/windows/infrastructure`
- `src/utilities/domain`
- `src/utilities/infrastructure`
- `src/viewer/domain`
- `src/ui/common`
- `src/icon`

다음 active source는 Phase 11 완료 blocker가 아니라 Phase 12 no-handoff 직접 목표로 확정했다.

- `src/app.cpp`, `src/app.h`
- `src/file_loader.cpp`, `src/file_loader.h`
- `src/vtk_viewer.cpp`, `src/vtk_viewer.h`
- `src/model_tree.cpp`, `src/model_tree.h`
- `src/font_manager.cpp`, `src/font_manager.h`
- `src/lcrs_tree.cpp`, `src/lcrs_tree.h`
- `src/mesh.cpp`, `src/mesh.h`
- `src/mesh_detail.cpp`, `src/mesh_detail.h`
- `src/mesh_group.cpp`, `src/mesh_group.h`
- `src/mesh_group_detail.cpp`, `src/mesh_group_detail.h`
- `src/mesh_manager.cpp`, `src/mesh_manager.h`
- `src/test_window.cpp`, `src/test_window.h`
- `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h`
- `src/atoms/ui/charge_density_ui.cpp`, `src/atoms/ui/charge_density_ui.h`

Host contract root 예외:

- `src/main.cpp`
- `src/bind_function.cpp`

Phase 12 계획 산출물:

- `docs/refactoring/phase12/phase12_no_handoff_final_structure_teardown_plan.md`
- `docs/refactoring/phase12/inventories/phase12_residual_baseline.md`
- `docs/refactoring/phase12_code_modification_detailed_work_plan.md`
- `docs/refactoring/phase12/logs/`

## 9. About Phase 정보

Phase 11 수행 중 About dialog는 단계별로 갱신했다.

- P11-5: `Phase 11 Redefined Stage 2`, `Final Structure Cleanup P11-5`, `manual test pending`
- P11-6: `Phase 11 Redefined Stage 3`, `Final Structure Cleanup P11-6`, `manual test pending`, `2026-09-10`

이 결과서 반영 작업에서는 source code를 수정하지 않았다. Phase 12 실행 계획은 Phase 12 코드 작업 착수 시 About dialog를 `Phase 12`, `No-Handoff Final Structure Teardown`, `in progress`로 갱신하도록 요구한다.

## 10. 최종 검증 로그 요약

| 검증 | 최종 Phase 11 로그 |
| --- | --- |
| CMake source entries | `docs/refactoring/phase11_redefined/logs/cmake_source_entries_after_p11_6.log` |
| include path scan | `docs/refactoring/phase11_redefined/logs/include_path_scan_after_p11_6.log` |
| dependency boundary scan | `docs/refactoring/phase11_redefined/logs/dependency_boundary_scan_after_p11_6.log` |
| host contract scan | `docs/refactoring/phase11_redefined/logs/host_contract_scan_after_p11_6.log` |
| artifact host contract scan | `docs/refactoring/phase11_redefined/logs/artifact_host_contract_scan_after_p11_6.log` |
| web WASM build | `docs/refactoring/phase11_redefined/logs/wasm_build_web_after_p11_6.log` |
| vscode WASM build | `docs/refactoring/phase11_redefined/logs/wasm_build_vscode_after_p11_6.log` |
| git diff check | `docs/refactoring/phase11_redefined/logs/git_diff_check_after_p11_6.log` |

## 11. 완료 판정

Phase 11은 completed로 닫는다.

완료 근거:

- Phase 11 재정의 기준선과 단계별 결과서가 작성됐다.
- P11-0~P11-6 source/doc/CMake 작업이 계획 범위 안에서 완료됐다.
- 각 주요 작업 후 CMake source list, include path, dependency scan, host contract scan, `git diff --check`를 수행하고 로그를 남겼다.
- 가능한 지점에서 web/vscode WASM build를 수행했고 PASS했다.
- 사용자 수동 검증에서 1단계와 2단계 특이사항 없음이 확인됐다.
- 2026-09-11 사용자 요청에 따라 Phase 11 완료 결과가 이 결과서에 반영됐다.
- 남은 대형 legacy/root/non-target source는 Phase 11 blocker가 아니라 Phase 12 no-handoff 계획과 기준선 inventory로 분리됐다.
