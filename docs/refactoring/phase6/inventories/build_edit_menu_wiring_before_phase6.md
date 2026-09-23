# Build/Edit menu wiring 기준선 before Phase 6

작성일: 2026-08-21

## App callback 기준선

| Menu | Callback 위치 | 현재 동작 |
| --- | --- | --- |
| `Edit > Atoms` | `src/app.cpp:413-417` | `createdAtoms` flag, focus request 후 `AtomsTemplate::RequestEditorSection(Atoms)` 직접 호출. |
| `Edit > Bonds` | `src/app.cpp:419-422` | `bondsManagement` flag, focus request 후 `AtomsTemplate::RequestEditorSection(Bonds)` 직접 호출. |
| `Edit > Cell` | `src/app.cpp:424-427` | `cellInformation` flag, focus request 후 `AtomsTemplate::RequestEditorSection(Cell)` 직접 호출. |
| `Build > Add atoms` | `src/app.cpp:429-432` | `periodicTable` flag, focus request 후 `AtomsTemplate::RequestBuilderSection(AddAtoms)` 직접 호출. |
| `Build > Bravais Lattice Templates` | `src/app.cpp:434-438` | `crystalTemplates` flag, focus request 후 `AtomsTemplate::RequestBuilderSection(BravaisLatticeTemplates)` 직접 호출. |

## UI menu renderer 기준선

`src/ui/menu/main_menu_bar.cpp`는 menu label과 callback 호출만 담당한다. label 계약은 다음과 같이 유지해야 한다.

- Build: `Build`, `Add atoms`, `Bravais Lattice Templates`
- Edit: `Edit`, `Atoms`, `Bonds`, `Cell`

## Phase 6 변경 목표

- `MainMenuBar`의 label과 callback field 이름은 유지한다.
- `App` callback 본문에서 `AtomsTemplate` Build/Edit section request 직접 호출을 제거하고 feature action facade로 연결한다.
- Measurement/Data/Utilities의 `AtomsTemplate` 직접 호출은 Phase 6 제외 범위이므로 유지한다.

