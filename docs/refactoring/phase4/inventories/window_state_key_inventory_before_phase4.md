# Window state/key inventory before Phase 4

저장 파일:

- `/settings/window_visibility.ini`

before visibility fields:

| Field | 기본값 | 저장 key | Window title |
| --- | --- | --- | --- |
| `m_bShowVtkViewer` | `true` | `viewer` | `ICON_FA6_DISPLAY "  Viewer"` |
| `m_bShowModelTree` | `false` | `model_tree` | `ICON_FA6_FOLDER_TREE "  Model Tree"` |
| `m_bShowPeriodicTableWindow` | `false` | `periodic_table_window` | `Periodic Table` |
| `m_bShowCrystalTemplatesWindow` | `false` | `crystal_templates_window` | `Crystal Templates` |
| `m_bShowBrillouinZonePlotWindow` | `false` | `brillouin_zone_plot_window` | `Brillouin Zone Plot` |
| `m_bShowCreatedAtomsWindow` | `false` | `created_atoms_window` | `Created Atoms` |
| `m_bShowBondsManagementWindow` | `false` | `bonds_management_window` | `Bonds Management` |
| `m_bShowCellInformationWindow` | `false` | `cell_information_window` | `Cell Information` |
| `m_bShowChargeDensityViewerWindow` | `false` | `charge_density_viewer_window` | `Charge Density Viewer` |
| `m_bShowSliceViewerWindow` | `false` | `slice_viewer_window` | `2D Slice Viewer` |
| `m_bShowMagnetizationArrowViewerWindow` | `false` | `magnetization_arrow_viewer_window` | `Magnetization Arrow Viewer` |

Phase 3 기준 legacy group keys:

| Legacy key | before write rule | before load rule |
| --- | --- | --- |
| `crystal_builder` | Periodic Table, Crystal Templates, Brillouin Zone Plot 중 하나라도 표시되면 `1` | 세 Builder 계열 창에 같은 값 적용 |
| `crystal_editor` | Created Atoms, Bonds Management, Cell Information 중 하나라도 표시되면 `1` | 세 Editor 계열 창에 같은 값 적용 |
| `advanced_view` | Charge Density Viewer, 2D Slice Viewer 중 하나라도 표시되면 `1` | 두 Data 계열 창에 같은 값 적용 |

주의:

- Phase 4 계획서의 legacy group key 예시는 `_window` 접미사를 붙였지만, 실제 Phase 3 기준 코드는 `crystal_builder`, `crystal_editor`, `advanced_view`를 사용한다.
- 책임 분리 후에도 실제 Phase 3 기준 key를 보존한다.
- 파일이 없으면 Viewer만 표시하고 나머지 주요 창은 숨기며 initial layout 적용을 요청한다.
