# Phase 11 Redefined Stage 1 Result - P11-0 to P11-4

작성일: 2026-09-03

## 범위

- 수행 범위: P11-0, P11-1, P11-2, P11-3, P11-4
- 중단 지점: P11-5 진입 전 수동 테스트 대기
- 수동 검증 후속 기록: 2026-09-03 수동 검증에서 특이사항 없음. P11-5 착수 가능.
- 기준선: Phase 10-1 완료 상태
- historical reference: `docs/refactoring/phase11_detailed_work_plan.md`, `docs/refactoring/phase11_detailed_work_result.md`
- 보존 확인: `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` 미수정

## 변경 요약

P11-0 기준선 고정:

- `docs/refactoring/phase11_redefined/inventories/`에 source tree, CMake source list, singleton/dependency/host contract scan, non-target source, residual reclassification inventory를 기록했다.
- `docs/refactoring/phase11_redefined/logs/`에 P11-0 baseline scan log를 기록했다.

P11-1 의존성 방향 위반 직접 제거:

- `src/windows/application/focus_service.*`, `layout_preset_service.*`에서 ImGui/DockBuilder 적용 책임을 제거하고 DTO/service 책임만 남겼다.
- ImGui 적용 책임은 `src/ui/app_shell/focus_shell.*`, `layout_preset_shell.*`로 이동했다.
- `src/file/application/file_actions.*`가 `FileLoader::Instance()`를 직접 호출하지 않도록 callback handler wiring으로 바꿨다.
- `src/file/infrastructure/legacy_file_action_handlers.*`와 `legacy_structure_export_scene_gateway.*`를 추가해 legacy singleton 접근을 infrastructure adapter로 옮겼다.
- `src/file/application/structure_export_coordinator.*`에서 `AtomsTemplate::Instance()` 접근을 `StructureExportSceneGateway` port 뒤로 이동했다.
- `src/build/application/build_actions.*`, `src/edit/application/edit_actions.*`에 UI용 facade entry를 추가하고, `src/ui/build/*`, `src/ui/edit/*`의 legacy gateway 직접 include를 제거했다.
- `src/ui/viewer/toolbar.*`의 boundary atoms 직접 singleton 접근을 `src/viewer/application/viewer_actions.*` facade로 이동했다.

P11-2 비활성 파일 삭제:

- 삭제: `src/atoms_template_periodic_table.cpp`
- 삭제: `src/atoms_template_bravais_lattice.cpp`
- 삭제: `src/atoms/ui/atoms_template_main_window_ui.cpp`
- 삭제: `src/atoms/ui/atoms_template_main_window_ui.h`
- 삭제: `src/atoms/infrastructure/rho_file_parser.h`
- 삭제: `src/atoms/infrastructure/slice_renderer.h`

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

## 검증 결과

- P11-1/P11-3/P11-4 target completion checks: PASS
  - log: `docs/refactoring/phase11_redefined/logs/target_completion_checks_final_stage1.log`
- CMake source/header existence scan: PASS
  - log: `docs/refactoring/phase11_redefined/logs/cmake_source_existence_final_stage1.log`
- host contract scan 기록 완료
  - log: `docs/refactoring/phase11_redefined/logs/host_contract_scan_final_stage1.log`
- dependency boundary scan 기록 완료
  - log: `docs/refactoring/phase11_redefined/logs/dependency_boundary_scan_final_stage1.log`
- `git diff --check`: exit 0, whitespace error 없음. 단, Git line-ending CRLF 변환 경고가 출력됨.
  - log: `docs/refactoring/phase11_redefined/logs/git_diff_check_final_stage1.log`
- web WASM build: PASS
  - log: `docs/refactoring/phase11_redefined/logs/wasm_build_web_after_p11_4.log`
  - output: `build-wasm-output/web/VTK-Workbench.js`, `.wasm`, `.data`
