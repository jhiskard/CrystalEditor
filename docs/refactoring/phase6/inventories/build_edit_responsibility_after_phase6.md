# Build/Edit 책임 사후 inventory after Phase 6

작성일: 2026-08-21

## 결과 평가

Phase 6에서는 Build/Edit menu 진입, split window render, atom 생성, Bravais lattice 적용, atom/cell 편집 적용을 feature 경계 뒤로 이동했다. `AtomsTemplate`는 scene/renderer/editor state를 실제로 보유하는 legacy facade로 남고, 신규 호출자는 `build/application`, `edit/application` facade를 통한다.

## Build 책임 위치

| 책임 | Phase 6 위치 | 평가 |
| --- | --- | --- |
| Build menu `Add atoms` 진입 | `src/app.cpp:431`, `src/build/application/build_actions.cpp:14-23` | App callback이 `BuildActions::OpenAddAtoms()`를 호출하고 action이 window flag/focus/section request를 보존한다. |
| Build menu `Bravais Lattice Templates` 진입 | `src/app.cpp:436`, `src/build/application/build_actions.cpp:26-35` | App callback이 `BuildActions::OpenBravaisLatticeTemplates()`를 호출한다. |
| Periodic Table window render | `src/app.cpp:582`, `src/build/application/build_actions.cpp:38-40`, `src/build/application/build_window_controller.cpp:9-11` | App은 Build action facade만 호출하고 controller/gateway가 legacy window render를 위임한다. |
| Crystal Templates window render | `src/app.cpp:585`, `src/build/application/build_actions.cpp:43-45`, `src/build/application/build_window_controller.cpp:13-15` | 동일한 Build render 경계로 이동했다. |
| atom 생성 | `src/ui/build/periodic_table_ui.cpp:393-412`, `src/build/application/build_service.cpp:16-23`, `src/build/infrastructure/legacy_atoms_template_build_gateway.cpp:42-47` | UI는 `BuildService::CreateAtom()`을 호출하고 legacy `createAtomSphere()` 호출은 gateway에만 남겼다. |
| Bravais lattice 적용 | `src/ui/build/bravais_lattice_ui.cpp:469-529`, `src/build/application/build_service.cpp:26-31`, `src/build/infrastructure/legacy_atoms_template_build_gateway.cpp:50-53` | UI는 `BuildService::ApplyBravaisLattice()`를 호출하고 legacy `setBravaisLattice()` 호출은 gateway에만 남겼다. |

## Edit 책임 위치

| 책임 | Phase 6 위치 | 평가 |
| --- | --- | --- |
| Edit menu `Atoms` 진입 | `src/app.cpp:416`, `src/edit/application/edit_actions.cpp:19-28` | App callback이 `EditActions::OpenAtoms()`를 호출한다. |
| Edit menu `Bonds` 진입 | `src/app.cpp:421`, `src/edit/application/edit_actions.cpp:31-40` | App callback이 `EditActions::OpenBonds()`를 호출한다. |
| Edit menu `Cell` 진입 | `src/app.cpp:426`, `src/edit/application/edit_actions.cpp:43-52` | App callback이 `EditActions::OpenCell()`을 호출한다. |
| Created Atoms window render | `src/app.cpp:592`, `src/edit/application/edit_actions.cpp:55-57`, `src/edit/application/edit_window_controller.cpp:9-11` | App은 Edit action facade만 호출한다. |
| Bonds Management window render | `src/app.cpp:595`, `src/edit/application/edit_actions.cpp:60-62`, `src/edit/application/edit_window_controller.cpp:13-15` | 동일한 Edit render 경계로 이동했다. |
| Cell Information window render | `src/app.cpp:598`, `src/edit/application/edit_actions.cpp:65-67`, `src/edit/application/edit_window_controller.cpp:17-19` | 동일한 Edit render 경계로 이동했다. |
| atom 편집 적용 | `src/ui/edit/atom_editor_ui.cpp:90-91`, `:837-838`, `:886-887`, `src/edit/application/atom_edit_service.cpp:9-15`, `src/edit/infrastructure/legacy_atoms_template_edit_gateway.cpp:44-46` | apply 경로는 `AtomEditService`와 gateway로 분리했다. |
| cell 편집 적용 | `src/ui/edit/cell_info_ui.cpp:36-37`, `src/edit/application/cell_edit_service.cpp:9-15`, `src/edit/infrastructure/legacy_atoms_template_edit_gateway.cpp:48-50` | apply 경로는 `CellEditService`와 gateway로 분리했다. |
| bond 편집/생성/삭제 | `src/ui/edit/bond_ui.cpp:54-233`, `src/edit/application/bond_edit_service.cpp:9-11` | Phase 6에서는 UI 위치와 marker service를 만들었고, 세부 bond manipulation은 compatibility 잔여부로 남겼다. |

## Phase 6 직접 제외 범위

- `src/app.cpp:442-488`, `:587-607`의 Measurement/Data/Utilities/ChargeDensity/BZ 직접 `AtomsTemplate` 호출은 Build/Edit 책임 분리 범위가 아니므로 유지했다.
- File 기능 Phase 5 전환기 잔여부는 Phase 6에서 직접 수정하지 않았다.

