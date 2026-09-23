# Phase 4 세부 작업계획서 - App UI shell, Windows, Settings 분리

작성일: 2026-08-14

상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`

기준 결과보고서: `docs/refactoring/phase3_detailed_work_result.md`

대상 범위: Phase 4. App UI shell, Windows, Settings 분리

## 0. 별도 대화창 실행 지시문

다음 대화창에서 Phase 4를 바로 실행할 때는 아래 문장을 사용한다.

```text
docs/refactoring/phase4_detailed_work_plan.md를 기준으로 Phase 4 작업을 실행한다.
Phase 3 결과 평가서를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며,
먼저 P4-0과 P4-1 기준선 inventory를 작성한 뒤 App UI shell, menu,
dialogs, window state, layout/focus, settings 책임을 작게 분리한다.
main.cpp bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름,
web/vscode menu/font/resize 계약은 변경하지 않는다.
기능 추가가 아니라 책임 분리만 수행하고, 신규/수정 코드에는 한글 Doxygen/계약 보존 주석을 남긴다.
About Phase 정보를 Phase 4 completed로 갱신한 뒤 web/vscode build, Docker /workbench,
VSCode extension package/install, Phase 1 기준 전체 수동 확인 체크리스트,
phase4_detailed_work_result.md 작성까지 진행한다.
```

## 1. 목적

Phase 4의 목적은 `App` singleton이 직접 소유하고 있는 ImGui shell 책임을 기능별 경계로 나누는 것이다. `main.cpp` bootstrap과 host export 계약은 Phase 3에서 고정되었으므로, Phase 4는 `App::renderDockSpaceAndMenu()`, About/progress popup, window visibility flag, layout preset, focus request, settings 초기값/저장 복원 책임을 작은 UI/application 모듈로 이동한다.

Phase 4는 사용자-visible 기능 추가 단계가 아니다. 메뉴 구성, 창 표시 상태, default font preset, progress popup 중 Viewer pause, web/vscode host 차이는 기존 동작과 같아야 한다.

Phase 4 완료 후 기대 상태:

- `src/app.cpp`의 직접 `ImGui::BeginMenu`, `ImGui::MenuItem` 호출이 menu renderer 또는 app shell helper로 이동한다.
- About dialog와 progress popup 렌더링이 `src/ui/dialogs`로 이동한다.
- DockSpace hosting, layout button, layout preset 적용, reset geometry, focus retry가 `src/ui/app_shell` 또는 `src/windows/application` 경계로 분리된다.
- `m_bShow...` window visibility flag가 `WindowState` 같은 명시적 상태 object로 모인다.
- `SaveImGuiIniFile()`와 `LoadImGuiIniFile()`의 embind 이름은 유지하되, window visibility key 저장/복원은 windows/settings 책임으로 나뉜다.
- web build의 `Open Structure File` 표시와 Large font default, vscode build의 import menu 숨김과 Small font default가 유지된다.
- Phase 1 기준 전체 기능 수동 확인과 web/vscode smoke가 완료된다.

## 2. 최신 기준선

Phase 4는 `docs/refactoring/phase3_detailed_work_result.md`의 최종 상태를 기준선으로 삼는다.

Phase 3 완료 상태:

- 평가 결론은 "Phase 3 완료"이다.
- `main.cpp` bootstrap 실행 순서 before/after가 동일하다.
- web build의 `createViewer` 계약이 유지된다.
- vscode build의 `callMain`, `_onBrowserResize` 계약이 유지된다.
- `bind_function.cpp` embind public 함수 이름이 유지된다.
- `BUILD_TARGET=web` 및 `BUILD_TARGET=vscode` WASM build가 완료되었다.
- Docker `/workbench` HTTP smoke가 완료되었다.
- VSIX package 생성과 VS Code extension 설치가 완료되었다.
- 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인이 완료되었고 다른 특이사항은 없다.
- Crystal Viewer 진입 초반 preload warning과 Brillouin Zone Plot 진입 시 반복 info 로그는 기능 회귀가 아닌 참고사항으로 원인 분석과 후속 개선 후보가 기록되어 있다.
- Phase 3 산출 코드에는 기능 이동, runtime wiring 변경, `VTK-Workbench.js` script URL 안정화, Brillouin Zone Plot cache 구현이 적용되지 않았다.

Phase 3 이후 제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 `0.0.4` 기준본에서도 재현된 기존 오동작이다. Phase 4 회귀 체크리스트에서도 제외한다.
- `window visibility 저장/복원 key가 기존 설정과 호환된다` 항목은 `/settings/window_visibility.ini`에 직접 접근하거나 legacy key를 주입해 확인해야 한다. 현재 수동 검증 환경에서는 접근 방법이 없으므로 전체 기능 체크리스트에서는 제외하되, Phase 4 구현 작업에서는 key 호환성 보존 inventory와 단위 수준 검증 항목으로 반드시 다룬다.

보존 파일:

- `CMakeLists_0.0.4.txt`는 리팩터링 착수 전 `CMakeLists.txt` 보존본이다. Phase 4에서 수정하지 않는다.

## 3. Phase 4 보호 계약

### 3.1 Phase 3 bootstrap/export 계약

Phase 4는 아래 항목을 변경하지 않는다.

- `main.cpp` bootstrap 실행 순서
- web build의 `createViewer(moduleConfig)` bootstrap
- vscode build의 `callMain` bootstrap
- `_onBrowserResize` C linkage, `EMSCRIPTEN_KEEPALIVE`, export symbol
- `RegisterVscodeResizeWindow(window)` 호출 위치
- CMake link/export option 값
- `src/bind_function.cpp`의 embind public 함수 이름

검증 기준은 Phase 3 inventory와 동일하다.

### 3.2 web/vscode UI 계약

반드시 유지할 사용자-visible 계약:

- web build에서는 File menu에 `Open Structure File`이 표시된다.
- vscode build에서는 File menu의 browser `Open Structure File` 항목이 숨겨진다.
- web build의 초기 font preset은 Large이다.
- vscode build의 초기 font preset은 Small이다.
- VSCode WebView resize 시 canvas, ImGui display size, OpenGL viewport 갱신이 유지된다.
- VSCode WebView에서 export는 VS Code Save Dialog 경로를 우선 사용한다.
- browser build에서 export는 browser download fallback을 유지한다.

### 3.3 window visibility key 계약

`SaveImGuiIniFile()`와 `LoadImGuiIniFile()`가 사용하는 stable key는 유지한다.

개별 window key:

- `viewer`
- `model_tree`
- `periodic_table_window`
- `crystal_templates_window`
- `brillouin_zone_plot_window`
- `created_atoms_window`
- `bonds_management_window`
- `cell_information_window`
- `charge_density_viewer_window`
- `slice_viewer_window`
- `magnetization_arrow_viewer_window`

legacy group key:

- `crystal_builder_window`
- `crystal_editor_window`
- `advanced_view_window`

저장/복원 책임을 분리하더라도 파일 경로 `/settings/window_visibility.ini`, key 이름, legacy group key 해석 결과는 보존한다.

### 3.4 progress popup 계약

`App::ShowProgressPopup()`, `App::SetProgressPopupText()`의 embind 이름과 host 호출 의미를 유지한다.

보존할 동작:

- progress popup이 표시되면 Viewer render pause 상태가 기존처럼 설정된다.
- progress popup이 닫히면 Viewer render pause 상태가 기존처럼 해제된다.
- popup title/text/progress 표시 흐름이 유지된다.

### 3.5 주석과 문서 계약

- 신규/수정 C++ header와 주요 class/function에는 한글 Doxygen 주석을 추가한다.
- 기존 코드 변경 지점에는 "Phase 4 책임 분리" 또는 "계약 보존" 의도를 짧게 남긴다.
- `docs/doxygen_comment_guide.md`가 있으면 해당 기준을 우선한다.

## 4. 포함 범위

### 4.1 코드 포함 범위

Phase 4에서 수정할 수 있는 기존 파일:

- `src/app.cpp`
- `src/app.h`
- `CMakeLists.txt`
- `src/ui/menu/menu_visibility_policy.h`
- `src/ui/menu/menu_visibility_policy.cpp`
- `src/platform/build_profile.h`
- `src/windows/domain/window_id.h`
- `src/windows/application/window_controller.h`
- `src/settings/application/settings_store.h`

Phase 4에서 추가할 수 있는 후보 파일:

```text
src/ui/menu/main_menu_bar.h
src/ui/menu/main_menu_bar.cpp
src/ui/dialogs/about_dialog.h
src/ui/dialogs/about_dialog.cpp
src/ui/dialogs/progress_popup.h
src/ui/dialogs/progress_popup.cpp
src/ui/app_shell/dockspace_shell.h
src/ui/app_shell/dockspace_shell.cpp
src/ui/app_shell/layout_bar.h
src/ui/app_shell/layout_bar.cpp
src/windows/domain/window_state.h
src/windows/application/focus_service.h
src/windows/application/focus_service.cpp
src/windows/application/layout_preset_service.h
src/windows/application/layout_preset_service.cpp
src/windows/application/window_visibility_store.h
src/windows/application/window_visibility_store.cpp
src/settings/application/default_ui_settings_provider.h
src/settings/application/default_ui_settings_provider.cpp
```

실제 파일명은 P4-1 inventory 후 기존 구조와 충돌하지 않도록 조정할 수 있다. 단, 새 `.cpp/.h` 파일을 추가하면 `CMakeLists.txt`의 `add_executable()` source list에는 `webassembly/src/...` prefix로 누락 없이 추가한다.

### 4.2 문서 포함 범위

Phase 4 실행 중 생성할 산출물:

```text
docs/refactoring/phase4/
  README.md
  inventories/
    app_ui_responsibility_before_phase4.md
    window_state_key_inventory_before_phase4.md
    menu_action_inventory_before_phase4.md
    layout_focus_inventory_before_phase4.md
    settings_profile_inventory_before_phase4.md
    cmake_source_list_before_phase4.txt
    app_ui_responsibility_after_phase4.md
    window_state_key_inventory_after_phase4.md
    menu_action_inventory_after_phase4.md
    layout_focus_inventory_after_phase4.md
    settings_profile_inventory_after_phase4.md
    cmake_source_list_after_phase4.txt
  logs/
    static_scan_before_phase4.log
    static_scan_after_phase4.log
    dependency_boundary_scan_after_phase4.log
    build_web_phase4.log
    docker_workbench_phase4.log
    build_vscode_phase4.log
    vscode_extension_package_phase4.log
  smoke_tests/
    manual_checklist_phase4.md

