# Phase 11-0 Final Residual Closure Matrix Before Phase 11

작성일: 2026-08-28

## Scope

- 이 문서는 Phase 11-0 최종 baseline inventory 산출물이다.
- 기준선 문서:
  - `docs/refactoring/phase11_detailed_work_plan.md`
  - `docs/refactoring/phase10_detailed_work_result.md`
  - `docs/refactoring/phase10_1_detailed_work_result.md`
  - `docs/refactoring/transitional_residuals_tracking.md`
  - `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`
- 기능 코드는 변경하지 않았다.
- 기존 사용자 변경은 되돌리지 않았다.
- Phase 11 completed 판정은 하지 않는다.

## Baseline Summary

`docs/refactoring/transitional_residuals_tracking.md` 기준 현재 Phase 11 처리 대상은 다음과 같다.

| 상태 | 수량 | 비고 |
| --- | ---: | --- |
| 열림 | 32 | Phase 0-4, File, Build/Edit, Measurement, Data, Utilities 잔여부 |
| 인계 | 3 | `P8-DATA-06`, `CARRY-01`, `CARRY-02` |
| 종료 재발 후보 | 12 | Phase 10 및 Phase 10-1 종료 항목 source-level 재발 scan 대상 |

## Closure Matrix

| ID | 기준선 상태 | Phase 11 실행 단위 | 현재 코드 근거 | Closure 기준 |
| --- | --- | --- | --- | --- |
| `P1-VAL-01` | 열림 | 11-1 | `src/windows/application/window_visibility_store.h:5,25,32`; `src/windows/application/window_visibility_store.cpp:28,55,129`; integrated plan `:1269` | `/settings/window_visibility.ini` 및 legacy key injection 예외를 11-1에서 source/manual 기준으로 닫거나 11-5에서 명시적 외부/수동 제외로 확정 |
| `P2-WIN-01` | 열림 | 11-1 | `src/windows/infrastructure/legacy_app_window_controller.cpp:12-40,43-67,70,76,80`; `src/app.h:252,259,266,273,280,287,294,301,309` | App/Window shell show/focus/progress registry ownership을 확인하고 legacy controller 경계를 종료 |
| `P3-WEB-01` | 열림 | 11-1 | `app/workbench/page.tsx:400,406,492`; Phase 3 result `:141-142` | web preload/cache-busting 경고를 현재 Next/Web shell 계약으로 재평가 후 종료 또는 명시적 보류 |
| `P3-UTIL-LOG-01` | 열림 | 11-1 | `src/ui/utilities/bz_plot_ui.cpp:64,207,218,231`; `src/utilities/application/brillouin_zone_service.cpp:74,76`; `src/utilities/domain/special_points.h:218,226,242,279-381` | BZ special point/lattice detection 반복 로그와 UI table 경계를 11-1 계약 scan에서 닫거나 11-4 BZ utility closure로 넘김 |
| `P4-WIN-01` | 열림 | 11-1 | `src/windows/application/layout_preset_service.h:13,61,72,75,88`; `src/windows/application/layout_preset_service.cpp:16-27,104-174`; `src/windows/application/focus_service.cpp:10,129,150` | Window application layer의 ImGui/DockBuilder 의존을 final boundary 기준으로 종료/예외화 |
| `P4-APP-01` | 열림 | 11-1 | `src/app.cpp:342-350,358,376,386-489,522-603,618,662-664`; `src/app.h:345,431,445,458` | App singleton/menu/window/file dialog/About/progress glue를 11-1에서 final App shell boundary로 정리 |
| `P5-FILE-01` | 열림 | 11-2 | `src/file/application/file_actions.cpp:15,19,23,27,31,35,36` | FileActions가 FileLoader singleton을 거치는 임시 facade인지 종료 가능한 boundary인지 11-2에서 확정 |
| `P5-FILE-02` | 열림 | 11-2 | `src/file/infrastructure/legacy_file_loader_adapter.h:16,23,24`; `src/file/infrastructure/legacy_file_loader_adapter.cpp:3,28-33,36-41`; `src/file_loader.cpp:843` | LegacyFileLoaderAdapter와 static/background entry 경계를 File 실행 단위에서 폐쇄 |
| `P5-FILE-03` | 열림 | 11-2 | `src/file/application/structure_import_coordinator.h:60`; `src/file_loader.cpp:403-422,474,487-488,618,627,638,653-672,842-846,933` | Structure import coordinator와 FileLoader transaction/progress/deferred state ownership을 종료 |
| `P5-FILE-04` | 열림 | 11-2 | `src/ui/file/export_warning_dialog.h:25`; `src/file_loader.h:91,213,220,299,303,318-319`; `src/file_loader.cpp:1988-2020,2061-2064,2087-2096` | XSF grid import popup/export warning popup 상태 소유를 File UI/application 경계로 정리 |
| `P5-FILE-05` | 열림 | 11-2 | `src/bind_function.cpp:9-26`; `src/file_loader.h:170,178,350,364-449`; `src/file_loader.cpp:842-846,943-1189,1201,1284,1502,1591,1673,1756,1839,1941,1968,1981` | WASM embind/background parse/apply callback/progress 계약을 11-2에서 baseline contract로 폐쇄 |
| `P5-FILE-06` | 열림 | 11-2 | `src/file_loader.h:301,311`; `src/file_loader.cpp:433,443,455,474,477-479,487-491,508-542,575-578,1222-1981` | FileLoader 내부 transaction/rollback/apply parse result 잔여부를 11-2에서 최종 정리 |
| `P5-FILE-07` | 열림 | 11-2 | `src/file/infrastructure/host_import_bridge.h:10,19-20,28,37,48`; `src/file/infrastructure/host_import_bridge.cpp:33-50,91,99,153,166,201,242-243`; `src/file/infrastructure/host_export_bridge.h:7-12,25`; `src/file/infrastructure/host_export_bridge.cpp:81-87,95,103,175-176`; `app/workbench/page.tsx:8,19-21,25,29-30,89,102,107,111,152,162-173` | Web/VSCode host import/export bridge, MemFS, postMessage, integrate API 계약을 11-2에서 폐쇄 |
| `P5-FILE-08` | 열림 | 11-2 | `src/file_loader.h:386,388,393,395,435,437,442,444`; `src/file_loader.cpp:97,105,1091-1106,1125-1141,1756-1807,1839-1890` | CIF/MOL callback naming and parse-apply split 잔여부를 11-2에서 정정/종료 |
| `P5-FILE-09` | 열림 | 11-2 | `src/file/application/file_format_registry.cpp:107,147,176,185` | File format detection/registry ownership을 11-2에서 최종 폐쇄 |
| `P5-FILE-10` | 열림 | 11-2 | `src/file/application/structure_export_coordinator.cpp:37,41,54,83,97-106,116-118,122,133,139-141`; `src/file/infrastructure/host_export_bridge.cpp:198,207,211` | Structure export/integrate XSF coordinator와 host bridge 계약을 11-2에서 폐쇄 |
| `CARRY-01` | 인계 | 11-2 | tracking doc `:105`; File 잔여부 `P5-FILE-01`~`P5-FILE-10` | Phase 8 inventory에서 File로 넘어온 잔여부를 11-2 File closure와 함께 중복 제거 |
| `P6-BE-01` | 열림 | 11-3 | `src/build/infrastructure/legacy_atoms_template_build_gateway.h:19,21-32`; `.cpp:11,14,18,30-35,38,42,50`; `src/build/application/build_actions.cpp:14,22-26,34-44` | Build gateway/facade와 AtomsTemplate coupling을 11-3에서 폐쇄 |
| `P6-BE-02` | 열림 | 11-3 | `src/ui/build/periodic_table_ui.h:47,160`; `.cpp:28-29,350`; `src/ui/build/bravais_lattice_ui.h:30,35,41,191`; `.cpp:47-48,448,471,508-530` | Build UI parent/AtomsTemplate dependency와 create/apply flow를 11-3에서 폐쇄 |
| `P6-BE-03` | 열림 | 11-3 | `src/atoms/atoms_template.h:621,624,630,633,636,1238-1239,1513`; `src/atoms/atoms_template.cpp:1313-1414,1698-1731,3126,3167-3174,3183,3223-3231,3275-3276,3352,3498` | AtomsTemplate build state and menus를 11-3에서 Build application boundary로 정리 |
| `P6-BE-04` | 열림 | 11-3 | `src/edit/infrastructure/legacy_atoms_template_edit_gateway.h:16,18-25`; `.cpp:11,14,18,32-48`; `src/edit/application/edit_actions.cpp:19,27-31,39-43,51-66` | Edit gateway/actions와 AtomsTemplate dependency를 11-3에서 폐쇄 |
| `P6-BE-05` | 열림 | 11-3 | `src/ui/edit/atom_editor_ui.h:41,54`; `.cpp:11,33-34,62-90,110,132,216-217,577-625,637-660,746-787,836-837,885-886`; `src/ui/edit/bond_ui.h:37,51`; `.cpp:20-21,54-55,72-73,111-112,138-139,170-173,199-202,233`; `src/ui/edit/cell_info_ui.h:34,47`; `.cpp:23-42` | Edit UI parent/gateway coupling과 selection/apply flow를 11-3에서 폐쇄 |
| `P6-BE-06` | 열림 | 11-3 | `src/build/application/build_service.cpp:9-29`; `src/edit/application/atom_edit_service.cpp:12`; `src/edit/application/cell_edit_service.cpp:12` | Build/Edit service extraction의 잔여 direct gateway 의존을 11-3에서 폐쇄 |
| `P6-BE-08` | 열림 | 11-3 | `src/atoms/atoms_template.h:75,79,1645-1655`; Build/Edit gateway and UI friend declarations | AtomsTemplate friend surface를 final residual 기준으로 제거/예외화 |
| `P7-MEAS-01` | 열림 | 11-3 | `src/atoms/atoms_template.h:267-280,317,332,1182-1188,1342,1358,1449-1482`; `src/atoms/atoms_template.cpp:667-670,2151-2154,3262-3333,3438-3499,3541,3572-3977,4187-4238,4281,4342,4414,4458-4927,5258-5261,5810-5836`; `src/measurement/infrastructure/legacy_atoms_template_measurement_gateway.h:21,24`; `.cpp:19-20,24,31-36,69` | Measurement state/mode/selection coupling을 11-3에서 application boundary로 정리 |
| `P7-MEAS-02` | 열림 | 11-3 | `src/ui/measurement/measurement_overlay_panel.h:18,27,73-77`; `.cpp:13-15,93`; `src/measurement/infrastructure/vtk_measurement_actor_factory.h:29`; `.cpp:63,92,150,172,198,210,242,281,307,336,366,397,402,408,416,434,445`; `src/measurement/infrastructure/vtk_measurement_overlay_session.h:61-153`; `.cpp:28-249,259-400,406-627`; `src/viewer/infrastructure/vtk_scene_gateway.h:29,46,53,58,60` | Measurement overlay UI/session/actor factory and viewer scene gateway boundary를 11-3에서 폐쇄 |
| `P7-MEAS-04` | 열림 | 11-3 | `src/atoms/atoms_template.cpp:3565-3605,3720,3751-3767,3844-3908,3961,4171-4172,4270-4271,4329-4330,4399-4400,4421-4449,4475-4494`; `src/vtk_viewer.cpp:2418-2452,2667-2693`; `src/vtk_viewer.h:222,247,305,320` | Measurement render/update/reset flows and VtkViewer scene interaction을 11-3에서 최종 폐쇄 |
| `P8-DATA-01` | 열림 | 11-4 | `src/atoms/atoms_template.h:377,639,642,645,1211`; `src/atoms/atoms_template.cpp:657-658,692,1422-1437,1473-1474,1516-1519,1537-1571,1593,1606`; `src/data/infrastructure/legacy_atoms_template_data_gateway.h:16-24`; `.cpp:68-89` | Data actions/gateway and AtomsTemplate data coupling을 11-4에서 폐쇄 |
| `P8-DATA-02` | 열림 | 11-4 | `src/atoms/ui/charge_density_ui.h:472-477,506-514,519-522,543,566,578,580,617-633,666-724,729-742,795-805,808-827,845-853,858-930`; `.cpp:256-333,382-430,1915-1935,3078-3107,3496-3509,3522-3548,3719-3998,4062-4151` | Charge density UI/data/service coupling을 11-4에서 폐쇄 |
| `P8-DATA-05` | 열림 | 11-4 | `src/model_tree.cpp:257-286,1238-1265,1384-1443,1481-1552,1572-1669,1717-1780,1801-2072,2108,2319` | ModelTree DataActions/cross-feature visibility coupling을 11-4에서 폐쇄 |
| `P8-DATA-06` | 인계 | 11-4 | `src/utilities/application/brillouin_zone_service.cpp:24,30-38,52,55-57`; `src/utilities/application/brillouin_zone_visibility_gateway.h:24,34,41`; `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.h:59,61-64`; `.cpp:187,199-207`; `src/atoms/atoms_template.h:1192,1265,1327,1485,1598-1608`; `.cpp:1886,1991-2003,2358-2371,3592,4418-4457` | BZ visibility가 Data/Utilities 경계에 걸친 인계 항목이므로 11-4에서 `P9-UTIL-07`과 함께 폐쇄 |
| `CARRY-02` | 인계 | 11-4 | tracking doc `:106`; `P8-DATA-06` 및 `P9-UTIL-07` scan 근거 | BZ/Data/Utilities 교차 인계 잔여부를 11-4에서 중복 제거 |
| `P9-UTIL-01` | 열림 | 11-4 | `src/atoms/atoms_template.h:627,752-753,1572-1608,1640,1655`; `src/atoms/atoms_template.cpp:651,1349-1354,2212-2228,2337-2371`; `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.cpp:37-58`; `src/ui/utilities/bz_plot_ui.cpp:17-21,29,39-48,132-168,207` | Utilities/BZ action state and AtomsTemplate gateway coupling을 11-4에서 폐쇄 |
| `P9-UTIL-05` | 열림 | 11-1, 11-4 | `src/app.cpp:441-444,551-553`; `src/utilities/application/utilities_actions.cpp:24-40`; `src/utilities/application/utilities_window_controller.cpp:11-14`; `src/ui/menu/main_menu_bar.cpp:277` | Window opening/menu glue는 11-1에서 확인하고 Utilities ownership은 11-4에서 최종 폐쇄 |
| `P9-UTIL-07` | 열림 | 11-4 | `src/utilities/application/brillouin_zone_service.cpp:24,30-38,52,55-57`; `src/utilities/application/brillouin_zone_visibility_gateway.h:24,34,41`; `src/utilities/infrastructure/legacy_atoms_template_utilities_gateway.cpp:187,199-207`; `src/atoms/atoms_template.cpp:1991-2003,2358-2371,4418-4457` | BZ visibility/camera/render cross-boundary closure를 11-4에서 `P8-DATA-06`과 함께 종료 |

