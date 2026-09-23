# Phase 7 세부 작업계획서 - Measurement 기능 분리

작성일: 2026-08-24

Phase 7 수동 테스트 반영: 2026-08-24 사용자 확인 기준, Measurement smoke matrix와 Phase 1 기준 전체 수동 확인에서 특이사항 없음.

상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`

호환성 보조 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_v2.md`

기준 결과보고서: `docs/refactoring/phase6_detailed_work_result.md`

잔여부 추적 문서: `docs/refactoring/transitional_residuals_tracking.md`

대상 범위: Phase 7. Measurement 기능 분리

## 0. 별도 대화창 실행 지시문

다음 대화창에서 Phase 7을 바로 실행할 때는 아래 문장을 사용한다.

```text
docs/refactoring/phase7_detailed_work_plan.md를 기준으로 Phase 7 작업을 실행한다.
Phase 6 결과 평가서를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며,
먼저 P7-0과 P7-1 기준선 inventory를 작성한 뒤 Measurement 기능 책임을 작게 분리한다.
현재 AtomsTemplate에 남아 있는 Measurement menu 진입, MeasurementMode/MeasurementType,
measurement item/list state, picked atom workflow, 빈 공간 클릭 처리, center 계열 drag selection,
Distance/Angle/Dihedral/Geometric Center/Center of Mass 계산, overlay actor 생성/삭제/visibility,
measurement mode overlay와 Preference style control 흐름을
measurement/domain, measurement/application, measurement/infrastructure, ui/measurement 경계로 나눈다.
main.cpp bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름,
web/vscode File menu 표시/숨김, progress popup, MemFS 파일 전달, window.vscodeApi exportFile
postMessage 우선 동작, browser download fallback, /api/integrate-xsf 계약은 변경하지 않는다.
Phase 6 Build/Edit 계약과 File 기능의 Phase 5 전환기 잔여부는 악화시키지 말고,
Phase 7에서 직접 건드린 잔여부만 정리하거나 docs/refactoring/transitional_residuals_tracking.md와
phase7_detailed_work_result.md의 "전환기 잔여부 및 후속 Phase 제거 예정 항목"에
현재 라인번호와 제거 예정 Phase를 함께 갱신한다.
기능 추가가 아니라 책임 분리만 수행하고, 신규/수정 코드에는 한글 Doxygen/계약 보존 주석을 남긴다.
About Phase 정보를 Phase 7 completed로 갱신한 뒤 web/vscode build, Docker /workbench,
VSCode extension package/install, Measurement smoke matrix, Phase 1 기준 전체 수동 확인 체크리스트,
phase7_detailed_work_result.md 작성까지 진행한다.
```

## 1. 목적

Phase 7의 목적은 `AtomsTemplate`와 `VtkViewer`에 흩어져 있는 Measurement 관련 UI, picking workflow, 계산, overlay actor 조작 책임을 기능 경계로 분리하는 것이다.

Phase 7은 사용자-visible 기능 추가 단계가 아니다. 메뉴 label, mode 이름, overlay title, Preference style control label, 측정 생성 규칙, measurement list 표시/삭제/visibility 의미, Viewer picking 의미, build/host/export 계약은 Phase 6 기준과 동일해야 한다.

Phase 7 완료 후 기대 상태:

- Measurement menu의 `Distance`, `Angle`, `Dihedral`, `Geometric Center`, `Center of Mass` 실행은 `measurement/application/MeasurementActions` 또는 동등한 facade를 통해 이루어진다.
- Measurement mode와 item/list domain type은 `src/measurement/domain`에 위치한다.
- 거리, 각도, 이면각, geometric center, center of mass 계산은 `MeasurementCalculator` 또는 동등한 pure domain/application helper로 분리된다.
- Measurement picking workflow는 `MeasurementService` 또는 동등한 application service 뒤로 이동한다.
- VTK actor 생성과 Viewer 등록/삭제는 `measurement/infrastructure` adapter 또는 `viewer::application::ISceneActorGateway` 기반 adapter 뒤로 모인다.
- Measurement overlay ImGui code는 `src/ui/measurement`에 위치하거나, 이동이 위험한 경우 wrapper와 line number가 결과 평가서에 잔여부로 기록된다.
- `App`과 `MainMenuBar`는 Measurement menu callback에서 `AtomsTemplate` concrete enum/API를 직접 알지 않는다.
- `VtkViewer`의 measurement click/empty click/drag selection 호출은 service facade 또는 작은 gateway를 통한다. 남는 직접 호출은 Phase 10 또는 Phase 11 잔여부로 기록한다.
- `AtomsTemplate`는 legacy atom scene gateway, compatibility facade, 또는 measurement state host로 축소되는 방향을 갖는다.
- web/vscode build, Docker `/workbench`, VSCode extension package/install, Phase 1 기준 전체 수동 확인이 완료된다.

## 2. 최신 기준선

Phase 7은 `docs/refactoring/phase6_detailed_work_result.md`의 최종 상태를 기준선으로 삼는다.

Phase 6 완료 상태:

- 평가 결론은 "Phase 6 완료"이다.
- Build/Edit 기능 책임이 `src/build`, `src/edit`, `src/ui/build`, `src/ui/edit` 경계로 분리되었다.
- `BUILD_TARGET=web`, `BUILD_TARGET=vscode` WASM build가 완료되었다.
- Docker `/workbench` HTTP smoke가 완료되었다.
- VSIX package 생성과 VS Code extension 설치가 완료되었다.
- 2026-08-24 사용자 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인이 완료되었고 특이사항은 없었다.
- 기존 bootstrap/export/embind/File 계약은 보존되었다.

Phase 7 시작 시 현재 Measurement 기준 상태:

- `src/ui/menu/main_menu_bar.h:23`은 UI menu용 `MeasurementCommand` enum을 갖는다.
- `src/ui/menu/main_menu_bar.h:68-69`는 `isMeasurementModeActive`, `enterMeasurementMode` callback을 노출한다.
- `src/ui/menu/main_menu_bar.cpp:145-160`은 Measurement menu label과 checked state를 렌더링한다.
- `src/app.cpp:103-116`은 `ui::menu::MeasurementCommand`를 `AtomsTemplate::MeasurementMode`로 직접 변환한다.
- `src/app.cpp:441-445`는 Measurement menu callback에서 `AtomsTemplate::Instance().GetMeasurementMode()`와 `EnterMeasurementMode()`를 직접 호출한다.
- `src/atoms/atoms_template.h:217`, `:228-240`, `:251-341`은 Measurement drag, mode/type, list item, mode 진입/해제, picking, overlay, list/visibility/delete public API를 노출한다.
- `src/atoms/atoms_template.h:1115-1242`는 Distance/Angle/Dihedral/Center measurement actor 소유 구조체와 measurement state를 `AtomsTemplate` private data로 보유한다.
- `src/atoms/atoms_template.h:1389-1538`은 measurement 생성, style, visibility, actor 제거, pruning helper를 private method로 보유한다.
- `src/atoms/atoms_template.cpp:549-1295`에는 measurement geometry 계산, format, VTK actor factory helper가 파일 local 함수로 남아 있다.
- `src/atoms/atoms_template.cpp:4074-4564`에는 mode 진입/해제, click/empty click, drag selection, picked visual sync, measurement 생성 workflow가 남아 있다.
- `src/atoms/atoms_template.cpp:4564-4682`에는 measurement mode overlay ImGui panel이 남아 있다.
- `src/atoms/atoms_template.cpp:4977-5175`에는 Preference style control ImGui와 style 적용 호출이 남아 있다.
- `src/atoms/atoms_template.cpp:5366-5690`에는 center/distance/angle/dihedral measurement actor와 state 생성 body가 남아 있다.
- `src/atoms/atoms_template.cpp:5694-6337`에는 measurement visibility, actor 제거, clear, structure별 제거, prune, list, delete API body가 남아 있다.
- `src/atoms/atoms_template.cpp:6650-6653`, `:7202-7229`는 structure 삭제/refresh 경로에서 measurement pruning과 visibility sync를 직접 호출한다.
- `src/vtk_viewer.cpp:1289-1291`, `:1394`, `:1411-1413`, `:1461-1463`, `:1810`은 Viewer input/render 경로에서 `AtomsTemplate` measurement API를 직접 호출한다.
- `src/viewer/application/scene_actor_gateway.h:21-33`과 `src/viewer/infrastructure/legacy_vtk_viewer_adapter.*`에는 measurement overlay actor add/remove 포트가 이미 존재한다.

