# Phase 11 재정의 코드 수정계획서 - 최종 구조 정렬 및 Legacy 해체

작성일: 2026-08-31
수정일: 2026-09-10

기준 문서:

- `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`
- `docs/refactoring/refactoring_second_midterm_progress_report_phase0_phase10_1.md`
- `docs/refactoring/transitional_residuals_tracking.md`
- Phase 5~10-1 상세 작업계획서 및 결과서

## 1. 문서 목적

이 문서는 복원 전 작성된 기존 `phase11_detailed_work_plan.md`를 그대로 이어받지 않고, Phase 10-1 완료 상태를 기준으로 Phase 11을 새로 정의한다.

새 Phase 11의 최종 방향은 다음과 같다.

1. 사용자 UI 메뉴 구조와 코드 디렉터리 구조가 일치하도록 기능별 책임 위치를 확정한다.
2. 최초 통합 계획서의 목표 디렉터리 구조에 포함되지 않는 활성 코드 디렉터리와 코드 파일은 기능별 위치로 해체, 이동한 뒤 최종적으로 제거한다.
3. `4. 빌드 타깃 및 Host 계약`에 명시된 web/vscode build, Emscripten export, embind public API, File import/export host 계약은 유지한다.
4. 새 기능 추가 시 위치가 예측 가능하도록 `UI -> Application -> Domain`, `Infrastructure -> Application/Domain contract` 의존 방향을 코드와 scan 기준으로 강제한다.

보존 예외:

- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen`은 과거 기준본/reference snapshot으로 유지한다. 새 Phase 11 및 후속 Phase의 "목표 구조 밖 코드 제거" 대상에 포함하지 않는다.

작업량이 Phase 11 한 단계에 과도하면 Phase 12를 후속 Phase로 도입한다. 이 문서는 Phase 11의 직접 작업 범위와 Phase 12 분리 기준을 함께 정의한다.

2026-09-10 보정: Phase 11 1~3단계 수동 검증에서 특이사항이 없었으므로 Phase 12 도입을 확정한다. 단, 새 Phase 12의 목표는 Phase 11의 Build Target 및 Host 계약을 유지하면서 목표 디렉터리 구조 밖 잔여부를 Phase 13으로 이관하지 않고 직접 해체하는 것이다. 따라서 이 문서의 기존 Phase 13 후보 항목은 별도 실행 Phase가 아니라 Phase 12 no-handoff 완료 기준에 흡수한다.

## 2. 현재 유효 기준선

현재 유효 진행 상태는 Phase 10-1 완료, Phase 11 진입 전이다.

- Phase 10-1 결과서 기준 `P7-MEAS-03`, `P7-MEAS-06` blocker는 종료됐다.
- 현재 About source 기준 최신 유효 표시는 `Phase 10-1`, `Measurement Overlay Blocker Cleanup`, `completed`, `2026-08-27`이다.
- Phase 11 관련 기존 문서와 산출물은 저장소에 남아 있더라도, 사용자 판단에 따라 실제 진행 완료 근거로 사용하지 않는다.
- 현재 워크트리에는 `src/utilities/application/brillouin_zone_controller.cpp` 기존 수정이 존재한다. Phase 11 재착수 시 이 변경을 먼저 기준선 inventory에 포함하거나 별도 사용자 변경으로 보호한다.

### 2.1 전환기 잔여부 추적문서 처리 기준

`transitional_residuals_tracking.md`는 복원 전 Phase 11 수행 중 조사된 잔여부 목록으로 참고하되, 그 문서의 Phase 11 완료/종료/대체 판정은 새 Phase 11의 완료 근거로 승계하지 않는다. 새 Phase 11에서는 현재 `src/`와 Phase 10-1 산출물을 기준으로 각 항목을 다시 scan한다.

- `P11-BLOCKER-FILE-XSF-01`은 취소된 이전 Phase 11 수행 이후 발견된 blocker이므로 현재 Phase 10-1 기준선에는 해당하지 않는다. 새 Phase 11에서는 별도 blocker로 이관하지 않고, File import host 계약과 일반 import smoke의 재검증 대상으로만 둔다.
- `P11-BLOCKER-BZ-01`은 현재 버전에서 `BrillouinZoneController::ExitSceneMode()`가 진입 전 `m_wasCellVisible` snapshot만 기준으로 Unit Cell visibility를 복원하도록 수정되어 있다. 따라서 새 Phase 11의 열림 blocker로 보지 않고, 현 워크트리 기준선 inventory와 BZ mode regression smoke에서 보호할 변경으로 분류한다.
- `P1-BASE-01`은 기존 기준선 동작 제외 항목, `P1-TOOL-01`은 외부 VSCode/Node 도구 경고로 유지한다. 둘 다 새 Phase 11 코드 수정 완료 판정의 직접 blocker가 아니다.
- 나머지 `P1`~`P9`, `CARRY-*` 항목은 기존 상태값을 승계하지 않고, 의존성 방향 또는 목표 구조 밖 코드가 현재 source scan에서 재확인될 때만 `P11-DEP-*` 또는 Phase 12 작업으로 등록한다.

Phase 11 시작 전 반드시 작성할 기준선 산출물:

- `docs/refactoring/phase11_redefined/inventories/source_tree_before_phase11.md`
- `docs/refactoring/phase11_redefined/inventories/non_target_source_before_phase11.md`
- `docs/refactoring/phase11_redefined/inventories/host_contract_before_phase11.md`
- `docs/refactoring/phase11_redefined/inventories/dependency_boundary_before_phase11.md`
- `docs/refactoring/phase11_redefined/inventories/cmake_source_list_before_phase11.txt`
- `docs/refactoring/phase11_redefined/inventories/transitional_residuals_reclassification_before_phase11.md`

## 3. 유지해야 할 Build Target 및 Host 계약

아래 계약은 통합 계획서 4장과 Phase 10-1까지의 검증에서 준수해 온 보호 범위를 새 Phase 11에 동등하게 승계한 것이다. 내부 구현체를 이동하더라도 public 이름, host 호출 순서, build target별 차이, runtime fallback 순서는 변경하지 않는다.

### 3.1 현재 빌드 타깃 계약

| 항목 | `BUILD_TARGET=web` | `BUILD_TARGET=vscode` |
| --- | --- | --- |
| 스크립트 설정 | `PTHREADS_OPT=ON` | `PTHREADS_OPT=OFF` |
| CMake 정의 | `WB_USE_PTHREADS=1`, `WB_VSCODE_EXTENSION=0` | `WB_USE_PTHREADS=0`, `WB_VSCODE_EXTENSION=1` |
| Emscripten pthread | `-sUSE_PTHREADS=1`, `-sSHARED_MEMORY=1`, `-pthread` | `-sUSE_PTHREADS=0` |
| JS module 형태 | `-sMODULARIZE=1`, `-sEXPORT_NAME='createViewer'` | non-modular JS, `callMain` runtime method |
| exported functions | `_main`, `_malloc`, `_free` | `_main`, `_malloc`, `_free`, `_onBrowserResize` |
| exported runtime methods | `FS`, `WORKERFS` | `FS`, `WORKERFS`, `callMain` |
| 기본 font preset | Large | Small |
| File > Open Structure File | 표시 | 숨김 |
| resize bridge | Next.js host resize와 ImGui/Viewer frame 흐름에 의존 | JS host가 `_onBrowserResize(w,h)` 호출 가능 |

### 3.2 Web/Next.js host 계약

`app/workbench/page.tsx`는 web build 산출물에 대해 다음 계약을 기대한다.

- `/wasm/VTK-Workbench.js`가 `createViewer(config)`를 전역으로 제공한다.
- `createViewer(config)`는 Promise로 module instance를 반환한다.
- module instance는 `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`를 사용할 수 있어야 한다.
- host는 `window.VtkModule = module`로 저장한 뒤 `module.initIdbfs()`를 호출한다.
- 외부 page 또는 parent/opener는 `postMessage`로 XSF text, URL, ArrayBuffer payload를 전달할 수 있다.
- web build에서는 File 메뉴의 `Open Structure File`이 표시된다.
- web build의 기본 font preset은 Large다.

### 3.3 VSCode/WebView host 계약

현재 VSCode/WebView build의 핵심 계약은 다음이다.

- `_onBrowserResize`가 export되어 host JS가 canvas 크기 변경을 C++/GLFW/ImGui에 전달할 수 있다.
- `main.cpp`의 `g_window`는 VSCode resize callback에서만 사용된다.
- VSCode build는 non-modular 산출물이며 host는 `callMain` runtime method를 사용할 수 있어야 한다.
- 기본 font preset은 Small이다.
- File 메뉴의 `Open Structure File`은 숨긴다.
- 파일 선택과 전달은 extension host가 담당한다.
- export는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 우선 사용한다.
- VSCode extension media copy, VSIX package, install/list 확인은 Phase 완료 검증에 포함한다.

### 3.4 외부 VSCode extension이 web 산출물을 embedding하는 경우

외부 extension이 `BUILD_TARGET=web` 산출물을 직접 WebView에 embedding하는 경우도 고려한다.

- web build는 계속 `createViewer(config)` bootstrap 방식을 유지한다.
- export는 compile-time `WB_VSCODE_EXTENSION`에 의존하지 않고 runtime의 `window.vscodeApi` 탐지로 동작해야 한다.
- import는 host가 MemFS에 파일을 쓰고 `handleStructureFile(fileName)` 또는 `loadArrayBuffer(fileName, true)`를 호출할 수 있어야 한다.
- resize는 `_onBrowserResize`가 없으므로 host가 canvas 크기를 먼저 맞추고, Viewer/ImGui frame이 기존 web 방식으로 따라가도록 유지한다.
- web build에서 `Open Structure File` 메뉴가 보이는 현재 동작은 유지한다. extension embedding에서 숨김이 필요하면 compile-time macro가 아니라 runtime host capability 기반 정책으로 별도 변경한다.

### 3.5 보존할 embind/API 이름

다음 embind 이름은 리팩터링 중 변경하지 않는다.

- `initIdbfs`
- `saveImGuiIniFile`
- `loadImGuiIniFile`
- `loadArrayBuffer`
- `loadChgcarFile`
- `handleXSFGridFile`
- `handleStructureFile`
- `writeChunk`
- `closeFile`
- `processFileInBackground`
- `showProgressPopup`
- `setProgressPopupText`

### 3.6 File import/export host 계약

Phase 11에서 `FileLoader` 구현을 분해하더라도 다음 동작은 유지한다.

- Browser import는 File menu 또는 host message를 통해 MemFS에 파일을 쓰고, 기존 embind entry로 parser/apply 경로를 호출한다.
- `writeChunk`/`closeFile` chunk 전달 경로와 `handleStructureFile(fileName)` 직접 전달 경로를 유지한다.
- `loadArrayBuffer(fileName, true)` 경로는 외부 host가 MemFS 준비 후 구조 파일 import를 트리거하는 호환 API로 유지한다.
- progress popup의 표시, 문구 갱신, 숨김 순서는 기존 host callback 계약을 따른다.
- XSF integrate는 Next.js `/api/integrate-xsf` POST와 parent/opener `postMessage` 계약을 유지한다.
- export는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 우선 시도하고, 실패하거나 VSCode API가 없으면 browser Blob download fallback을 사용한다.

### 3.7 금지 변경

다음 변경은 Host 계약 변경으로 간주하며 Phase 11에서 허용하지 않는다.

- web build에 `callMain` 기반 초기화를 섞지 않는다.
- vscode build에서 `createViewer` 전제를 강제하지 않는다.
- `_onBrowserResize`의 C linkage, `EMSCRIPTEN_KEEPALIVE`, export 이름을 바꾸지 않는다.
- `main.cpp`의 bootstrap 순서와 frame loop 초기화 순서를 검증 없이 바꾸지 않는다.
- embind public API 이름을 변경하거나 삭제하지 않는다.
- `Open Structure File`의 web 표시, vscode 숨김 정책을 compile-time target 의미와 다르게 바꾸지 않는다.
- `window.vscodeApi` export 우선순위와 browser fallback 순서를 뒤집지 않는다.
- `/api/integrate-xsf` route path와 request/response 의미를 바꾸지 않는다.

### 3.8 보호 코드 파일

아래 파일은 계약 검증 없이 삭제하거나 public surface를 바꾸지 않는다.

| 파일 | 보호 이유 | Phase 11 원칙 |
| --- | --- | --- |
| `CMakeLists.txt` | web/vscode export option, source staging, pthread/module/runtime method 계약 | source list는 갱신하되 export/function/runtime method 계약은 유지 |
| `build-wasm-windows.bat`, `build-wasm-linux.sh` | `BUILD_TARGET`에 따른 `PTHREADS_OPT`와 build flag 전환 계약 | build target별 flag 의미 유지 |
| `src/main.cpp` | `_main`, runtime loop, VSCode `g_window` resize callback, bootstrap 순서 계약 | 얇은 bootstrap으로 유지 가능하나 초기화 순서와 `_onBrowserResize` 계약 변경 금지 |
| `src/bind_function.cpp` | embind public API 이름 계약 | 이름 유지, 내부 delegate만 교체 |
| `src/platform/build_profile.h` | target별 compile-time profile | `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION`, 기본 font preset 의미 유지 |
| `src/platform/host_capabilities.h` | host capability policy | runtime capability 의미 유지 |
| `src/platform/vscode_webview_bridge.*` | `_onBrowserResize` bridge | export 이름, C linkage, resize 동작 유지 |
| `src/ui/menu/menu_visibility_policy.*` | File menu 표시/숨김 | web/vscode 표시 조건 유지 |
| `src/file/infrastructure/host_import_bridge.*` | MemFS, `handleStructureFile`, `loadArrayBuffer`, progress popup host 연결 | host callback 이름과 전달 순서 유지 |
| `src/file/infrastructure/host_export_bridge.*` | VSCode `exportFile` 우선, browser fallback, `/api/integrate-xsf` | postMessage 우선순위와 fallback 유지 |
| `app/workbench/page.tsx` | web host bootstrap, `window.VtkModule`, `initIdbfs`, postMessage import 계약 | `createViewer(config)`, module 저장, parent/opener message 계약 유지 |
| `app/api/integrate-xsf/route.ts` | XSF integrate API endpoint | route path와 request/response 의미 유지 |

`src/file_loader.*`, `src/app.*`, `src/vtk_viewer.*`는 보호 계약을 담은 legacy owner이지만 목표 디렉터리 구조에는 포함되지 않는다. 따라서 즉시 삭제 대상이 아니라 "계약 보존 shim으로 축소 후 제거 여부를 판정할 대상"으로 둔다. 이 파일들의 구현을 이동할 때는 먼저 대체 delegate가 public API scan과 web/vscode artifact contract scan을 통과해야 한다.

## 4. 목표 디렉터리 구조

Phase 11 이후 최종적으로 허용할 코드 디렉터리는 통합 계획서의 목표 구조를 기준으로 한다.

```text
src/
  platform/
  ui/
    app_shell/
    menu/
    dialogs/
    windows/
    widgets/
    file/
    edit/
    build/
    measurement/
    data/
    utilities/
    settings/
    viewer/
    fonts/
    icons/
  file/
    application/
    domain/
    infrastructure/
  edit/
    application/
    domain/
  build/
    application/
    domain/
  measurement/
    application/
    domain/
    infrastructure/
  data/
    application/
    domain/
    infrastructure/
  utilities/
    application/
    brillouin_zone/
  settings/
    application/
    domain/
    infrastructure/
  windows/
    application/
    domain/
  viewer/
    application/
    infrastructure/
  mesh/
    application/
    domain/
    infrastructure/
  atoms/
    domain/
    infrastructure/
  common/
  config/
  enum/
  macro/
