# Build/Edit domain/gateway 사후 inventory after Phase 6

작성일: 2026-08-21

## Build 경계

| Layer | 파일 | 책임 |
| --- | --- | --- |
| `build/domain` | `build_section.h`, `build_result.h`, `bravais_lattice_command.h` | menu section, result, Bravais lattice command 값 객체. |
| `build/application` | `build_atoms_gateway.h`, `build_service.*`, `build_window_controller.*`, `build_actions.*` | App/menu/window/use case orchestration. |
| `build/infrastructure` | `legacy_atoms_template_build_gateway.*` | `AtomsTemplate` singleton/legacy enum/private helper 호출을 한 곳에 모음. |
| `ui/build` | `periodic_table_ui.*`, `bravais_lattice_ui.*`, `build_windows.*` | ImGui Build UI와 content instance ownership. |

## Edit 경계

| Layer | 파일 | 책임 |
| --- | --- | --- |
| `edit/domain` | `edit_section.h`, `edit_result.h`, `atom_edit_command.h`, `bond_edit_command.h`, `cell_edit_command.h` | menu section, result, edit command marker 값 객체. |
| `edit/application` | `edit_atoms_gateway.h`, `atom_edit_service.*`, `cell_edit_service.*`, `bond_edit_service.*`, `edit_window_controller.*`, `edit_actions.*` | App/menu/window/use case orchestration. |
| `edit/infrastructure` | `legacy_atoms_template_edit_gateway.*` | `AtomsTemplate` singleton/legacy enum/private apply helper 호출을 한 곳에 모음. |
| `ui/edit` | `atom_editor_ui.*`, `bond_ui.*`, `cell_info_ui.*`, `edit_windows.*` | ImGui Edit UI와 content instance ownership. |

## Dependency scan 판정

- `build/application`, `build/domain`, `edit/application`, `edit/domain`에는 Emscripten/VSCode/browser export 문자열이 유입되지 않았다.
- `build/infrastructure`, `edit/infrastructure`만 `../../atoms/atoms_template.h`를 include하고 singleton compatibility를 담당한다.
- `ui/build`, `ui/edit`는 ImGui concrete UI와 legacy parent pointer를 유지한다. 이는 Phase 6 UI 위치 분리와 service/gateway 호출 도입 범위 안의 잔여부다.

## 후속 분리 후보

- `src/ui/edit/bond_ui.cpp:54-233`: bond 생성/삭제/style/tolerance 조작을 `BondEditService`와 gateway command로 이동.
- `src/ui/edit/atom_editor_ui.cpp:585-660`: bulk delete/duplicate 흐름의 surrounding atom, bond rebuild, `createAtomSphere()` 호출을 command/service로 이동.
- `src/ui/build/bravais_lattice_ui.cpp:37-38`, `:257`: `App::UiScale()`/`TextBaseWidth()` 표시 dependency를 UI scale provider로 이동.

