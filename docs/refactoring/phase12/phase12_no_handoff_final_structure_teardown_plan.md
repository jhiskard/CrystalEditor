# Phase 12 실행 계획서 - No-Handoff 최종 구조 잔여부 해체

작성일: 2026-09-10

상태: 도입 확정, 실행 전 계획.

## 1. 도입 판단

Phase 12는 도입한다.

근거:

- `docs/refactoring/phase12/logs/baseline_root_src_files.log` 기준, `src/main.cpp`와 `src/bind_function.cpp`를 제외한 다수의 root active `.cpp/.h` 파일이 남아 있다.
- `docs/refactoring/phase12/logs/baseline_non_target_paths.log` 기준, `src/atoms/ui`가 아직 존재한다.
- `docs/refactoring/phase12/logs/baseline_cmake_root_source_refs.log`와 `baseline_cmake_non_target_path_refs.log` 기준, CMake source list는 root legacy 파일과 `src/atoms/ui/charge_density_ui.cpp`를 계속 빌드한다.
- `docs/refactoring/phase12/logs/baseline_singleton_scan.log` 기준, `FileLoader::Instance`, `AtomsTemplate::Instance`, `VtkViewer::Instance`, `App::Instance` 호출이 root legacy, target infrastructure adapter, 일부 application/domain 경계에 남아 있다.
- `docs/refactoring/phase12/logs/baseline_emscripten_scan.log`와 `baseline_host_contract_scan.log` 기준, Emscripten/host 계약 지점이 `src/app.*`, `src/file_loader.*`, `src/vtk_viewer.*`, `src/atoms/ui/charge_density_ui.*`, `src/bind_function.cpp`, `app/workbench/page.tsx`에 걸쳐 있어 단일 Phase 11 마무리 작업으로 처리하기에는 회귀 위험이 크다.

따라서 Phase 12는 Phase 11 이후의 선택적 정리가 아니라, 최종 목표 디렉터리 구조 달성을 위한 필수 단계다.

## 2. No-Handoff 원칙

Phase 12의 목표는 Phase 11에서 유지하기로 한 Build Target 및 Host 계약을 깨지 않으면서 목표 디렉터리 구조 밖 잔여부를 모두 해체하는 것이다.

No-handoff는 다음을 의미한다.

- 기존 Phase 13 후보는 Phase 12 작업 ID와 완료 기준에 흡수한다.
- Phase 12 결과서에 `Phase 13 인계` 항목을 만들지 않는다.
- 잔여 active source는 `이동 완료`, `삭제 완료`, `Host 계약 예외` 중 하나로 닫는다.
- 기술 blocker가 확인되면 Phase 12 안에서 blocker로 멈추고 원인, 해소 조건, 계약 보호 방법을 기록한다. 다른 Phase로 넘기지 않는다.

Host 계약 예외:

- `src/main.cpp`: Emscripten main loop, GLFW/ImGui/VTK bootstrap, VSCode resize bridge의 `g_window` 소유.
- `src/bind_function.cpp`: embind public API 이름 등록 지점.

보존 예외:

- `src_260617_0.0.3`
- `src_260706_0.0.4`
- `src_260803_0.0.4_doxygen`

위 reference snapshot은 Phase 12 삭제 또는 이동 대상이 아니다.

## 3. 유지 계약

Phase 12의 모든 작업은 다음 계약을 유지한다.

