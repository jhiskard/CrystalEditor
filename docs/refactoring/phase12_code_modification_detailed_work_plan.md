# Phase 12 코드 수정 세부계획서 - 별도 대화 실행용

작성일: 2026-09-10

상태: 실행 전 세부계획. 이 문서는 Phase 12 코드 수정 작업을 별도 대화창에서 이어받아 수행하기 위한 실행 기준서다.

## 1. 목적

Phase 12의 목표는 Phase 11에서 유지해야 할 Build Target 및 Host 계약을 깨지 않고, 목표 디렉터리 구조 밖 active source 잔여부를 Phase 13으로 이관하지 않은 채 모두 해체하는 것이다.

이 문서는 다음을 실행자가 바로 따를 수 있게 정의한다.

- 반드시 먼저 읽을 문서와 기준선 로그.
- 수정 전 확인해야 할 source dependency.
- root active source와 `src/atoms/ui` 해체 순서.
- 단계별 코드 수정 범위, CMake 수정 범위, 검증 명령, 로그 위치.
- 완료할 수 없을 때 Phase 13으로 넘기지 않고 Phase 12 blocker로 멈추는 기준.

## 2. 별도 대화 시작 시 필수 입력 프롬프트

별도 대화에서 Phase 12 코드를 실제 수정할 때는 다음 프롬프트로 시작한다.

```text
현재 작업공간은 C:\Users\user\Downloads\CrystalViewer-master 이다.

Phase 12 코드 수정 작업을 수행한다. 반드시 먼저 다음 문서를 읽고, 그 문서의 계약과 세부계획을 기준으로 진행한다. 
- 이번 Phase 12의 메인 작업계획서는 [phase12_code_modification_detailed_work_plan.md]이다. 
- 다른 기준 문서와 표현이 다를 경우, 코드 수정 실행 단위, 검증 순서, 로그 위치, 계획 보정 판단은 이 메인 작업계획서를 우선한다.

C:\Users\user\Downloads\CrystalViewer-master\docs\refactoring\phase12_code_modification_detailed_work_plan.md
C:\Users\user\Downloads\CrystalViewer-master\docs\refactoring\phase12\phase12_no_handoff_final_structure_teardown_plan.md
C:\Users\user\Downloads\CrystalViewer-master\docs\refactoring\phase12\inventories\phase12_residual_baseline.md
C:\Users\user\Downloads\CrystalViewer-master\docs\refactoring\phase11_redefined_final_structure_cleanup_plan.md
C:\Users\user\Downloads\CrystalViewer-master\docs\refactoring\phase11_redefined\results\stage1_p11_0_to_p11_4_result.md
C:\Users\user\Downloads\CrystalViewer-master\docs\refactoring\phase11_redefined\results\stage2_p11_5_result.md
C:\Users\user\Downloads\CrystalViewer-master\docs\refactoring\phase11_redefined\results\stage3_p11_6_result.md
C:\Users\user\Downloads\CrystalViewer-master\docs\refactoring\phase11_redefined\inventories\atoms_facade_responsibility_matrix_after_p11_6.md

중요 전제:
- Phase 11 1~3단계 수동 검증에서는 특이사항이 없었다.
- Phase 12는 no-handoff 작업이다. 기존 Phase 13 후보를 별도 Phase로 넘기지 않고 Phase 12 안에서 완료하거나 blocker로 멈춘다.
- src_260617_0.0.3, src_260706_0.0.4, src_260803_0.0.4_doxygen 은 reference snapshot이므로 삭제하거나 이동하지 않는다.
- Build Target 및 Host 계약은 절대 깨면 안 된다. 특히 web/vscode build 차이, createViewer(config), callMain, _onBrowserResize, FS/WORKERFS, _malloc/_free, HEAPU8, window.VtkModule, initIdbfs, embind API, File import/export bridge, /api/integrate-xsf 계약을 유지한다.
- 사용자 변경으로 보이는 dirty worktree 변경은 되돌리지 않는다.
- 수동 코드 수정은 apply_patch를 사용한다.
- 실제 소스 수정 전에는 관련 파일을 읽고 현재 의존관계를 확인한다.
- 각 P12-* 패키지 후 CMake source list, include path, dependency scan, host contract scan, git diff --check를 수행하고 로그를 docs/refactoring/phase12/logs/after_<package_id>/ 아래에 기록한다.
- 각 패키지는 `읽기 -> 수정 -> CMake 갱신 -> scan -> build 가능 시 build -> 결과서 갱신 -> 남은 작업계획 보정 판단` 순서로 수행한다.
- 패키지 종료 후 `계획 유지 / 계획 보정 필요 / Blocker`를 판단하고, 결과서에 `남은 작업계획 수정 필요 여부: 없음/있음/Blocker`를 기록한다.
- 남은 패키지의 범위, 순서, 완료 기준, 검증 명령, 수동 테스트 항목이 바뀌어야 하면 다음 패키지 착수 전에 계획서를 먼저 보정한다.

먼저 P12-A 기준선/계약 고정부터 시작하라. 한 번에 전체 Phase 12를 무리하게 끝내지 말고, 아래 세부계획의 패키지별 자동 검증, 계획 보정 판단, 수동 테스트 게이트를 지켜라.
```

## 3. 필수 기준 문서

실행자는 소스 수정 전에 아래 문서를 읽어야 한다.

- `docs/refactoring/phase12_code_modification_detailed_work_plan.md`: 이번 Phase 12의 메인 작업계획서다. 코드 수정 실행 단위, 검증 순서, 로그 위치, 계획 보정 판단은 이 문서를 우선 기준으로 삼는다.
- `docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md`
- `docs/refactoring/phase11_redefined/results/stage1_p11_0_to_p11_4_result.md`
- `docs/refactoring/phase11_redefined/results/stage2_p11_5_result.md`
- `docs/refactoring/phase11_redefined/results/stage3_p11_6_result.md`
- `docs/refactoring/phase11_redefined/inventories/atoms_facade_responsibility_matrix_after_p11_6.md`
- `docs/refactoring/phase12/phase12_no_handoff_final_structure_teardown_plan.md`
- `docs/refactoring/phase12/inventories/phase12_residual_baseline.md`
- `docs/refactoring/phase12/logs/baseline_root_src_files.log`
- `docs/refactoring/phase12/logs/baseline_non_target_paths.log`
- `docs/refactoring/phase12/logs/baseline_cmake_root_source_refs.log`
- `docs/refactoring/phase12/logs/baseline_cmake_non_target_path_refs.log`
- `docs/refactoring/phase12/logs/baseline_singleton_scan.log`
- `docs/refactoring/phase12/logs/baseline_imgui_boundary_scan.log`
- `docs/refactoring/phase12/logs/baseline_ui_legacy_infra_scan.log`
- `docs/refactoring/phase12/logs/baseline_emscripten_scan.log`
- `docs/refactoring/phase12/logs/baseline_host_contract_scan.log`
- `docs/refactoring/phase12/logs/baseline_import_bridge_scan.log`
- `docs/refactoring/phase12/logs/baseline_export_bridge_scan.log`
- `docs/refactoring/phase12/logs/baseline_git_diff_check.log`
- `docs/refactoring/phase12/logs/baseline_git_status.log`

## 4. 절대 유지 계약

Phase 12에서는 public host surface를 바꾸지 않는다. 내부 구현 파일은 이동하거나 분해할 수 있지만, 아래 이름과 호출 의미는 유지한다.

| 구분               | 유지 항목                                                                                                                                                                                                                                                       |
| ------------------ | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| web build          | `BUILD_TARGET=web`, pthread/shared-memory, modular output, `createViewer(config)`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, Large font preset, `Open Structure File` 표시                                                                |
| vscode build       | `BUILD_TARGET=vscode`, non-modular output, `callMain`, `_onBrowserResize`, `g_window`, `FS`, `WORKERFS`, Small font preset, `Open Structure File` 숨김                                                                                            |
| embind             | `initIdbfs`, `saveImGuiIniFile`, `loadImGuiIniFile`, `loadArrayBuffer`, `loadChgcarFile`, `handleXSFGridFile`, `handleStructureFile`, `writeChunk`, `closeFile`, `processFileInBackground`, `showProgressPopup`, `setProgressPopupText` |
| import             | MemFS/WORKERFS file 전달, chunk upload,`handleStructureFile(fileName)`, `loadArrayBuffer(fileName, true)`, progress popup 표시/문구/숨김 순서                                                                                                               |
| export             | `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`, browser `Blob` fallback                                                                                                                                                          |
| integrate          | `/api/integrate-xsf`, parent/opener `postMessage`                                                                                                                                                                                                           |
| reference snapshot | `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` 보존                                                                                                                                                                                   |

## 5. 최종 구조 판정

Phase 12 완료 시 다음이 참이어야 한다.

