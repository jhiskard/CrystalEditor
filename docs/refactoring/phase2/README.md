# Phase 2 Refactoring Workspace

Phase 2 introduces the architecture skeleton for later feature-based
refactoring. The intent is additive: create target directories, define small
application/domain ports, and add legacy adapters without changing the current
runtime wiring.

## Scope Guard

- Existing root source files are not moved in this phase.
- Existing `App`, `FileLoader`, `AtomsTemplate`, and `VtkViewer` execution paths
  remain wired as before.
- `CMakeLists_0.0.4.txt` is a preserved reference and is not modified.
- `bind_function.cpp` embind names are not changed.
- New application/domain headers avoid ImGui, Emscripten, browser, VSCode, and
  concrete singleton includes.

## Baseline References

- Plan: `docs/refactoring/phase2_detailed_work_plan.md`
- Integrated plan: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`
- Phase 1 result: `docs/refactoring/phase1_detailed_work_result.md`

## Outputs

- Inventories: `docs/refactoring/phase2/inventories/`
- Logs: `docs/refactoring/phase2/logs/`
- Manual checklist: `docs/refactoring/phase2/smoke_tests/manual_checklist_phase2.md`
- Result report: `docs/refactoring/phase2_detailed_work_result.md`