docs/refactoring/phase4_detailed_work_result.md
```

## 5. 제외 범위

Phase 4에서는 아래 작업을 하지 않는다.

- `main.cpp` bootstrap 순서를 바꾸지 않는다.
- CMake export/link option 값을 바꾸지 않는다.
- `bind_function.cpp` embind 함수 이름을 변경하지 않는다.
- File import/export domain 구현을 `StructureImportService`/`StructureExportService`로 본격 wiring하지 않는다. 해당 작업은 Phase 5 범위이다.
- `download_text_file`, `post_xsf_to_api`, MemFS import bridge 의미를 변경하지 않는다.
- Build/Edit/Measurement/Data/Utilities 기능 UI를 별도 feature directory로 이동하지 않는다. 해당 작업은 Phase 6 이후 범위이다.
- Phase 3에서 기록한 `VTK-Workbench.js` script URL 안정화와 Brillouin Zone Plot cache 구현은 Phase 4 필수 범위가 아니다.
- 사용자-visible 메뉴명, 창 title, 저장 key, 기본 layout preset 의미를 변경하지 않는다.

## 6. 작업 원칙

- 기존 사용자 변경을 되돌리지 않는다.
- 먼저 inventory를 작성하고, 그 다음 코드 이동을 수행한다.
- 큰 함수 전체를 한 번에 재작성하지 않는다. renderer/helper 추출 후 기존 branch 결과와 비교한다.
- UI renderer는 ImGui를 호출할 수 있지만, build profile, host, file/dialog 정책은 기존 policy/helper를 통해 조회한다.
- 새 application/domain header는 가능하면 ImGui, Emscripten, VTK concrete header include를 피한다.
- 기존 singleton 직접 호출을 당장 모두 제거하려 하지 않는다. Phase 4의 핵심은 App shell 책임 분리이며, 기능별 service wiring은 후속 Phase로 남긴다.
- `App` public static wrapper와 embind entry는 외부 계약이므로 이름과 의미를 유지한다.

## 7. 세부 작업 패키지

### P4-0. 기준선 준비 및 보호 규칙 확인

작업:

- `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`의 Phase 4, 11.5, 11.6, 완료 정의를 확인한다.
- `docs/refactoring/phase3_detailed_work_result.md`의 Phase 3 완료, 수동 확인 완료, 참고사항, Phase 4 진입 조건을 확인한다.
- `git status --short`로 기존 변경과 untracked 파일을 확인한다.
- 기존 사용자 변경은 되돌리지 않는다는 원칙을 작업 기록에 남긴다.

완료 기준:

- Phase 4 기준선이 Phase 3 결과 평가서임을 명시한다.
- Phase 3 참고사항이 Phase 4 blocker가 아님을 기록한다.

### P4-1. Phase 4 시작 기준선 inventory 작성

작업:

- `docs/refactoring/phase4/README.md`와 하위 디렉터리를 만든다.
- `src/app.cpp`, `src/app.h`에서 App UI 책임을 inventory로 기록한다.
- window flag와 save/load key를 inventory로 기록한다.
- menu item별 action, window flag, focus target, host visibility 조건을 inventory로 기록한다.
- layout preset별 window visibility 결과와 DockBuilder docking target을 inventory로 기록한다.
- `SetInitFontSize()`와 `MenuVisibilityPolicy`의 build profile 의존성을 inventory로 기록한다.
- `CMakeLists.txt` source list before snapshot을 저장한다.
- static scan before log를 저장한다.

권장 명령:

```powershell
New-Item -ItemType Directory -Force docs/refactoring/phase4/inventories,docs/refactoring/phase4/logs,docs/refactoring/phase4/smoke_tests
rg -n "renderDockSpaceAndMenu|renderAboutPopup|renderProgressPopup|SaveImGuiIniFile|LoadImGuiIniFile|SetInitFontSize|BeginMenu|MenuItem|m_bShow|LayoutPreset|FocusTarget|WB_VSCODE_EXTENSION" src/app.cpp src/app.h > docs/refactoring/phase4/logs/static_scan_before_phase4.log
rg -n "webassembly/src/.*(app|ui|windows|settings|platform)" CMakeLists.txt > docs/refactoring/phase4/inventories/cmake_source_list_before_phase4.txt
```

완료 기준:

- before inventory가 App shell, menu, dialogs, window state, layout/focus, settings profile를 모두 포함한다.
- Phase 3 export/embind/bootstrap 계약 touchpoint가 변경 전 기준으로 확인되어 있다.

### P4-2. WindowState 도입

작업:

- `src/windows/domain/window_state.h`에 window visibility flag aggregate를 추가한다.
- 기존 `m_bShow...` flag를 한 번에 외부로 노출하지 않고, App 내부에서 `WindowState`를 소유하도록 전환한다.
- `WindowId`와 `WindowState` field mapping helper를 추가한다.
- public static wrapper인 `ShowCrystalBuilderWindow`, `ShowCrystalEditorWindow`, `ShowAdvancedViewWindow`, `ShowAtomsTemplateWindow` 의미를 보존한다.
- `renderImGuiWindows()`의 window 표시 조건이 기존 결과와 동일하도록 갱신한다.

완료 기준:

- 기존 window title과 visibility toggle 결과가 동일하다.
- `SaveImGuiIniFile()`와 `LoadImGuiIniFile()`가 사용하는 key 값이 변경되지 않는다.

### P4-3. Dialog renderer 분리

작업:

- About dialog를 `src/ui/dialogs/about_dialog.*`로 이동한다.
- progress popup 렌더링을 `src/ui/dialogs/progress_popup.*`로 이동한다.
- About dialog는 Phase 4 완료 시 `Phase 4`, `completed`, `App UI Shell Separation` 정보를 표시하도록 갱신한다.
- About dialog에서 `platform::BuildProfileName()` 표시를 유지한다.
- `App::renderAboutPopup()`와 `App::renderProgressPopup()`는 새 renderer 호출 facade로 축소하거나 제거한다.

완료 기준:

- About popup UI 텍스트와 layout이 기존과 동등하다.
- progress popup 표시 중 Viewer render pause 동작이 유지된다.
- web/vscode WASM 산출물에서 Phase 4 About 문자열이 검색된다.

### P4-4. Main menu renderer 분리

작업:

- `src/ui/menu/main_menu_bar.*`를 추가한다.
- `App::renderDockSpaceAndMenu()` 내부의 menu bar rendering을 `MainMenuBar`로 이동한다.
- `MenuVisibilityPolicy::ShouldShowBrowserStructureImport()`를 계속 사용한다.
- menu renderer는 action callback 또는 작은 action struct를 통해 App/legacy singleton 동작을 호출한다.
- File, Edit, Build, Measurement, Data, Utilities, Settings, Windows 메뉴명과 item label을 변경하지 않는다.
- `Open Structure File` 표시 조건은 web true, vscode false를 유지한다.

완료 기준:

- `src/app.cpp`에서 직접 `ImGui::BeginMenu`, `ImGui::MenuItem` 호출 수가 크게 줄어든다.
- web/vscode File menu visibility가 Phase 3와 동일하다.
- menu action 실행 결과가 Phase 3 수동 확인 기준과 동일하다.

### P4-5. DockSpace shell과 layout bar 분리

작업:

- DockSpace parent window setup, DockBuilder node 생성, DockSpace submit을 `src/ui/app_shell/dockspace_shell.*`로 이동한다.
- Layout 1/2/3/Reset button rendering을 `src/ui/app_shell/layout_bar.*` 또는 `dockspace_shell`의 하위 helper로 이동한다.
- Layout button label과 tooltip은 기존과 동일하게 유지한다.
- `m_bFullDockSpace` debug toggle 의미를 유지한다.

완료 기준:

- Docking enable/disable 조건에서 기존처럼 동작한다.
- Layout 1/2/3/Reset 적용 후 주요 window visibility와 docking 결과가 기존과 동일하다.

### P4-6. LayoutPresetService와 FocusService 분리

작업:

- `LayoutPresetService`가 `LayoutPreset` 요청을 받아 window state와 DockBuilder 적용을 담당하도록 분리한다.
- `FocusService`가 focus target, retry count, window title mapping을 담당하도록 분리한다.
- reset geometry 계산과 forced window layout 요청을 작은 helper로 분리한다.
- layout 전환 시 pending focus 초기화 규칙을 보존한다.

완료 기준:

- 메뉴에서 창을 열 때 focus 이동이 기존처럼 동작한다.
- Reset docking 후 기본 window geometry가 기존처럼 적용된다.
- layout preset 적용 후 Model Tree focus 요청이 기존처럼 동작한다.

### P4-7. Window visibility 저장/복원 분리

작업:

- `WindowVisibilityStore` 또는 동등한 helper를 추가한다.
- `SaveImGuiIniFile()`의 window visibility 쓰기를 helper로 이동한다.
- `LoadImGuiIniFile()`의 window visibility 읽기와 legacy group key 해석을 helper로 이동한다.
- `/settings/window_visibility.ini` path와 key 이름을 유지한다.
- 파일이 없을 때 default layout 적용, Viewer 표시, 기타 창 숨김 동작을 유지한다.
- `SaveImGuiIniFile()`와 `LoadImGuiIniFile()` static/embind 호출 이름은 유지한다.

완료 기준:

- 저장 파일 key 목록이 Phase 3와 동일하다.
- legacy group key를 읽었을 때 개별 window flag 결과가 Phase 3와 동일하다.
- IDBFS mount/sync 호출 순서가 변경되지 않는다.

### P4-8. Default UI settings provider 정리

작업:

- `SetInitFontSize()`의 build profile별 default 선택을 `DefaultUiSettingsProvider` 또는 `platform::DefaultFontSizePresetValue()` 호출로 정리한다.
- `WB_VSCODE_EXTENSION` 직접 분기가 App UI 코드에 반복되지 않도록 한다.
- color style과 font size localStorage key 이름을 유지한다.

완료 기준:

- web build default font preset Large가 유지된다.
- vscode build default font preset Small이 유지된다.
- localStorage에 저장된 font preset이 있으면 기존처럼 우선 적용된다.

### P4-9. CMake source list 갱신 및 주석 점검

작업:

- 새 `.cpp/.h` 파일을 `CMakeLists.txt` source list에 추가한다.
- `webassembly/src/...` prefix를 유지한다.
- Phase 3에서 보호한 link/export option block은 변경하지 않는다.
- 신규/수정 파일의 한글 Doxygen 주석과 계약 보존 주석을 점검한다.

완료 기준:

- CMake source list에 새 파일 누락이 없다.
- export option, compile definition, build target branch 의미가 Phase 3와 동일하다.

### P4-10. after inventory 및 정적 scan

작업:

- App UI responsibility after inventory를 작성한다.
- window state/key after inventory를 작성한다.
- menu action after inventory를 작성한다.
- layout/focus after inventory를 작성한다.
- settings profile after inventory를 작성한다.
- CMake source list after snapshot을 저장한다.
- `app.cpp` 직접 ImGui menu 호출 scan, `WB_VSCODE_EXTENSION` 직접 분기 scan, embind/export scan을 저장한다.
- `git diff --check`를 실행한다.

권장 명령:

```powershell
rg -n "BeginMenu|MenuItem|renderAboutPopup|renderProgressPopup|m_bShow|WB_VSCODE_EXTENSION" src/app.cpp src/app.h src/ui src/windows src/settings > docs/refactoring/phase4/logs/static_scan_after_phase4.log
rg -n "createViewer|callMain|onBrowserResize|_onBrowserResize|EMSCRIPTEN_KEEPALIVE|emscripten::function" CMakeLists.txt src/main.cpp src/platform src/bind_function.cpp > docs/refactoring/phase4/logs/dependency_boundary_scan_after_phase4.log
git diff --check
```

완료 기준:

- `app.cpp` menu/dialog/app shell 책임이 Phase 3보다 줄어든 것이 inventory에 나타난다.
- Phase 3 bootstrap/export/embind 계약 변경이 없음을 기록한다.

### P4-11. web build 및 Docker smoke

작업:

- `BUILD_TARGET=web` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `createViewer` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 4 About 문자열을 확인한다.
- Docker image를 빌드하고 `/workbench` HTTP 200을 확인한다.

권장 명령:

```powershell
cmd /c "..\emsdk\emsdk_env.bat && npm.cmd run build-wasm:release" 2>&1 | Tee-Object -FilePath docs/refactoring/phase4/logs/build_web_phase4.log
rg -a -n "createViewer" build-wasm-output/web/VTK-Workbench.js
rg -a -n "Phase 4|completed|App UI Shell Separation|Build target" build-wasm-output/web/VTK-Workbench.wasm
docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy . 2>&1 | Tee-Object -FilePath docs/refactoring/phase4/logs/docker_workbench_phase4.log
docker run --rm -d -p 3000:3000 --name crystalviewer-test-phase4 crystalviewer-nextjs:0.0.4
```

완료 기준:

- web build가 성공한다.
- Docker `/workbench`가 HTTP 200을 반환한다.
- About popup이 Phase 4 completed와 Build target web을 표시한다.

### P4-12. vscode build 및 extension smoke

작업:

- `BUILD_TARGET=vscode` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `callMain`, `onBrowserResize` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 4 About 문자열을 확인한다.
- VSCode extension `media/`에 vscode 산출물을 복사한다.
- VSIX package를 생성하고 VS Code에 설치한다.

권장 명령:

```powershell
$env:BUILD_TARGET='vscode'
cmd /c "build-wasm-windows.bat" 2>&1 | Tee-Object -FilePath docs/refactoring/phase4/logs/build_vscode_phase4.log
rg -a -n "callMain|onBrowserResize" build-wasm-output/vscode/VTK-Workbench.js
rg -a -n "Phase 4|completed|App UI Shell Separation|Build target" build-wasm-output/vscode/VTK-Workbench.wasm
```

확인:

- extension root는 `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`를 우선 사용한다.
- VSIX package가 생성된다.
- 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4` 또는 현재 package id가 확인된다.

