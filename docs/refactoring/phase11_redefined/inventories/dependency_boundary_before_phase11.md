# Phase 11 Redefined Dependency Boundary Baseline

Date: 2026-09-03
Baseline: Phase 10-1 completed state.

## Direct Phase 11 Targets

- `P11-DEP-FILE-01`: `src/file/application/file_actions.cpp` directly calls `FileLoader::Instance()`.
- `P11-DEP-FILE-02`: `src/file/application/structure_export_coordinator.cpp` directly calls `AtomsTemplate::Instance()`.
- `P11-DEP-WIN-01`: `src/windows/application/focus_service.cpp` and `layout_preset_service.*` contain ImGui/DockBuilder concrete usage.
- `P11-DEP-UI-01`: `src/ui/build/*` and `src/ui/edit/*` directly include legacy feature infrastructure gateways.
- `P11-DEP-VIEWER-01`: `src/ui/viewer/toolbar.cpp` directly includes `atoms_template.h` and calls `AtomsTemplate::Instance()` for boundary atoms.

## Deferred/Guarded Targets

- `P11-DEP-ATOM-01`: `src/atoms/domain` and `src/atoms/atoms_template.*` still carry legacy VTK/viewer side effects. This is too broad for P11-1 and must be handled by P11-6 or Phase 12/13.
- Contract-bearing singleton use in `src/app.*`, `src/file_loader.*`, and `src/vtk_viewer.*` is not deleted in P11-1. These files remain guarded until replacement delegates pass contract scans.

## Boundary Rules

- UI may include application facade headers and domain DTO headers.
- UI must not directly include `src/<feature>/infrastructure/legacy_*` gateways after P11-1.
- Windows application must not expose or call ImGui/DockBuilder concrete APIs after P11-1.
- File application must not directly call `FileLoader::Instance()` or `AtomsTemplate::Instance()` after P11-1.
- Viewer toolbar must not directly include `atoms_template.h` or call `AtomsTemplate::Instance()` after P11-1.

## Repeated Scan Patterns

```powershell
rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src
rg -n "#include <imgui|ImGui::|DockBuilder|ImGuiID|ImGuiDock" src -g "*/application/*" -g "*/domain/*" -g "windows/application/*"
rg -n "infrastructure/legacy_|/infrastructure/" src/ui
rg -n "AtomsTemplate::Instance|#include .*atoms_template" src/ui/viewer
```