- web build: `BUILD_TARGET=web`, pthread/shared-memory flags, modular output, `createViewer(config)`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`.
- vscode build: `BUILD_TARGET=vscode`, non-modular output, `callMain`, `_onBrowserResize`, `g_window`, `FS`, `WORKERFS`.
- embind public API: `initIdbfs`, `saveImGuiIniFile`, `loadImGuiIniFile`, `loadArrayBuffer`, `loadChgcarFile`, `handleXSFGridFile`, `handleStructureFile`, `writeChunk`, `closeFile`, `processFileInBackground`, `showProgressPopup`, `setProgressPopupText`.
- File import bridge: MemFS/WORKERFS routing, chunk upload, `handleStructureFile(fileName)`, `loadArrayBuffer(fileName, true)`, progress popup order.
- File export bridge: `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`, browser `Blob` fallback.
- XSF integrate bridge: `/api/integrate-xsf`, parent/opener `postMessage`.
- About dialog Phase/status text must be updated at execution start and final completion/manual pending points.

### 3.1 최종 폴더/파일 구조 기준

Phase 12의 최종 active source 구조는 `docs/refactoring/phase12_code_modification_detailed_work_plan.md`의 `5.1 최종 폴더/파일 구조`를 기준으로 한다.

핵심 구조:

```text
src/
  main.cpp
  bind_function.cpp
  platform/
  ui/
    app_shell/
    menu/
    dialogs/
    windows/
    widgets/
    file/
    build/
    edit/
    measurement/
    data/
    utilities/
    settings/
    viewer/
    fonts/
    icons/
  file/
    domain/
    application/
    infrastructure/
  build/
    domain/
    application/
  edit/
    domain/
    application/
  measurement/
    domain/
    application/
    infrastructure/
  data/
    domain/
    application/
    infrastructure/
  utilities/
    application/
    brillouin_zone/
  settings/
    domain/
    application/
    infrastructure/
  windows/
    domain/
    application/
  viewer/
    application/
    infrastructure/
  mesh/
    domain/
    application/
    infrastructure/
  atoms/
    domain/
    infrastructure/
  common/
  config/
  enum/
  macro/