라인번호는 2026-08-24 현재 작업 트리 기준이다. Phase 7 실제 착수 시 P7-1 inventory에서 현재 라인번호를 다시 갱신한다.

Phase 5/6 전환기 잔여부 중 Phase 7에서 주의할 항목:

- Phase 5 File 잔여부 `P5-FILE-01`부터 `P5-FILE-08`은 Phase 7의 주 범위가 아니다.
- Phase 6 Build/Edit 잔여부 `P6-BE-01`부터 `P6-BE-07`은 Phase 7의 주 범위가 아니다.
- `P6-BE-04`의 Bond UI direct parent 호출과 Bond Style slider 성능 이슈 추적은 Phase 7에서 악화시키지 않는다. Measurement style slider 정리 중 공통 render invalidation이나 style helper를 건드릴 경우 Bond smoke를 포함한다.
- Measurement와 BZ Plot의 visibility suppression 연결은 Phase 7에서 직접 영향을 받을 수 있으므로 Utilities/BZ smoke를 포함한다.

Phase 7 제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 Phase 4/5/6 결과 평가서의 기존 오동작이며 Phase 7에서 기능 개선으로 고치지 않는다.
- Phase 3 참고사항인 `VTK-Workbench.js` preload warning과 Brillouin Zone Plot 반복 `[info]` 로그는 Phase 7 blocker가 아니다.
- Data, Utilities, Settings, Windows, Viewer/Mesh의 본격 분리는 Phase 8 이후 범위이다.

## 3. Phase 7 보호 계약

### 3.1 bootstrap/export/embind 계약

Phase 7은 아래 항목을 변경하지 않는다.

- `src/main.cpp` bootstrap 실행 순서
- web build의 `createViewer(moduleConfig)` bootstrap
- vscode build의 `callMain` bootstrap
- `_onBrowserResize` C linkage, `EMSCRIPTEN_KEEPALIVE`, export symbol
- `RegisterVscodeResizeWindow(window)` 호출 위치
- CMake link/export option 값
- `src/bind_function.cpp`의 embind public 함수 이름

보존할 embind public API 이름:

- `initIdbfs`
- `saveImGuiIniFile`
- `loadImGuiIniFile`
- `loadArrayBuffer`
- `loadChgcarFile`
- `handleXSFGridFile`
- `handleStructureFile`
- `printMeshTree`
- `writeChunk`
- `closeFile`
- `processFileInBackground`
- `showProgressPopup`
- `setProgressPopupText`

### 3.2 web/vscode host와 File 계약

Phase 7은 Measurement 분리 단계이므로 File 기능 계약은 변경하지 않는다.

- web build에서는 File menu에 `Open Structure File`이 표시된다.
- vscode build에서는 File menu의 browser `Open Structure File` 항목이 숨겨진다.
- `Export XSF`, `Export CIF`, `Export MOL` label과 submenu 구조를 유지한다.
- progress popup title/text와 show/hide 의미를 유지한다.
- MemFS root 파일 생성, `handleStructureFile(fileName)`, `handleXSFGridFile(fileName)`, `loadChgcarFile(fileName)`, `writeChunk`, `closeFile`, `processFileInBackground`, `loadArrayBuffer` 의미를 유지한다.
- VSCode/WebView export는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 우선 사용한다.
- 일반 browser에서는 Blob download fallback을 유지한다.
- `/api/integrate-xsf` POST, `Content-Type: text/plain; charset=utf-8`, `X-File-Name` header 계약을 유지한다.

### 3.3 Build/Edit Phase 6 계약

Phase 7은 Build/Edit 기능 분리 후 계약을 변경하지 않는다.

- Build menu label `Build`, `Add atoms`, `Bravais Lattice Templates`를 유지한다.
- Edit menu label `Edit`, `Atoms`, `Bonds`, `Cell`을 유지한다.
- window title `Periodic Table`, `Crystal Templates`, `Created Atoms`, `Bonds Management`, `Cell Information`, `Crystal Builder`, `Crystal Editor`를 유지한다.
- `src/build/application`, `src/build/domain`, `src/edit/application`, `src/edit/domain`에 ImGui/VTK/Emscripten/browser/VSCode concrete API를 유입하지 않는다.
- Phase 6에서 `BuildActions`, `EditActions`, Build/Edit UI 경계로 옮긴 파일을 Measurement 작업 편의상 되돌리지 않는다.
- Build/Edit 잔여부를 직접 건드리면 `docs/refactoring/transitional_residuals_tracking.md`와 Phase 7 결과서에 현재 라인번호와 제거 예정 Phase를 갱신한다.

### 3.4 Measurement menu/UI 계약

보존할 menu label:

- `Measurement`
- `Distance`
- `Angle`
- `Dihedral`
- `Geometric Center`
- `Center of Mass`

보존할 mode overlay label:

- `Distance Mode`
- `Angle Mode`
- `Dihedral Mode`
- `Geometric Center Mode`
- `Center of Mass Mode`
- `Exit`
- `Selected: %zu`
- `Apply`
- `Clear`
- `Preference (Expand)`
- `Preference (Collapse)`
- `Style`

보존할 Preference style control label:

- Distance: `Line Color`, `Line Width (px)`, `Value Label Size`, `Reset Style`
- Angle: `Line(1,2) Color`, `Line Width (px)`, `Arc Radius Scale`, `Value Label Size`, `Reset Style`
- Dihedral: `Base Line Color`, `Base Line Width (px)`, `Helper Plane 1 Color`, `Helper Plane 1 Opacity`, `Helper Plane 2 Color`, `Helper Plane 2 Opacity`, `Value Label Size`, `Reset Style`
- Center 계열: `Center + Color`, `Center + Size`, `Selected + Color`, `Selected + Size`, `Coordinate Text Size`, `Reset Style`

보존할 동작:

- Measurement menu item checked state는 현재 active mode와 일치한다.
- 같은 mode를 다시 선택하면 선택 중인 picked atom list와 temporary visual이 초기화된다.
- `Exit`은 measurement mode를 종료하고 temporary pick visual을 제거한다.
- 빈 공간 클릭은 현재 picked atom list와 temporary visual을 정리한다.
- Distance/Angle/Dihedral은 각각 2/3/4개 atom을 클릭하면 measurement를 즉시 생성한다.
- Geometric Center/Center of Mass는 2개 이상 atom 선택 후 `Apply` 또는 Enter key로 measurement를 확정한다.
- Center 계열에서 `Clear`는 선택 중인 picked atom list만 정리한다.
- Distance/Angle/Dihedral은 drag rectangle measurement selection을 허용하지 않는다.
- Geometric Center/Center of Mass는 drag rectangle measurement selection을 허용한다.
- 다른 structure의 atom이 섞이면 기존처럼 pick list를 재시작하거나 무효화한다.
- measurement 생성 후 line/arc/plane/label/center marker actor와 visibility state가 기존처럼 Viewer에 반영된다.
- measurement list의 visibility toggle, remove, structure 삭제 시 자동 제거 의미를 유지한다.
- BZ Plot mode 진입/종료 시 measurement overlay suppression과 복원 의미를 유지한다.

### 3.5 Viewer input 계약

Phase 7은 Viewer의 일반 interaction 의미를 변경하지 않는다.

- measurement mode가 아닐 때 atom click selection과 same-element selection은 Phase 6과 동일하다.
- measurement mode일 때 click은 measurement workflow로 전달된다.
- measurement mode에서 empty click은 measurement pick list를 clear한다.
- center measurement mode에서 drag rectangle은 picked atom list에 반영된다.
- measurement mode 해제 후 Viewer rotate/pan/zoom/selection 동작은 기존처럼 돌아온다.
- `VtkViewer::Render()`의 overlay 표시 위치와 frame 순서는 사용자-visible 변화 없이 유지한다.

### 3.6 주석과 문서 계약

- 신규/수정 C++ header와 주요 class/function에는 한글 Doxygen 주석을 추가한다.
- 기존 코드 변경 지점에는 "Phase 7 책임 분리" 또는 "계약 보존" 의도를 짧게 남긴다.
- `docs/doxygen_comment_guide.md` 기준을 따른다.
- 결과 평가서의 "전환기 잔여부 및 후속 Phase 제거 예정 항목"에는 Phase 7에서 새로 남긴 compatibility wrapper, friend, gateway, Viewer input direct call을 현재 라인번호와 함께 기록한다.
- `docs/refactoring/transitional_residuals_tracking.md`에 Phase 7 신규 잔여부를 등록할 때 `제거 방향`은 `[예정 Phase: ...]` prefix로 시작한다.

## 4. 포함 범위

### 4.1 코드 포함 범위

Phase 7에서 수정할 수 있는 기존 파일:

- `src/app.cpp`
- `src/app.h`
- `src/ui/menu/main_menu_bar.h`
- `src/ui/menu/main_menu_bar.cpp`
- `src/vtk_viewer.cpp`
- `src/vtk_viewer.h`
- `src/atoms/atoms_template.h`
- `src/atoms/atoms_template.cpp`
- `src/atoms/ui/atoms_template_main_window_ui.h`
- `src/atoms/ui/atoms_template_main_window_ui.cpp`
- `src/viewer/application/scene_actor_gateway.h`
- `src/viewer/infrastructure/legacy_vtk_viewer_adapter.h`
- `src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp`
- `CMakeLists.txt`
- `src/ui/dialogs/about_dialog.cpp`

주의:

- `src/main.cpp`, `src/bind_function.cpp`, CMake export option block은 수정하지 않는 것을 기본으로 한다.
- `src/file_loader.*`, `src/file/application/*`, `src/file/infrastructure/*`, `src/ui/file/*`는 Phase 7 주 범위가 아니다. File 계약 scan 또는 결과 평가서 갱신 외 코드 변경은 피한다.
- `src/build/*`, `src/edit/*`, `src/ui/build/*`, `src/ui/edit/*`는 Phase 7 주 범위가 아니다. Measurement 분리 중 compile 영향이 있을 때만 최소 수정한다.
- `src/atoms/ui/bz_plot_ui.*`, `src/atoms/ui/charge_density_ui.*`는 BZ suppression 또는 measurement list 표시 영향이 있을 때만 최소 수정한다. 본격 분리는 Phase 8/9 범위이다.
- Measurement 수식 의미, formatting 단위, style default, overlay actor 모양을 재설계하지 않는다.

Phase 7에서 추가할 수 있는 후보 파일:

```text
src/measurement/domain/measurement_mode.h
src/measurement/domain/measurement_type.h
src/measurement/domain/measurement_item.h
src/measurement/domain/measurement_style.h
src/measurement/domain/measurement_geometry.h
src/measurement/domain/measurement_calculator.h
src/measurement/domain/measurement_calculator.cpp

src/measurement/application/measurement_actions.h
src/measurement/application/measurement_actions.cpp
src/measurement/application/measurement_service.h
src/measurement/application/measurement_service.cpp
src/measurement/application/measurement_scene_gateway.h
src/measurement/application/measurement_overlay_renderer.h
src/measurement/application/measurement_view_model.h

src/measurement/infrastructure/legacy_atoms_template_measurement_gateway.h
src/measurement/infrastructure/legacy_atoms_template_measurement_gateway.cpp
src/measurement/infrastructure/vtk_measurement_overlay_renderer.h
src/measurement/infrastructure/vtk_measurement_overlay_renderer.cpp

src/ui/measurement/measurement_overlay_panel.h
src/ui/measurement/measurement_overlay_panel.cpp
src/ui/measurement/measurement_menu_mapper.h
src/ui/measurement/measurement_menu_mapper.cpp
```

실제 파일명은 P7-1 inventory 후 기존 구조와 충돌하지 않도록 조정할 수 있다. 단, 새 `.cpp/.h` 파일을 추가하면 `CMakeLists.txt`의 `add_executable()` source list에는 `webassembly/src/...` prefix로 누락 없이 추가한다.

### 4.2 문서 포함 범위

Phase 7 실행 중 생성할 산출물:

```text
docs/refactoring/phase7/
  README.md
  inventories/
    measurement_responsibility_before_phase7.md
    measurement_menu_wiring_before_phase7.md
    atoms_template_measurement_before_phase7.md
    viewer_measurement_input_before_phase7.md
    measurement_overlay_contract_before_phase7.md
    measurement_domain_gateway_before_phase7.md
    cmake_source_list_before_phase7.txt
    measurement_responsibility_after_phase7.md
    measurement_menu_wiring_after_phase7.md
    atoms_template_measurement_after_phase7.md
    viewer_measurement_input_after_phase7.md
    measurement_overlay_contract_after_phase7.md
    measurement_domain_gateway_after_phase7.md
    cmake_source_list_after_phase7.txt
  logs/
    static_scan_before_phase7.log
    static_scan_after_phase7.log
    measurement_boundary_scan_before_phase7.log
    measurement_boundary_scan_after_phase7.log
    measurement_contract_scan_before_phase7.log
    measurement_contract_scan_after_phase7.log
    dependency_boundary_scan_after_phase7.log
    file_build_edit_contract_regression_scan_after_phase7.log
    git_diff_check_phase7.log
    build_web_phase7.log
    build_vscode_phase7.log
    docker_workbench_phase7.log
    vscode_extension_package_phase7.log
    about_strings_web_phase7.log
    about_strings_vscode_phase7.log
    embind_public_api_phase7.log
    export_host_bridge_strings_phase7.log
  smoke_tests/
    measurement_smoke_matrix_phase7.md
    manual_checklist_phase7.md

docs/refactoring/phase7_detailed_work_result.md
```

