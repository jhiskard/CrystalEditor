# Phase 9 Utilities/BZ 기준선 Inventory

작성일: 2026-08-25

## P9-0 기준선

- 기준 평가서: `docs/refactoring/phase8_detailed_work_result.md`
- Phase 8 첫 인계 항목: `P8-DATA-06`
- 원본 scan:
  - `docs/refactoring/phase9/inventories/utilities_bz_responsibility_inventory_before_phase9.txt`
  - `docs/refactoring/phase9/inventories/utilities_boundary_scan_before_phase9.txt`
  - `docs/refactoring/phase9/inventories/file_build_edit_measurement_data_contract_scan_before_phase9.txt`
  - `docs/refactoring/phase9/inventories/old_bz_path_scan_before_phase9.txt`

## P9-1 책임 위치

| 책임 | 기준선 위치 |
| --- | --- |
| Utilities menu 진입 | `src/app.cpp:440-443`, `src/ui/menu/main_menu_bar.h:73`, `src/ui/menu/main_menu_bar.cpp:186-190` |
| Brillouin Zone Plot window open/focus | `src/app.cpp:440-443`, `src/app.cpp:551`, `src/atoms/atoms_template.cpp:1797-1810` |
| BZ path/special point 입력 UI | `src/atoms/ui/bz_plot_ui.h`, `src/atoms/ui/bz_plot_ui.cpp:65-313` |
| BZ 계산/controller | `src/atoms/domain/bz_plot.h`, `src/atoms/domain/bz_plot.cpp:352-526` |
| special point/path parser | `src/atoms/domain/special_points.h` |
| BZ actor 생성/삭제/visibility | `src/atoms/infrastructure/vtk_renderer.h:293-320`, `src/atoms/infrastructure/vtk_renderer.cpp:934-1457`, `src/atoms/infrastructure/bz_plot_layer.h/.cpp` |
| BZ mode 진입/종료 | `src/atoms/atoms_template.cpp:2785-2833`, `src/atoms/domain/bz_plot.cpp:352-526` |
| Data visibility suppress/restore | `src/atoms/atoms_template.h:1280`, `src/atoms/atoms_template.cpp:2329-2353`, `src/atoms/atoms_template.cpp:2439-2444`, `src/atoms/atoms_template.cpp:2805`, `src/atoms/atoms_template.cpp:2816`, `src/atoms/atoms_template.cpp:2832` |
| Measurement visibility suppress/restore | `src/atoms/atoms_template.h:1207`, `src/atoms/atoms_template.h:1499-1500`, `src/atoms/atoms_template.cpp:2804`, `src/atoms/atoms_template.cpp:2817`, `src/atoms/atoms_template.cpp:2833`, `src/atoms/atoms_template.cpp:5177-5181` |
| Toolbar BZ camera alignment mode | `src/toolbar.cpp:448-484` |
| Build/CMake source ownership | `CMakeLists.txt:277-291`, `CMakeLists.txt:307-322` |

## 보존 계약

- `src/main.cpp` bootstrap 순서는 Phase 9 범위에서 변경하지 않는다.
- web/vscode Emscripten export, embind public API 이름, File menu 표시/숨김, progress popup, MemFS 전달, `window.vscodeApi` `exportFile` 우선 동작, browser download fallback, `/api/integrate-xsf` 계약은 변경하지 않는다.
- Phase 5 File, Phase 6 Build/Edit, Phase 7 Measurement, Phase 8 Data 계약은 직접 수정하지 않으며, Phase 9에서 건드리는 Data/Measurement suppression 경로만 Utilities application port로 감싼다.
