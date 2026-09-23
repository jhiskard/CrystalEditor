# Phase 11 Redefined Stage 3 Result - P11-6

Date: 2026-09-10

Status: automatic and manual validation completed. Phase 12 no-handoff planning baseline captured.

## Scope

P11-6 was limited to the corrected Stage 3 scope in
`docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md`.

The work intentionally did not attempt to delete or broadly move
`src/atoms/atoms_template.*` or `src/atoms/ui/charge_density_ui.*`. Those files
remain active contract-bearing facade/residual files and were classified with
concrete Phase 12 no-handoff work IDs.

## Source Changes

### UI Color Helper

- Moved the UI-only color conversion helper:
  - from `src/atoms/ui/ui_color_utils.h`
  - to `src/ui/widgets/ui_color_utils.h`
- Changed the helper namespace from `atoms::ui` to `ui::widgets`.
- Updated callers:
  - `src/ui/build/periodic_table_ui.cpp`
  - `src/ui/edit/atom_editor_ui.cpp`
- Updated domain comments that pointed at the old helper path:
  - `src/atoms/domain/color.h`
  - `src/atoms/domain/element_database.h`
- Updated `CMakeLists.txt` from
  `webassembly/src/atoms/ui/ui_color_utils.h` to
  `webassembly/src/ui/widgets/ui_color_utils.h`.

### About Dialog

- Updated `src/ui/dialogs/about_dialog.cpp` to show:
  - Phase: `Phase 11 Redefined Stage 3`
  - Title: `Final Structure Cleanup P11-6`
  - Status: `manual test pending`
  - Updated: `2026-09-10`
  - Summary: `Atoms facade responsibility split started`

## Documentation Changes

- Updated `docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md`
  with the P11-6 execution handoff IDs now absorbed by Phase 12 no-handoff:
  - `P12-ATOMS-DOMAIN-PORT-01`
  - `P12-ATOMS-STRUCTURE-REGISTRY-01`
  - `P12-ATOMS-RENDERER-SESSION-01`
  - `P12-DATA-CHARGE-UI-01`
  - `P12-DATA-GRID-DTO-01`
  - `P12-MEAS-ATOMS-FACADE-01`
  - `P12-UI-ATOMS-WINDOW-01`
  - `P12-DATA-CHARGE-UI-02`
- Added responsibility matrix:
  - `docs/refactoring/phase11_redefined/inventories/atoms_facade_responsibility_matrix_after_p11_6.md`

## Validation Logs

Logs were written under `docs/refactoring/phase11_redefined/logs/`.

- `cmake_source_entries_after_p11_6.log`
  - PASS: all CMake `add_executable` `webassembly/src` entries map to existing
    active `src` files.
  - PASS: CMake now references `webassembly/src/ui/widgets/ui_color_utils.h`.
- `include_path_scan_after_p11_6.log`
  - PASS: old `atoms/ui/ui_color_utils.h` include path no longer appears.
  - PASS: old `src/build/infrastructure`, `src/edit/infrastructure`, and
    `src/windows/infrastructure` paths were not reintroduced.
  - Expected residual infrastructure references remain in allowed
    feature/infrastructure paths.
- `dependency_boundary_scan_after_p11_6.log`
  - PASS: application/domain ImGui boundary scan completed.
  - Expected residual singleton/facade references remain in root legacy,
    infrastructure adapters, and P11-6/Phase 12 facade-split targets.
  - PASS: `src/ui` does not include direct `infrastructure/legacy_` or
    `/infrastructure/` paths in the required UI scan.
- `host_contract_scan_after_p11_6.log`
  - PASS: source/app/CMake contract markers remain visible for Emscripten,
    web/vscode bootstrap, file import/export bridge, and `/api/integrate-xsf`.
- `artifact_host_contract_scan_after_p11_6.log`
  - PASS: generated web/vscode JS artifacts and app shell still contain expected
    runtime bridge markers, including `createViewer`, `callMain`, `_onBrowserResize`,
    `FS`, `WORKERFS`, `HEAPU8`, `initIdbfs`, `_malloc`, `_free`, `postMessage`,
    `Blob`, and `/api/integrate-xsf`.
- `git_diff_check_after_p11_6.log`
  - PASS: `LASTEXITCODE=0`.
  - Note: Git reported LF-to-CRLF normalization warnings for dirty files; no
    whitespace error was reported.
- `wasm_build_web_after_p11_6.log`
  - PASS: `BUILD_TARGET=web`, `SRC_DIR=src`, Docker WASM build completed.
  - Output refreshed in `build-wasm-output/web`.
- `wasm_build_vscode_after_p11_6.log`
  - PASS: `BUILD_TARGET=vscode`, `SRC_DIR=src`, Docker WASM build completed.
  - Output refreshed in `build-wasm-output/vscode`.

## Remaining Risks / Phase 12 No-Handoff Targets

- `src/atoms/atoms_template.*` remains as the active facade for structure
  registry, file apply, renderer session ownership, charge density bridge,
  measurement workflow, and feature window wrappers.
- `src/atoms/domain/*manager.*` still carries mixed domain/renderer coupling via
  VTK types, `AtomsTemplate*`, batch callbacks, or `VtkViewer::Instance()`. This
  is now tracked by `P12-ATOMS-DOMAIN-PORT-01`.
- `src/atoms/ui/charge_density_ui.*` remains because it combines ImGui rendering,
  Data renderer ownership, MeshManager/ModelTree coordination, OpenGL/GLFW
  texture cache, and Emscripten PNG download bridge. This is tracked by
  `P12-DATA-CHARGE-UI-01`, `P12-DATA-GRID-DTO-01`, and `P12-DATA-CHARGE-UI-02`.
- `ChargeDensityUI::GridDataEntry` remains the active DTO for FileLoader and
  CHGCAR application paths. Replacing it requires a coordinate convention
  converter and import/export contract regression tests.

## Manual Test Checklist

Manual validation was later reported with no notable issues before Phase 12
planning began. The checklist used for that validation was:

- Open About and confirm the Phase 11 Redefined Stage 3 / P11-6 text is shown.
- Open Build > Add Atoms and confirm periodic table element colors/text contrast
  still render correctly.
- Add an atom from the Periodic Table window and confirm it appears.
- Open Edit > Created Atoms and confirm color cells/text contrast still render
  correctly.
- Edit an atom, apply changes, and confirm atom/bond rendering updates.
- Open Edit > Bonds Management and Cell Information and confirm existing edit
  workflows still respond.
- Import a supported structure file through the browser/web bridge path.
- Export a structure file and confirm browser download or VS Code postMessage
  export still works in the appropriate host.
- If test data is available, load CHGCAR/XSF grid data and confirm Charge Density,
  2D Slice, and Magnetization Arrow windows still open and update visibility.
- Confirm VS Code target still hides File > Open Structure File and resize remains
  responsive through `_onBrowserResize`.
- Exercise `/api/integrate-xsf` from the web host if that bridge is available in
  the manual environment.
- Recheck BZ mode entry/exit and Crystal Mode return, including Unit Cell
  visibility restoration.

Manual validation confirmed no notable regressions.