Phase 7에서 전환기 잔여부를 새로 남기거나 직접 건드린 기존 잔여부가 있으면 아래 문서도 갱신한다.

```text
docs/refactoring/transitional_residuals_tracking.md
```

## 5. 제외 범위

Phase 7에서는 아래 작업을 하지 않는다.

- `main.cpp` bootstrap 순서를 바꾸지 않는다.
- CMake export/link option 값을 바꾸지 않는다.
- embind public 함수 이름을 변경하지 않는다.
- `createViewer`, `callMain`, `_onBrowserResize` 계약을 변경하지 않는다.
- File import/export host 계약을 변경하지 않는다.
- 새로운 measurement mode, measurement type, style option, unit, label format을 추가하지 않는다.
- menu label, popup title, window title, button label을 변경하지 않는다.
- Distance/Angle/Dihedral/Geometric Center/Center of Mass 계산 결과를 개선 명목으로 변경하지 않는다.
- measurement overlay의 위치, 크기, opacity, docking behavior를 재설계하지 않는다.
- Build/Edit, Data, Utilities, Settings, Windows, Viewer/Mesh, ModelTree, Toolbar 본격 분리는 수행하지 않는다.
- Phase 5 File 전환기 잔여부 또는 Phase 6 Build/Edit 잔여부를 Phase 7 범위로 확대해 대규모 cleanup하지 않는다.

## 6. 작업 원칙

- 기존 사용자 변경을 되돌리지 않는다.
- 먼저 inventory를 작성하고, 그 다음 코드 이동과 facade 도입을 수행한다.
- `AtomsTemplate`를 한 번에 제거하려 하지 않는다. Measurement는 atom domain state, structure lifecycle, BZ suppression, Viewer input과 공유하므로 compatibility facade는 Phase 7 동안 일부 유지될 수 있다.
- `src/measurement/domain`은 ImGui, VTK, Emscripten, singleton을 include하지 않는다.
- `src/measurement/application`은 ImGui와 browser/VSCode concrete API를 include하지 않는다. VTK type이 필요하면 좁은 port나 forward declaration으로 제한한다.
- VTK actor 생성이 domain에 들어가지 않도록 한다. actor 생성은 infrastructure 또는 legacy adapter에 둔다.
- `src/ui/measurement`는 ImGui를 알고 application action/service를 호출한다.
- legacy singleton 호출은 `measurement/infrastructure` adapter 또는 명시된 compatibility facade에 모은다.
- Viewer input 경로는 작은 단위로 감싼다. picking regression 위험이 있으므로 click, empty click, drag selection을 한 번에 재작성하지 않는다.
- 기능 동작을 바꾸지 않고 책임만 이동한다.
- Phase 7에서 직접 줄이지 못한 `AtomsTemplate` public API, private state, `VtkViewer` direct call은 결과 평가서와 잔여부 추적 문서에 남긴다.

## 7. 작업 단계

### P7-0. 기준선 준비 및 보호 규칙 확인

작업:

- `git status --short`로 현재 작업 트리를 확인한다.
- Phase 6 결과 평가서와 `docs/refactoring/transitional_residuals_tracking.md`를 읽는다.
- `docs/refactoring/phase7/` 디렉터리 구조를 만든다.
- Phase 7 README 초안을 작성한다.
- 기존 사용자 변경으로 보이는 파일은 되돌리지 않는다.

완료 기준:

- Phase 7 기준선 문서 디렉터리가 준비되어 있다.
- Phase 6 완료 조건과 Phase 5/6 잔여부가 Phase 7 작업 범위에 반영되어 있다.

### P7-1. Measurement 기준선 inventory 작성

작업:

- Measurement responsibility before inventory를 작성한다.
- Measurement menu wiring before inventory를 작성한다.
- `AtomsTemplate` Measurement public/private API inventory를 작성한다.
- Viewer measurement input before inventory를 작성한다.
- Measurement overlay contract before inventory를 작성한다.
- Measurement domain/gateway before inventory를 작성한다.
- CMake source list before snapshot을 저장한다.

권장 명령:

```powershell
rg -n "Measurement|measurement|Distance|Angle|Dihedral|Geometric Center|Center of Mass|RenderMeasurementModeOverlay|HandleMeasurement|GetMeasurementsForStructure|SetMeasurementVisible|RemoveMeasurement" src/app.cpp src/ui/menu src/vtk_viewer.cpp src/atoms src/viewer CMakeLists.txt > docs/refactoring/phase7/logs/measurement_contract_scan_before_phase7.log
rg -n "AtomsTemplate::Instance\\(\\).*Measurement|EnterMeasurementMode|GetMeasurementMode|IsMeasurementModeActive|HandleMeasurementClickByPicker|HandleMeasurementEmptyClick|RenderMeasurementModeOverlay" src > docs/refactoring/phase7/logs/measurement_boundary_scan_before_phase7.log
rg -n "#include <imgui.h>|ImGui::|vtkActor|vtkActor2D|VtkViewer::Instance|EMSCRIPTEN|window.vscodeApi|exportFile" src/measurement src/ui/measurement src/atoms src/vtk_viewer.cpp 2>$null > docs/refactoring/phase7/logs/static_scan_before_phase7.log
rg -n "webassembly/src/(measurement|ui/measurement|atoms/atoms_template|vtk_viewer|viewer)" CMakeLists.txt > docs/refactoring/phase7/inventories/cmake_source_list_before_phase7.txt
```

완료 기준:

- 현재 line number가 inventory에 고정되어 있다.
- Measurement와 Build/Edit/File/Data/Utilities 경계 충돌 가능성이 기록되어 있다.

### P7-2. Measurement domain type 설계

작업:

- `MeasurementMode`, `MeasurementType`, `MeasurementListItem`, style snapshot, picked atom command/result type을 `src/measurement/domain` 후보로 설계한다.
- 기존 `AtomsTemplate::MeasurementMode` enum 값과 순서를 보존한다.
- UI menu용 `ui::menu::MeasurementCommand`와 domain `MeasurementMode` mapping 위치를 정한다.
- actor pointer를 포함하는 legacy struct는 domain으로 바로 이동하지 않는다. actor handle이 필요하면 infrastructure-owned record로 분리한다.

완료 기준:

- domain header가 ImGui/VTK/singleton을 include하지 않는다.
- 기존 public enum 값과 list item 의미가 보존된다.

### P7-3. MeasurementCalculator 분리

작업:

- `calcDistance`, angle geometry, dihedral geometry, center coordinate, center of mass 계산을 pure calculator로 이동한다.
- 기존 formatting 함수 `formatDistanceText`, `formatAngleText`, `formatDihedralText`, center coordinate text 생성 위치를 domain/application 중 한 곳으로 정리한다.
- 계산 결과와 actor 생성 입력을 분리한다.
- 수치 tolerance, degree/radian 변환, fallback vector, label position 계산 의미를 변경하지 않는다.

완료 기준:

- 계산 코드는 VTK actor 생성과 분리되어 있다.
- 계산 결과가 Phase 6 smoke 기준과 동일하게 사용된다.
- calculator 단위 검증이 가능하면 최소 테스트 또는 static sample check를 추가한다.

### P7-4. MeasurementActions facade 도입

작업:

- `measurement/application/MeasurementActions`를 추가한다.
- menu checked state 조회와 mode 진입을 action facade로 감싼다.
- `App`의 `toMeasurementMode()`와 direct `AtomsTemplate::Instance()` 호출을 facade 또는 mapper 뒤로 이동한다.
- `MainMenuBar`의 UI callback 계약은 유지하되 concrete `AtomsTemplate` type이 `App` menu wiring에 노출되지 않도록 줄인다.

완료 기준:

- Measurement menu callback이 `MeasurementActions` 또는 동등한 facade를 통해 동작한다.
- menu label과 checked state는 Phase 6과 동일하다.

### P7-5. Measurement legacy gateway와 service port 도입

작업:

- `measurement/application/measurement_scene_gateway.h` 또는 동등한 port를 설계한다.
- atom id 조회, structure id 확인, atom position/label/weight 조회, selection clear, render invalidation, measurement actor add/remove를 작은 메서드로 나눈다.
- `measurement/infrastructure/legacy_atoms_template_measurement_gateway.*`를 만들어 기존 `AtomsTemplate` state와 helper에 연결한다.
- 이미 존재하는 `viewer::application::ISceneActorGateway`와 `LegacyVtkViewerAdapter`를 재사용할 수 있는지 확인한다.

완료 기준:

- Measurement application은 `AtomsTemplate::Instance()`와 `VtkViewer::Instance()`를 직접 호출하지 않는다.
- legacy coupling은 infrastructure adapter 또는 결과 평가서의 잔여부로 제한된다.

### P7-6. MeasurementService workflow 분리

작업:

- `EnterMeasurementMode`, `ExitMeasurementMode`, `HandleMeasurementClickByPicker`, `HandleMeasurementEmptyClick`, center mode drag selection workflow를 service로 감싼다.
- fixed-count mode와 center mode pick accumulation 규칙을 그대로 보존한다.
- 같은 structure atom만 포함하는 규칙을 유지한다.
- picked atom visual sync와 measurement creation trigger를 명령 단위로 분리한다.
- 일반 atom selection과 measurement selection의 분기 의미를 유지한다.

완료 기준:

- service가 mode state, picked atom list, target pick count 규칙을 소유하거나 명확히 gateway를 통해 조작한다.
- `AtomsTemplate`에 남은 workflow body는 compatibility wrapper로 축소되었거나 잔여부로 기록된다.

### P7-7. Measurement overlay actor renderer adapter 분리

작업:

- VTK actor factory helper를 `measurement/infrastructure/vtk_measurement_overlay_renderer.*` 또는 동등한 adapter로 이동한다.
- line, segmented distance line, angle arc, dihedral helper plane/arc, value text actor, center marker, pick shell, order text actor 생성을 adapter 뒤로 이동한다.
- actor add/remove는 `ISceneActorGateway` 또는 adapter가 담당한다.
- style 변경 시 기존 actor에 즉시 반영되는 동작을 보존한다.

완료 기준:

- `measurement/domain`과 `measurement/application`은 VTK concrete header를 직접 include하지 않는다.
- VTK actor creation/removal 책임이 `AtomsTemplate`에서 줄어든다.
- WebGL render context와 measurement overlay actor 제거 누락이 없도록 smoke matrix에 clear/remove 항목을 둔다.

### P7-8. Measurement overlay UI 분리

작업:

- `RenderMeasurementModeOverlay()`의 ImGui body를 `src/ui/measurement/measurement_overlay_panel.*`로 이동하거나 wrapper로 감싼다.
- Preference style control 렌더링을 `ui/measurement`로 이동한다.
- UI는 view model과 command callback을 통해 service를 호출한다.
- overlay 위치, child id `##MeasurementModeOverlay`, style label, button label, keyboard Enter apply 의미를 보존한다.

완료 기준:

- measurement overlay ImGui code가 `src/ui/measurement` 경계에 위치한다.
- `AtomsTemplate::RenderMeasurementModeOverlay()`는 wrapper로 축소되거나 제거 예정 잔여부로 기록된다.

### P7-9. Viewer input wiring 재연결

작업:

- `VtkViewer`의 measurement mode active 조회, drag selection 가능 여부, click/empty click 처리를 Measurement facade 또는 input controller로 연결한다.
- 일반 atom selection 경로와 same-element selection 경로는 변경하지 않는다.
- `VtkViewer::Render()`에서 overlay panel을 호출하는 경로를 `ui/measurement` 또는 app/service wrapper로 재연결한다.
- 입력 경로 변경 전후로 line number inventory를 갱신한다.

완료 기준:

- Viewer input이 `AtomsTemplate` measurement concrete API를 직접 호출하는 지점이 감소한다.
- 남는 direct call은 Phase 10 Viewer 분리 또는 Phase 11 legacy facade 축소 예정 잔여부로 기록된다.

### P7-10. Measurement list/visibility/delete API 정리

작업:

- `GetMeasurementsForStructure`, `SetMeasurementVisible`, `RemoveMeasurement`, `RemoveMeasurementsByStructure`를 service 또는 gateway 뒤로 이동한다.
- 기존 distance 전용 legacy API `GetDistanceMeasurementsForStructure`, `SetDistanceMeasurementVisible`, `RemoveDistanceMeasurement` 의미를 유지한다.
- ModelTree 또는 measurement list UI caller가 있으면 compile path와 behavior를 보존한다.
- structure 삭제, file import reset, refresh 경로에서 measurement clear/prune이 유지되는지 확인한다.

완료 기준:

- measurement list/visibility/delete responsibility가 `measurement/application` 경계로 이동했거나, 남는 이유가 기록되어 있다.
- structure lifecycle과 stale actor 제거가 smoke matrix에 포함되어 있다.

### P7-11. BZ suppression과 Data/Utilities 경계 확인

작업:

- `setMeasurementVisibilitySuppressedByBZ()`와 BZ plot mode 진입/종료 경로를 확인한다.
- BZ Plot visibility suppression이 measurement actor, pick visual, charge density suppression과 충돌하지 않도록 gateway를 둔다.
- Utilities 본격 분리는 수행하지 않는다.

완료 기준:

- BZ Plot open/close 전후 measurement overlay visibility가 Phase 6과 동일하다.
- Data/Utilities code 이동 없이 필요한 최소 adapter만 적용된다.

### P7-12. AtomsTemplate Measurement facade 축소와 전환기 잔여부 정리

작업:

- `AtomsTemplate`에 남은 Measurement public enum/API, private state, actor ownership, friend/gateway 접근을 점검한다.
- 제거 가능한 direct UI ownership과 actor factory는 measurement 경계로 이동한다.
- 제거하기 위험한 항목은 "전환기 잔여부 및 후속 Phase 제거 예정 항목"으로 결과 평가서에 기록한다.
- Viewer/Data/Utilities가 쓰는 `AtomsTemplate` API는 위험하면 wrapper로 유지한다.

완료 기준:

- `AtomsTemplate`의 Measurement 책임이 Phase 6 기준보다 줄어든다.
- 남은 책임은 line number, 남은 이유, 제거 예정 Phase와 함께 문서화되어 있다.

### P7-13. CMake source list 갱신 및 주석 점검

작업:

- 새 `.cpp/.h` 파일을 `CMakeLists.txt` source list에 추가한다.
- 새 경로를 `webassembly/src/measurement/...`, `webassembly/src/ui/measurement/...`로 반영한다.
- Phase 3/4/5/6에서 보호한 link/export option block은 변경하지 않는다.
- 신규/수정 파일의 한글 Doxygen 주석과 계약 보존 주석을 점검한다.

완료 기준:

- CMake source list에 새 파일 누락이 없다.
- export option, compile definition, build target branch 의미가 Phase 6과 동일하다.

### P7-14. after inventory 및 정적 scan

작업:

- Measurement responsibility after inventory를 작성한다.
- Measurement menu wiring after inventory를 작성한다.
- `AtomsTemplate` Measurement after inventory를 작성한다.
- Viewer measurement input after inventory를 작성한다.
- Measurement overlay contract after inventory를 작성한다.
- Measurement domain/gateway after inventory를 작성한다.
- CMake source list after snapshot을 저장한다.
- `git diff --check`를 실행하고 로그를 저장한다.

권장 명령:

```powershell
rg -n "Measurement|measurement|Distance|Angle|Dihedral|Geometric Center|Center of Mass|RenderMeasurementModeOverlay|HandleMeasurement|GetMeasurementsForStructure|SetMeasurementVisible|RemoveMeasurement" src/app.cpp src/ui/menu src/ui/measurement src/measurement src/vtk_viewer.cpp src/atoms src/viewer CMakeLists.txt > docs/refactoring/phase7/logs/measurement_contract_scan_after_phase7.log
rg -n "AtomsTemplate::Instance\\(\\).*Measurement|EnterMeasurementMode|GetMeasurementMode|IsMeasurementModeActive|HandleMeasurementClickByPicker|HandleMeasurementEmptyClick|RenderMeasurementModeOverlay|VtkViewer::Instance\\(\\)" src/app.cpp src/measurement src/ui/measurement src/vtk_viewer.cpp src/atoms > docs/refactoring/phase7/logs/measurement_boundary_scan_after_phase7.log
rg -n "#include <imgui.h>|ImGui::" src/measurement/domain src/measurement/application > docs/refactoring/phase7/logs/static_scan_after_phase7.log
rg -n "vtkActor|vtkActor2D|vtkSmartPointer|VtkViewer::Instance" src/measurement/domain src/measurement/application > docs/refactoring/phase7/logs/dependency_boundary_scan_after_phase7.log
rg -n "handleStructureFile|handleXSFGridFile|loadArrayBuffer|writeChunk|download_text_file|exportFile|post_xsf_to_api|/api/integrate-xsf|BuildActions|EditActions|OpenAddAtoms|OpenBravais|OpenBonds" src app types > docs/refactoring/phase7/logs/file_build_edit_contract_regression_scan_after_phase7.log
rg -n "webassembly/src/(measurement|ui/measurement|atoms/atoms_template|vtk_viewer|viewer)" CMakeLists.txt > docs/refactoring/phase7/inventories/cmake_source_list_after_phase7.txt
git diff --check > docs/refactoring/phase7/logs/git_diff_check_phase7.log 2>&1
```

완료 기준:

- `src/measurement/domain`, `src/measurement/application`의 ImGui include가 없다.
- VTK concrete dependency는 infrastructure 또는 명시된 forward-declared port로 제한되어 있다.
- Phase 6 Build/Edit와 Phase 5 File 계약 변경이 없음을 기록한다.

### P7-15. web build 및 Docker smoke

작업:

- `BUILD_TARGET=web` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `createViewer` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 7 About 문자열을 확인한다.
- generated JS 또는 source scan에서 File embind/host callback 문자열을 확인한다.
- Docker image를 빌드하고 `/workbench` HTTP 200을 확인한다.

권장 명령:

```powershell
$env:BUILD_TARGET='web'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase7\logs\build_web_phase7.log 2>&1"
rg -a --no-filename --no-line-number -o "createViewer" build-wasm-output/web/VTK-Workbench.js > docs/refactoring/phase7/logs/export_host_bridge_strings_phase7.log
rg -a --no-filename --no-line-number -o "Phase 7|completed|Measurement Feature Separation|Build target" build-wasm-output/web/VTK-Workbench.wasm > docs/refactoring/phase7/logs/about_strings_web_phase7.log
cmd /c "docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy . > docs\refactoring\phase7\logs\docker_workbench_phase7.log 2>&1"
```

Docker `/workbench` 확인은 기존 Phase 6 방식처럼 임의 포트를 사용해 HTTP 200을 확인하고 컨테이너를 중지한다.

완료 기준:

- web build가 성공한다.
- Docker `/workbench`가 HTTP 200을 반환한다.
- About popup이 Phase 7 completed와 Build target web을 표시한다.
- Measurement menu와 overlay smoke가 Phase 6과 동일하다.

### P7-16. vscode build 및 extension smoke

작업:

- `BUILD_TARGET=vscode` WASM build를 수행하고 로그를 저장한다.
- `VTK-Workbench.js`에서 `callMain`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열을 확인한다.
- `VTK-Workbench.wasm`에서 Phase 7 About 문자열을 확인한다.
- VSCode extension `media/`에 vscode 산출물을 복사한다.
- VSIX package를 생성하고 VS Code에 설치한다.

권장 명령:

```powershell
$env:BUILD_TARGET='vscode'
cmd /c ".\build-wasm-windows.bat > docs\refactoring\phase7\logs\build_vscode_phase7.log 2>&1"
rg -a --no-filename --no-line-number -o "callMain|_onBrowserResize|onBrowserResize|window.vscodeApi|exportFile" build-wasm-output/vscode/VTK-Workbench.js >> docs/refactoring/phase7/logs/export_host_bridge_strings_phase7.log
rg -a --no-filename --no-line-number -o "Phase 7|completed|Measurement Feature Separation|Build target" build-wasm-output/vscode/VTK-Workbench.wasm > docs/refactoring/phase7/logs/about_strings_vscode_phase7.log
```

확인:

- extension root는 `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`를 우선 사용한다.
- VSIX package가 생성된다.
- 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4` 또는 현재 package id가 확인된다.
- 기존 `undefined_publisher.crystal-viewer@0.0.1`가 설치 목록에 함께 보이더라도 Phase 7 작업에서는 제거하지 않는다.

완료 기준:

- vscode build가 성공한다.
- `_onBrowserResize`, `callMain`, File menu import 숨김, default Small font 계약이 유지된다.
- VSCode WebView에서 Measurement menu와 File export 경로가 기존처럼 동작한다.

### P7-17. Measurement smoke matrix와 전체 수동 확인

작업:

- `docs/refactoring/phase7/smoke_tests/measurement_smoke_matrix_phase7.md`를 작성한다.
- 자동/CLI로 확인 가능한 항목과 실제 UI 확인 항목을 분리한다.
- Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영해 `manual_checklist_phase7.md`를 작성한다.
- `About`의 Phase 번호와 build target만 Phase 7 기준으로 갱신한다.
- web `/workbench`에서 8.1~8.10 항목을 확인한다.
- VSCode Extension에서 8.11 항목을 확인한다.
- Phase 7에서는 Measurement 메뉴 항목을 특히 상세히 확인한다.
- 수행하지 못한 항목이 있으면 삭제하지 않고 `[ ]`와 `미수행`으로 남긴다.
- 특이사항이 없으면 결과 기록란에 `발견 이슈: 없음`, `Phase 7 회귀 판정: 없음`으로 기록한다.

필수 Measurement matrix 항목:

| Case | 기대 결과 |
| --- | --- |
| Measurement menu `Distance` | Distance mode checked state가 켜지고 `Distance Mode` overlay가 표시된다. |
| Distance measurement 생성 | 같은 structure atom 2개 클릭 후 distance line과 value label이 표시된다. |
| Distance style | Line Color, Line Width, Value Label Size, Reset Style이 기존처럼 반영된다. |
| Measurement menu `Angle` | Angle mode checked state가 켜지고 `Angle Mode` overlay가 표시된다. |
| Angle measurement 생성 | atom 3개 클릭 후 두 line, arc, value label이 표시된다. |
| Angle style | Line Width, Arc Radius Scale, Value Label Size 변경과 Reset Style이 기존처럼 반영된다. |
| Measurement menu `Dihedral` | Dihedral mode checked state가 켜지고 `Dihedral Mode` overlay가 표시된다. |
| Dihedral measurement 생성 | atom 4개 클릭 후 base line, helper plane, helper arc, value label이 표시된다. |
| Dihedral style | helper plane color/opacity와 label size 변경이 기존처럼 반영된다. |
| Measurement menu `Geometric Center` | Geometric Center mode checked state가 켜지고 center overlay가 표시된다. |
| Geometric Center selection | click/drag selection으로 2개 이상 atom을 고르고 Apply 또는 Enter로 marker와 coordinate label이 생성된다. |
| Measurement menu `Center of Mass` | Center of Mass mode checked state가 켜지고 center overlay가 표시된다. |
| Center of Mass selection | click/drag selection 후 Apply 또는 Enter로 marker와 coordinate label이 생성된다. |
| Center mode Clear/Exit | Clear는 picked atom만 지우고 Exit은 mode와 temporary visual을 종료한다. |
| Empty click | 빈 공간 클릭 시 picked atom list와 temporary visual이 clear된다. |
| Visibility toggle | measurement list 또는 ModelTree visibility toggle이 actor visibility와 동기화된다. |
| Remove measurement | measurement 삭제 후 actor와 label이 Viewer에서 제거된다. |
| Structure delete/import reset | structure 삭제 또는 새 import 후 stale measurement actor가 남지 않는다. |
| BZ suppression | Brillouin Zone 표시 중 measurement overlay suppression과 복원이 기존처럼 동작한다. |
| Viewer interaction recovery | mode 종료 후 rotate/pan/zoom/selection이 정상 동작한다. |
| Build/Edit/File regression smoke | Phase 6 Build/Edit와 Phase 5 File 대표 경로가 동일하게 동작한다. |

완료 기준:

- Measurement 기능 변경 범위를 직접 겨냥한 smoke matrix가 작성되어 있다.
- 실패 시 Phase 7 변경 책임인지 기존 오동작인지 분리 기록할 기준이 있다.
- 전체 수동 확인 체크리스트가 결과 평가서에 반영되어 있다.

### P7-18. Phase 7 결과 평가서 작성

작업:

- `docs/refactoring/phase7_detailed_work_result.md`를 작성한다.
- Phase 6 결과 평가서의 양식을 따른다.
- Phase 6 기준선, 제외 항목, 수동 확인 완료/특이사항 상태를 반영한다.
- 변경 파일, 신규 파일, CMake source list, build 결과, Measurement smoke matrix, 전체 수동 확인 결과를 기록한다.
- "4. 코드 변경 평가"에는 `전환기 잔여부 및 후속 Phase 제거 예정 항목` 표를 포함하고 현재 라인번호와 제거 예정 Phase를 기록한다.
- Phase 5 File 전환기 잔여부와 Phase 6 Build/Edit 전환기 잔여부는 변경 없음/개선/악화 여부를 별도 문장으로 판정한다.
- 새 잔여부가 있으면 `docs/refactoring/transitional_residuals_tracking.md`도 함께 갱신한다.

필수 섹션:

1. 요약 평가
2. 주요 산출물 평가
3. 작업 항목별 평가
4. 코드 변경 평가
5. 보호 계약 평가
6. 검증 결과
7. Measurement smoke matrix 결과
8. 수동 확인 완료 및 참고 사항
9. Phase 7 이후 전체 기능 수동 확인 체크리스트
10. Phase 8 진입 조건 확인
11. 최종 판정

완료 기준:

- Phase 7 완료 여부와 Phase 8 진입 조건이 명확히 기록된다.
- 수동 확인 체크리스트와 Measurement smoke matrix가 결과 평가서에 병합되어 있다.
- 전환기 잔여부가 라인번호와 제거 예정 Phase와 함께 기록되어 후속 Phase에서 이어받을 수 있다.

## 8. About Phase 갱신 기준

Phase 7 구현 마지막 단계에서 `src/ui/dialogs/about_dialog.cpp`의 Phase 정보를 아래 값으로 갱신한다.

- Phase: `Phase 7`
- Title: `Measurement Feature Separation`
- Status: `completed`
- Updated: 실제 완료일
- Summary: `Measurement menu actions, picking workflow, calculators, and overlay rendering responsibilities separated`
- Build target: `platform::BuildProfileName()` 결과 유지

web/vscode WASM 산출물에서 아래 문자열을 확인한다.

```text
Phase 7
completed
Measurement Feature Separation
Build target
Measurement menu actions, picking workflow, calculators, and overlay rendering responsibilities separated
```

## 9. build와 검증 gate

필수 자동/CLI 검증:

- `git diff --check`
- `BUILD_TARGET=web` WASM build
- web artifact `createViewer` 문자열 확인
- web wasm Phase 7 About 문자열 확인
- web generated JS 또는 source에서 File embind/host callback 문자열 확인
- Docker `/workbench` HTTP 200
- `BUILD_TARGET=vscode` WASM build
- vscode artifact `callMain`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열 확인
- vscode wasm Phase 7 About 문자열 확인
- VSIX package 생성 및 VS Code 설치
- CMake source list 누락 없음
- `bind_function.cpp` embind 이름 변경 없음
- `main.cpp` bootstrap 실행 순서 변경 없음
- File menu import 표시/숨김 정책 변경 없음
- Build/Edit menu action과 window render 계약 변경 없음
- `src/measurement/domain`, `src/measurement/application`의 ImGui include 없음
- VTK concrete dependency가 `measurement/infrastructure` 또는 명시된 forward-declared port로 제한됨
- `src/ui/measurement` 파일이 CMake에 반영됨

필수 Measurement smoke 확인:

- `Distance`, `Angle`, `Dihedral`, `Geometric Center`, `Center of Mass` menu checked state
- 각 mode overlay 표시와 `Exit`
- Distance 2 atom measurement 생성
- Angle 3 atom measurement 생성
- Dihedral 4 atom measurement 생성
- Geometric Center 2개 이상 atom click/drag 선택과 Apply/Enter
- Center of Mass 2개 이상 atom click/drag 선택과 Apply/Enter
- Center mode Clear
- 빈 공간 클릭 clear
- Preference style control 변경과 Reset Style
- measurement visibility toggle
- measurement remove
- structure 삭제/import reset 후 stale actor 없음
- BZ Plot suppression/restore
- mode 종료 후 Viewer interaction recovery

필수 회귀 smoke 확인:

- File import/export 대표 경로
- Build menu Add atoms/Bravais 최소 smoke
- Edit menu Atoms/Bonds/Cell 최소 smoke
- Data menu window open 최소 smoke
- Utilities Brillouin Zone window open 최소 smoke
- Settings style/font/localStorage 최소 smoke
- VSCode resize/export/File menu 숨김 smoke

필수 수동 확인:

- web `/workbench`에서 Phase 1 기준 8.1~8.10 항목 확인
- VSCode Extension에서 Phase 1 기준 8.11 항목 확인
- 수동 확인 결과 기록란 작성

## 10. 완료 정의

Phase 7은 다음 조건을 모두 만족해야 완료로 판정한다.

- Phase 7 기준선 inventory가 `docs/refactoring/phase7/inventories/`에 작성되어 있다.
- Measurement responsibility before/after가 문서화되어 있다.
- Measurement menu callback이 feature action facade를 통해 기능을 호출한다.
- Measurement domain/application/infrastructure/UI 경계가 작성되어 있다.
- 계산 로직이 VTK actor 생성과 분리되어 있다.
- Measurement overlay ImGui code가 `src/ui/measurement`로 이동했거나, 남은 이유가 결과 평가서에 라인번호와 함께 기록되어 있다.
- `CMakeLists.txt`가 이동/추가 파일을 `webassembly/src/...` 경로로 반영한다.
- `src/measurement/domain`, `src/measurement/application`은 ImGui/Emscripten/browser/VSCode concrete API를 직접 include하지 않는다.
- VTK actor creation/removal은 infrastructure adapter 또는 명시된 compatibility facade에 제한되어 있다.
- legacy singleton 호출은 `measurement/infrastructure` 또는 결과 평가서에 기록된 compatibility facade에 제한되어 있다.
- `Distance`, `Angle`, `Dihedral`, `Geometric Center`, `Center of Mass` menu label과 checked state가 Phase 6과 동일하다.
- measurement overlay label, button label, style control label이 유지된다.
- click, empty click, drag selection, Apply, Enter, Clear, Exit 동작이 Phase 6과 동일하다.
- measurement actor visibility, remove, structure별 cleanup이 Phase 6과 동일하다.
- `main.cpp` bootstrap 실행 순서와 CMake export 계약이 Phase 6과 동일하다.
- embind public API 이름과 인자 의미가 변경되지 않았다.
- File import/export host 계약이 변경되지 않았다.
- Build/Edit Phase 6 계약이 변경되지 않았다.
- web build의 import menu 표시와 Large font default가 유지된다.
- vscode build의 import menu 숨김, Small font default, resize callback이 유지된다.
- About popup에 Phase 7 completed 정보가 반영되어 있다.
- `BUILD_TARGET=web` build와 Docker `/workbench` smoke가 성공한다.
- `BUILD_TARGET=vscode` build와 VSIX package/install이 성공한다.
- Measurement smoke matrix가 작성되어 있다.
- Phase 1 기준 전체 기능 수동 확인 체크리스트가 Phase 7 결과서에 반영되어 있다.
- 실제 web/vscode UI 수동 확인이 완료되고 특이사항이 없거나, 발견 이슈가 기존 오동작/Phase 7 신규 회귀/미수행으로 분리 기록되어 있다.
- `phase7_detailed_work_result.md`가 작성되어 있다.

## 11. Phase 7 이후 전체 기능 수동 확인 체크리스트 기준

Phase 7 결과 평가서에는 Phase 1 결과 평가서 8.1~8.12의 수동 테스트 항목을 그대로 반영한다. `About`의 Phase 번호와 수행 결과 기록만 Phase 7 기준으로 갱신한다.

제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 기존 오동작이므로 Phase 7 회귀 체크리스트에서 제외한다.
- `/settings/window_visibility.ini` legacy key 호환성은 수동 UI 체크리스트에서는 제외하되, inventory와 Phase 7 변경 범위 밖임을 결과서에 기록한다.

Phase 7에서 추가로 강조할 수동 확인:

- Measurement menu `Distance`, `Angle`, `Dihedral`, `Geometric Center`, `Center of Mass`
- mode checked state와 overlay mode label
- atom click picking과 empty click clear
- center 계열 drag selection
- Apply, Enter, Clear, Exit
- Preference style control과 Reset Style
- measurement visibility toggle과 remove
- structure delete/import reset 후 stale measurement actor 없음
- BZ Plot suppression/restore
- mode 해제 후 Viewer interaction recovery
- Build/Edit/File 계약 회귀 없음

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

## 12. Phase 8 진입 조건

Phase 8은 Data 기능 분리 단계이다. Phase 8 진입 전에는 다음 조건을 확인한다.

- Phase 7 결과 평가서가 작성되어 있다.
- Measurement domain/application/infrastructure/UI inventory가 before/after로 작성되어 있다.
- Measurement menu UI가 `AtomsTemplate` 직접 호출 대신 feature actions를 호출한다.
- Measurement 계산 로직과 actor 생성 책임이 분리되어 있다.
- `AtomsTemplate`에 남은 Measurement legacy facade가 after inventory와 잔여부 추적 문서에 명확히 기록되어 있다.
- Viewer input direct coupling이 줄었거나, 남은 경로가 Phase 10/11 제거 예정 항목으로 기록되어 있다.
- File import/export host 계약, embind 이름, MemFS path, VSCode export path가 보존되었다.
- Phase 6 Build/Edit 계약이 보존되었다.
- web/vscode build, Docker `/workbench`, VSIX package/install이 완료되어 있다.
- 실제 브라우저와 VS Code WebView의 전체 기능 수동 클릭 검증이 완료되었다.
- Measurement smoke matrix에서 신규 회귀가 없거나, 발견 이슈가 기존 오동작/Phase 7 신규 회귀/미수행으로 분리 기록되어 있다.
- Phase 8에서 다룰 Data feature 분리 범위와 Measurement/AtomsTemplate/BZ suppression 경계가 충돌하지 않도록 문서화되어 있다.