- `src` root active `.cpp/.h`는 `src/main.cpp`, `src/bind_function.cpp`만 남는다.
- `src/atoms/atoms_template.cpp`와 `src/atoms/atoms_template.h`는 존재하지 않는다.
- `src/atoms/ui`는 존재하지 않는다.
- `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`, `src/utilities/domain`, `src/utilities/infrastructure`, `src/viewer/domain`, `src/ui/common`, `src/icon`은 존재하지 않는다.
- CMake source list에 old root/non-target path가 남지 않는다.
- UI는 infrastructure concrete를 직접 include하지 않는다.
- application/domain은 ImGui, VTK, Emscripten, legacy singleton 직접 호출을 갖지 않는다. 불가피한 runtime adapter는 target infrastructure 안에서만 허용한다.

### 5.1 최종 폴더/파일 구조

Phase 12 완료 후 active `src/` tree는 아래 구조를 따른다. 구현 중 helper 파일을 추가할 수 있지만, 아래 소유 디렉터리 밖에 새 active source를 두지 않는다.

```text
src/
  main.cpp                         # Host contract exception: Emscripten/GLFW/ImGui bootstrap
  bind_function.cpp                # Host contract exception: embind public API registration

  platform/
    build_profile.h
    host_capabilities.h
    vscode_webview_bridge.h
    vscode_webview_bridge.cpp
    browser_host_bridge.h          # if browser-specific host helpers are split from App/FileLoader
    browser_host_bridge.cpp
    emscripten_runtime.h           # if shared EM_ASM/EM_JS/runtime helpers are split
    emscripten_runtime.cpp

  ui/
    app_shell/
      app_runtime.h
      app_runtime.cpp
      window_render_orchestrator.h
      window_render_orchestrator.cpp
      dockspace_shell.h
      dockspace_shell.cpp
      focus_shell.h
      focus_shell.cpp
      layout_bar.h
      layout_bar.cpp
      layout_preset_shell.h
      layout_preset_shell.cpp
    menu/
      main_menu_bar.h
      main_menu_bar.cpp
      menu_visibility_policy.h
      menu_visibility_policy.cpp
    dialogs/
      about_dialog.h
      about_dialog.cpp
      progress_popup.h
      progress_popup.cpp
    windows/
      model_tree_window.h
      model_tree_window.cpp
      mesh_detail_window.h
      mesh_detail_window.cpp
      mesh_group_detail_window.h
      mesh_group_detail_window.cpp
      debug_test_window.h          # only if TestWindow remains an intentional debug UI
      debug_test_window.cpp
    widgets/
      custom_ui.h
      custom_ui.cpp
      image.h
      image.cpp
      texture.h
      texture.cpp
      ui_color_utils.h
      ui_metrics.h
      ui_metrics.cpp
    file/
      structure_import_dialogs.h
      structure_import_dialogs.cpp
      export_warning_dialog.h
      export_warning_dialog.cpp
      import_export_popups.h
      import_export_popups.cpp
    build/
      build_windows.h
      build_windows.cpp
      periodic_table_ui.h
      periodic_table_ui.cpp
      bravais_lattice_ui.h
      bravais_lattice_ui.cpp
    edit/
      edit_windows.h
      edit_windows.cpp
      atom_editor_ui.h
      atom_editor_ui.cpp
      bond_ui.h
      bond_ui.cpp
      cell_info_ui.h
      cell_info_ui.cpp
    measurement/
      measurement_menu_mapper.h
      measurement_menu_mapper.cpp
      measurement_overlay_panel.h
      measurement_overlay_panel.cpp
    data/
      data_menu_mapper.h
      data_menu_mapper.cpp
      charge_density_toolbar_panel.h
      charge_density_toolbar_panel.cpp
      charge_density_window.h
      charge_density_window.cpp
      slice_viewer_window.h
      slice_viewer_window.cpp
      magnetization_arrow_window.h
      magnetization_arrow_window.cpp
    utilities/
      utilities_menu_mapper.h
      utilities_menu_mapper.cpp
      bz_plot_ui.h
      bz_plot_ui.cpp
    settings/
      settings_window.h            # only if settings UI is split from app shell
      settings_window.cpp
    viewer/
      viewer_window.h
      viewer_window.cpp
      toolbar.h
      toolbar.cpp
    fonts/
      font_manager.h
      font_manager.cpp
      font_scale_service.h
      font_scale_service.cpp
    icons/
      CodIcons.h
      FontAudio.h
      FontAwesome4.h
      FontAwesome5.h
      FontAwesome5Brands.h
      FontAwesome6.h
      FontAwesome6Brands.h
      ForkAwesome.h
      Kenney.h
      Lucide.h
      MaterialDesign.h
      MaterialDesignIcons.h
      MaterialSymbols.h
      icon_preview_window.h        # only if the icon preview remains intentionally available
      icon_preview_window.cpp

  file/
    domain/
      export_request.h
      import_error.h
      import_request.h
      structure_export_format.h
      structure_file_kind.h
    application/
      file_actions.h
      file_actions.cpp
      file_dialog.h
      file_format_registry.h
      file_format_registry.cpp
      structure_import_service.h
      structure_import_coordinator.h
      structure_import_coordinator.cpp
      structure_import_transaction.h
      structure_import_transaction.cpp
      background_import_task.h
      background_import_task.cpp
      structure_import_apply_queue.h
      structure_import_apply_queue.cpp
      structure_export_service.h
      structure_export_coordinator.h
      structure_export_coordinator.cpp
      structure_export_formatter.h
      structure_export_formatter.cpp
    infrastructure/
      host_import_bridge.h
      host_import_bridge.cpp
      host_export_bridge.h
      host_export_bridge.cpp
      memfs_stream_writer.h
      memfs_stream_writer.cpp
      file_loader_runtime_adapter.h
      file_loader_runtime_adapter.cpp
      structure_export_scene_gateway.h
      structure_export_scene_gateway.cpp

  build/
    domain/
      bravais_lattice_command.h
      build_result.h
      build_section.h
    application/
      build_actions.h
      build_actions.cpp
      build_atoms_gateway.h
      build_gateway_factory.h
      build_service.h
      build_service.cpp
      build_window_controller.h
      build_window_controller.cpp

  edit/
    domain/
      atom_edit_command.h
      bond_edit_command.h
      cell_edit_command.h
      edit_result.h
      edit_section.h
    application/
      atom_edit_service.h
      atom_edit_service.cpp
      bond_edit_service.h
      bond_edit_service.cpp
      cell_edit_service.h
      cell_edit_service.cpp
      edit_actions.h
      edit_actions.cpp
      edit_atoms_gateway.h
      edit_gateway_factory.h
      edit_window_controller.h
      edit_window_controller.cpp

  measurement/
    domain/
      measurement_calculator.h
      measurement_calculator.cpp
      measurement_geometry.h
      measurement_item.h
      measurement_mode.h
      measurement_mode.cpp
      measurement_style.h
      measurement_type.h
      measurement_type.cpp
    application/
      measurement_actions.h
      measurement_actions.cpp
      measurement_scene_gateway.h
      measurement_service.h
      measurement_service.cpp
      measurement_workflow_state.h
      measurement_workflow_state.cpp
    infrastructure/
      atoms_measurement_gateway.h
      atoms_measurement_gateway.cpp
      vtk_measurement_actor_factory.h
      vtk_measurement_actor_factory.cpp
      vtk_measurement_overlay_renderer.h
      vtk_measurement_overlay_renderer.cpp
      vtk_measurement_overlay_session.h
      vtk_measurement_overlay_session.cpp

  data/
    domain/
      charge_density_grid.h
      data_menu_request.h
      grid_data_entry.h
      grid_display_settings.h
      magnetization_arrow_item.h
      slice_display_settings.h
      volume_display_settings.h
    application/
      charge_density_service.h
      charge_density_service.cpp
      charge_density_panel_state.h
      charge_density_panel_state.cpp
      data_actions.h
      data_actions.cpp
      data_atoms_gateway.h
      data_gateway_factory.h
      data_window_controller.h
      data_window_controller.cpp
      grid_coordinate_converter.h
      grid_coordinate_converter.cpp
      magnetization_arrow_service.h
      magnetization_arrow_service.cpp
      slice_view_service.h
      slice_view_service.cpp
    infrastructure/
      atoms_data_gateway.h
      atoms_data_gateway.cpp
      charge_density_renderer.h
      charge_density_renderer.cpp
      charge_density_renderer_session.h
      charge_density_renderer_session.cpp
      magnetization_arrow_renderer.h
      magnetization_arrow_renderer.cpp
      slice_png_export_bridge.h
      slice_png_export_bridge.cpp

  utilities/
    application/
      brillouin_zone_controller.h
      brillouin_zone_controller.cpp
      brillouin_zone_scene_gateway.h
      brillouin_zone_service.h
      brillouin_zone_service.cpp
      brillouin_zone_visibility_gateway.h
      utilities_actions.h
      utilities_actions.cpp
      utilities_gateway_factory.h
      utilities_menu_request.h
      utilities_window_controller.h
      utilities_window_controller.cpp
    brillouin_zone/
      brillouin_zone_calculator.h
      brillouin_zone_calculator.cpp
      brillouin_zone_cell_info.h
      brillouin_zone_mode_state.h
      brillouin_zone_options.h
      special_points.h
      atoms_utilities_gateway.h
      atoms_utilities_gateway.cpp
      utilities_gateway_factory.cpp
      vtk_brillouin_zone_plot_session.h
      vtk_brillouin_zone_plot_session.cpp

  settings/
    domain/
      ui_settings.h
    application/
      default_ui_settings_provider.h
      default_ui_settings_provider.cpp
      settings_store.h
      ui_settings_service.h
      ui_settings_service.cpp
    infrastructure/
      idbfs_settings_store.h
      idbfs_settings_store.cpp
      local_storage_settings_store.h
      local_storage_settings_store.cpp

  windows/
    domain/
      window_id.h
      window_state.h
    application/
      focus_service.h
      focus_service.cpp
      layout_preset_service.h
      layout_preset_service.cpp
      window_visibility_store.h
      window_visibility_store.cpp

  viewer/
    application/
      camera_command.h
      camera_state.h
      render_invalidator.h
      viewer_actions.h
      viewer_actions.cpp
      viewer_camera_gateway.h
      viewer_camera_service.h
      viewer_camera_service.cpp
      viewer_gateway_factory.h
      viewer_input_dispatcher.h
      viewer_input_dispatcher.cpp
    infrastructure/
      mouse_interactor_style.h
      mouse_interactor_style.cpp
      viewer_gateway_factory.cpp
      vtk_scene_gateway.h
      vtk_scene_gateway_factory.h
      vtk_scene_gateway_factory.cpp
      vtk_viewer_session.h
      vtk_viewer_session.cpp
      vtk_viewer_runtime_adapter.h
      vtk_viewer_runtime_adapter.cpp

  mesh/
    domain/
      lcrs_tree.h
      lcrs_tree.cpp
      mesh.h
      mesh.cpp
      mesh_group.h
      mesh_group.cpp
      mesh_state.h
      mesh_state.cpp
    application/
      mesh_manager.h
      mesh_manager.cpp
      mesh_actions.h
      mesh_actions.cpp
      mesh_volume_settings_gateway.h
      volume_display_settings_service.h
      volume_display_settings_service.cpp
    infrastructure/
      mesh_vtk_pipeline.h
      mesh_vtk_pipeline.cpp
      mesh_scene_gateway.h
      mesh_scene_gateway.cpp
      mesh_volume_settings_gateway_adapter.h
      mesh_volume_settings_gateway_adapter.cpp
      unv_reader.h
      unv_reader.cpp

  atoms/
    domain/
      atom_selection_state.h
      atom_selection_state.cpp
      atom_domain_runtime_port.h
      charge_density.h
      charge_density.cpp
      color.h
      crystal_structure.h
      crystal_structure.cpp
      crystal_system.h
      crystal_system.cpp
      element_database.h
      element_database.cpp
      structure_registry.h
      structure_registry.cpp
      surrounding_atom_manager.h
      surrounding_atom_manager.cpp
    infrastructure/
      atom_manager.h
      atom_manager.cpp
      atoms_scene_runtime.h
      atoms_scene_runtime.cpp
      batch_update_system.h
      batch_update_system.cpp
      bond_manager.h
      bond_manager.cpp
      bond_renderer.h
      bond_renderer.cpp
      atoms_scene_build_gateway.h
      atoms_scene_build_gateway.cpp
      cell_manager.h
      cell_manager.cpp
      atoms_scene_edit_gateway.h
      atoms_scene_edit_gateway.cpp
      chgcar_parser.h
      chgcar_parser.cpp
      fdf_structure_parser.h
      fdf_structure_parser.cpp
      file_io_manager.h
      file_io_manager.cpp
      grid_coordinate_convention.h
      poscar_parser.h
      poscar_parser.cpp
      vasp_structure_parser.h
      vasp_structure_parser.cpp

  common/
    colormap.h
    colormap.cpp
    picking_result.h
    screen_rect.h
    string_utils.h
    string_utils.cpp

  config/
    log_config.h

  enum/
    app_enums.h
    font_icon_enums.h
    mesh_group_enum.h
    toolbar_enums.h
    tree_enums.h
    viewer_enums.h

  macro/
    ptr_macro.h
    singleton_macro.h
```