```

`src/main.cpp`와 `src/bind_function.cpp`만 root active source 예외다. `src/ui/mesh`, `src/atoms/application`, 기존 root legacy 파일, `src/atoms/ui`, 기존 non-target infrastructure/domain directory는 최종 Phase 12 source tree에서 허용하지 않는다.

## 4. Phase 12 작업 패키지

Phase 12 실행 단위는 `docs/refactoring/phase12_code_modification_detailed_work_plan.md`의 8장에 정의된 `P12-A`부터 `P12-L`까지의 패키지다. 과거 계획의 `P12-0`~`P12-10`과 세부 handoff ID는 아래 패키지의 흡수 ID로만 추적한다.

| 패키지 | 흡수 ID | 대상 | 완료 기준 |
| --- | --- | --- | --- |
| `P12-A` | `P12-0-BASELINE` | 기준선, dirty worktree, 계약 지점 | baseline inventory/logs 재확인, 결과서 skeleton 작성, 보호 계약 지점 기록 |
| `P12-B` | contract-bearing entry 보호 | `src/main.cpp`, `src/bind_function.cpp`, host-facing wrapper | public bootstrap/embind 이름 유지, root 해체 전 보호막 확정 |
| `P12-C` | `P12-ROOT-APP-01` | `src/app.*` | App lifecycle/UI shell/settings/progress 책임 분리, root `src/app.cpp/h` 삭제 |
| `P12-D` | `P12-FILE-LOADER-01` | `src/file_loader.*` | File application/infrastructure/UI bridge로 분해, import/export embind 계약 유지, root file 삭제 |
| `P12-E` | `P12-VIEWER-ROOT-01` | `src/vtk_viewer.*` | Viewer session/scene/input/UI 경계 분리, resize/render 계약 유지, root file 삭제 |
| `P12-F` | `P12-MESH-DOMAIN-01`, `P12-MESH-UI-01` | mesh/model tree root files | Mesh domain/application/infrastructure와 UI windows로 분리, 관련 root file 삭제 |
| `P12-G` | `P12-FONT-UI-01` | `src/font_manager.*` | fonts/icons/settings 책임으로 분해, web/vscode font preset 차이 유지, root file 삭제 |
| `P12-H` | `P12-ATOMS-DOMAIN-PORT-01`, `P12-ATOMS-STRUCTURE-REGISTRY-01` | Atoms facade domain-facing 책임 | atom/cell/bond/surrounding/structure state를 target boundary로 분리 |
| `P12-I` | `P12-ATOMS-RENDERER-SESSION-01`, `P12-MEAS-ATOMS-FACADE-01`, `P12-UI-ATOMS-WINDOW-01`, `P12-ATOMS-FACADE-01` | `src/atoms/atoms_template.*` | renderer/session, measurement, UI wrapper, file apply 연결 분리 후 facade file 삭제 |
| `P12-J` | `P12-DATA-GRID-DTO-01`, `P12-DATA-CHARGE-UI-01`, `P12-DATA-CHARGE-UI-02` | `src/atoms/ui/charge_density_ui.*`, `src/atoms/ui` | Data DTO/UI/application/infrastructure로 분해, PNG bridge 보호, `src/atoms/ui` 삭제 |
| `P12-K` | `P12-REGRESSION-NON-TARGET-01`, `P12-CMAKE-01` | CMake/source list, removed non-target paths | old root/non-target CMake refs 제거, P11-4/P11-5 제거 경로 미재생성 확인 |
| `P12-L` | `P12-FINAL-GATE-01` | 최종 구조/계약 검증 | web/vscode build 가능 시 수행, contract scan, artifact scan, manual smoke checklist 준비 |

## 5. 실행 순서

각 패키지는 `읽기 -> 수정 -> CMake 갱신 -> scan -> build 가능 시 build -> 결과서 갱신 -> 남은 작업계획 보정 판단` 순서로 수행한다. 패키지 완료 후에는 `계획 유지`, `계획 보정 필요`, `Blocker` 중 하나를 결과서에 기록하고, 남은 패키지의 범위나 검증 기준이 바뀌면 다음 패키지 착수 전에 계획서를 먼저 수정한다.

### P12-A. 기준선/계약 고정

- `docs/refactoring/phase12/inventories/phase12_residual_baseline.md`와 `docs/refactoring/phase12/logs/`를 기준선으로 재확인한다.
- `git status --short --untracked-files=all`을 기록하고 user-looking dirty change를 보존한다.
- root active source, non-target path, CMake root/non-target references, singleton scan, host contract scan을 `after_p12_a_baseline` 로그로 저장한다.
- 결과서 skeleton을 만들고 다음 패키지에서 보호해야 할 계약 지점을 기록한다.

### P12-B. Host-facing wrapper 보호

- `src/main.cpp`와 `src/bind_function.cpp`가 소유해야 하는 public bootstrap/embind 책임을 목록화한다.
- `App`, `FileLoader`, `VtkViewer`, `AtomsTemplate` class name이 public API 이름과 결합된 지점을 분리한다.
- About dialog를 Phase 12 실행 시작 상태로 바꾸는 경우 `Phase 12`, `No-Handoff Final Structure Teardown`, `in progress`를 사용한다.

### P12-C. App root 해체

- `src/app.*`의 lifecycle, menu/window orchestration, progress popup, settings/IDBFS 책임을 `src/ui/app_shell`, `src/ui/menu`, `src/ui/dialogs`, `src/settings/application`, `src/platform` 경계로 분해한다.
- `App::Instance()` 직접 호출은 composition/host bridge 허용 지점으로만 축소한다.
- 완료 시 `src/app.cpp`, `src/app.h`를 CMake에서 제거하고 실제 파일도 삭제한다.

### P12-D. FileLoader root 해체

- `src/file_loader.*`의 browser dialog, MemFS/chunk upload, parser routing, background apply, export/integrate 책임을 `src/file/application`, `src/file/infrastructure`, `src/ui/file` 경계로 분해한다.
- `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground` public embind 이름과 인자 의미를 유지한다.
- progress popup callback 순서, replace confirmation flow, export/integrate bridge를 regression checklist에 고정한다.
- 완료 시 `src/file_loader.cpp`, `src/file_loader.h`를 CMake에서 제거하고 실제 파일도 삭제한다.

### P12-E. Viewer root 해체

- `src/vtk_viewer.*`의 VTK scene, renderer, resize, camera, picker, overlay 책임을 `src/viewer/application`, `src/viewer/infrastructure`, `src/ui/viewer`로 분해한다.
- `_onBrowserResize`, `g_window`, web canvas resize, render invalidation 계약을 보존한다.
- `VtkViewer::Instance()` 직접 호출은 target infrastructure adapter 또는 composition root로 제한하고 application/domain에서는 제거한다.
- 완료 시 `src/vtk_viewer.cpp`, `src/vtk_viewer.h`를 CMake에서 제거하고 실제 파일도 삭제한다.

### P12-F. Mesh/ModelTree/UI root 해체

- `src/mesh.*`, `src/mesh_manager.*`, `src/mesh_group.*`, `src/lcrs_tree.*`를 mesh domain/application/infrastructure 책임으로 분리한다.
- `src/model_tree.*`, `src/mesh_detail.*`, `src/mesh_group_detail.*`, `src/test_window.*`는 UI/data/viewer/debug 책임으로 이동하거나 미사용이면 삭제한다.
- XSF/CHGCAR grid mesh tree, visibility propagation, actor ownership, volume rendering controls를 smoke 대상에 포함한다.
- 패키지가 너무 커지면 세부계획서 기준에 따라 `P12-F1`과 `P12-F2`로 나눠 진행한다.

### P12-G. Font/Icon/UI helper 해체

- `src/font_manager.*`를 `src/ui/fonts`, `src/ui/icons`, `src/settings/application` 책임으로 쪼갠다.
- icon preview 또는 debug-only table은 product UI에서 실제 사용되는 경로와 분리하고, 미사용이면 삭제한다.
- 기본 font preset의 web Large/vscode Small 차이를 유지한다.
- 완료 시 `src/font_manager.cpp`, `src/font_manager.h`를 CMake에서 제거하고 실제 파일도 삭제한다.

### P12-H. Atoms facade 해체 1차

- `atom_manager`, `bond_manager`, `cell_manager`, `surrounding_atom_manager`에서 `AtomsTemplate*`, VTK actor/transform, direct `VtkViewer::Instance()` 의존을 제거하거나 target infrastructure port 뒤로 제한한다.
- structure registry, unit cell visibility, atom/bond visibility map을 domain/application service로 분리한다.
- 이 패키지에서는 `src/atoms/atoms_template.*` 삭제를 완료 기준으로 삼지 않는다.

### P12-I. Atoms facade 해체 2차

- atom/bond/unit-cell renderer session ownership을 atoms/viewer infrastructure adapter로 분리한다.
- measurement workflow/state와 feature window wrapper를 measurement/application 또는 `src/ui/*` 경계로 이동한다.
- file parsed data apply path를 file application과 atoms domain/infrastructure port 조합으로 연결한다.
- 완료 시 `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h`가 존재하지 않아야 한다.

### P12-J. Charge Density/Data UI 해체

- `ChargeDensityUI::GridDataEntry`를 data domain DTO 또는 명시 converter 기반 DTO로 대체한다.
- `src/atoms/ui/charge_density_ui.*`를 render-only UI, Data application state, renderer/session ownership, Emscripten PNG download bridge로 분해한다.
- atoms UI directory cleanup은 별도 Phase가 아니라 이 패키지의 `src/atoms/ui` 삭제 완료 기준으로 흡수한다.
- 완료 시 `src/atoms/ui` directory가 존재하지 않아야 한다.

### P12-K. CMake/source list final sweep

- CMake source list에서 old root/non-target path를 모두 제거한다.
- `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`, `src/utilities/domain`, `src/utilities/infrastructure`, `src/viewer/domain`, `src/ui/common`, `src/icon`이 재생성되지 않았는지 확인한다.
- `src_260*` reference snapshot은 보존하고 active build/runtime 의존이 없는지만 확인한다.

### P12-L. Final validation and manual gate

- 가능한 경우 web/vscode WASM build를 모두 수행한다.
- generated JS/artifact에서 web/vscode bootstrap, File import/export, `/api/integrate-xsf` bridge marker를 scan한다.
- 실제 Browser/VSCode WebView manual smoke checklist를 결과서에 기록한다.
- About dialog는 final automatic validation 이후 `manual test pending`, 수동 확인 이후 `completed`로 갱신한다.

## 6. 반복 검증 명령

Phase 12 각 `P12-*` 패키지 후 다음 결과를 `docs/refactoring/phase12/logs/after_<package_id>/` 아래에 저장한다. 자동 검증과 결과서 갱신 뒤에는 남은 작업계획 수정 필요 여부를 `계획 유지`, `계획 보정 필요`, `Blocker` 중 하나로 판정한다.

```powershell
git status --short --untracked-files=all
Get-ChildItem src -File | Where-Object { $_.Extension -in '.h','.hpp','.cpp','.cxx' }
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
rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src
rg -n "#include <imgui|ImGui::|DockBuilder|ImGuiID|ImGuiDock" src/build/application src/build/domain src/edit/application src/edit/domain src/windows/application src/windows/domain src/data/application src/data/domain src/measurement/application src/measurement/domain src/viewer/application src/viewer/domain src/atoms/domain
rg -n "infrastructure/legacy_|/infrastructure/" src/ui
rg -n "EM_ASM|EM_JS|emscripten" src
rg -n "createViewer|callMain|_onBrowserResize|EMSCRIPTEN_KEEPALIVE|g_window|FS|WORKERFS|HEAPU8|window\\.VtkModule|initIdbfs" src app CMakeLists.txt
rg -n "handleStructureFile|loadArrayBuffer|writeChunk|closeFile|processFileInBackground|showProgressPopup|setProgressPopupText|Open Structure File" src app CMakeLists.txt
rg -n "exportFile|window\\.vscodeApi|Blob|/api/integrate-xsf|postMessage|parent|opener" src app CMakeLists.txt
rg -n "webassembly/src/(app|file_loader|vtk_viewer|model_tree|mesh|mesh_manager|mesh_detail|mesh_group|mesh_group_detail|font_manager|test_window|lcrs_tree|atoms/atoms_template|atoms/ui|build/infrastructure|edit/infrastructure|windows/infrastructure|utilities/domain|utilities/infrastructure|viewer/domain|ui/common|icon)" CMakeLists.txt
git diff --check
```

Build verification:

```powershell
cmd /c "..\emsdk\emsdk_env.bat && npm.cmd run build-wasm:release"
```

Run once with `BUILD_TARGET=web` defaults and once with the repository's vscode build path/script. If the local environment cannot run either build, record the reason and keep the contract scans mandatory.

## 7. 최종 완료 기준

Phase 12는 다음을 모두 만족해야 완료된다.

- Root active `.cpp/.h`는 `src/main.cpp`, `src/bind_function.cpp`만 남는다.
- `src/atoms/atoms_template.cpp`와 `src/atoms/atoms_template.h`가 존재하지 않는다.
- `src/atoms/ui`가 존재하지 않는다.
- P11-5/P11-4에서 제거된 non-target directory가 재생성되지 않는다.
- CMake source list에 old root/non-target path가 남지 않는다.
- UI는 infrastructure concrete를 직접 include하지 않는다.
- Application/domain은 ImGui, VTK, Emscripten, legacy singleton 직접 호출을 갖지 않는다. 유지가 필요한 adapter는 target infrastructure 안에서만 허용하고 결과서에 runtime adapter로 명시한다.
- web/vscode build target 차이와 host bridge 계약이 유지된다.
- File import/export, `/api/integrate-xsf`, Charge Density/CHGCAR, BZ mode, Measurement overlay, Build/Edit/Data/Viewer windows manual smoke가 통과한다.

## 8. 수동 검증 체크리스트

- About dialog가 Phase 12 상태를 정확히 표시한다.
- web build에서 `createViewer(config)` bootstrap, `window.VtkModule`, `initIdbfs`, Large font preset, `Open Structure File` 표시가 유지된다.
- vscode build에서 `callMain`, `_onBrowserResize`, Small font preset, `Open Structure File` 숨김이 유지된다.
- 구조 파일 import가 MemFS direct path와 chunk path에서 모두 동작한다.
- export가 VSCode `exportFile` message 또는 browser Blob fallback으로 동작한다.
- `/api/integrate-xsf`와 parent/opener `postMessage` bridge가 동작한다.
- XSF/CHGCAR grid load 후 Charge Density, 2D Slice, Magnetization Arrow UI가 열리고 visibility가 갱신된다.
- Mesh tree/model tree visibility, group/detail window, volume mesh controls가 동작한다.
- Build/Edit atom, bond, cell workflows가 렌더러와 동기화된다.
- Measurement picking, overlay, list state가 동작한다.
- BZ mode 진입/복귀 시 Unit Cell visibility가 진입 전 상태로 복원된다.
