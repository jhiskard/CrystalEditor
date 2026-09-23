# Layout/focus inventory before Phase 4

before owner:

- Layout preset enum: `App::LayoutPreset`
- Focus target enum: `App::FocusTarget`
- DockBuilder application: `App::renderDockSpaceAndMenu()`
- Focus retry processing: `App::renderImGuiWindows()`
- Reset geometry calculation: anonymous `ResetWindowLayout` and `buildResetWindowLayout()`

layout preset 결과:

| Preset | Visibility 결과 | DockBuilder 결과 | Focus/result |
| --- | --- | --- | --- |
| `DefaultFloating` | Viewer true, 주요 보조 창 false | left 30% node에 Model Tree/Builder/Edit/BZ tabs, main에 Viewer | Model Tree focus false |
| `DockRight` | Viewer/Model Tree/Charge Density/2D Slice true, 기타 주요 창 false | left 30% tool tabs, right panel Charge Density, right bottom 2D Slice, center Viewer | Model Tree focus true |
| `DockBottom` | Viewer/Model Tree true, 기타 주요 창 false | bottom 40% tool tabs, main Viewer | Model Tree focus true |
| `ResetDocking` | Viewer/Model Tree/Builder/Edit/BZ/Charge Density true, 2D Slice/Magnetization false | DockSpace node reset 후 추가 docking 없음 | forced floating geometry 2 frames |

focus target/window title mapping:

| FocusTarget | Window title | Visibility guard |
| --- | --- | --- |
| `ModelTree` | `ICON_FA6_FOLDER_TREE "  Model Tree"` | `m_bShowModelTree` |
| `PeriodicTable` | `Periodic Table` | `m_bShowPeriodicTableWindow` |
| `CrystalTemplates` | `Crystal Templates` | `m_bShowCrystalTemplatesWindow` |
| `BrillouinZonePlot` | `Brillouin Zone Plot` | `m_bShowBrillouinZonePlotWindow` |
| `CreatedAtoms` | `Created Atoms` | `m_bShowCreatedAtomsWindow` |
| `BondsManagement` | `Bonds Management` | `m_bShowBondsManagementWindow` |
| `CellInformation` | `Cell Information` | `m_bShowCellInformationWindow` |
| `ChargeDensityViewer` | `Charge Density Viewer` | `m_bShowChargeDensityViewerWindow` |
| `SliceViewer` | `2D Slice Viewer` | `m_bShowSliceViewerWindow` |
| `MagnetizationArrowViewer` | `Magnetization Arrow Viewer` | `m_bShowMagnetizationArrowViewerWindow` |

보존 메모:

- `requestFocus()`는 2 frame retry를 예약한다.
- layout preset 전환 시 pending focus target/pass를 초기화한다.
- reset docking 후 `VtkViewer::RequestForcedWindowLayout()`와 `AtomsTemplate::RequestForced*WindowLayout()` 호출 의미를 유지한다.