### 5.2 최종 구조 금지 항목

Phase 12 완료 상태에서는 다음 active path가 존재하면 실패로 판정한다.

```text
src/app.cpp
src/app.h
src/file_loader.cpp
src/file_loader.h
src/vtk_viewer.cpp
src/vtk_viewer.h
src/model_tree.cpp
src/model_tree.h
src/font_manager.cpp
src/font_manager.h
src/lcrs_tree.cpp
src/lcrs_tree.h
src/mesh.cpp
src/mesh.h
src/mesh_manager.cpp
src/mesh_manager.h
src/mesh_detail.cpp
src/mesh_detail.h
src/mesh_group.cpp
src/mesh_group.h
src/mesh_group_detail.cpp
src/mesh_group_detail.h
src/test_window.cpp
src/test_window.h
src/atoms/atoms_template.cpp
src/atoms/atoms_template.h
src/atoms/ui/
src/build/infrastructure/
src/edit/infrastructure/
src/windows/infrastructure/
src/utilities/domain/
src/utilities/infrastructure/
src/viewer/domain/
src/ui/common/
src/icon/
src/ui/mesh/
src/atoms/application/
```

최종 구조에 없는 새 directory가 필요해 보이면 먼저 이 문서를 갱신해야 하며, 그 directory가 통합 목표 구조를 깨지 않는지 별도 근거를 남긴다.

## 6. 현재 해체 대상

현재 root active source 해체 대상:

| 현재 파일                                                                    | 목표 위치/책임                                                                                            | 우선 접근                                                          |
| ---------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------ |
| `src/app.cpp`, `src/app.h`                                               | `src/ui/app_shell`, `src/ui/menu`, `src/ui/dialogs`, `src/settings/application`, `src/platform` | lifecycle와 host-facing static wrapper를 먼저 분리한 뒤 root 삭제  |
| `src/file_loader.cpp`, `src/file_loader.h`                               | `src/file/application`, `src/file/infrastructure`, `src/ui/file`                                    | embind wrapper를 유지하며 import/export/background/apply 책임 분해 |
| `src/vtk_viewer.cpp`, `src/vtk_viewer.h`                                 | `src/viewer/application`, `src/viewer/infrastructure`, `src/ui/viewer`                              | VTK session/scene adapter와 UI viewer window 분리                  |
| `src/model_tree.cpp`, `src/model_tree.h`                                 | `src/ui/windows`, mesh/data application                                                                 | ImGui tree/table UI와 mesh/structure action 분리                   |
| `src/font_manager.cpp`, `src/font_manager.h`                             | `src/ui/fonts`, `src/ui/icons`, `src/settings/application`                                          | font loading과 icon preview/debug table 분리                       |
| `src/lcrs_tree.cpp`, `src/lcrs_tree.h`                                   | `src/mesh/domain` 또는 `src/common`                                                                   | mesh tree domain type으로 이동                                     |
| `src/mesh.cpp`, `src/mesh.h`                                             | `src/mesh/domain`, `src/mesh/infrastructure`                                                          | state와 VTK pipeline을 분리                                        |
| `src/mesh_manager.cpp`, `src/mesh_manager.h`                             | `src/mesh/application`, `src/mesh/infrastructure`                                                     | tree/state/action과 VTK add/remove gateway 분리                    |
| `src/mesh_group.cpp`, `src/mesh_group.h`                                 | `src/mesh/domain` 또는 `src/mesh/infrastructure`                                                      | group state와 VTK actor ownership 분리                             |
| `src/mesh_detail.cpp`, `src/mesh_detail.h`                               | `src/ui/windows`, `src/mesh/application`                                                              | ImGui detail UI와 volume settings service 분리                     |
| `src/mesh_group_detail.cpp`, `src/mesh_group_detail.h`                   | `src/ui/windows` 또는 삭제                                                                              | group detail UI 사용 여부 확인 후 이동/삭제                        |
| `src/test_window.cpp`, `src/test_window.h`                               | debug-only 삭제 또는`src/ui/viewer` debug window                                                        | 실제 호출 여부 확인 후 삭제 우선                                   |
| `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h`             | `src/atoms/domain`, `src/atoms/infrastructure`, `src/ui/*`, feature application                     | facade 책임을 모두 분산하고 파일 삭제                              |
| `src/atoms/ui/charge_density_ui.cpp`, `src/atoms/ui/charge_density_ui.h` | `src/ui/data`, `src/data/application`, `src/data/domain`, `src/data/infrastructure`               | DTO, state, renderer session, PNG bridge, UI rendering 분리        |

Host contract 예외:

- `src/main.cpp`
- `src/bind_function.cpp`

## 7. 실행 원칙

### 7.1 이동과 해체 순서

대형 파일은 한 번에 전부 재작성하지 않는다. 아래 순서를 따른다.

