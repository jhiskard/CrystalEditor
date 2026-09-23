# Phase 11 Redefined P11-6 Atoms Facade Responsibility Matrix

Date: 2026-09-10

Scope: P11-6 classifies `src/atoms/atoms_template.*` and `src/atoms/ui/charge_density_ui.*`, performs only low-risk first separation, and assigns concrete Phase 12 no-handoff work IDs for the remaining facade responsibilities.

## Source Evidence

- `src/atoms/atoms_template.cpp`: 5375 lines.
- `src/atoms/atoms_template.h`: 1346 lines.
- `src/atoms/ui/charge_density_ui.cpp`: 3837 lines.
- `src/atoms/ui/charge_density_ui.h`: 806 lines.
- P11-6 code movement completed for the UI-only color helper:
  - moved from `src/atoms/ui/ui_color_utils.h`
  - moved to `src/ui/widgets/ui_color_utils.h`
  - callers now use `ui::widgets::ToImVec4()` and `ui::widgets::GetContrastTextColor()`

## Responsibility Matrix

| Responsibility | Current Owner | P11-6 Finding | P11-6 Action | Phase 12 package/ID |
| --- | --- | --- | --- | --- |
| Atom state and instancing input | `src/atoms/domain/atom_manager.*` plus `AtomsTemplate` | Domain state already exists, but `AtomGroupInfo` stores VTK smart pointers and `applyAtomChanges()` still requires `AtomsTemplate*` for batch/renderer/bond side effects. | No broad movement. Classified as mixed domain/renderer boundary. | `P12-ATOMS-DOMAIN-PORT-01` |
| Bond state and bond renderer updates | `src/atoms/domain/bond_manager.*`, `src/atoms/infrastructure/bond_renderer.*`, `AtomsTemplate` | `bond_manager` still includes `atoms_template.h`, calls renderer/batch APIs, and uses `VtkViewer::Instance()` for render invalidation. | No broad movement. Requires port/interface before code relocation. | `P12-ATOMS-DOMAIN-PORT-01`, `P12-ATOMS-RENDERER-SESSION-01` |
| Cell state and unit cell actor linkage | `src/atoms/domain/cell_manager.*`, `AtomsTemplate`, `VTKRenderer` | `cell_manager` owns global cell state but also exposes legacy `vtkActor` edge actors and applies changes through `AtomsTemplate*`. | No broad movement. Requires separating pure cell matrix service from unit-cell renderer adapter. | `P12-ATOMS-DOMAIN-PORT-01`, `P12-ATOMS-STRUCTURE-REGISTRY-01` |
| Surrounding atoms workflow | `src/atoms/domain/surrounding_atom_manager.*`, `AtomsTemplate` | Algorithm uses domain containers but directly drives `AtomsTemplate`, batch updates, atom creation, bond creation, and visibility state. | No broad movement. Requires application workflow port. | `P12-ATOMS-DOMAIN-PORT-01` |
| Structure registry and per-structure visibility | `src/atoms/atoms_template.*` | `m_Structures`, `m_UnitCells`, atom/bond visibility maps, structure removal, and refresh functions remain in the facade. | Classified as application/domain state to split from facade. | `P12-ATOMS-STRUCTURE-REGISTRY-01` |
| Atom/bond/unit-cell renderer session | `src/atoms/atoms_template.*`, `src/atoms/infrastructure/vtk_renderer.*`, `src/atoms/infrastructure/bond_renderer.*` | `AtomsTemplate` still brokers `initialize/update/clear` renderer calls and owns renderer instances. | Classified as infrastructure session adapter work. | `P12-ATOMS-RENDERER-SESSION-01` |
| File/structure apply | `src/atoms/atoms_template.*`, `src/atoms/infrastructure/file_io_manager.*`, `src/file_loader.*` | XSF/POSCAR/CIF/MOL/CHGCAR apply paths still update atom, cell, bond, structure registry, charge density, and MeshManager state together. | Deferred to avoid changing import/export host contracts. | Phase 12 legacy file decomposition |
| CHGCAR/grid Data bridge | `src/atoms/atoms_template.*`, `src/atoms/ui/charge_density_ui.*`, `src/data/infrastructure/*` | `ChargeDensityUI::GridDataEntry` remains the active DTO for FileLoader and CHGCAR application even though `data::domain::GridDataEntry` exists. Coordinate convention is still the atoms infrastructure enum. | DTO replacement deferred; coordinate converter requirement recorded. | `P12-DATA-GRID-DTO-01` |
| Charge Density UI/rendering | `src/atoms/ui/charge_density_ui.*` | File contains ImGui rendering, VTK renderer ownership, MeshManager coordination, OpenGL/GLFW texture cache, and Emscripten PNG bridge. | No path-only move. Classified into split targets. | `P12-DATA-CHARGE-UI-01`, `P12-DATA-CHARGE-UI-02` |
| Measurement workflow/state | `src/atoms/atoms_template.*`, `src/measurement/*` | Measurement services exist, but picking workflow, style state, list state, and overlay sync still remain in `AtomsTemplate`. | Deferred with explicit handoff. | `P12-MEAS-ATOMS-FACADE-01` |
| Feature window wrappers | `src/atoms/atoms_template.*`, `src/ui/build`, `src/ui/edit`, `src/ui/data` | `Render*Window` wrappers still live on `AtomsTemplate` and call UI classes directly. | Deferred with explicit handoff. | `P12-UI-ATOMS-WINDOW-01` |
| Build/Edit concrete adapters | `src/atoms/infrastructure/legacy_atoms_template_build_gateway.*`, `src/atoms/infrastructure/legacy_atoms_template_edit_gateway.*` | P11-5 moved concrete adapters out of Build/Edit infrastructure. They still intentionally call `AtomsTemplate::Instance()` as default runtime gateway. | Preserved. Regression scan must prevent old infrastructure paths from returning. | No P11-6 handoff beyond facade split IDs |
| UI color conversion helper | `src/atoms/ui/ui_color_utils.h` before P11-6 | Header was UI-only and only used by Build/Edit UI. | Moved to `src/ui/widgets/ui_color_utils.h`; namespace changed to `ui::widgets`. | Completed in P11-6 |

## Completion Notes

- `src/atoms/ui` remains because `charge_density_ui.*` is too entangled for safe Stage 3 path-only movement.
- The atoms UI directory cleanup is not a separate later-phase item. It is absorbed by Phase 12 `P12-J` through `P12-DATA-CHARGE-UI-02`, whose completion criterion is removal of `src/atoms/ui`.
- `src/atoms/atoms_template.*` remains because it is still the active facade for structure import, Data/Measurement bridge, renderer session ownership, and UI window wrappers.
- `src/build/infrastructure`, `src/edit/infrastructure`, and `src/windows/infrastructure` remain absent after P11-6.