완료 기준:

- vscode build가 성공한다.
- `_onBrowserResize`, `callMain`, File menu import 숨김, default Small font 계약이 유지된다.

### P4-13. 전체 기능 수동 확인

작업:

- Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영한다.
- `About`의 Phase 번호와 build target만 Phase 4 기준으로 갱신한다.
- web `/workbench`에서 8.1~8.10 항목을 확인한다.
- VSCode Extension에서 8.11 항목을 확인한다.
- 수행하지 못한 항목이 있으면 삭제하지 않고 `[ ]`와 `미수행`으로 남긴다.
- 특이사항이 없으면 결과 기록란에 `발견 이슈: 없음`, `Phase 4 회귀 판정: 없음`으로 기록한다.

완료 기준:

- `docs/refactoring/phase4/smoke_tests/manual_checklist_phase4.md`가 작성된다.
- Phase 4 결과 평가서 8절에 체크리스트가 병합된다.

### P4-14. Phase 4 결과 평가서 작성

작업:

- `docs/refactoring/phase4_detailed_work_result.md`를 작성한다.
- Phase 2/Phase 3 결과 평가서의 양식을 따른다.
- Phase 3 기준선, 제외 항목, 수동 확인 완료/특이사항 없음 상태를 반영한다.
- 변경 파일, 신규 파일, CMake source list, build 결과, 수동 확인 결과를 기록한다.