1. 관련 파일과 include/caller를 읽는다.
2. class 이름과 public method를 가능한 한 유지한 채 target path로 옮길 수 있는지 판단한다.
3. CMake source list와 include path를 갱신한다.
4. 자동 scan/build를 통과시킨다.
5. 그 다음 책임별 class/service/adapter로 쪼갠다.
6. singleton 직접 호출과 application/domain forbidden dependency를 제거한다.
7. 최종적으로 old root/non-target file과 directory가 없어졌는지 확인한다.

### 7.2 금지 작업

- `src_260*` reference snapshot 삭제/이동 금지.
- `src/main.cpp`와 `src/bind_function.cpp` public host/embind 계약 변경 금지.
- `createViewer`, `callMain`, `_onBrowserResize`, `_malloc`, `_free`, `HEAPU8`, `FS`, `WORKERFS`, `window.VtkModule`, `initIdbfs` 이름 변경 금지.
- `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground`, `showProgressPopup`, `setProgressPopupText` 이름 또는 인자 의미 변경 금지.
- user-looking dirty worktree 변경 되돌리기 금지.
- source 수정 전 dependency scan 없이 bulk rename 금지.

### 7.3 로그와 결과서

각 작업 묶음은 다음 경로를 사용한다.

- 로그: `docs/refactoring/phase12/logs/after_<package_id>/`
- 인벤토리: `docs/refactoring/phase12/inventories/`
- 결과서: `docs/refactoring/phase12/results/phase12_code_modification_result.md`

결과서에는 각 단계별로 변경 파일, 이동 파일, 삭제 파일, 검증 결과, 남은 위험, 수동 테스트 항목을 기록한다.

### 7.4 패키지 종료 후 계획 보정 판단

각 `P12-*` 패키지를 완료한 뒤에는 다음 패키지로 넘어가기 전에 남은 작업계획 수정 필요 여부를 판단한다. 이 판단은 자동 검증 로그와 결과서 갱신 이후, 수동 테스트 게이트가 필요한 경우에는 수동 테스트 결과까지 반영한 뒤 수행한다.

판단 절차:

1. 해당 패키지의 완료 기준과 실제 변경 결과를 비교한다.
2. 실패 scan, build 실패, 임시 adapter, 삭제 보류 파일, CMake 보류 항목, host 계약 영향 여부를 분류한다.
3. 남은 `P12-*` 패키지의 대상 파일, 순서, 완료 기준, 검증 명령, 수동 테스트 항목에 영향이 없으면 `계획 유지`로 기록한다.
4. 남은 패키지의 범위나 순서를 바꾸어야 하면, 다음 패키지 착수 전에 이 계획서를 먼저 수정하고 결과서에 수정 사유와 변경된 절 번호를 기록한다.
5. host 계약 또는 no-handoff 완료 기준을 위협하고 현재 패키지 안에서 해소할 수 없으면 다음 패키지로 진행하지 않고 `Blocker`로 기록한다.
6. 결과서의 각 패키지 기록에는 `남은 작업계획 수정 필요 여부: 없음/있음/Blocker` 중 하나를 반드시 남긴다.

`계획 보정 필요`로 판단하는 기준:

- 실제 dependency 방향이 계획서의 예상 책임 분류와 다르다.
- target path 이동만으로는 compile 가능한 중간 상태를 만들 수 없다.
- 삭제 예정 파일이 host-facing wrapper, embind API, generated artifact 계약에 직접 필요하다.
- 다음 패키지에서 처리하려던 책임을 현재 패키지에서 먼저 분리해야 한다.
- scan 결과 때문에 다음 패키지의 검증 명령이나 수동 테스트 항목을 추가해야 한다.

계획서를 수정할 때는 기존 완료된 패키지 결과를 덮어쓰지 않는다. 수정 대상은 남은 패키지, 검증 기준, 수동 테스트 기준, blocker 해소 조건으로 제한한다.

## 8. Phase 12 코드 수정 실행 패키지

8장부터 18장까지의 작업은 한 번의 프롬프트로 수행하지 않는다. 별도 대화에서 Phase 12를 실행할 때는 아래 `P12-A`부터 `P12-L`까지를 독립 작업 패키지로 취급하고, 각 패키지마다 `읽기 -> 수정 -> CMake 갱신 -> scan -> build 가능 시 build -> 결과서 갱신 -> 남은 작업계획 보정 판단` 순서를 반복한다.

각 패키지의 공통 산출물:

- 로그: `docs/refactoring/phase12/logs/after_<package_id>/`
- 결과서 갱신: `docs/refactoring/phase12/results/phase12_code_modification_result.md`
- 필요 시 인벤토리: `docs/refactoring/phase12/inventories/`
- 각 단계의 변경 파일, 이동 파일, 삭제 파일, 검증 결과, 남은 위험, 수동 테스트 항목
- 남은 작업계획 수정 필요 여부와 판단 근거

각 패키지 후 공통으로 수행할 최소 scan:

```powershell
git status --short --untracked-files=all
Get-ChildItem src -File | Where-Object { $_.Extension -in '.h','.hpp','.cpp','.cxx' } | Sort-Object Name
rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src
rg -n "#include <imgui|ImGui::|DockBuilder|ImGuiID|ImGuiDock" src/build/application src/build/domain src/edit/application src/edit/domain src/windows/application src/windows/domain src/data/application src/data/domain src/measurement/application src/measurement/domain src/viewer/application src/viewer/domain src/atoms/domain
rg -n "infrastructure/legacy_|/infrastructure/" src/ui
rg -n "EM_ASM|EM_JS|emscripten" src
rg -n "createViewer|callMain|_onBrowserResize|EMSCRIPTEN_KEEPALIVE|g_window|FS|WORKERFS|HEAPU8|window\\.VtkModule|initIdbfs" src app CMakeLists.txt
rg -n "handleStructureFile|loadArrayBuffer|writeChunk|closeFile|processFileInBackground|showProgressPopup|setProgressPopupText|Open Structure File" src app CMakeLists.txt
rg -n "exportFile|window\\.vscodeApi|Blob|/api/integrate-xsf|postMessage|parent|opener" src app CMakeLists.txt
git diff --check
```

### 8.1 P12-A: 기준선/계약 고정

목표: Phase 12 코드 수정 전 기준선과 보호 계약을 다시 고정한다. 이 패키지에서는 소스를 수정하지 않는다.

반드시 읽을 문서:

- `docs/refactoring/phase12_code_modification_detailed_work_plan.md`
- `docs/refactoring/phase12/phase12_no_handoff_final_structure_teardown_plan.md`
- `docs/refactoring/phase12/inventories/phase12_residual_baseline.md`
- `docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md`
- `docs/refactoring/phase11_redefined/results/stage1_p11_0_to_p11_4_result.md`
- `docs/refactoring/phase11_redefined/results/stage2_p11_5_result.md`
- `docs/refactoring/phase11_redefined/results/stage3_p11_6_result.md`
- `docs/refactoring/phase11_redefined/inventories/atoms_facade_responsibility_matrix_after_p11_6.md`

반드시 읽을 소스:

- `CMakeLists.txt`
- `src/main.cpp`
- `src/bind_function.cpp`
- `src/app.cpp`, `src/app.h`
- `src/file_loader.cpp`, `src/file_loader.h`
- `src/vtk_viewer.cpp`, `src/vtk_viewer.h`
- `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h`
- `src/atoms/ui/charge_density_ui.cpp`, `src/atoms/ui/charge_density_ui.h`

작업:

- Phase 11 Stage 3 이후 사용자 변경 또는 dirty worktree 변경이 있는지 기록한다.
- root active source 목록과 non-target directory 존재 여부를 재확인한다.
- CMake source list가 아직 가리키는 old root/non-target path를 기록한다.
- singleton scan과 host contract scan을 기준선으로 다시 저장한다.
- Phase 12 결과서 skeleton을 만든다.

필수 scan:

```powershell
git status --short --untracked-files=all
Get-ChildItem src -File | Where-Object { $_.Extension -in '.h','.hpp','.cpp','.cxx' } | Sort-Object Name
Test-Path src/atoms/ui
rg -n "webassembly/src/(app|file_loader|vtk_viewer|model_tree|mesh|mesh_manager|mesh_detail|mesh_group|mesh_group_detail|font_manager|test_window|lcrs_tree|atoms/atoms_template|atoms/ui)" CMakeLists.txt
rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src
rg -n "EM_ASM|EM_JS|emscripten" src
git diff --check
```

완료 기준:

- `docs/refactoring/phase12/logs/after_p12_a_baseline/`에 기준선 로그가 있다.
- 결과서 skeleton이 생성됐다.
- 소스 변경 없이 다음 패키지에서 보호해야 할 계약 지점이 명확히 기록됐다.

### 8.2 P12-B: Host-facing wrapper 보호

목표: root file 제거 전에 public host surface와 내부 구현체의 결합을 끊는다. 이 패키지는 이후 App/FileLoader root 해체의 보호막이다.

수정 후보:

- `src/main.cpp`
- `src/bind_function.cpp`
- `src/app.cpp`, `src/app.h`
- `src/file_loader.cpp`, `src/file_loader.h`
- `src/ui/app_shell/*`
- `src/ui/dialogs/progress_popup.*`
- `src/settings/application/*`
- `src/platform/*`
- `src/file/application/*`
- `src/file/infrastructure/host_import_bridge.*`
- `src/file/infrastructure/host_export_bridge.*`

App host wrapper 작업:

- `App::InitIdbfs`, `App::SaveImGuiIniFile`, `App::LoadImGuiIniFile`, `App::ShowProgressPopup`, `App::SetProgressPopupText`의 public embind 이름과 호출 의미를 고정한다.
- public embind 이름은 유지하되 구현을 `src/ui/app_shell`, `src/settings/application`, `src/platform`의 target service로 위임할 수 있게 만든다.
- `App::Instance()` 호출은 `main.cpp` composition root와 target host wrapper 외부로 확산되지 않게 한다.
- About dialog를 실제 Phase 12 코드 작업 착수 상태로 바꾸는 경우 `Phase 12`, `No-Handoff Final Structure Teardown`, `in progress`를 사용한다.

File host wrapper 작업:

- `FileLoader` static embind entry를 target file module의 stable wrapper function 또는 target facade로 분리할 기준을 만든다.
- `LoadArrayBuffer`, `WriteChunk`, `CloseFile`, `HandleXSFGridFile`, `HandleStructureFile`, `ProcessFileInBackground`, `LoadChgcarFile` 이름과 인자 의미를 유지한다.
- browser dialog, export, integrate action은 `file/application` port와 `file/infrastructure` bridge로 이동 가능한 연결점을 만든다.

완료 기준:

- `bind_function.cpp`의 public embind 이름은 변하지 않는다.
- `app/workbench/page.tsx`가 호출하는 public function name이 그대로 유지된다.
- web/vscode host contract scan에서 `createViewer`, `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`가 계속 확인된다.
- 이후 `src/app.*`, `src/file_loader.*`를 target path로 옮겨도 host-facing API가 직접 흔들리지 않는 구조가 된다.

### 8.3 P12-C: App root 해체

목표: `src/app.cpp`, `src/app.h`를 target path로 분해하고 root에서 삭제한다.

수정 후보:

- `src/app.cpp`, `src/app.h`
- `src/main.cpp`
- `src/bind_function.cpp`
- `src/ui/app_shell/*`
- `src/ui/menu/*`
- `src/ui/dialogs/*`
- `src/windows/application/*`
- `src/settings/application/*`
- `src/platform/*`
- `CMakeLists.txt`

책임 분류:

| 책임                                   | 현재 흔적                                                        | 목표 위치                                                          |
| -------------------------------------- | ---------------------------------------------------------------- | ------------------------------------------------------------------ |
| ImGui/GLFW/VTK lifecycle orchestration | `App::InitImGuiWindows`, `App::Render`                       | `src/ui/app_shell/app_runtime.*`                                 |
| DockSpace/menu/layout/focus            | `renderDockSpaceAndMenu`, `requestFocus`                     | `src/ui/app_shell`, `src/ui/menu`, `src/windows/application` |
| progress popup state                   | `ShowProgressPopup`, `SetProgressPopupText`, `SetProgress` | `src/ui/dialogs/progress_popup.*` + app shell controller         |
| settings/IDBFS                         | `InitIdbfs`, `SaveImGuiIniFile`, `LoadImGuiIniFile`        | `src/settings/application` 또는 `src/platform`                 |
| host capability defaults               | web/vscode font/menu/default                                     | `src/platform`, `src/settings/application`                     |
| feature window orchestration           | VtkViewer, ModelTree, MeshDetail, AtomsTemplate calls            | `src/ui/app_shell/window_render_orchestrator.*`                  |

작업:

1. `App` public method와 caller 목록을 작성한다.
2. lifecycle/runtime 책임을 `src/ui/app_shell/app_runtime.*`로 분리한다.
3. window rendering orchestration을 `src/ui/app_shell/window_render_orchestrator.*`로 분리한다.
4. progress popup state와 rendering 연결을 `src/ui/dialogs`와 app shell controller로 분리한다.
5. IDBFS/settings 저장/로드 책임을 `src/settings/application` 또는 `src/platform`으로 분리한다.
6. `main.cpp`가 새 app runtime header를 include하도록 수정한다.
7. `bind_function.cpp`는 embind 이름을 유지하면서 새 wrapper를 등록한다.
8. `CMakeLists.txt`에서 `webassembly/src/app.cpp`, `webassembly/src/app.h`를 제거하고 새 target files를 추가한다.
9. root `src/app.cpp`, `src/app.h`를 삭제한다.

완료 기준:

- `Test-Path src/app.cpp`와 `Test-Path src/app.h`가 모두 `False`다.
- `rg -n "#include \"app.h\"|#include \"../app.h\"|#include \"../../app.h\"" src`가 no match 또는 허용 wrapper만 남는다.
- application/domain에서 직접 `App::Instance()`를 호출하지 않는다.
- web/vscode build target별 bootstrap 계약이 유지된다.

### 8.4 P12-D: FileLoader root 해체

목표: `src/file_loader.cpp`, `src/file_loader.h`를 file target module로 분해하고 root에서 삭제한다.

수정 후보:

- `src/file_loader.cpp`, `src/file_loader.h`
- `src/bind_function.cpp`
- `src/file/domain/*`
- `src/file/application/*`
- `src/file/infrastructure/*`
- `src/ui/file/*`
- `src/atoms/infrastructure/file_io_manager.*`
- `src/data/application/*`
- `app/workbench/page.tsx`
- `CMakeLists.txt`

책임 분류:

| 책임                           | 목표 위치                                                                                                 |
| ------------------------------ | --------------------------------------------------------------------------------------------------------- |
| browser file dialog trigger    | `src/file/infrastructure/host_import_bridge.*`, `src/ui/file` action                                  |
| MemFS chunk map and close path | `src/file/infrastructure/memfs_stream_writer.*`                                                         |
| format detection/routing       | `src/file/application/file_format_registry.*`, `structure_import_coordinator.*`                       |
| background parse thread        | `src/file/application/background_import_task.*` 또는 `src/file/infrastructure`                        |
| main runtime apply callback    | `src/file/application/structure_import_apply_queue.*`                                                   |
| structure replace transaction  | `src/file/application/structure_import_transaction.*`                                                   |
| export/integrate               | `src/file/application/structure_export_coordinator.*`, `src/file/infrastructure/host_export_bridge.*` |
| popup rendering                | `src/ui/file/import_export_popups.*`                                                                    |

작업:

1. `FileLoader` static embind methods와 instance methods를 분리한다.
2. `s_FileMap` 같은 MemFS streaming state를 `memfs_stream_writer.*`로 이동한다.
3. parser별 background task와 apply callback을 format별 작은 module로 나눈다.
4. `App::Instance()` progress popup 호출을 application callback 또는 progress port로 바꾼다.
5. `AtomsTemplate::Instance()` direct apply는 atoms facade 해체 전까지 target infrastructure adapter로 한정한다.
6. XSF integrate/export flow를 `structure_export_coordinator.*`와 `host_export_bridge.*`로 고정한다.
7. import/export popup rendering은 `src/ui/file/import_export_popups.*`로 이동한다.
8. root `file_loader.*` include를 모두 target path include로 바꾼다.
9. CMake에서 root `file_loader.*`를 제거하고 새 파일을 추가한다.
10. root `src/file_loader.cpp`, `src/file_loader.h`를 삭제한다.

계약 테스트 포인트:

- `handleStructureFile(fileName)`는 XSF, XSF Grid, POSCAR, CONTCAR, CIF, MOL, FDF, CHGCAR routing을 유지한다.
- `loadArrayBuffer(fileName, true)`는 외부 host 호환 API로 유지한다.
- `writeChunk`/`closeFile`는 chunk order와 `_malloc/_free/HEAPU8` host path를 깨지 않는다.
- 모든 실패/성공 경로에서 progress popup이 닫힌다.
- `exportFile`, browser `Blob`, `/api/integrate-xsf`, parent/opener `postMessage` 계약이 유지된다.

완료 기준:

- `Test-Path src/file_loader.cpp`와 `Test-Path src/file_loader.h`가 모두 `False`다.
- `rg -n "file_loader.h|FileLoader::Instance" src CMakeLists.txt` 결과가 no match 또는 target infrastructure adapter whitelist와 일치한다.
- web/vscode build가 가능하면 수행한다.
- 이 패키지 뒤에는 File import/export 수동 테스트 체크리스트를 제시하고 필요 시 멈춘다.

### 8.5 P12-E: Viewer root 해체

목표: `src/vtk_viewer.cpp`, `src/vtk_viewer.h`를 viewer target module로 분해하고 root에서 삭제한다.

수정 후보:

- `src/vtk_viewer.cpp`, `src/vtk_viewer.h`
- `src/main.cpp`
- `src/platform/vscode_webview_bridge.*`
- `src/viewer/application/*`
- `src/viewer/infrastructure/*`
- `src/ui/viewer/*`
- `src/atoms/infrastructure/*`
- `src/measurement/infrastructure/*`
- `src/utilities/brillouin_zone/*`
- `CMakeLists.txt`

책임 분류:

| 책임                                          | 목표 위치                                                                                                    |
| --------------------------------------------- | ------------------------------------------------------------------------------------------------------------ |
| VTK renderer/render window/interactor session | `src/viewer/infrastructure/vtk_viewer_session.*`                                                           |
| scene prop add/remove/layering                | `src/viewer/infrastructure/vtk_scene_gateway.*`                                                            |
| camera command/state                          | `src/viewer/application`                                                                                   |
| mouse/picker/drag selection bridge            | `src/viewer/infrastructure/mouse_interactor_style.*`, `src/viewer/application/viewer_input_dispatcher.*` |
| viewer ImGui window rendering                 | `src/ui/viewer/viewer_window.*`, `toolbar.*`                                                             |
| background color popup/localStorage           | `src/ui/viewer` + `src/platform` 또는 settings service                                                   |
| performance overlay                           | `src/ui/viewer` 또는 viewer infrastructure stats DTO                                                       |

작업:

1. `VtkViewer` public method/caller matrix를 작성한다.
2. actor/volume add/remove API를 `viewer::infrastructure::VtkSceneGateway` 중심으로 모은다.
3. VTK render window/interactor/session state를 `vtk_viewer_session.*`로 이동한다.
4. `Render()` 내부의 ImGui window rendering과 VTK frame update를 분리한다.
5. `_onBrowserResize`와 `g_window`가 참조하는 resize path를 보호한다.
6. `AtomsTemplate` hover/pick/tooltip 호출은 atoms/measurement/viewer target port로 바꾸거나 target infrastructure adapter로 제한한다.
7. background color popup/localStorage와 performance overlay를 UI/settings 경계로 분리한다.
8. CMake에서 root `vtk_viewer.*`를 제거하고 새 파일을 추가한다.
9. root `src/vtk_viewer.cpp`, `src/vtk_viewer.h`를 삭제한다.

완료 기준:

- `Test-Path src/vtk_viewer.cpp`와 `Test-Path src/vtk_viewer.h`가 모두 `False`다.
- `src/viewer/infrastructure/legacy_vtk_viewer_adapter.*`가 root `vtk_viewer.h`를 include하지 않는다.
- application/domain에서 `VtkViewer::Instance()`가 제거된다.
- generated artifact scan에서 `_onBrowserResize`, `callMain`, `createViewer`, `FS`, `WORKERFS`가 유지된다.
- 이 패키지 뒤에는 viewer resize/render/camera smoke를 제시하고 필요 시 멈춘다.

### 8.6 P12-F: Mesh/ModelTree/UI root 해체

목표: mesh root files와 ModelTree/MeshDetail UI를 target path로 정리한다.

수정 후보:

- `src/lcrs_tree.*`
- `src/mesh.*`
- `src/mesh_manager.*`
- `src/mesh_group.*`
- `src/model_tree.*`
- `src/mesh_detail.*`
- `src/mesh_group_detail.*`
- `src/test_window.*`
- `src/mesh/domain/*`
- `src/mesh/application/*`
- `src/mesh/infrastructure/*`
- `src/ui/windows/*`
- `src/ui/data/*`
- `CMakeLists.txt`

이동 대상:

| 파일                    | 1차 목표                                                                                                      |
| ----------------------- | ------------------------------------------------------------------------------------------------------------- |
| `lcrs_tree.*`         | `src/mesh/domain/lcrs_tree.*`                                                                               |
| `mesh_group.*`        | `src/mesh/domain/mesh_group.*` 또는 VTK 의존이 강하면 `src/mesh/infrastructure`                           |
| `mesh.*`              | state DTO는`src/mesh/domain`, VTK pipeline은 `src/mesh/infrastructure`                                    |
| `mesh_manager.*`      | `src/mesh/application/mesh_manager.*`                                                                       |
| `model_tree.*`        | `src/ui/windows/model_tree_window.*`                                                                        |
| `mesh_detail.*`       | `src/ui/windows/mesh_detail_window.*` + `src/mesh/application` service                                    |
| `mesh_group_detail.*` | `src/ui/windows/mesh_group_detail_window.*` 또는 삭제                                                       |
| `test_window.*`       | 미사용이면 삭제, 사용 중이면`src/ui/windows/debug_test_window.*` 또는 `src/ui/viewer/debug_test_window.*` |

작업:

1. `rg -n "MeshManager::Instance|ModelTree::Instance|MeshDetail::Instance|MeshGroupDetail::Instance|TestWindow::Instance" src`로 singleton 사용자를 확인한다.
2. mesh state와 VTK actor ownership이 섞인 class는 먼저 target path로 이동한 뒤 service split을 수행한다.
3. ModelTree의 ImGui tree/table rendering은 `src/ui/windows/model_tree_window.*`로 이동한다.
4. ModelTree에서 structure delete, visibility 변경, measurement clear action을 application service로 빼고 UI는 command만 호출하게 만든다.
5. MeshDetail volume controls는 기존 `src/mesh/application/volume_display_settings_service.*`와 gateway를 우선 사용한다.
6. MeshGroupDetail은 실제 호출 여부를 확인하고, 필요하면 `src/ui/windows`로 이동하고 미사용이면 삭제한다.
7. TestWindow는 호출 경로를 확인한 뒤 미사용이면 삭제 우선으로 처리한다.
8. CMake source list에서 root mesh/model tree 파일을 제거하고 새 target files를 추가한다.

완료 기준:

- root `mesh.*`, `mesh_manager.*`, `mesh_group.*`, `lcrs_tree.*`, `model_tree.*`, `mesh_detail.*`, `mesh_group_detail.*`, `test_window.*`가 존재하지 않는다.
- mesh domain/application/infrastructure와 UI window 책임이 분리됐다.
- mesh import 후 tree node 표시, edge/face/volume visibility, XSF/CHGCAR child grid visibility propagation, delete/clear popup, volume controls smoke 항목이 결과서에 기록됐다.

예비 분할:

- 이 패키지가 너무 커지면 `P12-F1 Mesh domain/application 이동`과 `P12-F2 ModelTree/MeshDetail UI 이동`으로 나눠 진행한다.

### 8.7 P12-G: Font/Icon/UI helper 해체

목표: `src/font_manager.cpp`, `src/font_manager.h` root file을 제거한다.

수정 후보:

- `src/font_manager.cpp`, `src/font_manager.h`
- `src/main.cpp`
- `src/ui/app_shell/*`
- `src/ui/viewer/*`
- `src/ui/windows/*`
- `src/ui/fonts/*`
- `src/ui/icons/*`
- `src/settings/application/*`
- `CMakeLists.txt`

책임 분류:

| 책임                               | 목표 위치                                                               |
| ---------------------------------- | ----------------------------------------------------------------------- |
| default font and icon font loading | `src/ui/fonts/font_manager.*`                                         |
| font size preset and UI scale      | `src/settings/application` 또는 `src/ui/fonts/font_scale_service.*` |
| icon constants include             | `src/ui/icons`                                                        |
| icon preview/debug tables          | `src/ui/icons/icon_preview_window.*` 또는 삭제                        |

작업:

1. 실제 runtime에서 필요한 font load path와 debug icon window path를 분리한다.
2. 3MB급 icon preview rendering code가 product path에 필요한지 확인한다.
3. icon preview가 필요하면 `src/ui/icons/icon_preview_window.*`로 이동하고, 필요 없으면 DEBUG guard 또는 삭제 대상으로 정리한다.
4. font loading과 font scale/preset 책임을 `src/ui/fonts` 및 `src/settings/application`으로 분리한다.
5. `main.cpp`, app shell, viewer, model tree, mesh detail include를 target path로 바꾼다.
6. CMake에서 root `font_manager.*`를 제거하고 새 파일을 추가한다.

완료 기준:

- `Test-Path src/font_manager.cpp`와 `Test-Path src/font_manager.h`가 모두 `False`다.
- web Large, vscode Small default preset 계약이 scan 또는 manual checklist에 남아 있다.
- icon headers는 `src/ui/icons` 아래에만 존재한다.

### 8.8 P12-H: Atoms facade 해체 1차

목표: `AtomsTemplate`의 domain-facing 책임을 먼저 분리한다. 이 패키지에서는 `atoms_template.*` 삭제를 서두르지 않고, domain/application boundary 안정화를 우선한다.

수정 후보:

- `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h`
- `src/atoms/domain/atom_manager.*`
- `src/atoms/domain/bond_manager.*`
- `src/atoms/domain/cell_manager.*`
- `src/atoms/domain/surrounding_atom_manager.*`
- `src/atoms/domain/structure_registry.*`
- `src/build/application/*`
- `src/edit/application/*`
- `src/data/application/*`
- `src/measurement/application/*`
- `src/file/application/*`