- vscode WASM build: PASS
  - log: `docs/refactoring/phase11_redefined/logs/wasm_build_vscode_after_p11_4.log`
  - output: `build-wasm-output/vscode/VTK-Workbench.js`, `.wasm`, `.data`

## 남은 위험 및 인계

- `src/app.*`, `src/file_loader.*`, `src/vtk_viewer.*`, `src/model_tree.*`, `src/mesh*`의 legacy singleton 직접 접근은 Stage 1 범위 밖이며 P11-6 이후 Phase 12 no-handoff 대상으로 남는다.
- `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`는 P11-5 대상이다. P11-5 착수 전 검토 결과, Build/Edit gateway는 `src/atoms/infrastructure`로 이동하고 application 계층은 `Default*Gateway()` factory 선언만 보도록 보정한다.
- `src/windows/infrastructure/legacy_app_window_controller.*`는 현재 실제 생성/호출 경로가 확인되지 않으므로 P11-5에서 삭제 우선 후보로 다룬다. 삭제 후 `window_controller.h`, `progress_reporter.h`가 미사용이면 함께 삭제하고, 유지가 필요하면 Phase 12 인계 사유를 기록한다.
- `src/atoms/atoms_template.h`에는 Build/Edit legacy gateway friend 선언이 있으므로, gateway namespace/위치 변경 시 forward declaration과 friend 선언을 함께 갱신해야 한다.
- `src/atoms/atoms_template.*`, `src/atoms/ui/charge_density_ui.*`, `src/atoms/ui/ui_color_utils.h` 및 UI edit의 parent `AtomsTemplate` 의존은 P11-6 대상이다.
- Utilities legacy gateway는 `src/utilities/brillouin_zone` 아래로 이동했지만 namespace와 adapter 성격은 유지했다. 완전 해체는 P11-6 이후 Phase 12 판단 대상이다.
- build 수행 중 Docker 접근은 sandbox 밖 권한이 필요했다.

## P11-5 착수 전 보정 기록

- 기준 문서 `docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md`의 P11-5 작업/완료 기준을 2026-09-03 현재 소스 상태에 맞게 갱신했다.
- 현재 직접 경계 위반은 `src/build/application/build_actions.cpp`, `src/edit/application/edit_actions.cpp`가 각각 `../infrastructure/legacy_*` gateway를 include하는 경로다.
- `LegacyAppWindowController`는 CMake와 자기 파일 외 실제 참조가 없어, P11-5에서는 이동보다 삭제를 우선 검토한다.
- 작업 실행 프롬프트는 `docs/refactoring/phase11_redefined/prompts/p11_5_execution_prompt.md`에 기록한다.

## 수동 테스트 체크리스트

- web build 산출물로 workbench 초기 로딩, `createViewer(config)`, `window.VtkModule`, `initIdbfs` 동작 확인
- vscode build 산출물로 `callMain`, `_onBrowserResize`, VSCode/WebView resize 동작 확인
- File import: XSF/POSCAR/CIF/CHGCAR/MOL/UNV 파일 열기, 대용량 파일 streaming `writeChunk`/`closeFile`, progress popup 확인
- File export: XSF/POSCAR/CIF/MOL export, browser download, VSCode `window.vscodeApi` export 확인
- `/api/integrate-xsf` bridge를 통한 XSF integrate 요청/응답 확인
- Layout/focus: default floating, dock right, dock bottom, reset docking, menu focus 이동 확인
- Build UI: periodic table atom 추가, fractional/cartesian 좌표 추가, Bravais lattice 적용, overlap warning popup 확인
- Edit UI: atom edit, cell edit, bond controls, boundary atoms ON/OFF 확인
- Viewer toolbar: icon texture 표시, projection/camera reset/axis align, boundary atoms toggle, charge density toolbar 확인
- Utilities/BZ: Utilities > Brillouin Zone open, BZ mode enter/exit, Unit Cell visibility 복원, camera 복원, special point table 확인
- About dialog, icon/font 표시, 메뉴 visibility의 web/vscode 차이 확인
