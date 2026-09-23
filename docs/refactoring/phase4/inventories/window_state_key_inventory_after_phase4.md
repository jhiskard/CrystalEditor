# Window state/key inventory after Phase 4

기준선:

- `docs/refactoring/phase4/inventories/window_state_key_inventory_before_phase4.md`
- `src/windows/domain/window_state.h`
- `src/windows/application/window_visibility_store.*`

Phase 4 이후 visibility owner:

| WindowState field | 기본값 | 저장 key | Window title |
| --- | --- | --- | --- |
| `viewer` | `true` | `viewer` | `ICON_FA6_DISPLAY "  Viewer"` |
| `modelTree` | `false` | `model_tree` | `ICON_FA6_FOLDER_TREE "  Model Tree"` |
| `periodicTable` | `false` | `periodic_table_window` | `Periodic Table` |
| `crystalTemplates` | `false` | `crystal_templates_window` | `Crystal Templates` |
| `brillouinZonePlot` | `false` | `brillouin_zone_plot_window` | `Brillouin Zone Plot` |
| `createdAtoms` | `false` | `created_atoms_window` | `Created Atoms` |
| `bondsManagement` | `false` | `bonds_management_window` | `Bonds Management` |
| `cellInformation` | `false` | `cell_information_window` | `Cell Information` |
| `chargeDensityViewer` | `false` | `charge_density_viewer_window` | `Charge Density Viewer` |
| `sliceViewer` | `false` | `slice_viewer_window` | `2D Slice Viewer` |
| `magnetizationArrowViewer` | `false` | `magnetization_arrow_viewer_window` | `Magnetization Arrow Viewer` |

Phase 3 legacy group key 보존:

| Legacy key | write rule | load rule |
| --- | --- | --- |
| `crystal_builder` | Periodic Table, Crystal Templates, Brillouin Zone Plot 중 하나라도 표시되면 `1` | 세 Builder 계열 창에 같은 값을 적용 |
| `crystal_editor` | Created Atoms, Bonds Management, Cell Information 중 하나라도 표시되면 `1` | 세 Editor 계열 창에 같은 값을 적용 |
| `advanced_view` | Charge Density Viewer, 2D Slice Viewer 중 하나라도 표시되면 `1` | Charge Density Viewer와 2D Slice Viewer에 같은 값을 적용 |

보존 메모:

- 계획서의 예시 key가 아니라 Phase 3 실제 구현 key인 `crystal_builder`, `crystal_editor`, `advanced_view`를 기준선으로 삼았다.
- 신규 `_window` legacy alias는 추가하지 않았다. Phase 4는 책임 분리만 수행하므로 persistence surface를 확장하지 않는다.
- visibility 파일이 없을 때는 Viewer만 표시하고 초기 layout 적용을 요청하는 기존 동작을 유지했다.
- `AnyDataWindowVisible()`는 Phase 3 저장 규칙과 동일하게 Charge Density Viewer와 2D Slice Viewer만 포함한다. Magnetization Arrow Viewer를 legacy `advanced_view` 그룹에 새로 포함하지 않았다.