작업:

1. `AtomsTemplate` public method를 Build/Edit/Data/Measurement/File/Viewer/UI caller별로 분류한다.
2. atom state, selection state, created atom visibility state를 `src/atoms/domain`으로 분리한다.
3. cell state, unit cell visibility, current structure id, loaded file name, structure list를 `src/atoms/domain/structure_registry.*` 또는 feature application이 조합하는 target service로 이동한다.
4. bond state와 bond generation workflow에서 순수 domain 계산과 renderer side effect를 분리한다.
5. surrounding atom workflow에서 domain 계산과 Edit/Viewer application orchestration을 분리한다.
6. `atom_manager`, `bond_manager`, `cell_manager`, `surrounding_atom_manager`에서 `AtomsTemplate*`, VTK actor/transform, direct `VtkViewer::Instance()` 의존을 제거하거나 target infrastructure port 뒤로 제한한다.
7. Build/Edit UI action은 `build::application::BuildActions`, `edit::application::EditActions` 또는 feature application service를 통해 호출하게 한다.

완료 기준:

- `P12-ATOMS-DOMAIN-PORT-01`과 `P12-ATOMS-STRUCTURE-REGISTRY-01`이 닫혔다.
- `rg -n "#include <vtk|vtkSmartPointer|vtkActor|vtkTransform|VtkViewer::Instance" src/atoms/domain` 결과가 no match 또는 명시된 target infrastructure exception과 일치한다.
- application/domain에서 새 `AtomsTemplate::Instance()` 호출이 늘지 않았다.
- 결과서에 아직 남은 `AtomsTemplate` 책임이 P12-I 대상만으로 축소되어 있다.

### 8.9 P12-I: Atoms facade 해체 2차

목표: renderer/session, measurement, UI window wrapper, file apply 연결을 분리하고 `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h`를 삭제한다.

계획 보정:

- P12-H에서 확인된 `AtomGroupInfo`, `BondGroupInfo`, `cellEdgeActors`는 VTK renderer 입력 타입을 직접 보관한다.
- P12-I 완료 기준의 `src/atoms/domain` VTK no-match 조건을 우선하기 위해 `atom_manager.*`, `bond_manager.*`, `cell_manager.*`는 `src/atoms/infrastructure`로 이동한다.
- 네임스페이스와 public 함수 계약은 기존 호출 안정성을 위해 유지하되, 파일 소유 경로와 CMake source list는 VTK-bound infrastructure 책임으로 판단한다.
- 이후 P12-K 최종 sweep은 이 보정된 atoms 구조를 기준으로 한다.

수정 후보:

- `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h`
- `src/atoms/infrastructure/*`
- `src/viewer/infrastructure/*`
- `src/measurement/application/*`
- `src/measurement/infrastructure/*`
- `src/ui/build/*`
- `src/ui/edit/*`
- `src/ui/data/*`
- `src/ui/measurement/*`
- `src/file/application/*`
- `src/data/application/*`
- `CMakeLists.txt`

작업:

1. atom/bond/unit-cell VTK renderer session ownership을 `src/atoms/infrastructure`와 `src/viewer/infrastructure`로 이동한다.
2. batch update, renderer invalidation, actor add/remove side effect를 target infrastructure adapter로 제한한다.
3. measurement picking/list/overlay state를 `src/measurement/application`으로 이동하고 VTK overlay rendering은 `src/measurement/infrastructure`가 소유한다.
4. `Render*Window` wrapper를 `src/ui/build`, `src/ui/edit`, `src/ui/data`, `src/ui/measurement`, 필요 시 `src/ui/app_shell/window_render_orchestrator.*`로 이동한다.
5. file parsed data apply path는 file application과 atoms domain/infrastructure port 조합으로 연결한다.
6. `src/atoms/atoms_template.*` include를 모두 제거한다.
7. CMake에서 `webassembly/src/atoms/atoms_template.cpp`, `webassembly/src/atoms/atoms_template.h`를 제거한다.
8. root facade file을 삭제한다.

완료 기준:

```powershell
Test-Path src/atoms/atoms_template.cpp
Test-Path src/atoms/atoms_template.h
rg -n "atoms/atoms_template|AtomsTemplate::Instance|class AtomsTemplate" src CMakeLists.txt
rg -n "#include <vtk|vtkSmartPointer|vtkActor|vtkTransform|VtkViewer::Instance" src/atoms/domain
```

`Test-Path`는 모두 `False`여야 한다. `rg`는 허용된 target infrastructure 또는 문서 외에는 no match여야 한다.

### 8.10 P12-J: Charge Density/Data UI 해체

목표: `src/atoms/ui/charge_density_ui.*`와 `src/atoms/ui` directory를 제거한다.

수정 후보:

- `src/atoms/ui/charge_density_ui.cpp`, `src/atoms/ui/charge_density_ui.h`
- `src/data/domain/*`
- `src/data/application/*`
- `src/data/infrastructure/*`
- `src/ui/data/*`
- `src/file/application/*`
- `src/mesh/application/*`
- `CMakeLists.txt`

책임 분류:

| 책임                               | 목표 위치                                                                                            |
| ---------------------------------- | ---------------------------------------------------------------------------------------------------- |
| render-only ImGui panels           | `src/ui/data/charge_density_window.*`, `slice_viewer_window.*`, `magnetization_arrow_window.*` |
| grid DTO                           | `src/data/domain/grid_data_entry.*` 또는 existing domain DTO                                       |
| coordinate convention conversion   | `src/data/application/grid_coordinate_converter.*`                                                 |
| charge density renderer ownership  | `src/data/infrastructure`                                                                          |
| MeshManager/ModelTree coordination | `src/data/application` + `src/mesh/application` port                                             |
| OpenGL/GLFW texture preview cache  | `src/ui/data` 또는 `src/data/infrastructure` adapter                                             |
| Emscripten PNG download bridge     | `src/data/infrastructure/slice_png_export_bridge.*` 또는 `src/file/infrastructure`               |

작업:

1. `ChargeDensityUI::GridDataEntry` 사용자를 모두 찾는다.
2. `data::domain` DTO와 coordinate converter를 만든 뒤 File/CHGCAR/Data callers를 교체한다.
3. UI rendering methods와 state mutation/application action을 분리한다.
4. renderer/session ownership은 data infrastructure로 옮기고 UI는 application service/DTO만 호출한다.
5. PNG download `EM_JS`는 data/file infrastructure bridge로 이동한다.
6. `AtomsTemplate::chargeDensityUI()` 경로를 제거한다.
7. CMake에서 `webassembly/src/atoms/ui/charge_density_ui.cpp`를 제거하고 새 target files를 추가한다.
8. `src/atoms/ui` directory를 삭제한다.

완료 기준:

```powershell
Test-Path src/atoms/ui
rg -n "atoms/ui|ChargeDensityUI::GridDataEntry|chargeDensityUI\\(" src CMakeLists.txt
rg -n "EM_JS|HEAPU8|download_slice_png" src/ui src/data src/file
rg -n "infrastructure/legacy_|/infrastructure/" src/ui
```

`src/atoms/ui`는 `False`여야 한다. `EM_JS`/`HEAPU8`는 infrastructure bridge에서만 허용한다. 이 패키지 뒤에는 Charge Density, 2D Slice, Magnetization Arrow 수동 테스트 체크리스트를 제시하고 필요 시 멈춘다.

### 8.11 P12-K: CMake/source list final sweep

목표: source tree와 CMake가 최종 구조만 가리키게 한다.

작업:

- `CMakeLists.txt`의 old root path를 모두 제거한다.
- 새 target source/header를 기능별 주석 아래에 추가한다.
- 삭제된 파일 path가 CMake에 남지 않게 한다.
- CMake entry가 실제 active source 파일과 1:1 대응하는지 확인한다.
- `src/main.cpp`, `src/bind_function.cpp` 외 root active source가 남지 않았는지 확인한다.
- `src/atoms/ui`, `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`, `src/utilities/domain`, `src/utilities/infrastructure`, `src/viewer/domain`, `src/ui/common`, `src/icon`, `src/ui/mesh`, `src/atoms/application`이 재생성되지 않았는지 확인한다.

필수 scan:

```powershell
rg -n "webassembly/src/(app|file_loader|vtk_viewer|model_tree|mesh|mesh_manager|mesh_detail|mesh_group|mesh_group_detail|font_manager|test_window|lcrs_tree|atoms/atoms_template|atoms/ui)" CMakeLists.txt
rg -n "webassembly/src/(build/infrastructure|edit/infrastructure|windows/infrastructure|utilities/domain|utilities/infrastructure|viewer/domain|ui/common|icon)" CMakeLists.txt
Get-ChildItem src -File | Where-Object { $_.Extension -in '.h','.hpp','.cpp','.cxx' } | Sort-Object Name
```

완료 기준:

- 첫 두 `rg`는 no match다.
- root active source 목록은 `main.cpp`, `bind_function.cpp`만 남는다.
- CMake source list와 실제 파일 존재 여부가 일치한다.

