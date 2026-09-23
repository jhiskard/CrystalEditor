# Atoms UI file inventory after Phase 6

작성일: 2026-08-21

## 이동 결과

| 이전 위치 | Phase 6 위치 | 역할 |
| --- | --- | --- |
| `src/atoms/ui/periodic_table_ui.*` | `src/ui/build/periodic_table_ui.*` | Build `Add atoms` UI. |
| `src/atoms/ui/bravais_lattice_ui.*` | `src/ui/build/bravais_lattice_ui.*` | Build `Bravais Lattice Templates` UI. |
| `src/atoms/ui/atom_editor_ui.*` | `src/ui/edit/atom_editor_ui.*` | Edit `Atoms` UI. |
| `src/atoms/ui/bond_ui.*` | `src/ui/edit/bond_ui.*` | Edit `Bonds` UI. |
| `src/atoms/ui/cell_info_ui.*` | `src/ui/edit/cell_info_ui.*` | Edit `Cell` UI. |

## 새 wrapper

| 위치 | 역할 |
| --- | --- |
| `src/ui/build/build_windows.cpp:18-43` | Periodic Table, Bravais Lattice UI instance를 lazy static으로 보유하고 content render를 제공한다. |
| `src/ui/edit/edit_windows.cpp:19-59` | AtomEditor, BondUI, CellInfo UI instance를 lazy static으로 보유하고 content render를 제공한다. |

## `src/atoms/ui` 잔류 파일

| 파일 | 유지 사유 |
| --- | --- |
| `atoms_template_main_window_ui.*` | legacy collapsed Build/Edit panel shell. 내부 content는 `ui/build`, `ui/edit`로 위임한다. |
| `bz_plot_ui.*` | Utilities/BrillouinZone scope. Phase 6 Build/Edit 대상 아님. |
| `charge_density_ui.*` | Data/ChargeDensity scope. Phase 6 Build/Edit 대상 아님. |
| `ui_color_utils.h` | Build/Edit/Data UI 공통 색상 helper. |

## CMake 반영

`docs/refactoring/phase6/inventories/cmake_source_list_after_phase6.txt`에 `webassembly/src/build/*`, `webassembly/src/edit/*`, `webassembly/src/ui/build/*`, `webassembly/src/ui/edit/*` 반영 위치를 기록했다.