## Phase 10 / 10-1 Closed Residual Recurrence Scan

| 종료 항목 | 현재 source-level scan 결과 | 판정 |
| --- | --- | --- |
| `P6-BE-07` | `App::UiScale`/`App::TextBaseWidth` 직접 hit는 `src/ui/common/ui_metrics.cpp:16,20` 및 header `:24,29`로 제한됨. Build UI/Application 직접 재발 없음. | 재발 없음 |
| `P7-MEAS-03` | Phase 10-1 forbidden actor scan 파일은 `No matches`. 현재 scan에서도 actor factory/session은 `src/measurement/infrastructure/*`에 남아 있음. | 재발 없음 |
| `P7-MEAS-05` | Measurement application 및 viewer domain에서 `vtkActor`/`vtkRenderer` concrete exposure 없음. `src/viewer/domain/picking_result.h:6`은 DTO comment. | 재발 없음 |
| `P7-MEAS-06` | Phase 10-1 forbidden API scan 파일은 `No matches`. 현재 scan에서 old `AddMeasurementOverlay`/`RemoveMeasurementOverlay`/`measurementOverlay` API 문자열 없음. | 재발 없음 |
| `P7-MEAS-07` | `MeasurementActions` hit는 `src/viewer/application/viewer_input_dispatcher.cpp:12,16,21,25,30,34`에 제한됨. `src/vtk_viewer.cpp` 직접 재발 없음. | 재발 없음 |
| `P8-DATA-03` | Data renderers는 `DefaultVtkSceneGateway()`를 사용함: `charge_density_renderer.cpp:42-43`, `magnetization_arrow_renderer.cpp:34-35`. Direct `VtkViewer::Instance` 재발 없음. | 재발 없음 |
| `P8-DATA-04` | Mesh volume visibility는 `src/mesh/application/*` service와 `src/mesh/infrastructure/*` gateway에 남아 있고 호출부는 gateway를 경유함. | 재발 없음 |
| `P9-UTIL-02` | Utilities application/domain에서 VTK concrete exposure 없음. VTK concrete는 infrastructure/session 쪽에 제한됨. | 재발 없음 |
| `P9-UTIL-03` | BZ plot VTK session은 `src/utilities/infrastructure/vtk_brillouin_zone_plot_session.cpp`에 제한됨. | 재발 없음 |
| `P9-UTIL-04` | Utilities application/domain scan에서 concrete viewer/VTK 의존 재발 없음. | 재발 없음 |
| `P9-UTIL-06` | Viewer toolbar는 `ViewerActions`를 호출하고 direct `VtkViewer::Instance`는 `src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp`에 제한됨. | 재발 없음 |
| `P9-UTIL-08` | `src/utilities/brillouin_zone` 경로 없음. old BZPlotLayer source folder 재발 없음. | 재발 없음 |

