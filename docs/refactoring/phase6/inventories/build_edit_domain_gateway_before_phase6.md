# Build/Edit domain/gateway 기준선 before Phase 6

작성일: 2026-08-21

## 현재 상태

Phase 6 착수 전에는 `src/build/*`, `src/edit/*`, `src/ui/build/*`, `src/ui/edit/*` 경계가 없다. Build/Edit UI는 `src/atoms/ui`에 있고 legacy scene/editor API는 `AtomsTemplate` public/private 함수에 집중되어 있다.

## 직접 호출 기준선

| 기능 | 직접 호출 위치 | legacy 대상 |
| --- | --- | --- |
| Build section request | `src/app.cpp:431`, `:436-437` | `AtomsTemplate::RequestBuilderSection()` |
| Edit section request | `src/app.cpp:416`, `:421`, `:426` | `AtomsTemplate::RequestEditorSection()` |
| Build window render | `src/app.cpp:582`, `:585` | `AtomsTemplate::RenderPeriodicTableWindow()`, `RenderCrystalTemplatesWindow()` |
| Edit window render | `src/app.cpp:591`, `:594`, `:597` | `AtomsTemplate::RenderCreatedAtomsWindow()`, `RenderBondsManagementWindow()`, `RenderCellInformationWindow()` |
| atom 생성 | `src/atoms/ui/periodic_table_ui.cpp:390`, `:408` | `AtomsTemplate::createAtomSphere()` |
| Bravais 적용 | `src/atoms/ui/bravais_lattice_ui.cpp:467`, `:503`, `:517` | `AtomsTemplate::setBravaisLattice()` |
| atom apply | `src/atoms/ui/atom_editor_ui.cpp:89`, `:817`, `:865` | `AtomsTemplate::applyAtomChanges()` |
| cell apply | `src/atoms/ui/cell_info_ui.cpp:36` | `AtomsTemplate::applyCellChanges()` |
| bond 조작 | `src/atoms/ui/bond_ui.cpp:55-203` | `AtomsTemplate` bond/batch API |

## Phase 6 gateway 목표

- `build/application`과 `edit/application`은 ImGui, VTK, Emscripten, browser/VSCode API를 include하지 않는다.
- `build/domain`과 `edit/domain`은 singleton과 concrete UI를 include하지 않는다.
- legacy singleton 접근은 `build/infrastructure/legacy_atoms_template_build_gateway.*`와 `edit/infrastructure/legacy_atoms_template_edit_gateway.*`에 모은다.

