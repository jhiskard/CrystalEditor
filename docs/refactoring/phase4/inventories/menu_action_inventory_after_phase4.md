# Menu action inventory after Phase 4

기준선:

- `docs/refactoring/phase4/inventories/menu_action_inventory_before_phase4.md`
- `src/ui/menu/main_menu_bar.*`
- `docs/refactoring/phase4/logs/static_scan_after_phase4.log`

Phase 4 이후 owner:

- Menu rendering owner: `ui::menu::MainMenuBar`
- Menu state input: `ui::menu::MainMenuBarState`
- Feature execution boundary: `ui::menu::MainMenuBarActions`
- Host visibility policy: `ui::menu::MenuVisibilityPolicy`

보존한 menu/action 계약:

| Menu | Item | Phase 4 action boundary |
| --- | --- | --- |
| `Crystal Viewer` | `About` | `state.showAboutPopup = true` |
| `File` | `Open Structure File` | `actions.requestOpenStructureImport()` |
| `File > Export Structure` | `Export XSF/CIF/MOL` | `actions.exportStructure(...)` |
| `Edit` | `Atoms/Bonds/Cell` | window visibility toggle 후 editor section과 focus request callback |
| `Build` | `Add atoms/Bravais Lattice Templates` | window visibility toggle 후 builder section과 focus request callback |
| `Measurement` | 5개 측정 모드 | checked state 조회 callback과 mode request callback |
| `Data` | `Isosurface/Surface/Volumetric/Plane/Magnetization Arrow` | window visibility toggle 후 data menu/focus request callback |
| `Utilities` | `Brillouin Zone` | Brillouin Zone Plot 표시 후 builder section/focus request callback |
| `Settings` | `Node Tooltip`, `Viewer FPS Overlay` | feature setting getter/setter callback |
| `Settings > Style` | `Dark/Light/Classic` | color style getter/setter callback |
| `Settings > Font Size` | `small/medium/large` | font size getter/setter callback |
| `Settings` | `Background Color`, `Full Screen` | popup flag toggle, fullscreen callback |
| `Windows` | window toggle items | `WindowState` field toggle |

보존 메모:

- File import menu의 web/vscode 표시 계약은 `MenuVisibilityPolicy::ShouldShowBrowserStructureImport()`를 계속 사용한다.
- `MainMenuBar`는 feature singleton을 직접 소유하지 않고 callback만 호출한다.
- label, tooltip, checked state 의미, focus 요청 순서는 Phase 3 기준과 동일하게 유지했다.