#### P12-K scan 보정 메모

2026-09-15 P12-K 실행 시 기존 첫 번째 CMake scan의 `mesh` token이 target path인
`webassembly/src/mesh/application/*`, `webassembly/src/mesh/domain/*`,
`webassembly/src/mesh/infrastructure/*`까지 match하는 것이 확인됐다. 해당 scan은 root old file
entry 확인 목적이므로, P12-K 판정에는 기존 scan 결과와 함께 아래 exact old-root file scan을 사용한다.

```powershell
rg -n "webassembly/src/(app|file_loader|vtk_viewer|model_tree|mesh|mesh_manager|mesh_detail|mesh_group|mesh_group_detail|font_manager|test_window|lcrs_tree)\\.(cpp|h|hpp|cxx)|webassembly/src/atoms/atoms_template\\.(cpp|h|hpp|cxx)|webassembly/src/atoms/ui/" CMakeLists.txt
rg -n "webassembly/src/(build/infrastructure|edit/infrastructure|windows/infrastructure|utilities/domain|utilities/infrastructure|viewer/domain|ui/common|icon)(/|\\.(cpp|h|hpp|cxx))" CMakeLists.txt
```

첫 scan에서 target `mesh/application`, `mesh/domain`, `mesh/infrastructure`만 match하는 경우는
old root path 잔류가 아니라 regex 과포괄으로 기록하고, exact old-root file scan no match를 완료 기준으로 삼는다.

#### P12-J 이후 P12-K 보정 메모

2026-09-15 P12-J 실행 결과 `src/atoms/ui`와 `ChargeDensityUI::GridDataEntry` 경로는 제거됐지만,
`rg -n "infrastructure/legacy_|/infrastructure/" src/ui` scan에는 기존 Build/Edit/ModelTree 경로와
새 `src/ui/data/charge_density_window.*`의 renderer/session 직접 include가 남는다.

따라서 P12-K는 기존 CMake/source list final sweep에 더해 다음 항목을 함께 확인한다.

- `src/ui/data/charge_density_window.*`가 직접 보유한 data/atoms/mesh infrastructure include를 data application/service 또는 명시적 bridge 쪽으로 더 줄일 수 있는지 확인한다.
- 기존 `src/ui/build`, `src/ui/edit`, `src/ui/viewer`, `src/ui/windows`의 direct infrastructure include 잔여를 final sweep 대상에 포함한다.
- host/build 계약을 깨지 않고 위 경계를 제거할 수 없으면 P12-K 또는 P12-L에서 Phase 12 blocker로 기록한다.
- P12-K 검증에는 기존 scan에 더해 `rg -n "infrastructure/legacy_|/infrastructure/" src/ui` 결과를 필수 판단 자료로 유지한다.

### 8.12 P12-L: 최종 검증

목표: Phase 12 no-handoff 종료 조건을 전체 scan, build, artifact contract scan으로 확인한다.

반복 scan:

아래 명령을 `docs/refactoring/phase12/logs/after_p12_l_final/`에 저장한다.

```powershell
git status --short --untracked-files=all
Get-ChildItem src -File | Where-Object { $_.Extension -in '.h','.hpp','.cpp','.cxx' } | Sort-Object Name
Test-Path src/atoms/atoms_template.cpp
Test-Path src/atoms/atoms_template.h
Test-Path src/atoms/ui
Test-Path src/build/infrastructure
Test-Path src/edit/infrastructure
Test-Path src/windows/infrastructure
Test-Path src/utilities/domain
Test-Path src/utilities/infrastructure
Test-Path src/viewer/domain
Test-Path src/ui/common
Test-Path src/icon
rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src
rg -n "#include <imgui|ImGui::|DockBuilder|ImGuiID|ImGuiDock" src/build/application src/build/domain src/edit/application src/edit/domain src/windows/application src/windows/domain src/data/application src/data/domain src/measurement/application src/measurement/domain src/viewer/application src/viewer/domain src/atoms/domain
rg -n "infrastructure/legacy_|/infrastructure/" src/ui
rg -n "EM_ASM|EM_JS|emscripten" src
rg -n "createViewer|callMain|_onBrowserResize|EMSCRIPTEN_KEEPALIVE|g_window|FS|WORKERFS|HEAPU8|window\\.VtkModule|initIdbfs" src app CMakeLists.txt
rg -n "handleStructureFile|loadArrayBuffer|writeChunk|closeFile|processFileInBackground|showProgressPopup|setProgressPopupText|Open Structure File" src app CMakeLists.txt
rg -n "exportFile|window\\.vscodeApi|Blob|/api/integrate-xsf|postMessage|parent|opener" src app CMakeLists.txt
rg -n "webassembly/src/(app|file_loader|vtk_viewer|model_tree|mesh|mesh_manager|mesh_detail|mesh_group|mesh_group_detail|font_manager|test_window|lcrs_tree|atoms/atoms_template|atoms/ui|build/infrastructure|edit/infrastructure|windows/infrastructure|utilities/domain|utilities/infrastructure|viewer/domain|ui/common|icon)" CMakeLists.txt
git diff --check
```

Build:

가능한 경우 web/vscode WASM build를 모두 수행하고 로그를 저장한다. vscode build는 repository의 기존 vscode build command/script를 확인한 뒤 같은 방식으로 수행한다.

```powershell
cmd /c "..\emsdk\emsdk_env.bat && npm.cmd run build-wasm:release"
```

Artifact contract scan:

빌드가 성공하면 generated JS/artifact에서 아래 문자열을 확인한다.

- web: `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`
- vscode: `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`
- import/export: `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground`, `exportFile`, `Blob`
- integrate: `/api/integrate-xsf`, `postMessage`, `parent`, `opener`

완료 기준:

- 5장의 최종 폴더/파일 구조 기준을 모두 만족한다.
- web/vscode build와 artifact contract scan이 PASS 또는 미수행 사유가 명확히 기록됐다.
- `docs/refactoring/phase12/inventories/final_source_tree_after_phase12.md`와 `final_contract_scan_after_phase12.md`가 작성됐다.
- 결과서가 final automatic validation 상태로 갱신됐다.

## 9. 수동 테스트 게이트

자동 검증 후에는 다음 수동 테스트를 수행하고 결과를 `docs/refactoring/phase12/results/phase12_code_modification_result.md`에 기록한다.

- About dialog가 Phase 12 상태를 표시한다.
- web build에서 `createViewer(config)`, `window.VtkModule`, `initIdbfs`, Large font preset, `Open Structure File` 표시가 유지된다.
- vscode build에서 `callMain`, `_onBrowserResize`, Small font preset, `Open Structure File` 숨김이 유지된다.
- Browser/MemFS direct import와 chunk import가 모두 동작한다.
- XSF, XSF Grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF import routing이 기존과 동등하다.
- export가 VSCode `exportFile` 또는 browser Blob fallback으로 동작한다.
- `/api/integrate-xsf`와 parent/opener `postMessage` bridge가 동작한다.
- Mesh tree/model tree, mesh detail, group detail, volume controls가 동작한다.
- Charge Density, 2D Slice, Magnetization Arrow UI가 동작한다.
- Build/Edit atom, bond, cell workflow가 renderer와 동기화된다.
- Measurement picking, overlay, list visibility/delete가 동작한다.
- BZ mode 진입/복귀 시 Unit Cell visibility가 진입 전 상태로 복원된다.

## 10. Blocker 처리 기준

Phase 12는 no-handoff이므로 Phase 13 인계를 만들지 않는다.

다음 상황이면 작업을 멈추고 Phase 12 blocker로 기록한다.

- Host 계약을 유지한 채 root/non-target file 제거가 불가능한 구체 원인이 확인됐다.
- web 또는 vscode build 계약 중 하나가 깨졌고 원인을 현 단계에서 해결할 수 없다.
- `src/main.cpp`, `src/bind_function.cpp` 외 root active source를 제거하면 public embind/host API가 깨지는 사실이 확인됐다.
- user-looking dirty change와 충돌하여 의도 판단 없이는 진행할 수 없다.

Blocker 기록에는 다음을 포함한다.

- blocker ID.
- 재현 명령과 로그 경로.
- 깨지는 계약.
- 관련 파일과 책임.
- 계획 보정으로 해결할 수 없는 이유.
- Phase 12 안에서 재개하기 위한 최소 해소 조건.

## 11. 최종 산출물

Phase 12 완료 시 다음 산출물이 있어야 한다.

- `docs/refactoring/phase12/results/phase12_code_modification_result.md`
- `docs/refactoring/phase12/inventories/final_source_tree_after_phase12.md`
- `docs/refactoring/phase12/inventories/final_contract_scan_after_phase12.md`
- `docs/refactoring/phase12/logs/after_p12_l_final/`
- web/vscode build logs 또는 미수행 사유.
- manual smoke checklist 결과.
- 패키지별 남은 작업계획 보정 판단 기록.
- About dialog final status update.
