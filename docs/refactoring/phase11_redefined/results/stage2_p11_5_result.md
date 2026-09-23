# Phase 11 Redefined Stage 2 Result - P11-5

Date: 2026-09-03

Status: automatic and manual validation completed. Phase 12 no-handoff planning baseline captured later.

## Scope

P11-5 was limited to the Build/Edit/Windows infrastructure teardown described by
`docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md` and
`docs/refactoring/phase11_redefined/prompts/p11_5_execution_prompt.md`.

The Stage 1 dirty worktree state was preserved. Historical Phase 11 documents and
reference snapshots were not modified.

## Source Changes

### Build Infrastructure

- Moved the legacy Build adapter responsibility from `src/build/infrastructure` to
  `src/atoms/infrastructure`.
- Added the Build application factory facade:
  - `src/build/application/build_gateway_factory.h`
  - `src/atoms/infrastructure/build_gateway_factory.cpp`
- Added the moved concrete adapter:
  - `src/atoms/infrastructure/legacy_atoms_template_build_gateway.h`
  - `src/atoms/infrastructure/legacy_atoms_template_build_gateway.cpp`
- Updated `src/build/application/build_actions.cpp` to use
  `DefaultBuildAtomsGateway()` / `MakeBuildAtomsGateway()` instead of including a
  concrete infrastructure adapter directly.
- Deleted the old Build infrastructure files:
  - `src/build/infrastructure/legacy_atoms_template_build_gateway.h`
  - `src/build/infrastructure/legacy_atoms_template_build_gateway.cpp`
- Removed empty directory `src/build/infrastructure`.

### Edit Infrastructure

- Moved the legacy Edit adapter responsibility from `src/edit/infrastructure` to
  `src/atoms/infrastructure`.
- Added the Edit application factory facade:
  - `src/edit/application/edit_gateway_factory.h`
  - `src/atoms/infrastructure/edit_gateway_factory.cpp`
- Added the moved concrete adapter:
  - `src/atoms/infrastructure/legacy_atoms_template_edit_gateway.h`
  - `src/atoms/infrastructure/legacy_atoms_template_edit_gateway.cpp`
- Updated `src/edit/application/edit_actions.cpp` to use
  `DefaultEditAtomsGateway()` / `MakeEditAtomsGateway()` instead of including a
  concrete infrastructure adapter directly.
- Deleted the old Edit infrastructure files:
  - `src/edit/infrastructure/legacy_atoms_template_edit_gateway.h`
  - `src/edit/infrastructure/legacy_atoms_template_edit_gateway.cpp`
- Removed empty directory `src/edit/infrastructure`.

### Windows Infrastructure

- Confirmed that the legacy Windows infrastructure controller had no runtime call
  path after Stage 1.
- Deleted unused legacy Windows abstractions:
  - `src/windows/infrastructure/legacy_app_window_controller.h`
  - `src/windows/infrastructure/legacy_app_window_controller.cpp`
  - `src/windows/application/window_controller.h`
  - `src/windows/application/progress_reporter.h`
- Removed empty directory `src/windows/infrastructure`.

### Shared Updates

- Updated `src/atoms/atoms_template.h` forward declarations and friend declarations
  to the new `atoms::infrastructure` adapter namespace without making private
  legacy APIs public.
- Updated `CMakeLists.txt` so the active source list matches the moved/deleted
  Build/Edit/Windows files.
- Updated `src/ui/dialogs/about_dialog.cpp` to show:
  - Phase: `Phase 11 Redefined Stage 2`
  - Title: `Final Structure Cleanup P11-5`
  - Status: `manual test pending`
  - Summary: `Build/Edit/Windows infrastructure teardown completed`

## Validation Logs

Logs were written under `docs/refactoring/phase11_redefined/logs/`.

- `cmake_source_entries_after_p11_5.log`
  - PASS: all `webassembly/src` entries listed by CMake exist.
  - Removed Build/Edit/Windows infrastructure entries no longer appear in the
    P11-5 CMake scan.
