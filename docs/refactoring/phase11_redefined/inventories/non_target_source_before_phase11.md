# Phase 11 Redefined Non-Target Source Inventory

Date: 2026-09-03
Baseline: Phase 10-1 completed state. Existing Phase 11 plan/result files are historical reference only.

## Worktree State

- `git status --porcelain=v1 -uall` before Phase 11 source edits: no output.
- No user dirty files were present when this inventory was created.
- If user-looking dirty changes appear during Phase 11, they must not be reverted without explicit user approval.

## Preserved Reference Snapshots

The following directories are historical snapshots and are excluded from active cleanup:

- `src_260617_0.0.3`
- `src_260706_0.0.4`
- `src_260803_0.0.4_doxygen`

## Root Source Files Outside Target Structure

These active `src/` root files are outside the target directory structure and must be moved, deleted, or explicitly handed to Phase 12/13. Host contract exceptions are noted separately.

- Host contract exceptions: `src/main.cpp`, `src/bind_function.cpp`
- Contract-bearing legacy facades to shrink later: `src/app.*`, `src/file_loader.*`, `src/vtk_viewer.*`
- Large legacy/root cleanup candidates: `src/model_tree.*`, `src/mesh*.h/cpp`, `src/mesh_manager.*`, `src/mesh_detail.*`, `src/mesh_group_detail.*`, `src/font_manager.*`, `src/lcrs_tree.*`, `src/test_window.*`
- P11-3 direct move candidates: `src/custom_ui.*`, `src/image.*`, `src/texture.*`, `src/mouse_interactor_style.*`, `src/unv_reader.*`
- P11-2 direct delete candidates: `src/atoms_template_periodic_table.cpp`, `src/atoms_template_bravais_lattice.cpp`
- Non-code/runtime files in `src/`: `src/batchOnly.md`, `src/imgui.ini`

## Non-Target Active Directories

- `src/atoms/ui`: contains active Data/Edit/Build UI remnants. `atoms_template_main_window_ui.*` is P11-2 delete scope. `charge_density_ui.*` and `ui_color_utils.h` remain Phase 12/13 candidates unless safely movable later.
- `src/build/infrastructure`: active legacy Build gateway. P11-1 removes UI direct dependency; P11-5 handles directory teardown.
- `src/edit/infrastructure`: active legacy Edit gateway. P11-1 removes UI direct dependency; P11-5 handles directory teardown.
- `src/windows/infrastructure`: active legacy App window controller. P11-5 handles directory teardown.
- `src/utilities/domain`: active BZ files currently under non-target path. P11-4 moves BZ-owned files to `src/utilities/brillouin_zone`.
- `src/utilities/infrastructure`: active BZ/legacy gateway files currently under non-target path. P11-4 moves these to allowed Utilities/BZ responsibility locations or records Phase 12 handoff.
- `src/viewer/domain`: active DTO path not present in final target structure. P11-3 moves viewer command/state to `src/viewer/application` and shared DTOs to `src/common`.
- `src/ui/common`: active UI metric helper path not present in final target structure. P11-3 moves it to `src/ui/widgets`.
- `src/icon`: generated icon constants path. P11-3 moves it to `src/ui/icons`.

## Immediate P11-2 Delete Evidence

Before deletion, active source/CMake scan only found the following candidates inside themselves:

- `src/atoms_template_periodic_table.cpp`: defines `AtomsTemplate::renderPeriodicTable`; no active caller in `src/` or CMake source list.
- `src/atoms_template_bravais_lattice.cpp`: defines `AtomsTemplate::renderCrystalTemplate`; no active caller in `src/` or CMake source list.
- `src/atoms/ui/atoms_template_main_window_ui.*`: `AtomsTemplateMainWindowUI` references are self-contained.
- `src/atoms/infrastructure/rho_file_parser.h`: `RhoFileParser`, `RhoParseResult`, and `rho_file_parser` references are self-contained.
- `src/atoms/infrastructure/slice_renderer.h`: `SliceRenderer` and `slice_renderer` references are self-contained.

The same or similarly named files under `src_260*` are snapshots and must not be deleted.
