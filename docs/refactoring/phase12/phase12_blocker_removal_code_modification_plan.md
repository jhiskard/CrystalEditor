# Phase 12 Blocker 제거 코드 수정 계획서

작성일: 2026-09-16

상태: P12-L 이후 blocker 재개용 실행 계획.

대상 blocker:

- `P12-BLOCKER-FINAL-BOUNDARY-001`

관련 결과서:

- `docs/refactoring/phase12/results/phase12_code_modification_result.md`

관련 최종 inventory:

- `docs/refactoring/phase12/inventories/final_source_tree_after_phase12.md`
- `docs/refactoring/phase12/inventories/final_contract_scan_after_phase12.md`

관련 로그:

- `docs/refactoring/phase12/logs/after_p12_l_final/`

## 1. 목적

이 문서는 기존 `docs/refactoring/phase12_code_modification_detailed_work_plan.md`와 별도로 작성하는 P12-L blocker 제거용 코드 수정 계획서다.

목표는 Phase 12를 완료 상태로 전환하기 위해 P12-L에서 확인된 모든 boundary 잔류를 제거하는 것이다.

여기서 "잔류 파일 제거"는 active source 파일을 무조건 삭제한다는 뜻이 아니다. P12-L scan에서 잔류 파일로 잡히지 않도록 다음 의존을 제거하는 것을 뜻한다.

- `src/ui`에서 concrete `*/infrastructure/*` 직접 include 제거.
- application/domain에서 VTK type 직접 include 제거.
- application/domain에서 `VtkViewer::Instance()`, `App::Instance()`, `FileLoader::Instance()`, `AtomsTemplate::Instance()` 직접 호출 제거.
- 기존 host/build/file bridge 계약은 유지.

## 2. 현재 검증 전제

사용자 확인 기준:

- 현 시점에서 web/vscode 빌드 후 수동 기능검증 결과, 특이사항 없음.

이 확인은 P12-M 이후 변경 작업의 기준선으로 사용한다. 단, P12-M 이후 실제 코드가 다시 변경되므로 최종 완료 전에는 web/vscode build와 수동 smoke를 다시 수행해야 한다.

P12-L 자동 검증 기준:

- root active source: PASS.
- old root/non-target path 제거: PASS.
- CMake source list/source existence: PASS.
- web WASM build: PASS.
- vscode WASM build: PASS.
- host/artifact contract scan: PASS.
- final source boundary: FAIL.

## 3. 우선순위와 계약

P12-M 이후 작업은 이 문서를 실행 계획으로 사용한다. 다만 아래 계약은 기존 Phase 12 상세 계획서를 계속 따른다.

- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않는다.
- `src/main.cpp`, `src/bind_function.cpp` host exception은 유지한다.
- web/vscode build target split은 유지한다.
- `createViewer(config)`, `callMain`, `_onBrowserResize`, `FS/WORKERFS`, `_malloc/_free`, `HEAPU8`, `window.VtkModule`, `initIdbfs` 계약을 유지한다.
- embind API, File import/export bridge, `/api/integrate-xsf`, parent/opener `postMessage` 계약을 유지한다.
- user-looking dirty worktree 변경은 되돌리지 않는다.
- 각 패키지는 `읽기 -> 수정 -> CMake 갱신 -> scan -> build 가능 시 build -> 결과서 갱신 -> 남은 작업계획 보정 판단` 순서로 수행한다.

## 4. P12-L 잔류 전체 목록

아래 목록은 P12-L의 `ui_infrastructure_residual_scan.log`, `application_domain_singleton_scan.log`, `application_domain_vtk_emscripten_scan.log`에서 확인된 잔류를 파일 단위로 중복 제거한 것이다.