- `include_path_scan_after_p11_5.log`
  - PASS: Build/Edit application and UI paths no longer include concrete legacy
    Build/Edit infrastructure adapters.
  - Remaining `legacy_atoms_template_build_gateway` /
    `legacy_atoms_template_edit_gateway` references are in the new
    `src/atoms/infrastructure` adapter/factory files and CMake source list.
- `dependency_boundary_scan_after_p11_5.log`
  - PASS: `src/build/infrastructure`, `src/edit/infrastructure`, and
    `src/windows/infrastructure` do not exist.
  - PASS: no old Build/Edit/Windows infrastructure path references remain in
    `src` or `CMakeLists.txt`.
  - PASS: no `IWindowController`, `IProgressReporter`, or
    `LegacyAppWindowController` references remain.
  - PASS: no ImGui/DockBuilder references were found in the expanded
    application/domain boundary scan.
  - Expected residual singleton usages remain outside P11-5 scope and are left
    for later phases.
- `host_contract_scan_after_p11_5.log`
  - PASS: source/app/CMake contract markers remain visible for Emscripten,
    web/vscode bootstrap, file import/export bridge, and `/api/integrate-xsf`.
- `artifact_host_contract_scan_after_p11_5.log`
  - PASS: generated web/vscode JS artifacts and app shell still expose/contain
    expected runtime bridge markers including `createViewer`, `callMain`, `FS`,
    `WORKERFS`, `HEAPU8`, `initIdbfs`, `_malloc`, `_free`, `postMessage`, `Blob`,
    and `/api/integrate-xsf`.
- `git_diff_check_after_p11_5.log`
  - PASS: `LASTEXITCODE=0`.
  - Note: Git reported existing LF-to-CRLF normalization warnings for many dirty
    files; no whitespace error was reported.
- `wasm_build_web_after_p11_5.log`
  - PASS: `BUILD_TARGET=web`, `SRC_DIR=src`, Docker WASM build completed.
  - Output refreshed in `build-wasm-output/web`.
- `wasm_build_vscode_after_p11_5.log`
  - PASS: `BUILD_TARGET=vscode`, `SRC_DIR=src`, Docker WASM build completed.
  - Output refreshed in `build-wasm-output/vscode`.

## Remaining Risks / Phase 12 Context

- `AtomsTemplate::Instance()`, `VtkViewer::Instance()`, `FileLoader::Instance()`,
  and `App::Instance()` still exist in broader legacy/infrastructure paths. This
  is expected after P11-5 and remains part of the P11-6 / Phase 12 no-handoff facade and
  infrastructure separation work.
- The moved Build/Edit adapters still use `AtomsTemplate::Instance()` for the
  default runtime gateway. This is intentional for P11-5 and keeps legacy UI
  behavior stable while removing direct Build/Edit infrastructure ownership.
- No P11-5-specific Phase 12 handoff is required for
  `src/build/infrastructure`, `src/edit/infrastructure`, or
  `src/windows/infrastructure`; all three directories were removed.

## Manual Test Checklist

Manual validation was later reported with no notable issues before proceeding to
P11-6. The checklist used for that validation was:

- Open About and confirm the Phase 11 Redefined Stage 2 / P11-5 text is shown.
- Open Build > Add Atoms and confirm the Periodic Table window opens/focuses.
- Create a simple atom from the Periodic Table window and confirm it appears.
- Open Build > Crystal Templates and apply a Bravais lattice template.
- Open Edit > Created Atoms, edit an atom, apply changes, and confirm rendering
  updates.
- Open Edit > Bonds Management, create/clear bonds, and confirm rendering updates.
- Open Edit > Cell Information, edit/apply cell data, and confirm the structure
  remains usable.
- Confirm layout/focus actions still work after deleting the unused Windows
  legacy controller.
- Import a supported structure file through the browser/web bridge path.
- Export a structure file and confirm browser download or VS Code postMessage
  export still works in the appropriate host.
- Exercise `/api/integrate-xsf` from the web host if that bridge is available in
  the manual environment.

Manual validation confirmed no notable regressions.
