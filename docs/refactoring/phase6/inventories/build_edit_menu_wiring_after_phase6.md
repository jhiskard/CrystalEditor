# Build/Edit menu wiring 사후 inventory after Phase 6

작성일: 2026-08-21

## App callback 사후 상태

| Menu | Callback 위치 | Phase 6 동작 |
| --- | --- | --- |
| `Edit > Atoms` | `src/app.cpp:415-418` | `EditActions::OpenAtoms()`가 `createdAtoms` flag, focus request, legacy section request를 보존한다. |
| `Edit > Bonds` | `src/app.cpp:420-423` | `EditActions::OpenBonds()`가 `bondsManagement` flag, focus request, legacy section request를 보존한다. |
| `Edit > Cell` | `src/app.cpp:425-428` | `EditActions::OpenCell()`이 `cellInformation` flag, focus request, legacy section request를 보존한다. |
| `Build > Add atoms` | `src/app.cpp:430-433` | `BuildActions::OpenAddAtoms()`가 `periodicTable` flag, focus request, legacy section request를 보존한다. |
| `Build > Bravais Lattice Templates` | `src/app.cpp:435-438` | `BuildActions::OpenBravaisLatticeTemplates()`가 `crystalTemplates` flag, focus request, legacy section request를 보존한다. |

## Label/callback 계약

`src/ui/menu/main_menu_bar.cpp`와 callback field 이름은 변경하지 않았다. 따라서 다음 표시 문자열과 menu 구조는 Phase 5와 동일하다.

- Build: `Build`, `Add atoms`, `Bravais Lattice Templates`
- Edit: `Edit`, `Atoms`, `Bonds`, `Cell`

## Compatibility 경로

- `src/build/infrastructure/legacy_atoms_template_build_gateway.cpp:18-28`이 Build section enum을 `AtomsTemplate::BuilderSectionRequest`로 변환한다.
- `src/edit/infrastructure/legacy_atoms_template_edit_gateway.cpp:18-29`가 Edit section enum을 `AtomsTemplate::EditorSectionRequest`로 변환한다.
- `src/app.cpp:481`의 `BrillouinZone` builder section request는 Utilities menu 범위이므로 Phase 6 Build menu 분리 대상에서 제외했다.

