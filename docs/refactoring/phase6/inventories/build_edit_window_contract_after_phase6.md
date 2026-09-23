# Build/Edit window contract after Phase 6

작성일: 2026-08-21

## Window flag/focus 계약

| Window | Flag | FocusTarget | Phase 6 action |
| --- | --- | --- | --- |
| Periodic Table | `WindowState::periodicTable` | `FocusTarget::PeriodicTable` | `BuildActions::OpenAddAtoms()` |
| Crystal Templates | `WindowState::crystalTemplates` | `FocusTarget::CrystalTemplates` | `BuildActions::OpenBravaisLatticeTemplates()` |
| Created Atoms | `WindowState::createdAtoms` | `FocusTarget::CreatedAtoms` | `EditActions::OpenAtoms()` |
| Bonds Management | `WindowState::bondsManagement` | `FocusTarget::BondsManagement` | `EditActions::OpenBonds()` |
| Cell Information | `WindowState::cellInformation` | `FocusTarget::CellInformation` | `EditActions::OpenCell()` |

## Render 계약

| Window | App render 위치 | Feature path | Legacy wrapper |
| --- | --- | --- | --- |
| Periodic Table | `src/app.cpp:582` | `BuildActions -> BuildWindowController -> BuildAtomsGateway` | `AtomsTemplate::RenderPeriodicTableWindow()` |
| Crystal Templates | `src/app.cpp:585` | `BuildActions -> BuildWindowController -> BuildAtomsGateway` | `AtomsTemplate::RenderCrystalTemplatesWindow()` |
| Created Atoms | `src/app.cpp:592` | `EditActions -> EditWindowController -> EditAtomsGateway` | `AtomsTemplate::RenderCreatedAtomsWindow()` |
| Bonds Management | `src/app.cpp:595` | `EditActions -> EditWindowController -> EditAtomsGateway` | `AtomsTemplate::RenderBondsManagementWindow()` |
| Cell Information | `src/app.cpp:598` | `EditActions -> EditWindowController -> EditAtomsGateway` | `AtomsTemplate::RenderCellInformationWindow()` |

## Host/export 비변경 확인

- `main.cpp` bootstrap 순서는 변경하지 않았다.
- `CMakeLists.txt:328-346`의 web `createViewer`, vscode `callMain`, `_onBrowserResize`, runtime export 계약은 유지했다.
- `src/bind_function.cpp:9-26`의 embind public API 이름은 변경하지 않았다.
- `docs/refactoring/phase6/logs/export_host_bridge_strings_phase6.log`에 web/vscode artifact 문자열 확인 결과를 남겼다.