| 파일 | 잔류 유형 | 담당 패키지 |
| --- | --- | --- |
| `src/mesh/application/mesh_manager.cpp` | application layer의 VTK include, `VtkViewer::Instance()` | P12-M |
| `src/mesh/application/mesh_manager.h` | application public header의 VTK type 노출 | P12-M |
| `src/ui/windows/model_tree_window.cpp` | mesh/atoms infrastructure 직접 include | P12-N |
| `src/ui/windows/mesh_detail_window.cpp` | P12-M에서 transitive include 제거 후 드러난 mesh infrastructure 직접 include | P12-N |
| `src/ui/windows/mesh_group_detail_window.cpp` | mesh infrastructure 직접 include | P12-N |
| `src/ui/build/bravais_lattice_ui.cpp` | atoms infrastructure 직접 include | P12-O |
| `src/ui/build/periodic_table_ui.cpp` | atoms infrastructure 직접 include | P12-O |
| `src/ui/edit/atom_editor_ui.cpp` | atoms infrastructure 직접 include | P12-O |
| `src/ui/edit/bond_ui.cpp` | atoms infrastructure 직접 include | P12-O |
| `src/ui/edit/cell_info_ui.cpp` | atoms infrastructure 직접 include | P12-O |
| `src/ui/viewer/toolbar.cpp` | atoms infrastructure 직접 include | P12-O |
| `src/ui/data/charge_density_window.cpp` | atoms/data/mesh infrastructure 직접 include | P12-P |
| `src/ui/data/charge_density_window.h` | atoms/data infrastructure 직접 include | P12-P |
| `src/ui/app_shell/app_runtime.cpp` | atoms infrastructure 직접 include | P12-Q |

## 5. 공통 검증 명령

각 패키지 후 로그는 `docs/refactoring/phase12/logs/after_<package_id>/` 아래에 저장한다.

필수 scan:

```powershell
git status --short --untracked-files=all
Get-ChildItem src -File | Where-Object { $_.Extension -in '.h','.hpp','.cpp','.cxx' } | Sort-Object Name
Test-Path src/atoms/atoms_template.cpp
Test-Path src/atoms/atoms_template.h
Test-Path src/atoms/ui
Test-Path src/build/infrastructure
Test-Path src/edit/infrastructure
Test-Path src/windows/infrastructure
Test-Path src/utilities/domain
Test-Path src/utilities/infrastructure
Test-Path src/viewer/domain
Test-Path src/ui/common
Test-Path src/icon
rg -n "infrastructure/legacy_|/infrastructure/" src/ui
rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src/build/application src/build/domain src/edit/application src/edit/domain src/windows/application src/windows/domain src/data/application src/data/domain src/measurement/application src/measurement/domain src/viewer/application src/atoms/domain src/file/application src/file/domain src/mesh/application src/mesh/domain src/settings/application src/utilities/application
rg -n "#include <vtk|vtkSmartPointer|vtkActor|vtkTransform|EM_ASM|EM_JS|emscripten" src/build/application src/build/domain src/edit/application src/edit/domain src/windows/application src/windows/domain src/data/application src/data/domain src/measurement/application src/measurement/domain src/viewer/application src/atoms/domain src/file/application src/file/domain src/mesh/application src/mesh/domain src/settings/application src/utilities/application
rg -n "#include <imgui|ImGui::|DockBuilder|ImGuiID|ImGuiDock" src/build/application src/build/domain src/edit/application src/edit/domain src/windows/application src/windows/domain src/data/application src/data/domain src/measurement/application src/measurement/domain src/viewer/application src/atoms/domain src/file/application src/file/domain src/mesh/application src/mesh/domain src/settings/application src/utilities/application
rg -n "webassembly/src/(app|file_loader|vtk_viewer|model_tree|mesh|mesh_manager|mesh_detail|mesh_group|mesh_group_detail|font_manager|test_window|lcrs_tree)\.(cpp|h|hpp|cxx)|webassembly/src/atoms/atoms_template\.(cpp|h|hpp|cxx)|webassembly/src/atoms/ui/" CMakeLists.txt
rg -n "webassembly/src/(build/infrastructure|edit/infrastructure|windows/infrastructure|utilities/domain|utilities/infrastructure|viewer/domain|ui/common|icon)(/|\.(cpp|h|hpp|cxx))" CMakeLists.txt
git diff --check
```

CMake source existence scan:

```powershell
rg -o "webassembly/src/[^ )\"']+\.(cpp|cxx|cc|c|h|hpp)" CMakeLists.txt
```

Build:

```powershell
$env:BUILD_TARGET = "web"
cmd /c ".\build-wasm-windows.bat"

$env:BUILD_TARGET = "vscode"
cmd /c ".\build-wasm-windows.bat"
```

Artifact contract scan:

- web: `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`.
- vscode: `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`.
- import/export: `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground`, `exportFile`, `Blob`.
- integrate: `/api/integrate-xsf`, `postMessage`, `parent`, `opener`.

`opener`는 WASM artifact가 아니라 Next.js host shell source owner인 `app/workbench/page.tsx`, `app/api/integrate-xsf/route.ts`에서 확인한다.

## 6. P12-M: Mesh application boundary 해체

목표:

- `src/mesh/application/mesh_manager.cpp`, `src/mesh/application/mesh_manager.h`가 더 이상 VTK type, VTK include, `VtkViewer::Instance()`를 직접 소유하지 않게 한다.
- mesh application은 UI와 다른 application layer가 호출할 수 있는 VTK-free facade와 DTO만 제공한다.
- VTK actor/dataset/viewer coupling은 `src/mesh/infrastructure` 또는 viewer gateway 뒤로 이동한다.

수정 후보:

- `src/mesh/application/mesh_manager.cpp`
- `src/mesh/application/mesh_manager.h`
- `src/mesh/application/mesh_volume_settings_gateway.h`
- `src/mesh/infrastructure/mesh.cpp`
- `src/mesh/infrastructure/mesh.h`
- `src/mesh/infrastructure/mesh_group.cpp`
- `src/mesh/infrastructure/mesh_group.h`
- 새 파일 후보:
  - `src/mesh/domain/mesh_descriptor.h`
  - `src/mesh/domain/mesh_tree_item.h`
  - `src/mesh/application/mesh_tree_actions.*`
  - `src/mesh/application/mesh_tree_query_service.*`
  - `src/mesh/application/mesh_scene_gateway.h`
  - `src/mesh/infrastructure/mesh_scene_runtime.*`
  - `src/mesh/infrastructure/vtk_mesh_scene_gateway.*`

작업:

1. 현재 `MeshManager`의 public API를 VTK-free API와 VTK-bound API로 분류한다.
2. `vtkSmartPointer<vtkDataSet>`, `vtkActor`, `vtkActor2D`, `vtkScalarBarActor`가 public application header에 드러나지 않게 한다.
3. mesh import/render 등록처럼 VTK object가 필요한 경로는 infrastructure gateway로 옮긴다.
4. tree query, visibility toggle, delete, clear, selected mesh id, volume setting 조회는 application facade와 domain DTO로 제공한다.
5. 기존 호출 안정성이 필요한 경우 `MeshManager` 이름은 VTK-free application facade로 유지할 수 있다. 단 application source/header에는 VTK include와 `VtkViewer::Instance()`가 없어야 한다.
6. CMake source list를 새 파일에 맞게 갱신한다.

완료 기준:

- `rg -n "#include <vtk|vtkSmartPointer|vtkActor|vtkTransform|VtkViewer::Instance" src/mesh/application src/mesh/domain`: no match.
- `rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src/mesh/application src/mesh/domain`: no match.
- 기존 mesh import, tree, volume control 호출자는 compile된다.
- `src/ui` direct infrastructure scan은 아직 남을 수 있지만, `mesh_manager.*`는 잔류 파일 목록에서 제거된다.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_m_mesh_application_boundary/`

계획 보정 판단:

- `계획 유지 / 계획 보정 필요 / Blocker` 중 하나를 결과서에 기록한다.

## 7. P12-N: ModelTree/Mesh UI boundary 해체

목표:

- `src/ui/windows/model_tree_window.cpp`, `src/ui/windows/mesh_detail_window.cpp`, `src/ui/windows/mesh_group_detail_window.cpp`에서 mesh/atoms infrastructure 직접 include를 제거한다.
- Model Tree, MeshDetail, MeshGroupDetail UI는 application facade와 domain DTO만 사용한다.

수정 후보:

- `src/ui/windows/model_tree_window.cpp`
- `src/ui/windows/model_tree_window.h`
- `src/ui/windows/mesh_detail_window.cpp`
- `src/ui/windows/mesh_detail_window.h`
- `src/ui/windows/mesh_group_detail_window.cpp`
- `src/ui/windows/mesh_group_detail_window.h`
- `src/mesh/application/*`
- `src/data/application/*`
- `src/measurement/application/*`
- `src/windows/application/*`

새 파일 후보:

- `src/mesh/application/mesh_tree_presenter.*`
- `src/mesh/application/mesh_detail_actions.*`
- `src/mesh/application/mesh_group_detail_actions.*`
- `src/data/application/grid_visibility_actions.*`
- `src/windows/application/model_tree_focus_actions.*`

작업:

1. `model_tree_window.cpp`에서 `mesh/infrastructure/legacy_mesh_volume_settings_gateway.h`, `atoms/infrastructure/atoms_scene_runtime.h`, `atoms/infrastructure/bond_manager.h`, `atoms/infrastructure/atom_manager.h` 직접 include를 제거한다.
2. structure/atom/bond/unit cell/measurement/grid visibility와 delete action을 application facade로 이동한다.
3. UI table row 구성에 필요한 값은 DTO snapshot으로 가져온다.
4. `mesh_detail_window.cpp`에서 `mesh/infrastructure/mesh.h` 직접 include를 제거하고 mesh detail snapshot/action facade를 사용한다.
5. `mesh_group_detail_window.cpp`에서 `mesh/infrastructure/mesh.h` 직접 include를 제거하고 group detail snapshot/action facade를 사용한다.
6. UI는 ImGui rendering과 command dispatch만 소유한다.

완료 기준:

- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui/windows`: no match.
- Model Tree, MeshDetail, MeshGroupDetail UI가 compile된다.
- XSF/CHGCAR child grid visibility propagation과 volume control 계약이 유지된다.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_n_model_tree_mesh_ui_boundary/`

## 8. P12-O: Build/Edit/Toolbar atoms UI boundary 해체

목표:

- Build/Edit/Toolbar UI에서 atoms infrastructure 직접 include를 제거한다.
- atom/bond/cell 상태 조회와 변경은 build/edit/viewer application facade를 경유한다.

수정 후보:

- `src/ui/build/bravais_lattice_ui.cpp`
- `src/ui/build/periodic_table_ui.cpp`
- `src/ui/edit/atom_editor_ui.cpp`
- `src/ui/edit/bond_ui.cpp`
- `src/ui/edit/cell_info_ui.cpp`
- `src/ui/viewer/toolbar.cpp`
- `src/build/application/*`
- `src/edit/application/*`
- `src/viewer/application/*`
- `src/atoms/infrastructure/*`

새 파일 후보:

- `src/build/application/build_atoms_view_model.*`
- `src/edit/application/atom_edit_view_model.*`
- `src/edit/application/bond_edit_view_model.*`
- `src/edit/application/cell_edit_view_model.*`
- `src/viewer/application/unit_cell_view_actions.*`

작업:

1. `cell_manager`, `atom_manager`, `bond_manager`, `atoms_scene_runtime` include가 UI source에 노출되는 지점을 기능별 application facade로 대체한다.
2. 좌표 변환, cell matrix 조회, inverse matrix 계산은 edit/build application service 또는 atoms domain pure helper로 이동한다. UI는 infrastructure helper를 직접 호출하지 않는다.
3. atom table, bond controls, cell edit controls는 view-model snapshot을 받아 렌더링한다.
4. renderer update, batch guard, surrounding atom/bond 재생성은 edit/build application action으로 위임한다.
5. Toolbar의 unit cell 관련 동작은 viewer/data/build application action으로 위임한다.

완료 기준:

- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui/build src/ui/edit src/ui/viewer`: no match.
- Build/Edit atom, bond, cell workflow가 compile된다.
- Toolbar visibility/action 계약이 유지된다.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_o_build_edit_toolbar_boundary/`

## 9. P12-P: Charge Density/Data UI boundary 해체

목표:

- `src/ui/data/charge_density_window.cpp`, `src/ui/data/charge_density_window.h`에서 atoms/data/mesh infrastructure 직접 include를 제거한다.
- CHGCAR parsing, charge density rendering, slice PNG bridge, magnetization renderer, mesh volume sync는 data application facade와 infrastructure gateway 뒤로 이동한다.

수정 후보:

- `src/ui/data/charge_density_window.cpp`
- `src/ui/data/charge_density_window.h`
- `src/data/application/charge_density_service.*`
- `src/data/application/slice_view_service.*`
- `src/data/application/magnetization_arrow_service.*`
- `src/data/application/data_window_controller.*`
- `src/data/infrastructure/charge_density_renderer.*`
- `src/data/infrastructure/magnetization_arrow_renderer.*`
- `src/data/infrastructure/slice_png_export_bridge.*`
- `src/data/infrastructure/atoms_scene_data_gateway.*`
- `src/mesh/application/volume_display_settings_service.*`

새 파일 후보:

- `src/data/application/charge_density_window_controller.*`
- `src/data/application/charge_density_view_model.*`
- `src/data/application/slice_png_export_port.h`
- `src/data/infrastructure/emscripten_slice_png_exporter.*`
- `src/data/infrastructure/charge_density_render_gateway.*`
- `src/data/infrastructure/chgcar_grid_loader.*`

작업:

1. `charge_density_window.h`에서 `chgcar_parser.h`, `magnetization_arrow_renderer.h` 직접 include를 제거하고 application/domain DTO만 노출한다.
2. UI 내부 state 중 renderer/session ownership에 해당하는 멤버는 application controller 또는 infrastructure gateway로 이동한다.
3. CHGCAR parse result와 grid DTO 변환은 data application service가 담당한다.
4. PNG download는 `SlicePngExportPort`를 통해 호출하고 Emscripten 구현은 data infrastructure에 둔다.
5. mesh volume setting sync는 mesh application facade를 통해 수행한다.
6. UI는 tab/panel rendering, input state, command dispatch만 소유한다.

완료 기준:

- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui/data`: no match.
- `rg -n "EM_ASM|EM_JS|emscripten|HEAPU8" src/ui/data`: no match.
- CHGCAR, XSF DATAGRID, 2D Slice, PNG export, Magnetization Arrow build가 유지된다.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_p_charge_density_data_ui_boundary/`

분할 기준:

- 이 패키지가 너무 커지면 계획서를 먼저 보정한 뒤 `P12-P1: Data controller/service 분리`, `P12-P2: renderer/PNG infrastructure gateway 분리`로 나눈다.

## 10. P12-Q: App shell composition boundary 해체

목표:

- `src/ui/app_shell/app_runtime.cpp`에서 atoms infrastructure 직접 include를 제거한다.
- App shell은 frame-level UI orchestration만 담당하고 feature concrete runtime은 application facade 또는 composition context를 통해 접근한다.

수정 후보:

- `src/ui/app_shell/app_runtime.cpp`
- `src/ui/app_shell/app_runtime.h`
- `src/ui/app_shell/window_render_orchestrator.*`
- `src/build/application/*`
- `src/edit/application/*`
- `src/data/application/*`
- `src/measurement/application/*`
- `src/utilities/application/*`
- `src/viewer/application/*`

새 파일 후보:

- `src/ui/app_shell/feature_runtime_context.h`
- `src/ui/app_shell/window_render_orchestrator.*`
- `src/windows/application/feature_window_registry.*`

작업:

1. `app_runtime.cpp`의 `atoms/infrastructure/atoms_scene_runtime.h` 직접 include를 제거한다.
2. build/edit/data/measurement/utilities window rendering 진입점은 application facade 또는 UI wrapper를 통해 호출한다.
3. App shell이 singleton concrete runtime을 직접 소유하거나 조회하는 경로를 composition context로 한정한다.
4. About dialog 상태는 P12-M 이후 작업 진행 중에는 `blocker removal in progress` 또는 동등한 상태로 유지하고, P12-R 자동 검증 성공 시 `manual test pending`으로 바꾼다.

완료 기준:

- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui/app_shell`: no match.
- App frame loop, menu/window orchestration, focus/layout reset build가 유지된다.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_q_app_shell_composition_boundary/`

## 11. P12-R: 최종 blocker close 검증

목표:

- `P12-BLOCKER-FINAL-BOUNDARY-001`을 닫고 Phase 12를 완료 상태로 전환한다.

작업:

1. P12-L의 모든 final scan을 재수행한다.
2. `rg -n "infrastructure/legacy_|/infrastructure/" src/ui`가 no match인지 확인한다.
3. application/domain singleton refined scan이 no match인지 확인한다.
4. application/domain VTK/Emscripten refined scan이 no match인지 확인한다.
5. CMake source list/source existence를 확인한다.
6. web/vscode WASM build를 모두 수행한다.
7. artifact contract scan을 수행한다.
8. `docs/refactoring/phase12/inventories/final_source_tree_after_phase12.md`를 blocker resolved 상태로 갱신한다.
9. `docs/refactoring/phase12/inventories/final_contract_scan_after_phase12.md`를 PASS 상태로 갱신한다.
10. `docs/refactoring/phase12/results/phase12_code_modification_result.md`에 P12-R 결과와 blocker close 판단을 기록한다.
11. About dialog를 자동 검증 성공 후 `manual test pending`으로 갱신한다.
12. 수동 smoke 완료 후 특이사항이 없으면 About dialog와 결과서를 `completed` 상태로 갱신한다.

완료 기준:

- root active source는 `src/main.cpp`, `src/bind_function.cpp`만 남는다.
- old root/non-target path는 존재하지 않는다.
- CMake old root/non-target scan은 no match다.
- UI infrastructure residual scan은 no match다.
- application/domain singleton refined scan은 no match다.
- application/domain VTK/Emscripten refined scan은 no match다.
- web/vscode build가 PASS다.
- artifact contract scan이 PASS다.
- 수동 smoke 결과가 특이사항 없음으로 기록된다.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/`

## 12. 수동 기능검증 항목

P12-R 자동 검증 후 다음 수동 smoke를 수행하고 결과서에 기록한다.

- About dialog가 Phase 12 최종 상태를 표시한다.
- web build에서 `createViewer(config)`, `window.VtkModule`, `initIdbfs`, Large font preset, `Open Structure File` 표시가 유지된다.
- vscode build에서 `callMain`, `_onBrowserResize`, Small font preset, `Open Structure File` 숨김이 유지된다.
- Browser/MemFS direct import와 chunk import가 모두 동작한다.
- XSF, XSF Grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF import routing이 기존과 동등하다.
- export가 VSCode `exportFile` 또는 browser Blob fallback으로 동작한다.
- `/api/integrate-xsf`와 parent/opener `postMessage` bridge가 동작한다.
- Mesh tree/model tree, mesh detail, group detail, volume controls가 동작한다.
- Charge Density, 2D Slice, Magnetization Arrow UI가 동작한다.
- Build/Edit atom, bond, cell workflow가 renderer와 동기화된다.
- Measurement picking, overlay, list visibility/delete가 동작한다.
- BZ mode 진입/복귀 시 Unit Cell visibility가 진입 전 상태로 복원된다.

## 13. Blocker 재발 기준

다음 중 하나라도 발생하면 결과서에 새 blocker 또는 기존 blocker 지속으로 기록하고 멈춘다.

- web 또는 vscode build가 실패하고 현재 패키지에서 해결할 수 없다.
- host/artifact contract marker가 사라진다.
- UI direct infrastructure include를 제거하려면 사용자 확인 없는 기능 삭제가 필요하다.
- application/domain VTK/singleton 제거가 구조 변경 범위를 넘어 수동 검증 기준을 다시 정의해야 한다.
- user-looking dirty change와 충돌해 의도 판단 없이 진행할 수 없다.

## 14. 결과서 기록 규칙

각 패키지 종료 후 `docs/refactoring/phase12/results/phase12_code_modification_result.md`에 다음 양식으로 기록한다.

- 패키지 ID.
- 접수 ID.
- 결과.
- 로그 디렉터리.
- 소스 변경.
- 완료 확인.
- 계약 보존.
- 기대 잔류 또는 blocker.
- 검증.
- 수동 게이트.
- 계획 보정 판단.

`남은 작업계획 수정 필요 여부`는 반드시 `없음`, `있음`, `Blocker` 중 하나로 기록한다.

## 15. 커밋 기준

권장 커밋 단위:

- `P12-M` 완료 후 커밋 가능.
- `P12-N`과 `P12-O`는 UI boundary 변경 폭이 크므로 각각 커밋한다.
- `P12-P`는 분할 시 각 분할 단위로 커밋한다.
- `P12-Q`와 `P12-R`은 최종 검증 전후로 분리 커밋한다.

커밋 전 필수:

- 관련 패키지 결과서 갱신.
- 로그 저장.
- `git diff --check` PASS.
- 가능한 경우 web/vscode build PASS.
