# Build/Edit window 계약 기준선 before Phase 6

작성일: 2026-08-21

## 보존해야 할 title과 표시 흐름

| Window | Render wrapper | Title 계약 |
| --- | --- | --- |
| Periodic Table | `src/atoms/atoms_template.cpp:2141-2158` | `Periodic Table` |
| Crystal Templates | `src/atoms/atoms_template.cpp:2122-2139` | `Crystal Templates` |
| Created Atoms | `src/atoms/atoms_template.cpp:2179-2196` | `Created Atoms` |
| Bonds Management | `src/atoms/atoms_template.cpp:2198-2215` | `Bonds Management` |
| Cell Information | `src/atoms/atoms_template.cpp:2217-2234` | `Cell Information` |

## legacy 통합 window

- `src/atoms/atoms_template.cpp:2433-2558`의 `Crystal Builder`, `Crystal Editor` title은 보존한다.
- Phase 6의 split-window action과 render 분리는 legacy 통합 window label을 변경하지 않는다.

## layout/focus 계약

- App window flag: `periodicTable`, `crystalTemplates`, `createdAtoms`, `bondsManagement`, `cellInformation`.
- Focus target: `PeriodicTable`, `CrystalTemplates`, `CreatedAtoms`, `BondsManagement`, `CellInformation`.
- Reset layout은 `AtomsTemplate::RequestForcedBuilderWindowLayout()`와 `RequestForcedEditorWindowLayout()`을 통해 기존 group geometry를 유지한다.