## Execution Handoff

| 실행 단위 | 처리 대상 |
| --- | --- |
| 11-1 | `P1-VAL-01`, `P2-WIN-01`, `P3-WEB-01`, `P3-UTIL-LOG-01`, `P4-WIN-01`, `P4-APP-01`, `P9-UTIL-05`의 App/Window/menu 열림 경계 |
| 11-2 | `P5-FILE-01`~`P5-FILE-10`, `CARRY-01` |
| 11-3 | `P6-BE-01`~`P6-BE-06`, `P6-BE-08`, `P7-MEAS-01`, `P7-MEAS-02`, `P7-MEAS-04` |
| 11-4 | `P8-DATA-01`, `P8-DATA-02`, `P8-DATA-05`, `P8-DATA-06`, `P9-UTIL-01`, `P9-UTIL-05`, `P9-UTIL-07`, `CARRY-02` |
| 11-5 | Phase 11 final verification, About/results/docs status closure, 외부/수동 제외 잔여부 최종 판정 |

## Non-Decisions

- 이 문서는 Phase 11-0 baseline inventory이며 Phase 11 completed 판정을 포함하지 않는다.
- build/smoke/test 실행 결과가 아니며 source-level scan 기반이다.
- 기능 코드 변경 또는 리팩토링 실행은 포함하지 않는다.