필수 섹션:

1. 종합 평가
2. 주요 산출물 평가
3. 작업 패키지별 평가
4. 코드 변경 평가
5. 빌드 및 계약 검증 결과
6. 완료 정의 충족 여부
7. 수동 확인 완료 및 참고 사항
8. Phase 4 이후 전체 기능 수동 확인 체크리스트
9. Phase 5 진입 조건 확인
10. 최종 판정

완료 기준:

- Phase 4 완료 여부와 Phase 5 진입 조건이 명확히 기록된다.
- 수동 확인 체크리스트가 결과 평가서에 병합되어 있다.

## 8. About Phase 갱신 기준

Phase 4 구현 마지막 단계에서 `src/app.cpp` 또는 분리된 About dialog renderer의 Phase 정보를 아래 값으로 갱신한다.

- Phase: `Phase 4`
- Title: `App UI Shell Separation`
- Status: `completed`
- Updated: `2026-08-14` 또는 실제 완료일
- Summary: `App menu, dialogs, window state, layout, and settings responsibilities separated`
- Build target: `platform::BuildProfileName()` 결과 유지

web/vscode WASM 산출물에서 아래 문자열을 확인한다.

```text
Phase 4
completed
App UI Shell Separation
Build target
App menu, dialogs, window state, layout, and settings responsibilities separated
```

