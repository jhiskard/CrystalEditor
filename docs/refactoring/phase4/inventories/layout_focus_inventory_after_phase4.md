# Layout/focus inventory after Phase 4

기준선:

- `docs/refactoring/phase4/inventories/layout_focus_inventory_before_phase4.md`
- `src/windows/application/layout_preset_service.*`
- `src/windows/application/focus_service.*`

Phase 4 이후 owner:

| 책임 | Owner |
| --- | --- |
| Layout preset enum | `windows::application::LayoutPreset` |
| Focus target enum | `windows::application::FocusTarget` |
| Pending focus state | `windows::application::FocusRequestState` |
| DockBuilder preset 적용 | `windows::application::LayoutPresetService` |
| Reset floating geometry 계산 | `windows::application::LayoutPresetService::BuildResetWindowLayout()` |
| Focus title/visibility mapping | `windows::application::FocusService` |

Layout preset 보존 결과:

| Preset | Visibility 결과 | DockBuilder/floating 결과 |
| --- | --- | --- |
| `DefaultFloating` | Viewer true, 주요 보조 창 false | left 30% node와 main viewer layout 유지, Model Tree focus clear |
| `DockRight` | Viewer/Model Tree/Charge Density/2D Slice true | left 30%, right 70/30 split, right bottom Slice 0.50 유지 |
| `DockBottom` | Viewer/Model Tree true | bottom 40% tool tabs, main Viewer 유지 |
| `ResetDocking` | Viewer/Model Tree/Builder/Edit/BZ/Charge Density true, Slice/Magnetization false | DockSpace reset 후 2 frame forced floating geometry 유지 |

Focus 보존 결과:

| FocusTarget | WindowState guard | Window title |
| --- | --- | --- |
| `ModelTree` | `modelTree` | `ICON_FA6_FOLDER_TREE "  Model Tree"` |
| `PeriodicTable` | `periodicTable` | `Periodic Table` |
| `CrystalTemplates` | `crystalTemplates` | `Crystal Templates` |
| `BrillouinZonePlot` | `brillouinZonePlot` | `Brillouin Zone Plot` |
| `CreatedAtoms` | `createdAtoms` | `Created Atoms` |
| `BondsManagement` | `bondsManagement` | `Bonds Management` |
| `CellInformation` | `cellInformation` | `Cell Information` |
| `ChargeDensityViewer` | `chargeDensityViewer` | `Charge Density Viewer` |
| `SliceViewer` | `sliceViewer` | `2D Slice Viewer` |
| `MagnetizationArrowViewer` | `magnetizationArrowViewer` | `Magnetization Arrow Viewer` |

보존 메모:

- focus 요청은 기존과 같이 2 frame retry를 사용한다.
- layout preset 요청 시 pending focus state를 clear하는 기존 의미를 유지했다.
- reset docking의 forced layout 호출 대상과 geometry는 기존 구현값을 그대로 이동했다.
