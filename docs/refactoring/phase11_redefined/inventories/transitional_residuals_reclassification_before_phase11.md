# Phase 11 Redefined Transitional Residual Reclassification

Date: 2026-09-03
Baseline: Phase 10-1 completed state.

`docs/refactoring/transitional_residuals_tracking.md` is historical reference only for this run. Its previous Phase 11 statuses are not accepted as completion evidence.

## Reclassification

| Historical ID/group | Redefined Phase 11 classification | Reason |
| --- | --- | --- |
| `P11-BLOCKER-FILE-XSF-01` | Revalidation target | Discovered after the cancelled previous Phase 11 run. It is not treated as an open blocker in the Phase 10-1 baseline, but File import host contract and general import smoke must protect this path. |
| `P11-BLOCKER-BZ-01` | Already reflected/protected baseline behavior | Current baseline contains the `BrillouinZoneController::ExitSceneMode()` Unit Cell visibility restoration behavior. P11-4 must preserve it and manual BZ regression smoke must cover it. |
| `P1-BASE-01` | Baseline exclusion | Existing baseline behavior, not a direct Phase 11 refactoring blocker. |
| `P1-TOOL-01` | External dependency/manual verification warning | VSCode/Node toolchain warning, not a source cleanup blocker. |
| Historical `P1`-`P9`, `CARRY-*` closed/replaced states | Historical reference only | Current source scans decide whether a new `P11-DEP-*`, Phase 12, or Phase 13 item is required. |
| `P4-WIN-01` style Windows ImGui residuals | `P11-DEP-WIN-01` direct target | Current source still shows ImGui/DockBuilder usage in `src/windows/application`. |
| `P5-FILE-01`/`P5-FILE-10` style File residuals | `P11-DEP-FILE-01`, `P11-DEP-FILE-02` direct target | Current source still shows File application singleton access. |
| `P6-BE-*` style Build/Edit residuals | `P11-DEP-UI-01` direct target, P11-5 handoff for infrastructure directory teardown | Current UI source still includes legacy Build/Edit infrastructure gateway headers. |
| `P9-UTIL-*` Utilities path residuals | P11-4 direct target | Current source still has BZ files under `src/utilities/domain` and `src/utilities/infrastructure`, which are outside the redefined target tree. |

## Blocking Rule

If a change required to close a residual would alter public host/API contracts listed in `host_contract_before_phase11.md`, that change is excluded from Phase 11 direct edits unless it can be implemented through an adapter preserving the public contract.