## 9. build와 검증 gate

필수 자동/CLI 검증:

- `git diff --check`
- `BUILD_TARGET=web` WASM build
- web artifact `createViewer` 문자열 확인
- web wasm Phase 4 About 문자열 확인
- Docker `/workbench` HTTP 200
- `BUILD_TARGET=vscode` WASM build
- vscode artifact `callMain`, `onBrowserResize` 문자열 확인
- vscode wasm Phase 4 About 문자열 확인
- VSIX package 생성 및 VS Code 설치
- CMake source list 누락 없음
- `bind_function.cpp` embind 이름 변경 없음
- `main.cpp` bootstrap 실행 순서 변경 없음

필수 수동 확인:

- web `/workbench`에서 Phase 1 기준 8.1~8.10 항목 확인
- VSCode Extension에서 Phase 1 기준 8.11 항목 확인
- 수동 확인 결과 기록란 작성

## 10. 완료 정의

Phase 4는 다음 조건을 모두 만족해야 완료로 판정한다.

- Phase 4 기준선 inventory가 `docs/refactoring/phase4/inventories/`에 작성되어 있다.
- `src/app.cpp`의 menu/dialog/app shell 직접 렌더링 책임이 분리되어 있다.
- window visibility flag가 `WindowState` 또는 동등한 명시적 상태 object로 모여 있다.
- window visibility 저장/복원 key와 legacy group key 호환성이 보존되어 있다.
- layout preset과 focus retry 동작이 기존과 동일하다.
- progress popup 표시 중 Viewer render pause 동작이 유지된다.
- web build의 import menu 표시와 Large font default가 유지된다.
- vscode build의 import menu 숨김과 Small font default가 유지된다.
- `main.cpp` bootstrap 실행 순서와 CMake export 계약이 Phase 3와 동일하다.
- `bind_function.cpp` embind public 함수 이름이 변경되지 않았다.
- About popup에 Phase 4 completed 정보가 반영되어 있다.
- `BUILD_TARGET=web` build와 Docker `/workbench` smoke가 성공한다.
- `BUILD_TARGET=vscode` build와 VSIX package/install이 성공한다.
- Phase 1 기준 전체 기능 수동 확인 체크리스트가 Phase 4 결과서에 반영되어 있다.
- 실제 web/vscode UI 수동 확인이 완료되고 특이사항이 없거나, 발견 이슈가 기존 오동작/신규 회귀/미수행으로 분리 기록되어 있다.
- `phase4_detailed_work_result.md`가 작성되어 있다.

