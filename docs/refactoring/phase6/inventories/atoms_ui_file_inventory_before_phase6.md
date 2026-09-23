# Atoms UI 파일 기준선 before Phase 6

작성일: 2026-08-21

## Build/Edit UI 파일 위치

| 파일 | 현재 위치 | Phase 6 목표 |
| --- | --- | --- |
| `periodic_table_ui.*` | `src/atoms/ui/` | `src/ui/build/` |
| `bravais_lattice_ui.*` | `src/atoms/ui/` | `src/ui/build/` |
| `atom_editor_ui.*` | `src/atoms/ui/` | `src/ui/edit/` |
| `bond_ui.*` | `src/atoms/ui/` | `src/ui/edit/` |
| `cell_info_ui.*` | `src/atoms/ui/` | `src/ui/edit/` |

## Phase 6 제외 UI 파일

| 파일 | 현재 위치 | 이유 |
| --- | --- | --- |
| `bz_plot_ui.*` | `src/atoms/ui/` | Utilities/Brillouin Zone 분리는 Phase 7 이후 범위이다. |
| `charge_density_ui.*` | `src/atoms/ui/` | Data/Charge Density 분리는 Phase 7 이후 범위이다. |
| `atoms_template_main_window_ui.*` | `src/atoms/ui/` | legacy 통합 window compatibility UI이다. Phase 6에서는 Build/Edit 이동 영향만 확인한다. |
| `ui_color_utils.h` | `src/atoms/ui/` | Build/Edit와 잔여 atoms UI가 공유하는 color helper이다. 직접 이동은 include 파급이 커서 Phase 6에서는 유지한다. |

## CMake 기준선

`docs/refactoring/phase6/inventories/cmake_source_list_before_phase6.txt` 기준으로 Build/Edit UI source는 `CMakeLists.txt:199-208`에서 `webassembly/src/atoms/ui/...` 경로로 나열되어 있다.

