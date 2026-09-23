# Menu action inventory before Phase 4

before menu owner:

- `App::renderDockSpaceAndMenu()`

menu/action 기준:

| Menu | Item | Action | Visibility/focus 계약 |
| --- | --- | --- | --- |
| `Crystal Viewer` | `About` | About popup 표시 | `m_bShowAboutPopup = true` |
| `File` | `Open Structure File` | `FileLoader::RequestOpenStructureImport()` | `MenuVisibilityPolicy::ShouldShowBrowserStructureImport()`: web true, vscode false |
| `File > Export Structure` | `Export XSF` | `FileLoader::ExportStructure(XSF)` | host export 경로 변경 없음 |
| `File > Export Structure` | `Export CIF` | `FileLoader::ExportStructure(CIF)` | host export 경로 변경 없음 |
| `File > Export Structure` | `Export MOL` | `FileLoader::ExportStructure(MOL)` | host export 경로 변경 없음 |
| `Edit` | `Atoms` | Created Atoms 표시, editor section Atoms 요청 | `FocusTarget::CreatedAtoms` |
| `Edit` | `Bonds` | Bonds Management 표시, editor section Bonds 요청 | `FocusTarget::BondsManagement` |
| `Edit` | `Cell` | Cell Information 표시, editor section Cell 요청 | `FocusTarget::CellInformation` |
| `Build` | `Add atoms` | Periodic Table 표시, builder section AddAtoms 요청 | `FocusTarget::PeriodicTable` |
| `Build` | `Bravais Lattice Templates` | Crystal Templates 표시, builder section BravaisLatticeTemplates 요청 | `FocusTarget::CrystalTemplates` |
| `Measurement` | `Distance` | measurement mode Distance 진입 | checked state 유지 |
| `Measurement` | `Angle` | measurement mode Angle 진입 | checked state 유지 |
| `Measurement` | `Dihedral` | measurement mode Dihedral 진입 | checked state 유지 |
| `Measurement` | `Geometric Center` | measurement mode GeometricCenter 진입 | checked state 유지 |
| `Measurement` | `Center of Mass` | measurement mode CenterOfMass 진입 | checked state 유지 |
| `Data` | `Isosurface` | Model Tree, Charge Density Viewer 표시, data menu Isosurface 요청 | `FocusTarget::ChargeDensityViewer` |
| `Data` | `Surface` | Model Tree, Charge Density Viewer 표시, data menu Surface 요청 | `FocusTarget::ChargeDensityViewer` |
| `Data` | `Volumetric` | Model Tree, Charge Density Viewer 표시, data menu Volumetric 요청 | `FocusTarget::ChargeDensityViewer` |
| `Data` | `Plane` | Model Tree, 2D Slice Viewer 표시, data menu Plane 요청 | `FocusTarget::SliceViewer` |
| `Data` | `Magnetization Arrow` | Model Tree, Magnetization Arrow Viewer 표시, data menu MagnetizationArrow 요청 | `FocusTarget::MagnetizationArrowViewer` |
| `Utilities` | `Brillouin Zone` | Brillouin Zone Plot 표시, builder section BrillouinZone 요청 | `FocusTarget::BrillouinZonePlot` |
| `Settings` | `Node Tooltip` | `AtomsTemplate::SetNodeInfoEnabled()` | label 유지 |
| `Settings` | `Viewer FPS Overlay` | `VtkViewer::SetPerformanceOverlayEnabled()` | label 유지 |
| `Settings > Style` | `Dark/Light/Classic` | `App::SetColorStyle()` | localStorage key `App-ColorStyle` 유지 |
| `Settings` | `Background Color` | background color popup toggle | `m_bShowBgColorPopup` |
| `Settings > Font Size` | `small/medium/large` | `App::SetFontSizePreset()` | localStorage key `App-FontSize` 유지 |
| `Settings` | `Full Screen` | `canvas.requestFullscreen()` | Emscripten inline JS 의미 유지 |
| `Windows` | window toggle items | 각 window visibility flag toggle | title/label 유지 |
| menu bar | `Layout 1/2/3/Reset` | pending layout preset 변경 | tooltip 유지 |

분리 원칙:

- `MainMenuBar`는 ImGui menu 렌더링을 소유하고, 기능 실행은 callback/action 구조로 App에 되돌린다.
- File import/export host bridge, AtomsTemplate feature request 의미는 Phase 5 이후 범위이므로 변경하지 않는다.
