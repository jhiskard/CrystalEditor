# Phase 12 Residual Baseline Inventory

Date: 2026-09-10
Rechecked: 2026-09-14

Status: planning baseline captured after Phase 11 Stage 3 manual validation reported no issues.

## Source Of Truth

- Phase 11 final structure and host contract plan:
  `docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md`
- Phase 11 Stage 3 result:
  `docs/refactoring/phase11_redefined/results/stage3_p11_6_result.md`
- Phase 11 atoms facade responsibility matrix:
  `docs/refactoring/phase11_redefined/inventories/atoms_facade_responsibility_matrix_after_p11_6.md`
- Phase 12 planning scan logs:
  `docs/refactoring/phase12/logs/`
- Phase 12 code modification detailed plan:
  `docs/refactoring/phase12_code_modification_detailed_work_plan.md`

## Current Residual Summary

Phase 12 introduction is required. The following active source files remain outside the target directory structure:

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

The following active non-target directory remains:

- `src/atoms/ui`

The following previously targeted non-target directories are absent and must remain absent:

- `src/build/infrastructure`
- `src/edit/infrastructure`
- `src/windows/infrastructure`
- `src/utilities/domain`
- `src/utilities/infrastructure`
- `src/viewer/domain`
- `src/ui/common`
- `src/icon`

`src/main.cpp` and `src/bind_function.cpp` are active root files but are treated as Host contract exceptions, not residual teardown targets. Their public bootstrap and embind names must remain stable.

## Baseline Log Index

- `baseline_root_src_files.log`: root active source files remaining after P11-6.
- `baseline_non_target_paths.log`: old and current non-target directory existence.
- `baseline_cmake_root_source_refs.log`: CMake references to root legacy files.
- `baseline_cmake_non_target_path_refs.log`: CMake references to non-target directories.
- `baseline_singleton_scan.log`: `FileLoader::Instance`, `AtomsTemplate::Instance`, `VtkViewer::Instance`, `App::Instance` usage.
- `baseline_imgui_boundary_scan.log`: application/domain ImGui boundary scan. Current log is empty.
- `baseline_ui_legacy_infra_scan.log`: direct UI to infrastructure legacy include scan. Current log is empty.
- `baseline_emscripten_scan.log`: Emscripten usage points requiring host contract protection.
- `baseline_host_contract_scan.log`: web/vscode/bootstrap/runtime contract markers.
- `baseline_import_bridge_scan.log`: import bridge public API markers.
- `baseline_export_bridge_scan.log`: export and `/api/integrate-xsf` bridge markers.
- `baseline_git_diff_check.log`: whitespace check baseline. Rechecked on 2026-09-14 with PASS and no output.
- `baseline_git_status.log`: worktree status baseline. Rechecked on 2026-09-14 with no tracked or untracked non-ignored changes reported.