```

주의:

- `src/icon`은 통합 계획서 7.11장에서 `src/ui/icons` 이동 대상으로 명시되어 있다. 새 Phase 11에서는 generated icon constants/resource boundary로만 임시 허용하되, 최종 cleanup에서는 include 경로를 `src/ui/icons`로 갱신하고 root `src/icon`을 제거한다.
- `src/main.cpp`와 `src/bind_function.cpp`는 top-level file이지만 Host 계약상 예외로 둔다.
- 그 외 top-level `.h/.cpp`는 목표 구조 밖 파일로 분류하고 기능별 디렉터리로 해체한다.
- 현재 활성 `src/`에는 목표 구조에 없는 `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`, `src/utilities/domain`, `src/utilities/infrastructure`, `src/viewer/domain`, `src/ui/common`이 남아 있다. 이 경로들은 삭제 후보가 아니라 먼저 책임 위치를 정한 뒤 이동/해체해야 하는 active non-target 경로다.

## 5. 사용자 UI 메뉴와 책임 매핑

| 사용자 UI 영역 | 최종 UI 위치 | 최종 기능 위치 | 책임 |
| --- | --- | --- | --- |
| Crystal Viewer/About | `src/ui/dialogs`, `src/ui/app_shell` | `src/platform`, `src/settings/application` | About 표시, build target 표시, app lifecycle 표시 |
| File | `src/ui/file`, `src/ui/menu` | `src/file/application`, `src/file/domain`, `src/file/infrastructure` | import/export/integrate, popup, parser routing, host bridge |
| Build | `src/ui/build` | `src/build/application`, `src/build/domain`, `src/atoms/domain`, 필요 시 `src/atoms/infrastructure` 또는 composition root adapter | Add atoms, periodic table, Bravais lattice template. UI는 build application facade만 호출하고 atoms 적용/renderer side effect는 adapter 경유 |
| Edit | `src/ui/edit` | `src/edit/application`, `src/edit/domain`, `src/atoms/domain`, 필요 시 `src/atoms/infrastructure` 또는 composition root adapter | atom/bond/cell edit command와 적용. UI는 edit application facade만 호출하고 legacy atoms mutation은 adapter 경유 |
| Measurement | `src/ui/measurement` | `src/measurement/application`, `src/measurement/domain`, `src/measurement/infrastructure` | mode, picking workflow, 계산, overlay actor/session |
| Data | `src/ui/data` | `src/data/application`, `src/data/domain`, `src/data/infrastructure` | charge density, grid/slice/volume/surface/magnetization |
| Utilities | `src/ui/utilities` | `src/utilities/application`, `src/utilities/brillouin_zone` | Brillouin Zone menu, BZ 계산, BZ scene mode |
| Settings | `src/ui/settings`, `src/ui/menu` | `src/settings/application`, `src/settings/domain`, `src/settings/infrastructure` | style, font size, tooltip/FPS overlay, fullscreen |
| Windows/Layout | `src/ui/windows`, `src/ui/app_shell` | `src/windows/application`, `src/windows/domain` | visibility, focus, dock layout preset, persisted window state, Full Dockspace toggle, feature window visibility, Show Font Icons window toggle |
| Viewer/Toolbar | `src/ui/viewer` | `src/viewer/application`, `src/viewer/infrastructure`, cross-feature application facades | viewer window, toolbar, camera/projection/reset/input. Data/Utilities/Atoms quick action은 각 feature application facade 경유 |
| Mesh/Model Tree | `src/ui/windows`, `src/ui/data` | `src/mesh/application`, `src/mesh/domain`, `src/mesh/infrastructure` | mesh tree, mesh/group/detail, UNV import result, visibility/property |
| Atoms core | 없음 또는 feature UI 경유 | `src/atoms/domain`, `src/atoms/infrastructure` | atom/cell/bond core state와 VTK atom/bond rendering adapter |
| Shared UI resources/widgets | `src/ui/widgets`, `src/ui/fonts`, `src/ui/icons`, 필요 시 `src/ui/app_shell` | `src/common`, `src/settings/application`, 필요 시 `src/viewer/infrastructure` | `custom_ui.*`, `image.*`, `texture.*`, `ui_metrics.*`, `font_manager.*`, generated icon headers와 font/icon preview/debug 표시 책임 |

## 6. 현재 해체 대상

Phase 11 시작 시 다음 항목을 "목표 구조 밖 코드"로 inventory에 등록한다.

### 6.1 Root source files

| 현재 파일 | 목표 위치 | 처리 방향 |
| --- | --- | --- |
| `src/app.h/cpp` | `src/ui/app_shell`, `src/windows`, `src/settings`, feature application wiring | composition root/lifecycle만 임시 보존하고 UI/window/settings 구현은 이동 |
| `src/file_loader.h/cpp` | `src/file/application`, `src/file/infrastructure`, `src/ui/file` | embind/API shim만 남기고 parser/apply/transaction/export 구현 이동 |
| `src/vtk_viewer.h/cpp` | `src/viewer/application`, `src/viewer/infrastructure`, `src/ui/viewer` | render engine, scene gateway, input, viewer UI 분리 |
| `src/model_tree.h/cpp` | `src/ui/windows`, `src/mesh/application`, `src/data/application` | tree rendering과 feature action 분리 |
| `src/mesh*.h/cpp`, `src/mesh_manager.*` | `src/mesh/domain`, `src/mesh/application`, `src/mesh/infrastructure` | mesh state, actor lifecycle, UI property edit 분리 |
| `src/mesh_detail.*`, `src/mesh_group_detail.*` | `src/ui/data` 또는 `src/ui/windows`, `src/mesh/application` | ImGui detail panel과 mutation service 분리 |
| `src/font_manager.*` | `src/ui/fonts`, `src/ui/icons`, `src/settings/application` | font loading, style/font preset, icon preview 분리 |
| `src/image.*`, `src/texture.*` | `src/ui/widgets` 또는 `src/viewer/infrastructure` | UI texture/image resource helper로 이동 |
| `src/lcrs_tree.*` | `src/common` 또는 `src/mesh/domain` | 순수 tree structure이면 common, mesh 전용이면 mesh domain |
| `src/mouse_interactor_style.*` | `src/viewer/infrastructure` | VTK/interaction adapter로 이동 |
| `src/unv_reader.*` | `src/mesh/infrastructure` 또는 `src/file/infrastructure` | mesh file parser/loader로 이동 |
| `src/custom_ui.*` | `src/ui/widgets` | 공통 ImGui helper로 이동하거나 미사용 시 제거 |
| `src/test_window.*` | `src/ui/windows` debug 영역 또는 제거 | 현재 CMake와 `App::InitImGuiWindows()`에는 연결되어 있으나 render path는 주석 처리된 debug 창이다. product UI에 필요 없으면 CMake, App include/init flag 참조를 함께 제거한 뒤 삭제 |
| `src/atoms_template_periodic_table.cpp`, `src/atoms_template_bravais_lattice.cpp` | 없음 | 현재 활성 `CMakeLists.txt`에 포함되지 않고 활성 `src/`에서 include/reference되지 않는 orphan root 파일이다. Phase 11에서 단순 제거한다. 보존 reference snapshot인 `src_260*` 내부 동명 파일은 삭제하지 않는다. |
| `src/batchOnly.md`, `src/imgui.ini` | docs/runtime output 영역 | code source tree에서 제거 또는 build input 여부 확인 |

### 6.2 목표 구조 밖 활성 코드 경로

현재 `CMakeLists.txt`에 포함되어 있거나 활성 `src/`에서 참조되는 경로 중 목표 구조에 없는 항목은 다음과 같이 inventory에 등록한다.

| 현재 경로 | 현재 상태 | 처리 방향 |
| --- | --- | --- |
| `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h` | CMake 포함 active facade이며 목표 구조의 `src/atoms/domain`, `src/atoms/infrastructure` 직하 구조 밖에 있다. | atom/cell/bond state는 `src/atoms/domain`, renderer/file I/O/legacy bridge는 `src/atoms/infrastructure`, UI/window wrapper는 `src/ui/*`, feature action 연결은 각 feature application으로 해체한다. 완전 제거가 크면 Phase 12 ID와 no-handoff 완료 기준을 부여한다. |
| `src/atoms/ui` | `charge_density_ui.*`, `ui_color_utils.h`는 active이고 `atoms_template_main_window_ui.*`는 비활성이다. 목표 구조에는 `src/atoms/ui`가 없다. | `atoms_template_main_window_ui.*`는 단순 제거하고, `charge_density_ui.*`와 `ui_color_utils.h`는 `src/ui/data`, `src/ui/widgets` 또는 feature-specific UI로 이동한 뒤 디렉터리를 제거한다. |
| `src/build/infrastructure` | CMake 포함 active legacy gateway가 남아 있지만 목표 구조의 Build에는 `application`, `domain`만 있다. | UI/application의 concrete adapter 직접 의존을 제거하고, adapter가 계속 필요하면 composition root 또는 `src/atoms/infrastructure` 쪽 호환 경계로 옮긴 뒤 `src/build/infrastructure`를 제거한다. |
| `src/edit/infrastructure` | CMake 포함 active legacy gateway가 남아 있지만 목표 구조의 Edit에는 `application`, `domain`만 있다. | UI/application의 concrete adapter 직접 의존을 제거하고, adapter가 계속 필요하면 composition root 또는 `src/atoms/infrastructure` 쪽 호환 경계로 옮긴 뒤 `src/edit/infrastructure`를 제거한다. |
| `src/windows/infrastructure` | CMake 포함 active legacy app window controller가 남아 있지만 목표 구조의 Windows에는 `application`, `domain`만 있다. | ImGui/App concrete 적용부를 `src/ui/app_shell` 또는 `src/ui/windows` adapter로 이동하고, Windows application에는 DTO/service만 남긴다. |
| `src/utilities/domain` | CMake 포함 active BZ domain/calculator 파일이 있으나 목표 구조는 `src/utilities/application`, `src/utilities/brillouin_zone`이다. | BZ option/state/cell/calculator/special point 파일은 `src/utilities/brillouin_zone`로 이동하고, menu request 성격 파일은 `src/utilities/application` 또는 `src/ui/utilities` 경계로 재분류한다. |
| `src/utilities/infrastructure` | CMake 포함 active BZ VTK session과 legacy gateway/factory가 있으나 목표 구조에는 Utilities infrastructure가 없다. | VTK BZ session은 `src/utilities/brillouin_zone` 또는 `src/viewer/infrastructure` 중 실제 책임 위치로 이동하고, legacy gateway/factory는 composition root/adapter 경계로 축소한 뒤 디렉터리를 제거한다. |
| `src/viewer/domain` | CMake 포함 active DTO/command 파일이 있으나 목표 구조의 Viewer에는 `application`, `infrastructure`만 있다. | Viewer 전용 command/state는 `src/viewer/application` 경계로, measurement 등 여러 feature가 공유하는 picking/screen DTO는 `src/common` 또는 명시 공유 DTO 위치로 이동한다. |
| `src/ui/common` | CMake 포함 active `UiMetrics` helper가 있으나 목표 구조에는 `src/ui/common`이 없다. | UI helper 성격이면 `src/ui/widgets` 또는 `src/ui/app_shell`로 이동하고, feature-agnostic 값 객체라면 `src/common`으로 이동한다. |
| `src/icon` | 현재 여러 UI 파일과 `font_manager.*`가 include하는 generated icon header 디렉터리다. 통합 계획서에서는 `src/ui/icons` 이동 대상으로 명시되어 있다. | include 경로를 `src/ui/icons`로 갱신하고, icon preview/debug UI는 `src/ui/icons` 또는 `src/ui/fonts`로 분리한 뒤 root `src/icon`을 제거한다. |

### 6.3 보존 예외 및 제외 영역

| 현재 경로 | 처리 방향 |
| --- | --- |
| `src_260617_0.0.3` | 과거 기준본/reference snapshot으로 유지. 삭제/이관하지 않음 |
| `src_260706_0.0.4` | 과거 기준본/reference snapshot으로 유지. 삭제/이관하지 않음 |
| `src_260803_0.0.4_doxygen` | Doxygen 포함 과거 기준본/reference snapshot으로 유지. 삭제/이관하지 않음 |

`src_260617_0.0.3/`, `src_260706_0.0.4/`, `src_260803_0.0.4_doxygen/`, `resources/`, `dependencies/`, `examples/`, `docs/`, `app/`, `components/`, `lib/`, `types/`는 C++ `src/` 목표 구조와 별도 영역이므로 이 문서의 "목표 구조 밖 코드 제거" 대상에 포함하지 않는다.

### 6.4 현재 비활성 코드 파일 판정

`atoms_template_periodic_table.cpp`, `atoms_template_bravais_lattice.cpp`와 같은 단순 제거 후보는 다음 기준을 모두 만족하는 파일로 판정한다.

- 현재 활성 `CMakeLists.txt`의 `webassembly/src/...` source list에 포함되지 않는다.
- 활성 `src/` 코드에서 파일명 include/reference 또는 선언 symbol reference가 자기 자신 외에 발견되지 않는다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` 내부 동명 파일은 reference snapshot이므로 판정 대상에서 제외한다.

| 파일 | 판정 근거 | Phase 11 처리 |
| --- | --- | --- |
| `src/atoms_template_periodic_table.cpp` | 현재 CMake source list에 없고, 활성 `src/`에서 `renderPeriodicTable` 호출이 없다. 동일 책임은 `src/ui/build/periodic_table_ui.cpp`와 `BuildWindows::RenderPeriodicTableContent`가 수행한다. | 이동 없이 단순 제거 |
| `src/atoms_template_bravais_lattice.cpp` | 현재 CMake source list에 없고, 활성 `src/`에서 `renderCrystalTemplate` 호출이 없다. 동일 책임은 `src/ui/build/bravais_lattice_ui.cpp`와 `BuildWindows::RenderCrystalTemplatesContent`가 수행한다. | 이동 없이 단순 제거 |
| `src/atoms/ui/atoms_template_main_window_ui.cpp`, `src/atoms/ui/atoms_template_main_window_ui.h` | `.cpp`가 현재 CMake source list에 없고, `AtomsTemplateMainWindowUI` symbol은 두 파일 내부에서만 발견된다. Build/Edit/Utilities 패널 호출 책임은 이미 `src/ui/build`, `src/ui/edit`, `src/ui/utilities`로 분산되어 있다. | 두 파일을 함께 단순 제거 |
| `src/atoms/infrastructure/rho_file_parser.h` | 현재 CMake source list에 없고, `RhoFileParser`, `RhoParseResult`, `rho_file_parser` reference가 파일 내부 외에는 발견되지 않는다. 파일 주석도 활성 코드 경로 미참조 legacy 선언으로 기록하고 있다. | 단순 제거 |
| `src/atoms/infrastructure/slice_renderer.h` | 현재 CMake source list에 없고, `SliceRenderer`, `slice_renderer` reference가 파일 내부 외에는 발견되지 않는다. 파일 주석도 활성 코드 경로 미참조 legacy 선언으로 기록하고 있다. | 단순 제거 |

유사하게 파일명 include가 거의 없는 `src/data/domain/charge_density_grid.h`, `grid_data_entry.h`, `slice_display_settings.h`, `volume_display_settings.h`는 현재 CMake source list와 목표 `src/data/domain` 구조에 포함되어 있으므로 이 절의 단순 제거 후보로 분류하지 않는다. 이 파일들은 Data UI 이관 시 실제 사용 여부를 별도 판정한다.

별도 관찰: `src/test_window.*`는 render path가 `src/app.cpp`에서 주석 처리되어 있지만 CMake source list, `src/app.cpp`, `src/app.h`에 아직 연결되어 있다. 따라서 위 표의 "단순 제거"와 달리 App/CMake 참조 제거가 동반되어야 하는 debug UI cleanup 후보로 다룬다. `src/font_manager.*`, `src/atoms/ui/charge_density_ui.cpp`, `src/mouse_interactor_style.*` 내부에도 비활성 코드 block/comment가 있으나 포함 파일 자체는 활성 build path에 있으므로 파일 단위 단순 제거 후보로 분류하지 않는다.

## 7. 현재 의존성 위반 후보

2차 중간보고서 작성 시점의 scan 기준 대표 잔여부는 다음과 같다.

| ID | 근거 | 문제 | 목표 |
| --- | --- | --- | --- |
| P11-DEP-FILE-01 | `src/file/application/file_actions.cpp:15`, `:19`, `:23`, `:27`, `:31`, `:35-36` | File application이 `FileLoader::Instance()` 직접 호출 | `FileActionService` 또는 import/export port 뒤로 이동 |
| P11-DEP-FILE-02 | `src/file/application/structure_export_coordinator.cpp:37` | File application이 `AtomsTemplate::Instance()` 직접 호출 | scene snapshot gateway를 infrastructure로 이동 |
| P11-DEP-WIN-01 | `src/windows/application/focus_service.cpp`, `layout_preset_service.*` | Windows application이 ImGui/DockBuilder 직접 호출 | ImGui 적용은 `src/ui/app_shell` adapter로 이동 |
| P11-DEP-UI-01 | `src/ui/build/*`, `src/ui/edit/*` 일부 | UI가 feature infrastructure gateway 직접 include | UI는 application facade/service만 include |
| P11-DEP-VIEWER-01 | `src/ui/viewer/toolbar.cpp:144` | Viewer UI가 `AtomsTemplate::Instance()` 직접 호출 | boundary atoms action을 build/edit/atoms application service로 이동 |
| P11-DEP-ATOM-01 | `src/atoms/domain/*manager*` | atoms domain이 VTK/Viewer render side effect 보유 | 장기적으로 infrastructure adapter로 이동 또는 legacy exception 명시 |

Phase 11은 최소한 P11-DEP-FILE-01, P11-DEP-FILE-02, P11-DEP-WIN-01, P11-DEP-UI-01, P11-DEP-VIEWER-01을 직접 종료 대상으로 삼는다. P11-DEP-ATOM-01은 범위가 크므로 Phase 12 후보로 둘 수 있지만, 새 domain 코드에 같은 패턴이 확산되지 않도록 금지 scan에 포함한다.

## 8. Phase 11 직접 작업계획

### P11-0. 기준선 및 보호 계약 고정

작업:

- 기존 `docs/refactoring/phase11_detailed_work_plan.md`와 `phase11_detailed_work_result.md`는 historical 문서로만 취급한다.
- 현재 작업트리의 dirty file을 확인하고, 사용자 변경을 되돌리지 않는 기준을 문서화한다.
- Phase 10-1 completed 상태를 기준으로 `src/`, CMake source list, include 경로, singleton/API 사용처, dependency boundary inventory를 재스캔한다.
- `transitional_residuals_tracking.md`의 각 ID를 현재 기준선에서 "재검증 대상", "해당 없음", "기준선 제외", "외부 의존", "이미 반영된 사용자 변경"으로 재분류한다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen`은 보존 예외로 잠근다.
- web/vscode build option과 generated artifact에서 확인해야 할 문자열 목록을 3.1~3.8의 상세 계약 기준으로 고정한다.
- `PTHREADS_OPT`, `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION`, pthread/shared-memory option, modular/non-modular bootstrap, exported function/runtime method 차이를 `host_contract_before_phase11.md`에 명시한다.
- `bind_function.cpp`, `main.cpp`, `app/workbench/page.tsx`, host import/export bridge, `/api/integrate-xsf`를 no-contract-change 파일로 표시한다.
- `createViewer(config)`, `window.VtkModule`, `initIdbfs`, `FS`/`WORKERFS`, `_malloc`/`_free`, `HEAPU8`, `callMain`, `_onBrowserResize`, `g_window` 조건부 사용을 반복 scan 대상으로 문서화한다.
- File import/export 계약의 `writeChunk`, `closeFile`, `handleStructureFile`, `loadArrayBuffer(fileName, true)`, progress popup, `window.vscodeApi` `exportFile`, browser Blob fallback, `/api/integrate-xsf`, parent/opener `postMessage`를 반복 scan 대상으로 문서화한다.
- Phase 11 각 작업 후 반복할 contract scan 명령을 문서화한다.

완료 기준:

- `phase11_redefined/inventories/*before_phase11*` 문서가 존재한다.
- Phase 11 작업 전 dirty file 목록과 처리 방침이 기록되어 있다.
- `transitional_residuals_reclassification_before_phase11.md`에 이전 Phase 11 잔여부의 새 Phase 11 적용 여부가 기록되어 있다.
- `host_contract_before_phase11.md`에 3.1~3.8의 build target/host/API 계약, 보호 파일, scan pattern이 통합 계획서 4장과 동등한 상세 수준으로 기록된다.
- 이후 작업에서 public API 이름, bootstrap 방식, build target별 export/runtime method, File import/export host 계약 변경이 발생하면 Phase 11을 즉시 blocked로 판정하는 규칙이 명시된다.
- Host 계약 변경이 필요한 작업은 Phase 11 직접 수정에서 제외되거나 adapter 방식으로 재설계된다.

### P11-1. 의존성 방향 위반 직접 제거

작업:

- `FocusService`는 focus target과 window title mapping만 계산하게 하고, `LayoutPresetService`는 layout preset DTO, dock split plan, selected tab plan만 생성하게 한다.
- `ImGui::SetWindowFocus`, `DockBuilder*`, `ImGuiViewport`, `ImGuiID`, `ImGuiDockNodeFlags` 적용은 `src/ui/app_shell` 또는 `src/ui/windows` adapter로 이동한다.
- `src/windows/application` header에서 `imgui.h` include를 제거한다.
- `FileActions`가 직접 `FileLoader::Instance()`를 호출하지 않도록 `FileActionService` 또는 기존 `StructureImportService`, `StructureExportService`, `FileDialog` port를 실제 wiring한다.
- `RenderFileDialogs()`는 application state와 `ui/file` renderer를 연결하되, concrete popup state owner는 File application DTO 또는 infrastructure adapter 뒤로 이동한다.
- `StructureExportCoordinator`의 `AtomsTemplate::Instance()` 접근을 `StructureExportSceneGateway` 성격의 port로 이동한다.
- `LegacyFileLoaderAdapter`가 필요하면 `file/infrastructure`에 두되 application에서는 interface만 본다.
- `src/ui/build/bravais_lattice_ui.cpp`, `periodic_table_ui.cpp`에서 `build/infrastructure/legacy_atoms_template_build_gateway.h` 직접 include를 제거한다.
- `src/ui/edit/atom_editor_ui.cpp`, `cell_info_ui.cpp`에서 `edit/infrastructure/legacy_atoms_template_edit_gateway.h` 직접 include를 제거한다.
- UI는 `BuildActions`, `BuildService`, `EditActions`, `AtomEditService`, `CellEditService`, `BondEditService` 또는 application-level facade만 include한다.
- legacy gateway 생성은 feature factory 또는 composition root가 담당한다.
- boundary atoms quick button의 상태 조회와 토글을 application action으로 이동한다.
- 후보 위치는 `src/build/application`, `src/edit/application`, 또는 `src/atoms` application 부재를 고려한 `src/viewer/application` bridge다.
- UI toolbar는 `AtomsTemplate` header를 include하지 않고 action/facade만 호출한다.

완료 기준:

- `rg -n "#include <imgui|ImGui::|DockBuilder|ImGuiID|ImGuiDock" src/windows/application` 결과가 no match다.
- `rg -n "FileLoader::Instance|AtomsTemplate::Instance" src/file/application` 결과가 no match다.
- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui/build src/ui/edit` 결과가 no match다.
- `rg -n "AtomsTemplate::Instance|#include .*atoms_template" src/ui/viewer` 결과가 no match다.
- layout/focus, File import/export, Add atoms, Bravais lattice, Created Atoms, Bonds, Cell Information, boundary atoms ON/OFF smoke가 유지된다.
- UI는 application facade만 호출하고, concrete legacy/VTK 접근은 infrastructure 또는 composition root가 소유한다.

### P11-2. 단순 제거 가능한 비활성 파일 삭제

작업:

- `src/atoms_template_periodic_table.cpp`를 삭제한다.
- `src/atoms_template_bravais_lattice.cpp`를 삭제한다.
- `src/atoms/ui/atoms_template_main_window_ui.cpp`, `src/atoms/ui/atoms_template_main_window_ui.h`를 삭제한다.
- `src/atoms/infrastructure/rho_file_parser.h`를 삭제한다.
- `src/atoms/infrastructure/slice_renderer.h`를 삭제한다.
- 삭제 전후 CMake source list와 활성 `src/` reference를 다시 확인한다.

완료 기준:

- 단순 제거 대상 파일은 `Test-Path src/atoms_template_periodic_table.cpp`, `Test-Path src/atoms_template_bravais_lattice.cpp`, `Test-Path src/atoms/ui/atoms_template_main_window_ui.cpp`, `Test-Path src/atoms/ui/atoms_template_main_window_ui.h`, `Test-Path src/atoms/infrastructure/rho_file_parser.h`, `Test-Path src/atoms/infrastructure/slice_renderer.h` 결과가 모두 `False`다.
- 위 파일명 또는 대표 symbol에 대한 활성 `src/` reference scan이 no match다.
- `src_260*` 내부 동명 파일은 삭제하지 않는다.

### P11-3. 작은 활성 non-target 경로 우선 이동

작업:

- 후보: `custom_ui.*` -> `ui/widgets`, `image.*`/`texture.*` -> `ui/widgets` 또는 `viewer/infrastructure`, `mouse_interactor_style.*` -> `viewer/infrastructure`, `unv_reader.*` -> `mesh/infrastructure`.
- `src/ui/common/ui_metrics.*`를 `src/ui/widgets` 또는 `src/ui/app_shell`로 이동한다.
- `src/icon/*`를 `src/ui/icons/*`로 이동하고 include 경로를 갱신한다.
- `src/viewer/domain/*` 중 viewer command/state는 `src/viewer/application`, shared DTO는 `src/common`으로 이동한다.
- 이동마다 CMake source list와 include path를 함께 갱신한다.

완료 기준:

- 이동한 파일은 old path에 남지 않는다.
- `src/ui/common`, `src/icon`, `src/viewer/domain`은 제거되거나 Phase 12 인계 사유가 파일별로 기록된다.
- icon/font/toolbar/About 표시 smoke가 유지된다.
- CMake source existence scan이 PASS다.
- host/export/bootstrap artifact contract가 유지된다.

### P11-4. Utilities/BZ 경로 재배치

작업:

- `src/utilities/domain`의 BZ option/state/cell/calculator/special point를 `src/utilities/brillouin_zone`로 이동한다.
- menu request 성격 코드는 `src/utilities/application` 또는 `src/ui/utilities`로 재분류한다.
- `src/utilities/infrastructure`의 VTK BZ session과 legacy gateway/factory를 실제 책임 위치로 이동한다.
- BZ controller의 Unit Cell visibility 복원 동작을 baseline 보호 항목으로 유지한다.

완료 기준:

- BZ mode 진입/복귀 동작, Crystal Mode 복귀 시 Unit Cell visibility 복원 동작이 유지된다.
- `src/utilities/domain`, `src/utilities/infrastructure`는 제거되거나 Phase 12 작업 ID를 가진다.
- Utilities UI는 application/BZ facade만 include한다.

### P11-5. Build/Edit/Windows infrastructure 해체

작업:

- P11-4 완료 및 수동 검증에서 특이사항이 없음을 확인한 뒤에만 착수한다.
- `src/build/infrastructure/legacy_atoms_template_build_gateway.*`는 `AtomsTemplate` concrete adapter 성격이므로 `src/atoms/infrastructure`로 이동한다.
- `src/edit/infrastructure/legacy_atoms_template_edit_gateway.*`는 `AtomsTemplate` concrete adapter 성격이므로 `src/atoms/infrastructure`로 이동한다.
- Build/Edit application 계층은 Data/Utilities의 `Default*Gateway()` 패턴을 따른다. 즉 application header에는 port/factory 선언만 두고, concrete legacy adapter 생성은 infrastructure 구현 파일에 숨긴다.
- `BuildActions`와 `EditActions`는 `../infrastructure/legacy_*`를 직접 include하지 않고 `DefaultBuildAtomsGateway()`, `DefaultEditAtomsGateway()` 같은 application-level factory 함수만 사용한다.
- gateway namespace를 이동하는 경우 `src/atoms/atoms_template.h`의 forward declaration과 friend 선언을 함께 갱신한다. friend 접근이 필요한 private legacy API를 public으로 넓히지 않는다.
- `src/windows/infrastructure/legacy_app_window_controller.*`는 현재 실제 생성/호출 경로가 없으면 삭제한다. 실제 사용처가 발견되면 `src/ui/app_shell` 또는 `src/ui/windows` adapter로 이동하고, 그 근거를 결과 문서에 기록한다.
- `src/windows/application/window_controller.h`, `src/windows/application/progress_reporter.h`는 legacy controller 삭제 후 미사용이면 함께 삭제한다. 유지가 필요하면 어떤 호출자가 어떤 Phase 12 작업으로 제거할지 명확히 문서화한다.
- Build/Edit/Windows application 계층에는 DTO/service/port contract만 남긴다. application 구현이 concrete legacy adapter header, `AtomsTemplate::Instance()`, `App::Instance()`, ImGui/DockBuilder를 직접 보지 않도록 한다.

완료 기준:

- `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`가 제거되거나 명확한 Phase 12 인계 대상이 된다.
- `rg -n "build/infrastructure|edit/infrastructure|windows/infrastructure" src CMakeLists.txt` 결과가 no match이거나, 결과 문서의 Phase 12 인계 whitelist와 일치한다.
- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui/build src/ui/edit src/build/application src/edit/application src/windows/application` 결과가 no match다.
- `rg -n "AtomsTemplate::Instance|App::Instance" src/build src/edit src/windows` 결과가 `src/atoms/infrastructure`로 이동한 Build/Edit adapter 외 no match다.
- `rg -n "IWindowController|IProgressReporter|LegacyAppWindowController|window_controller.h|progress_reporter.h" src CMakeLists.txt` 결과가 no match이거나, 결과 문서의 Phase 12 인계 whitelist와 일치한다.
- Build/Edit UI와 Windows application smoke가 유지된다.

### P11-6. `src/atoms/atoms_template.*` facade 책임 분류 보정 및 저위험 1차 분리

착수 전 보정:

- P11-5 이후 `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`는 제거 완료된 기준선으로 취급한다. P11-6/Phase 12에서는 이 경로들이 재생성되지 않는지만 regression scan으로 보존한다.
- P11-6은 `atoms_template.*`의 완전 삭제나 대량 이동을 완료 기준으로 삼지 않는다. 목표는 facade 책임 분류, 저위험 1차 분리, 남은 책임의 Phase 12 no-handoff 완료 조건 확정이다.
- 현재 `src/atoms/domain`에는 atom/bond/cell/surrounding manager가 이미 있으나 일부가 `AtomsTemplate*`, VTK 타입, renderer/batch callback에 의존한다. 따라서 새 domain으로의 기계적 이동보다 domain -> facade 역의존 제거 계획과 port화가 우선이다.
- `src/atoms/ui/charge_density_ui.*`는 ImGui, Emscripten `EM_JS`, OpenGL/GLFW texture, VTK/data renderer, MeshManager, AtomsTemplate 의존을 함께 가진 대형 잔여 파일이다. 단순 path move를 기본 작업으로 삼지 않고, 책임 분류와 저위험 분리만 수행한다.
- `data/domain/grid_data_entry.h` 등 Data domain DTO 후보는 이미 존재하므로, `ChargeDensityUI::GridDataEntry` 유지/대체 여부를 실제 사용 경로 기준으로 판정한다.

작업:

- `src/atoms/atoms_template.*`의 책임을 atom/cell/bond domain state, structure registry, VTK renderer/session, file/CHGCAR/grid apply, Data/charge density, measurement, UI/window wrapper, feature action adapter로 분류하고 문서화한다.
- atom/cell/bond manager의 `AtomsTemplate*`, VTK 타입, renderer/batch callback 의존을 dependency scan으로 확인하고, 직접 제거 가능한 역의존만 port/interface 또는 application callback으로 낮춘다.
- VTK rendering, file I/O, embind/host bridge, worker/FS 관련 책임은 Build Target 및 Host 계약을 건드리지 않는 범위에서만 분리한다.
- UI/window wrapper와 feature action 연결은 `src/ui/*` 또는 각 feature application으로 이동 가능한지 판정하되, About/host bridge/manual test 계약을 변경하지 않는다.
- `src/atoms/ui/ui_color_utils.h`는 include scan으로 UI-only 사용이 확인되면 `src/ui/widgets` 또는 더 적절한 UI 공용 경로로 이동한다.
- `src/atoms/ui/charge_density_ui.*`는 render-only UI, data DTO, renderer/session ownership, Emscripten PNG download bridge, MeshManager/ModelTree coordination으로 책임을 분류한다. 이동은 작은 helper/DTO 수준으로 제한하고, 파일 전체 이동은 Phase 12 후보로 남긴다.
- `ChargeDensityUI::GridDataEntry`를 `data::domain::GridDataEntry`로 대체할 경우 coordinate convention 변환을 명시하고, import/export/embind public name과 `/api/integrate-xsf` 계약은 유지한다.
- measurement workflow/state가 `AtomsTemplate`에 남아 있으면 Phase 12 인계 항목으로 분리 조건과 완료 기준을 기록한다.
- 남은 책임이나 코드 파일이 있으면 이 문서의 남은 계획, Phase 12 no-handoff 기준, 완료 기준을 실제 상태에 맞게 수정한다.

완료 기준:

- `src/atoms/atoms_template.*`가 계속 남는 경우, 남은 책임과 제거 조건이 파일/책임 단위로 명시된다.
- `src/atoms` 직하 facade 유지가 최종 상태로 오해되지 않고, Phase 12 작업 ID가 붙는다.
- `src/atoms/ui` 제거 가능 여부가 파일별로 판정되고, 제거하지 못한 파일은 Phase 12 작업 ID와 완료 기준을 가진다.
- P11-5에서 제거된 `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure` 경로가 재생성되지 않았음이 scan log로 확인된다.

P11-6 실행 후 확정 인계 ID:

- `P12-ATOMS-DOMAIN-PORT-01`: `atom_manager`, `bond_manager`, `cell_manager`, `surrounding_atom_manager`에서 `AtomsTemplate*`, VTK transform/actor 타입, renderer/batch callback 의존을 제거한다.
- `P12-ATOMS-STRUCTURE-REGISTRY-01`: `AtomsTemplate`의 structure registry, unit cell visibility, atom/bond visibility map을 application/domain service로 분리한다.
- `P12-ATOMS-RENDERER-SESSION-01`: `AtomsTemplate`의 atom/bond/unit-cell VTK bridge와 refresh/sync 함수를 renderer session adapter로 축소한다.
- `P12-DATA-CHARGE-UI-01`: `src/atoms/ui/charge_density_ui.*`를 render-only UI, Data application state, renderer/session ownership, Emscripten PNG bridge로 분리한다.
- `P12-DATA-GRID-DTO-01`: `ChargeDensityUI::GridDataEntry`를 `data::domain::GridDataEntry` 또는 명시 converter 기반 DTO로 대체하고 coordinate convention 변환 계약을 고정한다.
- `P12-MEAS-ATOMS-FACADE-01`: `AtomsTemplate`에 남은 measurement workflow/state를 measurement application facade와 overlay session adapter로 이동한다.
- `P12-UI-ATOMS-WINDOW-01`: `AtomsTemplate::Render*Window` wrapper를 `src/ui/build`, `src/ui/edit`, `src/ui/data`, `src/ui/measurement` 또는 각 application controller로 이동한다.
- `P12-DATA-CHARGE-UI-02`: `src/atoms/ui`에 `charge_density_ui.*`만 남은 상태에서 최종 Data UI 이동 후 디렉터리를 제거한다.

### P11-7. 대형 root legacy 파일 분해 범위 판정

작업:

- `src/app.*`, `src/file_loader.*`, `src/vtk_viewer.*`, `src/model_tree.*`, `src/font_manager.*`, `src/mesh*.h/cpp`, `mesh_detail.*`, `mesh_group_detail.*`를 책임별로 분류한다.
- Host 계약 shim, lifecycle, composition root는 임시 보존 가능 항목으로 분리한다.
- UI rendering, business logic, parser, VTK adapter, feature action은 목표 디렉터리로 이동한다.
- Phase 11에서 완전 분해가 큰 파일은 Phase 12 후속 작업 ID와 완료 기준을 부여한다.

완료 기준:

- Phase 11에서 이동할 파일과 Phase 12로 넘길 파일이 분리된다.
- 남은 root 파일은 Host 계약 예외 또는 구체적 후속 작업 ID를 가진다.
- `src/app.*`에 직접 ImGui menu rendering, feature business logic, file/build/edit/data/measurement/utilities concrete logic이 남는 경우 제거 조건이 명시된다.
- `App::Instance()` 직접 호출 위치가 Phase 10-1 대비 감소한다.

### P11-8. 통합 검증 및 결과서

작업:

- web/vscode WASM build를 수행한다.
- generated artifact에서 `createViewer`, `callMain`, `_onBrowserResize`, embind API, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8` 관련 host contract 문자열을 확인한다.
- web build의 `Open Structure File` 표시, Large font preset, Next.js `/workbench` bootstrap, `window.VtkModule`/`initIdbfs` 순서를 확인한다.
- vscode build의 `Open Structure File` 숨김, Small font preset, non-modular `callMain`, `_onBrowserResize` export, `g_window` resize bridge를 확인한다.
- File import/export의 MemFS 전달, `loadArrayBuffer(fileName, true)`, progress popup, `exportFile` 우선, browser Blob fallback, `/api/integrate-xsf`를 확인한다.
- Docker `/workbench` HTTP smoke를 수행한다.
- VSCode extension media copy, package, install을 수행한다.
- Phase 1 baseline 전체 수동 확인 체크리스트를 갱신한다.
- BZ mode 진입 후 Crystal Mode 복귀 시 Unit Cell visibility가 진입 전 표시 상태로 복원되는지 확인한다.
- Phase 11 결과서에는 "완료", "Phase 12 인계", "blocked"를 분리해 기록한다.

완료 기준:

- 자동/계약 검증 PASS. 이때 3.1~3.8의 상세 Host 계약 중 확인 불가 항목은 결과서에 `미수행` 또는 `수동 검증 대기`로 분리 기록한다.
- 실제 Browser/VSCode WebView 수동 확인 결과가 기록된다.
- Phase 11 직접 종료 대상으로 지정한 dependency 위반이 no match다.
- 모든 목표 구조 밖 활성 경로는 `삭제 완료`, `이동 완료`, `Phase 12 인계`, `Host 계약 예외` 중 하나로 판정된다.

## 9. Phase 12 도입 기준

다음 중 하나라도 해당하면 Phase 12를 도입한다.

- `src/file_loader.*`, `src/vtk_viewer.*`, `src/model_tree.*`, `src/font_manager.*` 같은 대형 legacy file 해체가 Phase 11 검증 안정성을 해칠 정도로 커진다.
- `src/atoms/ui/charge_density_ui.*`를 `src/ui/data`로 이동하려면 Data UI state, renderer session, ModelTree action, Emscripten/texture bridge를 함께 분리해야 한다.
- `src/atoms/atoms_template.*`, `src/file_loader.*`, `src/vtk_viewer.*`, `src/model_tree.*`, `src/font_manager.*`, `src/utilities/domain`, `src/utilities/infrastructure`, `src/viewer/domain`, `src/ui/common`, `src/icon` 해체가 여러 feature boundary와 CMake source list를 동시에 바꿔야 한다.
- P11-5에서 제거 완료된 `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`는 Phase 12 직접 목표가 아니라 regression scan 보존 항목으로만 다룬다.
- `src/mesh*.h/cpp`, `mesh_detail.*`, `mesh_group_detail.*`를 `src/mesh`와 `src/ui/windows`로 분리하는 작업이 독립 smoke matrix를 요구한다.
- root file 또는 active non-target directory 제거가 Host 계약 shim 유지와 충돌한다.

권장 Phase 12 제목:

```text
Phase 12. No-Handoff 최종 구조 잔여부 해체
```

Phase 12 직접 목표:

- `src/file_loader.*`를 File application/infrastructure/ui로 분해한다.
- `src/vtk_viewer.*`를 Viewer infrastructure와 UI viewer window로 분해한다.
- `src/model_tree.*`, `mesh_detail.*`, `mesh_group_detail.*`를 UI windows/data와 mesh application/domain으로 분해한다.
- `src/font_manager.*`를 `src/ui/fonts`, `src/ui/icons`, `src/settings/application`으로 분해한다.
- `P12-ATOMS-DOMAIN-PORT-01`, `P12-ATOMS-STRUCTURE-REGISTRY-01`, `P12-ATOMS-RENDERER-SESSION-01` 기준으로 `src/atoms/atoms_template.*`를 domain/application/infrastructure/adapter로 분해한다.
- `P12-DATA-CHARGE-UI-01`, `P12-DATA-GRID-DTO-01` 기준으로 `src/atoms/ui/charge_density_ui.*`를 Data UI/application/infrastructure 경계로 분해한다.
- `P12-MEAS-ATOMS-FACADE-01`, `P12-UI-ATOMS-WINDOW-01` 기준으로 measurement workflow와 feature window wrapper를 `AtomsTemplate`에서 제거한다.
- P11-5에서 제거된 `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure` 경로가 재생성되지 않도록 금지 scan과 완료 기준에 유지한다.
- `src/utilities/domain`, `src/utilities/infrastructure`의 BZ 책임을 `src/utilities/brillouin_zone`, `src/utilities/application`, 필요 시 `src/viewer/infrastructure`로 재배치한다.
- `src/viewer/domain`, `src/ui/common`, `src/icon`을 목표 구조의 허용 위치로 이동하고 old directory를 제거한다.
- `P12-DATA-CHARGE-UI-02` 기준으로 `src/atoms/ui` 제거를 완료한다.

## 10. Phase 13 비도입 및 Phase 12 흡수 기준

2026-09-10 보정 기준으로 Phase 13은 별도 실행 단계로 도입하지 않는다. 기존 Phase 13 후보였던 최종 cleanup 항목은 Phase 12 완료 기준에 흡수한다.

Phase 12로 흡수할 최종 cleanup 목표:

- 목표 구조 밖 root `.h/.cpp` 삭제 완료. 단, `src/main.cpp`, `src/bind_function.cpp` 같은 Host 계약 예외는 보존한다.
- 6.2의 활성 non-target 경로가 모두 허용 구조로 이동되었거나 삭제되었음을 확인한다.
- `src_260*` historical source directories는 보존 대상으로 유지하고, 활성 build/runtime 의존이 없음을 최종 확인한다.
- CMake source list에서 삭제된 파일 path 제거.
- forbidden dependency scan을 CI/checklist 수준으로 고정.
- `transitional_residuals_tracking.md`를 최종 상태로 재작성한다.
- About 정보를 최종 Phase completed로 갱신한다.

Phase 12 no-handoff 완료 기준:

- `Get-ChildItem src -File -Include *.h,*.cpp` 결과가 Host 계약 예외만 남는다.
- `Test-Path src/atoms/atoms_template.cpp`, `Test-Path src/atoms/atoms_template.h` 결과가 모두 `False`다.
- `Test-Path src/atoms/ui`, `Test-Path src/build/infrastructure`, `Test-Path src/edit/infrastructure`, `Test-Path src/windows/infrastructure`, `Test-Path src/utilities/domain`, `Test-Path src/utilities/infrastructure`, `Test-Path src/viewer/domain`, `Test-Path src/ui/common`, `Test-Path src/icon` 결과가 모두 `False`다.
- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui` 결과가 no match다.
- `rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src/*/application src/*/domain` 결과가 whitelist 외 no match다.
- web/vscode build, Docker `/workbench`, VSCode extension package/install, 실제 UI smoke가 PASS다.

Phase 12 진행 중 위 항목 중 하나가 기술적으로 즉시 종료 불가능한 blocker로 확인되면 Phase 13으로 넘기지 않는다. 같은 Phase 12 안에서 blocker 상태, 원인, 해소 조건, 계약 보호 방법을 기록하고 작업을 멈춘다.

## 11. 반복 검증 명령

Phase 11 각 작업 단위 후 다음 scan을 로그로 저장한다.

```powershell
rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src
# PowerShell에서는 src/*/application 같은 path wildcard가 rg 경로 인자로 안전하게 확장되지 않을 수 있으므로,
# 실제 로그 작성 시에는 Get-ChildItem으로 application/domain 경로를 펼치거나 명시 경로를 사용한다.
rg -n "#include <imgui|ImGui::|DockBuilder|ImGuiID|ImGuiDock" src/build/application src/build/domain src/edit/application src/edit/domain src/windows/application src/windows/domain src/data/application src/data/domain src/measurement/application src/measurement/domain src/viewer/application src/viewer/domain src/atoms/domain
rg -n "infrastructure/legacy_|/infrastructure/" src/ui
rg -n "EM_ASM|EM_JS|emscripten" src
rg -n "PTHREADS_OPT|WB_USE_PTHREADS|WB_VSCODE_EXTENSION|-sUSE_PTHREADS|-sSHARED_MEMORY|-pthread|-sMODULARIZE|-sEXPORT_NAME='createViewer'|EXPORTED_FUNCTIONS|EXPORTED_RUNTIME_METHODS" CMakeLists.txt build-wasm-windows.bat build-wasm-linux.sh
rg -n "createViewer|callMain|_onBrowserResize|EMSCRIPTEN_KEEPALIVE|g_window|FS|WORKERFS|HEAPU8|window\\.VtkModule|initIdbfs" src app CMakeLists.txt
rg -n "handleStructureFile|loadArrayBuffer|writeChunk|closeFile|processFileInBackground|showProgressPopup|setProgressPopupText|Open Structure File" src app CMakeLists.txt
rg -n "exportFile|window\\.vscodeApi|Blob|/api/integrate-xsf|postMessage|parent|opener" src app CMakeLists.txt
rg -n "webassembly/src/(atoms/atoms_template|build/infrastructure|edit/infrastructure|windows/infrastructure|utilities/domain|utilities/infrastructure|viewer/domain|ui/common|icon)" CMakeLists.txt
rg -n "#include .*\\.\\./\\.\\./icon|#include .*icon/" src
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
git diff --check
```

권장 로그 위치:

- `docs/refactoring/phase11_redefined/logs/dependency_boundary_scan_after_<step>.log`
- `docs/refactoring/phase11_redefined/logs/host_contract_scan_after_<step>.log`
- `docs/refactoring/phase11_redefined/logs/cmake_source_entries_after_<step>.log`
- `docs/refactoring/phase11_redefined/logs/git_diff_check_after_<step>.log`

## 12. Phase 11 완료 판정

Phase 11은 다음 조건을 만족하면 완료로 판정한다.

1. 기존 Phase 11 산출물을 유효 진행 근거로 사용하지 않고, 재정의 기준선과 결과서가 새로 작성됐다.
2. 3.1~3.8에 명시한 Build Target 및 Host 계약 보호 scan이 PASS다.
3. P11-DEP-FILE-01, P11-DEP-FILE-02, P11-DEP-WIN-01, P11-DEP-UI-01, P11-DEP-VIEWER-01이 종료됐다.
4. 목표 구조 밖 root/source directory 해체 대상이 파일별로 "삭제 완료", "이동 완료", "Phase 12 인계", "Host 계약 예외" 중 하나로 분류됐다.
5. `src/app.*`, `src/file_loader.*`, `src/vtk_viewer.*` 같은 contract-bearing legacy files는 남아 있더라도 남은 책임과 제거 조건이 명시되어 있다.
6. web/vscode WASM build, Docker `/workbench`, VSCode extension package/install, 실제 Browser/VSCode WebView smoke 결과가 기록됐다.

Phase 11에서 모든 목표 구조 밖 파일을 제거하지 못해도 완료가 가능하다. 단, 그 경우 Phase 12 계획서가 함께 작성되어야 하며, 남은 파일은 "막연한 잔여부"가 아니라 구체적인 Phase 12 작업 ID와 완료 기준을 가져야 한다.

## 13. 최종 목표 판정

전체 리팩터링 최종 완료는 Phase 11만으로 자동 달성되지 않는다. 최종 목표는 다음 기준을 모두 만족할 때 달성된 것으로 본다.

- 사용자 UI 메뉴 구조와 `src/ui/<menu-area>`, `src/<feature>/application`, `src/<feature>/domain`, `src/<feature>/infrastructure` 위치가 일치한다.
- 목표 디렉터리 구조 밖 활성 코드 디렉터리와 코드 파일은 제거됐거나 Host 계약 예외로 명시되어 있다. `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen`은 reference snapshot 보존 예외로 유지한다.
- UI 계층은 application/domain DTO만 알고 infrastructure concrete를 직접 include하지 않는다.
- Application 계층은 ImGui, VTK, Emscripten, legacy singleton을 직접 호출하지 않는다.
- Domain 계층은 UI, platform, infrastructure, VTK/Emscripten에 의존하지 않는다. 기존 `atoms/domain` 예외가 남으면 별도 legacy exception 문서와 후속 제거 계획이 있어야 한다.
- Infrastructure 계층은 concrete legacy/VTK/Emscripten 접근을 소유하되 UI rendering을 하지 않는다.
- `4. 빌드 타깃 및 Host 계약`의 web/vscode 차이, pthread/shared-memory flag, modular/non-modular bootstrap, exported function/runtime method, embind public API, Web/Next.js host, VSCode/WebView host, 외부 extension embedding, File import/export host 동작이 유지된다.