## 11. Phase 4 이후 전체 기능 수동 확인 체크리스트 기준

Phase 4 결과 평가서에는 Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영한다. `About`의 Phase 번호와 수행 결과 기록만 Phase 4 기준으로 갱신한다.

제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 기존 오동작이므로 Phase 4 회귀 체크리스트에서 제외한다.
- `/settings/window_visibility.ini` legacy key 호환성은 수동 UI 체크리스트에서는 제외하되, Phase 4 구현 및 inventory 검증 항목으로 별도 확인한다.

체크리스트 구성:

- 수동 확인 공통 조건
- 공통 UI 및 Viewer
- File 메뉴
- Build 메뉴
- Edit 메뉴
- Measurement 메뉴
- Data 메뉴
- Utilities 메뉴
- Settings 메뉴
- Windows 메뉴와 Layout
- VSCode Extension 수동 확인
- 수동 확인 결과 기록란

## 12. Phase 5 진입 조건

Phase 5는 File 기능 분리 단계이다. Phase 5 진입 전에는 다음 조건을 확인한다.

- Phase 4 결과 평가서가 작성되어 있다.
- App menu/dialog/app shell 분리 후 기존 UI 동작이 보존되었다.
- `main.cpp` bootstrap 실행 순서와 web/vscode export 계약이 유지된다.
- `bind_function.cpp` embind 이름이 유지된다.
- web/vscode build, Docker `/workbench`, VSIX package/install이 완료되어 있다.
- 실제 브라우저와 VS Code WebView의 전체 기능 수동 클릭 검증이 완료되었다.
- File menu import/export 동작이 Phase 3/4 기준과 동일하다.
- Phase 5에서 다룰 host import/export 계약 변경 가능 지점이 결과 평가서에 분리 기록되어 있다.
