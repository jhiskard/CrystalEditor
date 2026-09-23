# Phase 12 코드 수정 결과

작성일: 2026-09-21

상태: P12-R 자동 검증과 수동 smoke 완료. `P12-BLOCKER-FINAL-BOUNDARY-001`은 resolved이며, Phase 12는 completed 상태다.

## 실행 계약

- 메인 실행 계획서: `docs/refactoring/phase12_code_modification_detailed_work_plan.md`
- 충돌 기준: 다른 참고 문서와 내용이 다를 경우, Phase 12 상세 작업계획서가 코드 수정 실행 단위, 검증 순서, 로그 위치, 계획 보정 판단을 우선한다.
- No-handoff 규칙: 남은 Phase 13 후보는 별도 Phase로 넘기지 않고 Phase 12 안에서 완료하거나 Phase 12 blocker로 기록한다.
- reference snapshot은 보존하며 해체 대상이 아니다.
  - `src_260617_0.0.3`
  - `src_260706_0.0.4`
  - `src_260803_0.0.4_doxygen`

## P12-A 기준선 / 계약 고정

패키지 ID: `P12-A`

흡수 ID: `P12-0-BASELINE`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_a_baseline/`

### Dirty Worktree 기준선

- `git status --short --untracked-files=all`: P12-A 스캔 시점에 추적 중이거나 추적되지 않은 비무시 변경은 보고되지 않았다.
- 사용자 변경으로 보이는 dirty 변경: Git 기준 없음. 무시 대상인 `docs/`, `*.log`, `build-wasm-output/` 산출물은 보존했다.

### 활성 소스 기준선

최종 target 구조 밖의 root 활성 `.cpp/.h` 파일:

- `src/app.cpp`, `src/app.h`
- `src/file_loader.cpp`, `src/file_loader.h`
- `src/font_manager.cpp`, `src/font_manager.h`
- `src/lcrs_tree.cpp`, `src/lcrs_tree.h`
- `src/mesh.cpp`, `src/mesh.h`
- `src/mesh_detail.cpp`, `src/mesh_detail.h`
- `src/mesh_group.cpp`, `src/mesh_group.h`
- `src/mesh_group_detail.cpp`, `src/mesh_group_detail.h`
- `src/mesh_manager.cpp`, `src/mesh_manager.h`
- `src/model_tree.cpp`, `src/model_tree.h`
- `src/test_window.cpp`, `src/test_window.h`
- `src/vtk_viewer.cpp`, `src/vtk_viewer.h`

Host 계약상 root 예외:

- `src/main.cpp`
- `src/bind_function.cpp`

현재 non-target path 상태:

- `src/atoms/atoms_template.cpp`: 존재.
- `src/atoms/atoms_template.h`: 존재.
- `src/atoms/ui`: 존재.
- `src/build/infrastructure`: 없음.
- `src/edit/infrastructure`: 없음.
- `src/windows/infrastructure`: 없음.
- `src/utilities/domain`: 없음.
- `src/utilities/infrastructure`: 없음.
- `src/viewer/domain`: 없음.
- `src/ui/common`: 없음.
- `src/icon`: 없음.

### CMake / Include / Dependency 스캔

- CMake source list scan은 `cmake_source_list.log`에 기록했다.
- root legacy CMake 참조는 P12-B부터 P12-J 전까지 남아 있는 것이 기대 상태다.
- `src/atoms/ui/charge_density_ui.cpp`는 P12-J 전까지 CMake에 남아 있는 것이 기대 상태다.
- include path scan, singleton scan, ImGui boundary scan, UI legacy infrastructure scan, Emscripten scan, host contract scan, import bridge scan, export bridge scan, combined old-path CMake scan, `git diff --check`를 기록했다.
- `git diff --check`: PASS, `LASTEXITCODE=0`.

### Build / Artifact 검증

- web WASM build: PASS.
  - 로그: `wasm_build_web.log`
  - 명령 경로: `BUILD_TARGET=web`, `build-wasm-windows.bat`
- vscode WASM build: PASS.
  - 로그: `wasm_build_vscode.log`
  - 명령 경로: `BUILD_TARGET=vscode`, `build-wasm-windows.bat`
- artifact host contract scan: PASS, `LASTEXITCODE=0`.
  - 로그: `artifact_host_contract_scan.log`

### P12-B 이후 보호할 계약 지점

root/non-target 파일을 해체하는 동안 다음 항목은 안정적으로 유지해야 한다.

- web build: `BUILD_TARGET=web`, pthread/shared-memory, modular `createViewer(config)`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, Large font preset, 표시되는 `Open Structure File`.
- vscode build: `BUILD_TARGET=vscode`, non-modular output, `callMain`, `_onBrowserResize`, `g_window`, `FS`, `WORKERFS`, Small font preset, 숨겨진 `Open Structure File`.
- embind 이름: `initIdbfs`, `saveImGuiIniFile`, `loadImGuiIniFile`, `loadArrayBuffer`, `loadChgcarFile`, `handleXSFGridFile`, `handleStructureFile`, `writeChunk`, `closeFile`, `processFileInBackground`, `showProgressPopup`, `setProgressPopupText`.
- import bridge: MemFS/WORKERFS file delivery, chunk upload, `handleStructureFile(fileName)`, `loadArrayBuffer(fileName, true)`, progress popup 순서.
- export bridge: VSCode `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })` 우선, browser `Blob` fallback 차순.
- integrate bridge: `/api/integrate-xsf`, parent/opener `postMessage`.
- `src/main.cpp`: Emscripten/GLFW/ImGui/VTK bootstrap과 VSCode resize callback state.
- `src/bind_function.cpp`: embind public API registration names.

### 수동 게이트

P12-A는 소스 동작을 변경하지 않았으므로 수동 smoke는 실행하지 않았다. 상세 계획서의 수동 체크리스트는 관련 해체 패키지 이후와 최종 검증에서 계속 필요하다.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 다음 패키지: `P12-B` Host-facing wrapper 보호.

## P12-B Host-facing wrapper 보호

패키지 ID: `P12-B`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_b_host_wrapper/`

### 소스 변경

- `src/bind_function.cpp`를 수정해 embind public name이 `App`, `FileLoader`, `MeshManager` static member function pointer에 직접 binding되지 않고, file-local `host_api` wrapper function을 경유하도록 변경했다.
- 기존 public embind 이름과 parameter 의미는 유지했다.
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
  - `DEBUG_BUILD`의 `printMeshTree`
- `src/ui/dialogs/about_dialog.cpp`에 Phase 12 실행 상태를 표시하도록 갱신했다.
  - Phase: `Phase 12`
  - Title: `No-Handoff Final Structure Teardown`
  - Status: `in progress`
  - Plan: `Phase 12 Code Modification Detailed Work Plan`
  - Updated: `2026-09-14`

### CMake 갱신

- P12-B는 기존 source file만 수정했으므로 CMake source list 변경은 필요하지 않았다.

### 보호한 계약 지점

- `src/main.cpp`는 GLFW/ImGui/Emscripten bootstrap, Emscripten main loop registration, VSCode resize window registration을 담당하는 host-contract root 예외로 유지했다.
- `src/bind_function.cpp`는 embind public API registration unit으로 유지하되, public API name과 legacy class method pointer의 결합은 `host_api` wrapper layer로 분리했다.
- `App`, `FileLoader`, `MeshManager`는 wrapper layer 뒤에서 계속 사용된다. concrete call 제거는 replacement delegate가 준비되는 각 해체 패키지로 의도적으로 미뤘다.

### 검증

- CMake source list scan: `cmake_source_list.log`.
- CMake root/non-target reference scan: `cmake_root_source_refs.log`, `cmake_non_target_path_refs.log`, `combined_old_path_cmake_scan.log`.
- 기존 root/non-target reference는 이후 해체 패키지 전까지 기대 잔류로 유지된다.
- Include-path scan: `include_path_scan.log`.
- Bind registration scan: `bind_registration_scan.log`. public embind name이 `host_api::*` wrapper를 가리키는 것을 확인했다.
- Main bootstrap scan: `main_bootstrap_scan.log`. bootstrap과 VSCode resize bridge marker가 유지됨을 확인했다.
- Singleton, ImGui boundary, UI legacy infrastructure, Emscripten, host contract, import bridge, export bridge scan을 기록했다.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 수정된 두 파일에 대해 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS.
  - 로그: `wasm_build_vscode.log`
- artifact host contract scan: PASS, `LASTEXITCODE=0`.
  - 로그: `artifact_host_contract_scan.log`

### 수동 게이트

P12-B에서는 수동 smoke를 실행하지 않았다. About dialog 문구 변경은 다음 수동 smoke checkpoint와 최종 Phase 12 수동 체크리스트에 포함해야 한다.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 다음 패키지: `P12-C` App root 해체.

## P12-C App root 해체

패키지 ID: `P12-C`

흡수 ID: `P12-ROOT-APP-01`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_c_app_root/`

### 소스 변경

- App runtime/orchestration owner를 root 밖으로 이동했다.
  - 기존: `src/app.cpp`
  - 기존: `src/app.h`
  - 신규: `src/ui/app_shell/app_runtime.cpp`
  - 신규: `src/ui/app_shell/app_runtime.h`
- 모든 활성 source include를 기존 `app.h` 경로에서 `ui/app_shell/app_runtime.h`로 갱신했다.
- `CMakeLists.txt`를 갱신했다.
  - `webassembly/src/app.cpp`와 `webassembly/src/app.h` 제거.
  - `webassembly/src/ui/app_shell/app_runtime.cpp`와 `webassembly/src/ui/app_shell/app_runtime.h` 추가.
  - root file 제거 후 target-path include가 안정적으로 동작하도록 `${CMAKE_SOURCE_DIR}/webassembly/src`를 target include directory에 추가.
- UI app shell의 `file/infrastructure/legacy_file_action_handlers.h` 직접 include를 제거했다.
- File application boundary에 `file::application::InstallDefaultFileActionHandlers()`를 추가하고, 기존 legacy infrastructure translation unit에서 구현했다. 이를 통해 App runtime 생성 시 default file action을 설치하되 concrete `FileLoader` wiring은 application/infrastructure 경계 뒤에 남겼다.

### 완료 확인

- `Test-Path src/app.cpp`: `False`.
- `Test-Path src/app.h`: `False`.
- `Test-Path src/ui/app_shell/app_runtime.cpp`: `True`.
- `Test-Path src/ui/app_shell/app_runtime.h`: `True`.
- 기존 `app.h` include scan: PASS, match 없음.
- application/domain `App::Instance()` 및 `app_runtime.h` include scan: PASS, match 없음.
- UI direct infrastructure include scan: PASS, match 없음.
- CMake source existence scan: PASS, 모든 non-comment `webassembly/src` entry가 실제 `src` file에 대응한다.

### 기대 잔류

- `App::Instance()`는 `main.cpp`, `bind_function.cpp`, `file_loader.cpp`, mesh/viewer root legacy file, `src/ui/app_shell/app_runtime.cpp` 같은 composition/root-adjacent 및 legacy runtime 경로에 남아 있다.
- 이후 패키지 대상인 CMake root legacy reference가 남아 있다.
  - `file_loader.*`
  - `vtk_viewer.*`
  - mesh/model tree/font/test root files
  - `atoms/atoms_template.*`
  - `atoms/ui/charge_density_ui.cpp`
- 이 잔류는 P12-D부터 P12-J 대상이며 P12-C blocker가 아니다.

### 검증

- CMake source list scan: `cmake_source_list.log`.
- CMake source existence scan: `cmake_source_existence.log`.
- App root completion scan: `app_root_completion_check.log`.
- App runtime include/application-domain scan: `app_runtime_include_scan.log`, `app_instance_application_domain_scan.log`.
- Singleton, ImGui boundary, UI legacy infrastructure, Emscripten, host contract, import bridge, export bridge, old CMake path scan을 기록했다.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS.
  - 로그: `wasm_build_vscode.log`
- artifact host contract scan: PASS, `LASTEXITCODE=0`.
  - 로그: `artifact_host_contract_scan.log`

### 수동 게이트

P12-C에서는 수동 smoke를 실행하지 않았다. 다음 수동 smoke checkpoint에는 다음 항목을 포함해야 한다.

- About dialog Phase 12 문구.
- web/vscode bootstrap 및 resize 동작.
- File menu import/export dialog. file action handler 설치가 File application boundary를 경유하도록 변경되었기 때문이다.
- Layout/focus reset 동작. App runtime이 여전히 frame-level orchestration을 담당하기 때문이다.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 다음 패키지: `P12-D` FileLoader root 해체.

## P12-D FileLoader root 해체

패키지 ID: `P12-D`

흡수 ID: `P12-FILE-LOADER-01`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_d_file_loader/`

### 소스 변경

- legacy FileLoader runtime/embind compatibility owner를 root 밖으로 이동했다.
  - 기존: `src/file_loader.cpp`
  - 기존: `src/file_loader.h`
  - 신규: `src/file/infrastructure/file_loader_runtime_adapter.cpp`
  - 신규: `src/file/infrastructure/file_loader_runtime_adapter.h`
- 활성 include를 target path로 갱신했다.
  - `src/bind_function.cpp`
  - `src/file/infrastructure/legacy_file_loader_adapter.cpp`
  - `src/file/infrastructure/legacy_file_action_handlers.cpp`
- `CMakeLists.txt`를 갱신했다.
  - `webassembly/src/file_loader.cpp`와 `webassembly/src/file_loader.h` 제거.
  - `webassembly/src/file/infrastructure/file_loader_runtime_adapter.cpp`와 `webassembly/src/file/infrastructure/file_loader_runtime_adapter.h` 추가.
- 기존 `FileLoader` class name과 public static method를 유지해 P12-B embind wrapper name과 call semantics를 보존했다.

### 완료 확인

- `Test-Path src/file_loader.cpp`: `False`.
- `Test-Path src/file_loader.h`: `False`.
- `Test-Path src/file/infrastructure/file_loader_runtime_adapter.cpp`: `True`.
- `Test-Path src/file/infrastructure/file_loader_runtime_adapter.h`: `True`.
- 기존 root `file_loader.h` include 및 CMake path scan: PASS, match 없음.
- `FileLoader::Instance()` whitelist scan: 모든 match가 `src/file/infrastructure` 내부에 있다.
- CMake source existence scan: PASS, 모든 non-comment `webassembly/src` entry가 실제 `src` file에 대응한다.
- UI direct infrastructure include scan: PASS, match 없음.

### 계약 보존

- Embind public name은 `src/bind_function.cpp` wrapper를 통해 계속 등록된다.
  - `loadArrayBuffer`
  - `loadChgcarFile`
  - `handleXSFGridFile`
  - `handleStructureFile`
  - `writeChunk`
  - `closeFile`
  - `processFileInBackground`
- Browser import host bridge 문자열은 source와 artifact에서 계속 확인된다.
  - `handleStructureFile`
  - `loadArrayBuffer`
  - `writeChunk`
  - `closeFile`
  - `processFileInBackground`
  - `showProgressPopup`
  - `setProgressPopupText`
- Export/integrate bridge 문자열은 source와 artifact에서 계속 확인된다.
  - `exportFile`
  - `Blob`
  - `/api/integrate-xsf`
  - `postMessage`
  - `parent`
  - `opener`

### 기대 잔류

- `FileLoader`는 legacy compatibility class로 남지만 이제 `src/file/infrastructure` 아래 runtime adapter에 위치한다.
- Parser thread/apply callback state, `s_FileMap`, replace transaction state, progress popup callback, AtomsTemplate/MeshManager/VtkViewer integration은 `file_loader_runtime_adapter.*`에 남아 있다.
- 이 잔류는 P12-D에서 허용된다. root 활성 파일이 제거되었고 직접 `FileLoader::Instance()` 사용이 target infrastructure에 한정되었기 때문이다. 추가 추출은 이후 file/data/atoms facade 패키지의 boundary에서 필요할 경우 수행한다.

### 검증

- FileLoader completion scan: `file_loader_completion_check.log`.
- CMake source list/source existence scan: `cmake_source_list.log`, `cmake_source_existence.log`.
- Runtime adapter scan: `file_loader_runtime_scan.log`.
- Singleton, ImGui boundary, UI legacy infrastructure, Emscripten, host contract, import bridge, export bridge, old CMake path scan을 기록했다.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS.
  - 로그: `wasm_build_vscode.log`
- artifact host contract scan: PASS, `LASTEXITCODE=0`.
  - 로그: `artifact_host_contract_scan.log`

### 수동 게이트

P12-D에서는 수동 smoke를 실행하지 않았다. 다음 수동 smoke checkpoint에는 다음 항목을 포함해야 한다.

- `handleStructureFile(fileName)`을 통한 Browser/MemFS direct import.
- `writeChunk` / `closeFile` / `processFileInBackground`를 통한 chunk import.
- `loadArrayBuffer(fileName, true)` host compatibility path.
- XSF, XSF Grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF routing.
- 성공/실패 경로의 progress popup open/text update/close 동작.
- VSCode `exportFile` 및 browser Blob fallback export.
- `/api/integrate-xsf`와 parent/opener `postMessage` bridge.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 다음 패키지: `P12-E` Viewer root 해체.

## P12-E Viewer root 해체

패키지 ID: `P12-E`

흡수 ID: `P12-VIEWER-ROOT-01`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_e_viewer_root/`

### 소스 변경

- legacy VtkViewer runtime/compatibility owner를 root 밖으로 이동했다.
  - 기존: `src/vtk_viewer.cpp`
  - 기존: `src/vtk_viewer.h`
  - 신규: `src/viewer/infrastructure/vtk_viewer_runtime_adapter.cpp`
  - 신규: `src/viewer/infrastructure/vtk_viewer_runtime_adapter.h`
- 활성 include를 viewer infrastructure runtime adapter path로 갱신했다.
- `CMakeLists.txt`를 갱신했다.
  - `webassembly/src/vtk_viewer.cpp`와 `webassembly/src/vtk_viewer.h` 제거.
  - `webassembly/src/viewer/infrastructure/vtk_viewer_runtime_adapter.cpp`와 `webassembly/src/viewer/infrastructure/vtk_viewer_runtime_adapter.h` 추가.
  - compatibility adapter include가 안정적으로 해석되도록 viewer infrastructure include path 추가.
- `atoms/domain`에 남아 있던 viewer runtime adapter 직접 의존을 제거했다.
  - `AtomsTemplate::RequestViewerRender()` 추가.
  - `src/atoms/domain/bond_manager.cpp`가 `VtkViewer::Instance()` 대신 `AtomsTemplate` facade를 통해 render를 요청하도록 변경.
- 기존 `VtkViewer` class name과 public API를 보존해 App, viewer infrastructure adapter, embind/browser resize path, 기존 scene/camera caller의 call semantics를 유지했다.

### 완료 확인

- `Test-Path src/vtk_viewer.cpp`: `False`.
- `Test-Path src/vtk_viewer.h`: `False`.
- `Test-Path src/viewer/infrastructure/vtk_viewer_runtime_adapter.cpp`: `True`.
- `Test-Path src/viewer/infrastructure/vtk_viewer_runtime_adapter.h`: `True`.
- 기존 root `vtk_viewer.h` include 및 CMake path scan: PASS, match 없음.
- `src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp`는 제거된 root header가 아니라 `vtk_viewer_runtime_adapter.h`를 include한다.
- Application/domain direct `VtkViewer::Instance()` 및 `vtk_viewer_runtime_adapter` scan: PASS, match 없음.
- CMake source existence scan: PASS, 모든 non-comment `webassembly/src` entry가 실제 `src` file에 대응한다.

### 계약 보존

- Browser/vscode build target split은 유지된다.
- `_onBrowserResize`, `callMain`, `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`는 generated artifact에서 계속 확인된다.
- Embind 및 file import/export bridge 문자열은 source와 artifact에서 계속 확인된다.
  - `handleStructureFile`
  - `loadArrayBuffer`
  - `loadChgcarFile`
  - `handleXSFGridFile`
  - `writeChunk`
  - `closeFile`
  - `processFileInBackground`
  - `showProgressPopup`
  - `setProgressPopupText`
  - `exportFile`
  - `Blob`
  - `/api/integrate-xsf`
  - `postMessage`
  - `parent`
  - `opener`

### 기대 잔류

- `VtkViewer`는 legacy compatibility class로 남지만 이제 `src/viewer/infrastructure` 아래 runtime adapter에 위치한다.
- App shell, viewer infrastructure, mesh root file, atoms facade, file runtime adapter, utilities legacy gateway에는 각자의 이후 패키지 또는 허용된 compatibility layer에서 정리할 `VtkViewer::Instance()` 호출이 남아 있다.
- `src/ui/app_shell/app_runtime.cpp`는 여전히 viewer runtime adapter를 include한다. App root가 이미 UI app shell로 이동했고 frame-level viewer orchestration을 여전히 담당하므로 P12-E에서는 허용한다.
- `src/atoms/ui/charge_density_ui.*`의 direct infrastructure include는 기존 P12-J 잔류이며 P12-E viewer root 완료 기준에는 포함하지 않는다.

### 검증

- Viewer completion scan: `viewer_completion_check.log`.
- CMake source list/source existence scan: `cmake_source_list.log`, `cmake_source_existence.log`.
- Include path, dependency, singleton, ImGui boundary, UI legacy infrastructure, Emscripten, host contract, import bridge, export bridge, old CMake path scan을 기록했다.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS, `LASTEXITCODE=0`.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS, `LASTEXITCODE=0`.
  - 로그: `wasm_build_vscode.log`
- Build exit summary: PASS.
  - 로그: `build_exit_summary.log`
- artifact host contract scan: PASS, `LASTEXITCODE=0`.
  - 로그: `artifact_host_contract_scan.log`

### 수동 게이트

P12-E에서는 수동 smoke를 실행하지 않았다. 다음 수동 smoke checkpoint에는 다음 항목을 포함해야 한다.

- Viewer initial render 및 frame dirty refresh.
- `_onBrowserResize`를 통한 Browser/VSCode resize 동작.
- Camera reset, fit-to-visible, projection mode toggle, axis alignment command.
- Mesh, atoms, charge density, Brillouin zone view에서 actor/volume add-remove path.
- Mouse picking, hover tooltip, drag selection, measurement overlay interaction, interaction LOD.
- Viewer background color popup/localStorage persistence.
- Performance overlay toggle 및 progress-popup render pause/resume 동작.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 다음 패키지: `P12-F` Mesh/ModelTree/UI root 해체.

## P12-F Mesh/ModelTree/UI root 해체

패키지 ID: `P12-F`

흡수 ID: `P12-MESH-MODELTREE-UI-ROOT-01`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_f_mesh_modeltree_ui_root/`

### 소스 변경

- Mesh tree/domain 자료구조를 root 밖으로 이동했다.
  - 기존: `src/lcrs_tree.cpp`
  - 기존: `src/lcrs_tree.h`
  - 신규: `src/mesh/domain/lcrs_tree.cpp`
  - 신규: `src/mesh/domain/lcrs_tree.h`
- Mesh VTK pipeline과 MeshGroup VTK actor 소유자를 mesh infrastructure로 이동했다.
  - 기존: `src/mesh.cpp`, `src/mesh.h`
  - 신규: `src/mesh/infrastructure/mesh.cpp`, `src/mesh/infrastructure/mesh.h`
  - 기존: `src/mesh_group.cpp`, `src/mesh_group.h`
  - 신규: `src/mesh/infrastructure/mesh_group.cpp`, `src/mesh/infrastructure/mesh_group.h`
- Mesh ownership/tree/action singleton을 mesh application으로 이동했다.
  - 기존: `src/mesh_manager.cpp`, `src/mesh_manager.h`
  - 신규: `src/mesh/application/mesh_manager.cpp`, `src/mesh/application/mesh_manager.h`
- ModelTree/MeshDetail/MeshGroupDetail ImGui window를 UI window target으로 이동했다.
  - 기존: `src/model_tree.cpp`, `src/model_tree.h`
  - 신규: `src/ui/windows/model_tree_window.cpp`, `src/ui/windows/model_tree_window.h`
  - 기존: `src/mesh_detail.cpp`, `src/mesh_detail.h`
  - 신규: `src/ui/windows/mesh_detail_window.cpp`, `src/ui/windows/mesh_detail_window.h`
  - 기존: `src/mesh_group_detail.cpp`, `src/mesh_group_detail.h`
  - 신규: `src/ui/windows/mesh_group_detail_window.cpp`, `src/ui/windows/mesh_group_detail_window.h`
- `src/test_window.cpp`, `src/test_window.h`는 실제 render 경로가 비활성 주석 상태였고 App에서 singleton 생성만 남아 있었으므로 삭제했다.
- App shell의 비활성 `TestWindow` 주석/상태 멤버를 제거했다.
- 활성 include를 새 target path로 갱신했다.
  - `mesh/application/mesh_manager.h`
  - `mesh/domain/lcrs_tree.h`
  - `mesh/infrastructure/mesh.h`
  - `mesh/infrastructure/mesh_group.h`
  - `ui/windows/model_tree_window.h`
  - `ui/windows/mesh_detail_window.h`
  - `ui/windows/mesh_group_detail_window.h`
- `MeshManager::ShowMesh()`에서 `MeshDetail` UI cache를 직접 읽던 application -> UI 의존을 제거하고, tree show 요청 시 edge/face/volume visibility를 MeshManager가 직접 복원하도록 변경했다.
- `CMakeLists.txt`에서 P12-F root file entry를 제거하고 새 target path entry를 추가했다.

### 완료 확인

- 다음 root file은 모두 존재하지 않는다.
  - `src/lcrs_tree.cpp`, `src/lcrs_tree.h`
  - `src/mesh.cpp`, `src/mesh.h`
  - `src/mesh_manager.cpp`, `src/mesh_manager.h`
  - `src/mesh_group.cpp`, `src/mesh_group.h`
  - `src/model_tree.cpp`, `src/model_tree.h`
  - `src/mesh_detail.cpp`, `src/mesh_detail.h`
  - `src/mesh_group_detail.cpp`, `src/mesh_group_detail.h`
  - `src/test_window.cpp`, `src/test_window.h`
- 새 target file은 모두 존재한다.
  - `src/mesh/domain/lcrs_tree.*`
  - `src/mesh/infrastructure/mesh.*`
  - `src/mesh/infrastructure/mesh_group.*`
  - `src/mesh/application/mesh_manager.*`
  - `src/ui/windows/model_tree_window.*`
  - `src/ui/windows/mesh_detail_window.*`
  - `src/ui/windows/mesh_group_detail_window.*`
- 기존 root include/path 및 `TestWindow` 참조 scan: PASS, match 없음.
- P12-F old root CMake reference scan: PASS, match 없음.
- CMake source existence scan: PASS, 모든 non-comment `webassembly/src` entry가 실제 `src` file에 대응한다.
- Mesh application/domain boundary scan: PASS, `src/mesh/application`과 `src/mesh/domain`에는 ImGui/UI window 직접 의존이 없다.

### 계약 보존

- Browser/vscode build target split은 유지된다.
- `_onBrowserResize`, `callMain`, `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`는 generated artifact에서 계속 확인된다.
- Embind 및 file import/export bridge 문자열은 source와 artifact에서 계속 확인된다.
- P12-B에서 보호한 `printMeshTree` DEBUG embind 경로는 `MeshManager` class name과 static API를 유지해 보존했다.

### 기대 잔류

- `MeshManager`, `ModelTree`, `MeshDetail`, `MeshGroupDetail` singleton class name은 host/app 호출 안정성을 위해 유지했다.
- `Mesh`와 `MeshGroup`은 VTK actor/mapper 소유 책임이 커서 `src/mesh/infrastructure`에 남겼다.
- `src/ui/windows/model_tree_window.cpp`는 volume visibility UI 동기화를 위해 기존 `mesh/infrastructure/legacy_mesh_volume_settings_gateway.h`를 계속 사용한다. 이는 P12-F에서 root 해체와 기존 volume control 계약을 동시에 보존하기 위한 target infrastructure adapter 잔류다.
- `src/ui/windows/mesh_group_detail_window.cpp`는 MeshGroup detail 표시와 조작을 위해 Mesh/MeshGroup 객체를 직접 조회한다. root file은 제거되었지만 MeshGroup application facade 분리는 이번 패키지의 필수 완료 조건으로 확장하지 않았다.
- `src/atoms/ui/charge_density_ui.*`의 direct infrastructure include는 기존 P12-J 잔류이며 P12-F 완료 기준에는 포함하지 않는다.
- `src/font_manager.*` root file은 P12-G 대상이다.
- `src/atoms/atoms_template.*`와 `src/atoms/ui`는 P12-H부터 P12-J 대상이다.

### 검증

- Mesh/ModelTree completion scan: `mesh_modeltree_completion_check.log`.
- CMake source list/source existence scan: `cmake_source_list.log`, `cmake_source_existence.log`.
- P12-F old root CMake scan: `cmake_p12_f_old_root_refs.log`.
- Include path, dependency, mesh boundary, singleton, ImGui boundary, UI legacy infrastructure, Emscripten, host contract, import bridge, export bridge, old CMake path scan을 기록했다.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS, `LASTEXITCODE=0`.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS, `LASTEXITCODE=0`.
  - 로그: `wasm_build_vscode.log`
- Build exit summary: PASS.
  - 로그: `build_exit_summary.log`
- artifact host contract scan: PASS, `LASTEXITCODE=0`.
  - 로그: `artifact_host_contract_scan.log`

### 수동 게이트

P12-F에서는 수동 smoke를 실행하지 않았다. 다음 수동 smoke checkpoint에는 다음 항목을 포함해야 한다.

- mesh import 후 Model Tree node 표시.
- 일반 Mesh 및 XSF/CHGCAR structure 하위 grid Mesh의 tree 계층 표시.
- tree eye icon을 통한 edge/face/volume visibility 전파.
- XSF/CHGCAR child grid visibility propagation과 charge density visibility 동기화.
- Mesh delete 및 XSF/CHGCAR structure delete confirmation popup.
- measurement clear confirmation popup.
- MeshDetail edge/face/volume property table과 shared volume controls.
- MeshGroupDetail 표시, visibility, point size, color 변경.
- P12-F에서 `ShowMesh()`가 UI cache 직접 의존 없이 edge/face/volume visibility를 복원하도록 바뀐 경로.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 다음 패키지: `P12-G` Font/Icon/UI helper 해체.

## P12-G Font/Icon/UI helper 해체

패키지 ID: `P12-G`

흡수 ID: `P12-FONT-ICON-UI-HELPER-01`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_g_font_icon_ui_helper/`

### 소스 변경

- FontManager root file을 UI font target으로 이동했다.
  - 기존: `src/font_manager.cpp`
  - 기존: `src/font_manager.h`
  - 신규: `src/ui/fonts/font_manager.cpp`
  - 신규: `src/ui/fonts/font_manager.h`
- FontManager include를 새 target path로 갱신했다.
  - `src/main.cpp`
  - `src/ui/app_shell/app_runtime.cpp`
  - `src/viewer/infrastructure/vtk_viewer_runtime_adapter.cpp`
  - `src/ui/windows/model_tree_window.cpp`
  - `src/ui/windows/mesh_detail_window.cpp`
  - `src/ui/windows/mesh_group_detail_window.cpp`
- `CMakeLists.txt`에서 root `font_manager.*` entry를 제거하고 `src/ui/fonts/font_manager.*` entry를 추가했다.
- icon header는 기존처럼 `src/ui/icons` 아래에만 남아 있음을 확인했다.

### 완료 확인

- `src/font_manager.cpp`: 없음.
- `src/font_manager.h`: 없음.
- `src/ui/fonts/font_manager.cpp`: 존재.
- `src/ui/fonts/font_manager.h`: 존재.
- root `font_manager.*` include/path scan: PASS, match 없음.
- CMake root `font_manager.*` reference scan: PASS, match 없음.
- CMake source existence scan: PASS, 모든 non-comment `webassembly/src` entry가 실제 `src` file에 대응한다.
- icon header location scan: PASS, 활성 icon header는 `src/ui/icons` 아래에만 있다.
- web/vscode 기본 font preset 계약 scan: PASS.

### 계약 보존

- Browser/vscode build target split은 유지된다.
- web 기본 font preset은 Large, vscode 기본 font preset은 Small인 기존 계약을 유지했다.
- font preset 저장/복원 key `App-FontSize`와 localStorage fallback 경로를 유지했다.
- FontAwesome6 icon merge와 기존 icon glyph include 경로를 유지했다.
- `_onBrowserResize`, `callMain`, `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`는 generated artifact에서 계속 확인된다.
- Embind 및 file import/export bridge 문자열은 source와 artifact에서 계속 확인된다.

### 기대 잔류

- `FontManager` singleton class name과 public API는 App shell, viewer adapter, window UI 호출 안정성을 위해 유지했다.
- `SHOW_FONT_ICONS` 조건부 icon preview/debug table은 기본 CMake에서 꺼져 있으며, 이번 패키지에서는 `src/ui/fonts/font_manager.cpp` 내부로 함께 이동한 잔류로 둔다.
- font size preset policy 자체는 `settings/application/default_ui_settings_provider.*`와 `platform/build_profile.h`의 기존 경로를 유지한다. P12-G 완료 조건은 root `font_manager.*` 제거와 Font/Icon helper 위치 정리로 한정했다.
- `src/atoms/atoms_template.*`와 `src/atoms/ui`는 P12-H부터 P12-J 대상이다.

### 검증

- Font/Icon completion scan: `font_icon_completion_check.log`.
- CMake source list/source existence scan: `cmake_source_list.log`, `cmake_source_existence.log`.
- P12-G old root CMake scan: `cmake_p12_g_old_root_refs.log`.
- Include path, dependency, singleton, ImGui boundary, UI legacy infrastructure, Emscripten, host contract, import bridge, export bridge, old CMake path scan을 기록했다.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS, `LASTEXITCODE=0`.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS, `LASTEXITCODE=0`.
  - 로그: `wasm_build_vscode.log`
- Build exit summary: PASS.
  - 로그: `build_exit_summary.log`
- artifact host contract scan: PASS, `LASTEXITCODE=0`.
  - 로그: `artifact_host_contract_scan.log`
- build 후 `git diff --check`: PASS, `LASTEXITCODE=0`.
  - 로그: `git_diff_check_after_build.log`

### 수동 게이트

P12-G에서는 수동 smoke를 실행하지 않았다. 다음 수동 smoke checkpoint에는 다음 항목을 포함해야 한다.

- web build 첫 실행 시 기본 font size preset이 Large로 적용되는지 확인.
- vscode build 첫 실행 시 기본 font size preset이 Small로 적용되는지 확인.
- menu font size Small/Medium/Large 변경 및 `App-FontSize` 저장/복원 확인.
- 기본 UI font 로딩과 한글 표시 확인.
- main menu, viewer toolbar, model tree, mesh detail, mesh group detail의 FontAwesome6 icon glyph 표시 확인.
- 디버그 빌드에서 `SHOW_FONT_ICONS`를 켜는 경우 icon preview table이 기존처럼 동작하는지 확인.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 다음 패키지: `P12-H` Atoms facade 해체 1차.

## P12-H Atoms facade 해체 1차

패키지 ID: `P12-H`

흡수 ID:

- `P12-ATOMS-DOMAIN-PORT-01`
- `P12-ATOMS-STRUCTURE-REGISTRY-01`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_h_atoms_facade_domain_port/`

### 소스 변경

- atoms domain manager가 `AtomsTemplate*` concrete facade를 직접 받지 않도록 `src/atoms/domain/atom_domain_runtime_port.h`를 추가했다.
- `AtomsTemplate`는 기존 public API와 singleton facade 역할을 유지하면서 `atoms::domain::AtomDomainRuntimePort` 구현체가 되도록 연결했다.
- 다음 domain workflow의 인자를 `AtomsTemplate*`에서 `AtomDomainRuntimePort&` 또는 `AtomDomainRuntimePort*`로 교체했다.
  - `atoms::domain::applyAtomChanges()`
  - `atoms::domain::applyCellChanges()`
  - `atoms::domain::createBond()`
  - `atoms::domain::createBondsForAtoms()`
  - `atoms::domain::clearAllBonds()`
  - `atoms::domain::addBondsToGroups()`
  - `atoms::domain::updateAllBondGroupThickness()`
  - `atoms::domain::updateAllBondGroupOpacity()`
  - `atoms::domain::SurroundingAtomManager`
- `SurroundingAtomManager`의 batch scope는 `BatchUpdateSystem` concrete include 대신 `ScopedAtomDomainBatch`로 감쌌다.
- structure/file/unit-cell registry 저장소를 `src/atoms/domain/structure_registry.cpp`, `src/atoms/domain/structure_registry.h`로 분리했다.
- `AtomsTemplate::StructureEntry`, `AtomsTemplate::UnitCellEntry` public type 이름은 유지하고 domain registry type alias로 연결했다.
- `AtomsTemplate`의 `m_LoadedFileName`, `m_StructureVisible`, `m_CurrentStructureId`, `m_Structures`, `m_UnitCells`, `m_StructureBondsVisible` 저장소는 `atoms::domain::StructureRegistry` 필드에 위임했다.
- `CMakeLists.txt`에 새 domain port/registry 파일을 추가했다.

### 완료 확인

- `src/atoms/domain`에서 `atoms_template.h`, `AtomsTemplate*`, `AtomsTemplate&`, `::AtomsTemplate`, `AtomsTemplate::Instance`, `VtkViewer::Instance`, `m_parent`, `batchSystem()`, `bondRenderer()`, `vtkRenderer()` 직접 의존 scan: PASS, match 없음.
- application/domain singleton scan: PASS, 새 `AtomsTemplate::Instance()` 직접 호출 없음.
- CMake source existence scan: PASS, 모든 non-comment `webassembly/src` entry가 실제 `src` file에 대응한다.
- domain port/registry scan: PASS, 새 port와 registry가 source 및 CMake에 등록되어 있다.

### 계약 보존

- `AtomsTemplate` class name, singleton facade, public method 이름은 유지했다.
- Build/Edit/Data/Measurement/File 기존 adapter와 `AtomsTemplate` public API 호출 계약은 유지했다.
- Browser/vscode build target split은 유지된다.
- `_onBrowserResize`, `callMain`, `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `VtkModule`, `initIdbfs`는 source 또는 generated artifact에서 계속 확인된다.
- Embind 및 file import/export bridge 문자열은 source와 artifact에서 계속 확인된다.

### 기대 잔류

- `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h`는 P12-H 완료 기준에서 삭제 대상이 아니며, P12-I에서 renderer/session, measurement, UI wrapper, file apply 연결을 분리한 뒤 삭제한다.
- `AtomGroupInfo`, `BondGroupInfo`, `cellEdgeActors`에는 `vtkSmartPointer`, `vtkTransform`, `vtkActor` 등 renderer input 타입이 남아 있다. P12-H에서는 concrete facade 호출을 port 뒤로 제한했고, 이 VTK renderer input 잔류는 `atoms_domain_vtk_residual_scan.log`에 명시한 target-boundary 예외로 둔다.
- `src/atoms/ui/charge_density_ui.*`와 `src/atoms/ui`는 P12-J 대상이다.

### 검증

- CMake source list/source existence scan: `cmake_source_list.log`, `cmake_source_existence.log`.
- Include path scan: `include_path_scan.log`.
- Atoms domain facade dependency scan: `atoms_domain_facade_dependency_scan.log`.
- Atoms domain VTK residual scan: `atoms_domain_vtk_residual_scan.log`.
- Domain port/registry scan: `domain_port_registry_scan.log`.
- Application/domain singleton scan: `application_domain_singleton_scan.log`.
- Singleton, Emscripten, host contract, import bridge, export bridge scan을 기록했다.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS, `LASTEXITCODE=0`.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS, `LASTEXITCODE=0`.
  - 로그: `wasm_build_vscode.log`
- Build exit summary: PASS.
  - 로그: `build_exit_summary.log`
- artifact host contract scan: PASS, 누락 계약 없음.
  - 로그: `artifact_host_contract_scan.log`
- build 후 `git diff --check`: PASS, `LASTEXITCODE=0`.
  - 로그: `git_diff_check_after_build.log`

### 수동 게이트

P12-H에서는 수동 smoke를 실행하지 않았다. 다음 수동 smoke checkpoint에는 다음 항목을 포함해야 한다.

- atom 편집 후 Apply 시 atom group renderer 갱신과 bond 재생성 확인.
- symbol 변경, position 변경, visual radius 변경 각각의 bond 재생성/생략 경로 확인.
- unit cell 편집 Apply 후 cell actor 재생성, fractional 좌표 동기화, surrounding atom 재생성 확인.
- boundary/surrounding atom 토글 시 surrounding atom/bond 생성과 숨김 확인.
- Model Tree에서 structure visibility, unit cell visibility, bond visibility 토글 확인.
- XSF/POSCAR/CIF/MOL/CHGCAR import 후 structure registry 이름, current structure id, loaded file name, rollback 경로 확인.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 다음 패키지: `P12-I` Atoms facade 해체 2차.

## P12-I Atoms facade 해체 2차

패키지 ID: `P12-I`

흡수 ID:

- `P12-ATOMS-RENDERER-SESSION-01`
- `P12-MEAS-ATOMS-FACADE-01`
- `P12-UI-ATOMS-WINDOW-01`
- `P12-ATOMS-FACADE-01`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_i_atoms_facade_runtime_adapter/`

### 소스 변경

- root atoms facade 파일을 제거하고 target infrastructure runtime adapter로 이동했다.
  - 삭제: `src/atoms/atoms_template.cpp`
  - 삭제: `src/atoms/atoms_template.h`
  - 신규: `src/atoms/infrastructure/atoms_scene_runtime.cpp`
  - 신규: `src/atoms/infrastructure/atoms_scene_runtime.h`
- 기존 `AtomsTemplate` class와 `AtomsTemplate::Instance()` 호출을 내부 runtime adapter인 `AtomsSceneRuntime`과 `AtomsSceneRuntime::Instance()`로 교체했다.
- Build/Edit/Data/Measurement/Utilities gateway 파일과 class 이름에서 `legacy_atoms_template` 의존명을 제거했다.
  - `src/atoms/infrastructure/atoms_scene_build_gateway.*`
  - `src/atoms/infrastructure/atoms_scene_edit_gateway.*`
  - `src/data/infrastructure/atoms_scene_data_gateway.*`
  - `src/measurement/infrastructure/atoms_scene_measurement_gateway.*`
  - `src/utilities/brillouin_zone/atoms_scene_utilities_gateway.*`
- `atom_manager.*`, `bond_manager.*`, `cell_manager.*`는 VTK renderer input 타입을 직접 보관하므로 `src/atoms/domain`에서 `src/atoms/infrastructure`로 이동했다.
- `src/atoms/domain`에는 P12-H에서 만든 `AtomDomainRuntimePort`, `StructureRegistry`, 순수 domain 타입 및 `SurroundingAtomManager`만 남기고, VTK include/actor/transform 직접 의존을 제거했다.
- File import apply path, structure export gateway, viewer/app shell, model tree, build/edit/data/measurement UI include를 새 adapter 경로로 갱신했다.
- `CMakeLists.txt`에서 `webassembly/src/atoms/atoms_template.*`, `legacy_atoms_template_*`, `atoms/domain/{atom,bond,cell}_manager.*` entry를 제거하고 새 target infrastructure 파일을 등록했다.
- P12-I에서 확인된 VTK-bound manager 위치 보정을 `docs/refactoring/phase12_code_modification_detailed_work_plan.md`에 반영했다.

### 완료 확인

- `src/atoms/atoms_template.cpp`: 없음.
- `src/atoms/atoms_template.h`: 없음.
- `rg -n "atoms/atoms_template|AtomsTemplate::Instance|class AtomsTemplate" src CMakeLists.txt`: PASS, match 없음.
- `rg -n "AtomsTemplate|atoms_template|legacy_atoms_template|atoms/atoms_template" src CMakeLists.txt`: PASS, match 없음.
- `rg -n "#include <vtk|vtkSmartPointer|vtkActor|vtkTransform|VtkViewer::Instance" src/atoms/domain`: PASS, match 없음.
- old atoms manager include path scan: PASS, `atoms/domain/{atom,bond,cell}_manager.*` 참조 없음.
- CMake source existence scan: PASS, 모든 non-comment `webassembly/src` entry가 실제 `src` file에 대응한다.

### 계약 보존

- Browser/vscode build target split은 유지된다.
- web artifact에서 `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`가 확인됐다.
- vscode artifact에서 `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`가 확인됐다.
- import/export embind 및 bridge marker인 `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground`, `exportFile`, `Blob`가 artifact에서 확인됐다.
- `/api/integrate-xsf`, `postMessage`, `parent`, `opener` bridge 계약은 artifact/source scan에서 확인됐다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않았다.

### 기대 잔류

- `AtomsSceneRuntime` singleton은 public host API가 아니라 target infrastructure runtime adapter로 남긴다. 기존 Build/Edit/Data/Measurement/File/UI 호출 의미를 유지하기 위한 내부 호환층이다.
- `atom_manager`, `bond_manager`, `cell_manager`는 호출 안정성을 위해 `atoms::domain` namespace와 public 전역 상태 이름을 유지하지만, VTK-bound source file 소유권은 `src/atoms/infrastructure`로 이동했다.
- `FileLoader::Instance`, `VtkViewer::Instance`, `App::Instance` 기존 singleton 이름은 P12-B~P12-E의 host/app 호환 계약에 따라 유지된다.
- `src/atoms/ui/charge_density_ui.*`와 `src/atoms/ui`는 아직 남아 있으며, 다음 패키지 `P12-J`에서 제거한다.

### 검증

- P12-I facade completion scan: `p12_i_facade_completion_scan.log`.
- CMake source list/source existence scan: `cmake_source_list.log`, `cmake_source_existence.log`.
- Include path scan: `include_path_scan.log`.
- Atoms facade dependency scan: `atoms_facade_dependency_scan.log`.
- Atoms domain VTK scan: `atoms_domain_vtk_scan.log`.
- Singleton, Emscripten, host contract, import bridge, export bridge scan을 기록했다.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS, `LASTEXITCODE=0`.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS, `LASTEXITCODE=0`.
  - 로그: `wasm_build_vscode.log`
- Build exit summary: PASS.
  - 로그: `build_exit_summary.log`
- artifact host contract scan: PASS, 누락 계약 없음.
  - 로그: `artifact_host_contract_scan.log`

### 수동 게이트

P12-I에서는 수동 smoke를 실행하지 않았다. 다음 수동 smoke checkpoint에는 다음 항목을 포함해야 한다.

- Build/Edit atom, bond, cell workflow가 renderer와 동기화되는지 확인.
- atom 선택, hover tooltip, same-element selection, drag selection이 기존처럼 동작하는지 확인.
- Measurement picking, overlay, list visibility/delete가 동작하는지 확인.
- XSF/POSCAR/CONTCAR/CIF/MOL/FDF/CHGCAR import 후 structure registry, unit cell, atom/bond renderer가 동기화되는지 확인.
- Model Tree에서 structure, atom, bond, unit cell, measurement visibility/delete가 유지되는지 확인.
- BZ mode 진입/복귀 시 atom/bond/unit-cell/grid/measurement suppression과 복원이 유지되는지 확인.

### 계획 보정 판단

- 판단: 계획 보정 필요, 보정 완료.
- 남은 작업계획 수정 필요 여부: 있음.
- 보정 내용: P12-I 완료 기준의 `src/atoms/domain` VTK no-match 조건을 우선하여, VTK-bound `atom_manager.*`, `bond_manager.*`, `cell_manager.*`의 최종 소유 경로를 `src/atoms/infrastructure`로 수정했다.
- 다음 패키지: `P12-J` Charge Density/Data UI 해체.

## P12-J Charge Density/Data UI 해체

패키지 ID: `P12-J`

접수 ID:

- `P12-DATA-UI-CHARGE-DENSITY-01`
- `P12-DATA-GRID-DTO-01`
- `P12-DATA-PNG-BRIDGE-01`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_j_charge_density_data_ui/`

### 소스 변경

- `src/atoms/ui/charge_density_ui.cpp`, `src/atoms/ui/charge_density_ui.h`를 제거했다.
- 기존 Charge Density/2D Slice/Magnetization Arrow window 구현을 `src/ui/data/charge_density_window.cpp`, `src/ui/data/charge_density_window.h`로 이동하고 class명을 `ui::data::ChargeDensityWindow`로 정리했다.
- `AtomsSceneRuntime::chargeDensityUI()` 경로를 `AtomsSceneRuntime::chargeDensityWindow()`로 교체했다.
- `ChargeDensityUI::GridDataEntry` 의존을 제거하고 `data::domain::GridDataEntry`를 FileLoader/AtomsSceneRuntime grid entry 전달 DTO로 사용했다.
- XSF parser의 grid coordinate convention과 domain DTO convention 사이 변환 helper를 추가했다.
- slice PNG download `EM_JS`/`HEAPU8` bridge를 `src/data/infrastructure/slice_png_export_bridge.cpp`, `src/data/infrastructure/slice_png_export_bridge.h`로 분리했다.
- `CMakeLists.txt`에서 old `webassembly/src/atoms/ui/charge_density_ui.cpp` entry를 제거하고 새 `ui/data/charge_density_window.*`, `data/infrastructure/slice_png_export_bridge.*` entry를 추가했다.

### 완료 확인

- `Test-Path src/atoms/ui`: `False`.
- `rg -n "atoms/ui|ChargeDensityUI::GridDataEntry|chargeDensityUI\(" src CMakeLists.txt`: PASS, match 없음.
- `rg -n "EM_JS|HEAPU8|download_slice_png" src/ui src/data src/file`: PASS, PNG download bridge는 `data/infrastructure/slice_png_export_bridge.cpp`로 이동했고 기존 host import/export bridge는 유지된다.
- CMake source existence scan: PASS, `webassembly/src` source entry가 실제 active source 파일과 대응한다.
- web WASM build: PASS, `EXIT_CODE=0`.
- vscode WASM build: PASS, `EXIT_CODE=0`.

### 계약 보존

- Browser/vscode build target split은 유지됐다.
- web build의 `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs` 계약은 source/artifact scan 대상으로 유지했다.
- vscode build의 `callMain`, `_onBrowserResize`, `FS`, `WORKERFS` 계약은 source/artifact scan 대상으로 유지했다.
- File import/export bridge, embind public API, `/api/integrate-xsf`, `postMessage`, `parent`, `opener` 경로는 수정하지 않았다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않았다.

### 기대 잔류

- P12-J의 old path 제거 목표인 `src/atoms/ui`, `ChargeDensityUI::GridDataEntry`, `chargeDensityUI()` 경로는 제거됐다.
- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui`는 아직 match가 있으며, `scan_ui_infrastructure_refs.log`에 기록했다.
- 이번 패키지에서 이동한 `src/ui/data/charge_density_window.*`는 renderer/session ownership을 완전히 application/service로 분리하지 못해 data/atoms/mesh infrastructure include가 남는다.
- 기존 `src/ui/build`, `src/ui/edit`, `src/ui/viewer`, `src/ui/windows`의 direct infrastructure include도 P12-J 이후 scan에 계속 남는다.
- 위 잔류는 runtime 오류가 아니라 P12-K 계획 보정 대상으로 남긴 경계 잔류다. host/build 계약을 유지한 채 제거할 수 없으면 P12-K 또는 P12-L에서 Phase 12 blocker로 기록한다.

### 검증

- P12-J legacy completion scan: `scan_charge_density_legacy_refs.log`.
- `src/atoms/ui` directory existence scan: `scan_atoms_ui_path.log`.
- CMake source list/source existence scan: `cmake_source_list_scan.log`, `cmake_source_existence.log`.
- Include path scan: `include_path_scan.log`.
- Dependency scan: `dependency_scan.log`.
- PNG bridge scan: `scan_png_bridge_refs.log`.
- UI infrastructure residual scan: `scan_ui_infrastructure_refs.log`.
- Host contract scan: `host_contract_scan.log`.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS, `EXIT_CODE=0`.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS, `EXIT_CODE=0`.
  - 로그: `wasm_build_vscode.log`

### 수동 게이트

P12-J에서는 수동 smoke를 실행하지 않았다. 다음 수동 smoke checkpoint에는 다음 항목을 포함해야 한다.

- CHGCAR import 후 Charge Density panel에서 grid 목록, data information, isosurface 표시/숨김이 기존처럼 동작하는지 확인.
- XSF DATAGRID import 후 simple grid visibility와 Model Tree advanced surface/volume visibility가 서로 어긋나지 않는지 확인.
- 2D Slice Viewer에서 slice plane, Miller index, window/level, preview, PNG 다운로드가 동작하는지 확인.
- Magnetization Arrow Viewer에서 x/y/z component grid 감지, arrow visibility, group/atom별 토글이 동작하는지 확인.
- web/vscode build 각각에서 file import/export bridge와 host bootstrap이 깨지지 않는지 확인.

### 계획 보정 판단

- 판단: 계획 보정 필요, 보정 완료.
- 남은 작업계획 수정 필요 여부: 있음.
- 보정 내용: P12-K에 `src/ui` direct infrastructure include 잔여 확인/축소를 명시했다. host/build 계약을 유지한 채 제거할 수 없으면 P12-K 또는 P12-L에서 Phase 12 blocker로 기록한다.
- 다음 패키지: `P12-K` CMake/source list final sweep.

## P12-K CMake/source list final sweep

패키지 ID: `P12-K`

접수 ID:

- `P12-CMAKE-SOURCE-LIST-01`
- `P12-ROOT-SOURCE-FINAL-01`
- `P12-UI-INFRASTRUCTURE-RESIDUAL-01`

결과: 완료. 단, `src/ui` direct infrastructure include 잔류는 P12-L 최종 검증에서 해결 또는 Phase 12 blocker 판단 대상으로 유지한다.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_k_cmake_source_final_sweep/`

### 소스 변경

- P12-K 범위에서 production source와 `CMakeLists.txt`의 추가 수정은 없었다.
- P12-J까지의 CMake source list가 실제 active source 파일과 대응하는지 최종 확인했다.
- P12-K 계획의 첫 번째 raw CMake scan은 `mesh` token 때문에 target path인 `webassembly/src/mesh/application/*`, `webassembly/src/mesh/domain/*`, `webassembly/src/mesh/infrastructure/*`를 false positive로 match했다.
- 위 false positive를 피하기 위해 old root file과 `atoms/ui`를 정확히 겨냥하는 보정 scan을 계획서에 기록하고, P12-K 완료 기준은 보정 scan no-match로 판정했다.

### 완료 확인

- root active source scan 결과, `src` root의 활성 C/C++ 파일은 host 계약 예외인 `main.cpp`, `bind_function.cpp`만 남았다.
- final path existence scan 결과, `src/atoms/ui`, `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`, `src/utilities/domain`, `src/utilities/infrastructure`, `src/viewer/domain`, `src/ui/common`, `src/icon`, `src/ui/mesh`, `src/atoms/application`은 존재하지 않는다.
- 보정된 old root CMake scan: PASS, match 없음.
- non-target CMake path scan: PASS, match 없음.
- CMake source existence scan: PASS, 모든 non-comment `webassembly/src` source entry가 실제 `src` 파일과 대응한다.
- include path scan: PASS, old root include match 없음.
- dependency scan: PASS, old root dependency match 없음.
- application/domain ImGui boundary scan: PASS, match 없음.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS, `EXIT_CODE=0`.
- vscode WASM build: PASS, `EXIT_CODE=0`.

### 계약 보존

- Browser/vscode build target split은 유지됐다.
- P12-K에서는 host-facing wrapper, embind API, bootstrap, file import/export bridge, `/api/integrate-xsf` 경로를 수정하지 않았다.
- web/vscode 양쪽 WASM build가 통과해 `createViewer(config)`, `callMain`, `_onBrowserResize`, `FS/WORKERFS`, `_malloc/_free`, `HEAPU8`, `window.VtkModule`, `initIdbfs` 계약 보존을 재확인했다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않았다.

### 기대 잔류

- `cmake_old_root_scan_plan_raw.log`에는 target `mesh` 경로에 대한 false positive가 남는다. 완료 판단은 `cmake_old_root_scan_exact.log`의 no-match를 기준으로 한다.
- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui`는 아직 match가 있으며, `ui_infrastructure_residual_scan.log`에 기록했다.
- 잔류 항목은 `src/ui/build`, `src/ui/edit`, `src/ui/viewer`, `src/ui/windows`, `src/ui/app_shell`, `src/ui/data`의 direct infrastructure include다.
- 이 잔류는 CMake/source list 불일치가 아니라 UI 경계 해체 잔류다. P12-L에서 host/build 계약을 유지한 해결 가능 여부를 최종 판단하고, 제거할 수 없으면 Phase 12 blocker로 기록한다.

### 검증

- Git/worktree snapshot: `git_status.log`.
- Root active source scan: `root_active_source_scan.log`.
- Non-target directory scan: `non_target_directory_scan.log`.
- Raw CMake old-root scan: `cmake_old_root_scan_plan_raw.log`.
- 보정 CMake old-root scan: `cmake_old_root_scan_exact.log`.
- Non-target CMake path scan: `cmake_non_target_path_scan.log`.
- CMake source list/source existence scan: `cmake_source_list_scan.log`, `cmake_source_existence.log`.
- Include/dependency scan: `include_path_scan.log`, `dependency_scan.log`.
- UI infrastructure residual scan: `ui_infrastructure_residual_scan.log`.
- Host/Emscripten contract scan: `host_contract_scan.log`, `emscripten_scan.log`.
- Application/domain ImGui scan: `application_domain_imgui_scan.log`.
- Final path existence scan: `final_path_existence_scan.log`.
- `git diff --check`: `git_diff_check.log`.
- web WASM build: PASS, `EXIT_CODE=0`.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS, `EXIT_CODE=0`.
  - 로그: `wasm_build_vscode.log`

### 수동 게이트

P12-K에서는 수동 smoke를 실행하지 않았다. 다음 P12-L 최종 검증에서 Phase 12 전체 수동 게이트 여부를 판단해야 한다.

- web/vscode bootstrap과 file import/export bridge가 각각 정상 동작하는지 확인.
- Build/Edit/Data/Measurement/Utilities 주요 UI가 root 해체 이후에도 정상 진입/조작되는지 확인.
- CHGCAR/XSF data UI, Model Tree visibility/delete, measurement overlay, BZ mode 진입/복귀가 기존 수동 checkpoint와 일치하는지 확인.

### 계획 보정 판단

- 판단: 계획 보정 필요, 보정 완료.
- 남은 작업계획 수정 필요 여부: 있음.
- 보정 내용: P12-K raw CMake scan의 `mesh` false positive를 보정 scan으로 대체하고, `src/ui` direct infrastructure include 잔류를 P12-L 최종 검증의 해결 또는 blocker 판단 대상으로 유지한다.
- 다음 패키지: `P12-L` 최종 검증.

## P12-L 최종 검증

패키지 ID: `P12-L`

접수 ID:

- `P12-FINAL-GATE-01`

결과: Blocker. 자동 scan/build/artifact contract 검증은 수행했지만 Phase 12 최종 구조 조건 중 UI/application boundary 조건이 충족되지 않았다.

Blocker ID:

- `P12-BLOCKER-FINAL-BOUNDARY-001`

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_l_final/`

최종 inventory:

- `docs/refactoring/phase12/inventories/final_source_tree_after_phase12.md`
- `docs/refactoring/phase12/inventories/final_contract_scan_after_phase12.md`

### 소스 변경

- `src/ui/dialogs/about_dialog.cpp`의 Phase 12 상태 표시를 `automatic validation blocked`로 갱신했다.
- About dialog의 갱신일을 `2026-09-15`로 바꿨다.
- About dialog summary를 `Final validation found UI-infrastructure boundary residuals`로 바꿨다.
- P12-L 범위에서 production source 추가 이동/삭제 또는 `CMakeLists.txt` 변경은 수행하지 않았다.

### 완료 확인

- root active source scan: PASS, `src/main.cpp`, `src/bind_function.cpp`만 남았다.
- final path existence scan: PASS, `src/atoms/atoms_template.*`, `src/atoms/ui`, P11/P12 non-target directory가 존재하지 않는다.
- 보정 old-root CMake scan: PASS, match 없음.
- non-target CMake path scan: PASS, match 없음.
- CMake source/header existence scan: PASS.
- application/domain ImGui boundary scan: PASS, match 없음.
- `git diff --check`: PASS, `LASTEXITCODE=0`. Git은 LF-to-CRLF normalization warning만 보고했다.
- web WASM build: PASS, `EXIT_CODE=0`.
- vscode WASM build: PASS, `EXIT_CODE=0`.
- artifact contract scan: web/vscode bootstrap, import/export bridge, `/api/integrate-xsf`, `postMessage`, `parent`는 PASS.
- `opener`는 WASM artifact scan에서는 FAIL이지만, WebAssembly artifact 소유 문자열이 아니라 Next.js shell source owner인 `app/workbench/page.tsx`, `app/api/integrate-xsf/route.ts`에서 PASS로 확인했다.
- About dialog blocker 상태 문자열은 web/vscode artifact에서 확인했다.

### 계약 보존

- Browser/vscode build target split은 유지됐다.
- web artifact에서 `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`를 확인했다.
- vscode artifact에서 `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`를 확인했다.
- import/export artifact에서 `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground`, `exportFile`, `Blob`을 확인했다.
- integrate bridge는 WASM artifact와 Next.js shell source owner를 함께 확인했다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않았다.

### 기대 잔류

- 이번 잔류는 기대 잔류가 아니라 최종 구조 blocker다.
- `src/ui` direct infrastructure include가 남아 있다.
- `src/mesh/application/mesh_manager.cpp`, `src/mesh/application/mesh_manager.h`가 application layer에서 VTK type과 `VtkViewer::Instance()`를 직접 사용한다.
- 넓은 singleton scan에는 target infrastructure adapter와 `src/batchOnly.md`의 비활성 markdown 예시도 match되지만, blocker 판정은 refined scan인 `application_domain_singleton_scan.log`, `application_domain_vtk_emscripten_scan.log`를 기준으로 한다.

모든 잔류 파일 목록:

아래 목록은 `ui_infrastructure_residual_scan.log`, `application_domain_singleton_scan.log`, `application_domain_vtk_emscripten_scan.log`에서 확인된 잔류를 파일 단위로 중복 제거한 전체 목록이다.

- `src/ui/build/bravais_lattice_ui.cpp`
- `src/ui/build/periodic_table_ui.cpp`
- `src/ui/edit/atom_editor_ui.cpp`
- `src/ui/edit/bond_ui.cpp`
- `src/ui/edit/cell_info_ui.cpp`
- `src/ui/data/charge_density_window.cpp`
- `src/ui/data/charge_density_window.h`
- `src/ui/windows/model_tree_window.cpp`
- `src/ui/windows/mesh_group_detail_window.cpp`
- `src/ui/viewer/toolbar.cpp`
- `src/ui/app_shell/app_runtime.cpp`
- `src/mesh/application/mesh_manager.cpp`
- `src/mesh/application/mesh_manager.h`

### 검증

- Git/worktree snapshot: `git_status.log`.
- Root active source scan: `root_active_source_scan.log`.
- Final path existence scan: `final_path_existence_scan.log`.
- Singleton raw scan: `singleton_scan.log`.
- Application/domain singleton refined scan: `application_domain_singleton_scan.log`.
- Application/domain VTK/Emscripten refined scan: `application_domain_vtk_emscripten_scan.log`.
- ImGui boundary scan: `imgui_boundary_scan.log`.
- UI infrastructure residual scan: `ui_infrastructure_residual_scan.log`.
- Emscripten/host/import/export source scan: `emscripten_scan.log`, `host_contract_scan.log`, `import_bridge_scan.log`, `export_bridge_scan.log`.
- CMake scan: `cmake_old_root_non_target_scan_raw.log`, `cmake_old_root_scan_exact.log`, `cmake_non_target_path_scan_exact.log`, `cmake_source_entries_filtered.log`, `cmake_source_existence.log`.
- About dialog status scan: `about_dialog_status_scan.log`.
- `git diff --check`: `git_diff_check.log`.
- web WASM build: PASS, `EXIT_CODE=0`.
  - 로그: `wasm_build_web.log`
- vscode WASM build: PASS, `EXIT_CODE=0`.
  - 로그: `wasm_build_vscode.log`
- artifact contract scan:
  - `artifact_contract_web_scan.log`
  - `artifact_contract_vscode_scan.log`
  - `artifact_contract_import_export_scan.log`
  - `artifact_contract_integrate_scan.log`

### 수동 게이트

P12-L에서는 실제 Browser/VSCode WebView 수동 smoke를 실행하지 않았다. 자동 검증에서 blocker가 확인됐으므로 완료 상태로 승격하지 않는다.

수동 smoke가 재개되면 다음 항목을 확인해야 한다.

- About dialog가 `Phase 12`, `automatic validation blocked` 또는 blocker 해소 후 갱신된 최종 상태를 표시하는지 확인.
- web build에서 `createViewer(config)`, `window.VtkModule`, `initIdbfs`, Large font preset, `Open Structure File` 표시가 유지되는지 확인.
- vscode build에서 `callMain`, `_onBrowserResize`, Small font preset, `Open Structure File` 숨김이 유지되는지 확인.
- Browser/MemFS direct import와 chunk import가 모두 동작하는지 확인.
- XSF, XSF Grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF import routing이 기존과 동등한지 확인.
- export가 VSCode `exportFile` 또는 browser Blob fallback으로 동작하는지 확인.
- `/api/integrate-xsf`와 parent/opener `postMessage` bridge가 동작하는지 확인.
- Mesh tree/model tree, mesh detail, group detail, volume controls가 동작하는지 확인.
- Charge Density, 2D Slice, Magnetization Arrow UI가 동작하는지 확인.
- Build/Edit atom, bond, cell workflow가 renderer와 동기화되는지 확인.
- Measurement picking, overlay, list visibility/delete가 동작하는지 확인.
- BZ mode 진입/복귀 시 Unit Cell visibility가 진입 전 상태로 복원되는지 확인.

### 계획 보정 판단

- 판단: Blocker.
- 남은 작업계획 수정 필요 여부: Blocker.
- Blocker ID: `P12-BLOCKER-FINAL-BOUNDARY-001`.
- 재현 명령:
  - `rg -n "infrastructure/legacy_|/infrastructure/" src/ui`
  - `rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" <application/domain target dirs>`
  - `rg -n "#include <vtk|vtkSmartPointer|vtkActor|vtkTransform|EM_ASM|EM_JS|emscripten" <application/domain target dirs>`
- 깨지는 계약: Phase 12 최종 구조 계약 중 UI concrete infrastructure 직접 include 금지, application/domain VTK 및 legacy singleton 직접 호출 금지.
- 관련 책임: Build/Edit/Data/ModelTree/Toolbar/App shell UI가 Atoms/Mesh/Data infrastructure concrete를 직접 참조하고, Mesh application이 VTK viewer singleton과 VTK dataset type을 직접 소유한다.
- 계획 보정으로 해결할 수 없는 이유: P12-L은 최종 검증 패키지이며 남은 패키지가 없다. 잔류 해소는 단순 path 치환이 아니라 UI-facing application facade, data/mesh/viewer bridge, mesh infrastructure ownership 재분리가 필요한 구조 변경이다. 즉시 변경하면 CHGCAR/XSF grid, atom/bond/cell 편집, Model Tree visibility/delete, BZ/Measurement/Viewer render 경로를 동시에 흔들 위험이 크다.
- Phase 12 안에서 재개하기 위한 최소 해소 조건: 위 대표 잔류 파일에 대해 UI가 application facade 또는 명시 bridge만 호출하도록 API를 정의하고, `mesh_manager`의 VTK actor/dataset/viewer coupling을 mesh infrastructure 또는 viewer gateway 뒤로 이동한 뒤 web/vscode build와 전체 수동 smoke를 다시 수행한다.
- 다음 패키지: 없음. No-handoff 규칙에 따라 Phase 13 인계 없이 Phase 12 blocker로 멈춘다.

## P12-M Mesh application boundary 해체

패키지 ID: `P12-M`

착수 ID: `P12-BLOCKER-FINAL-BOUNDARY-001`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_m_mesh_application_boundary/`

### 소스 변경

- `src/mesh/domain/volume_render_settings.h`를 추가해 volume render mode, color preset alias, quality enum을 VTK-free domain 타입으로 분리했다.
- `src/mesh/infrastructure/mesh_scene_runtime.cpp`, `src/mesh/infrastructure/mesh_scene_runtime.h`를 추가해 `vtkDataSet` 기반 Mesh 생성과 `VtkViewer` scene 등록을 mesh infrastructure 책임으로 이동했다.
- `src/mesh/application/mesh_manager.h`, `src/mesh/application/mesh_manager.cpp`에서 VTK public type 노출, VTK include, `VtkViewer::Instance()` 직접 호출을 제거했다.
- `MeshManager::InsertMesh(...)`를 `MeshManager::RegisterMesh(std::unique_ptr<Mesh>, parentId)` ownership 등록 API로 대체했다.
- 기존 mesh import 호출부는 `mesh::infrastructure::InsertMesh(...)`를 사용하도록 변경했다.
- `src/mesh/infrastructure/mesh.h`는 기존 `Mesh::VolumeRenderMode`, `Mesh::VolumeColorPreset`, `Mesh::VolumeQuality` 호출부 호환성을 유지하도록 domain enum alias를 제공한다.
- `CMakeLists.txt`에 새 domain header와 mesh scene runtime source/header를 추가했다.
- `mesh_manager.h`의 transitive `mesh.h` include 제거로 드러난 concrete Mesh 사용 파일에 명시 include를 추가했다. 이 중 UI direct infrastructure include는 P12-N/P12-P/P12-Q 잔류 대상으로 남긴다.
- `docs/refactoring/phase12/phase12_blocker_removal_code_modification_plan.md`의 P12-N 범위에 `src/ui/windows/mesh_detail_window.cpp`, `src/ui/windows/mesh_detail_window.h`를 추가했다.

### 완료 확인

- `src/mesh/application`, `src/mesh/domain` VTK/viewer scan: no match.
- `src/mesh/application`, `src/mesh/domain` legacy singleton scan: no match.
- 전체 application/domain VTK/Emscripten scan: no match.
- 전체 application/domain singleton refined scan: no match.
- CMake source list/source existence scan: PASS.
- `git diff --check`: PASS, `EXIT_CODE=0`. LF-to-CRLF warning만 보고되었다.
- web WASM build: PASS, `EXIT_CODE=0`.
- vscode WASM build: PASS, `EXIT_CODE=0`.
- artifact/source host contract summary: PASS, `EXIT_CODE=0`.

### 계약 보존

- Browser/vscode build target split을 유지했다.
- `createViewer`, `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs` 계약 marker를 artifact 또는 source owner에서 확인했다.
- embind file import/export bridge와 `/api/integrate-xsf` bridge source owner를 유지했다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않았다.

### 기대 잔류

- `src/mesh/application/mesh_manager.cpp`, `src/mesh/application/mesh_manager.h`는 P12-L blocker 잔류 목록에서 제거된다.
- `src/ui` direct infrastructure include는 다음 패키지 대상으로 남는다.
- 현재 UI residual 목록:
  - `src/ui/build/bravais_lattice_ui.cpp`
  - `src/ui/build/periodic_table_ui.cpp`
  - `src/ui/edit/atom_editor_ui.cpp`
  - `src/ui/edit/bond_ui.cpp`
  - `src/ui/edit/cell_info_ui.cpp`
  - `src/ui/data/charge_density_window.cpp`
  - `src/ui/data/charge_density_window.h`
  - `src/ui/windows/model_tree_window.cpp`
  - `src/ui/windows/mesh_detail_window.cpp`
  - `src/ui/windows/mesh_group_detail_window.cpp`
  - `src/ui/viewer/toolbar.cpp`
  - `src/ui/app_shell/app_runtime.cpp`

### 검증

- Git/worktree snapshot: `git_status.log`.
- CMake scan: `cmake_source_list_scan.log`, `cmake_source_existence.log`, `cmake_old_root_non_target_scan.log`.
- Include/dependency scan: `include_path_scan.log`, `mesh_insert_dependency_scan.log`, `mesh_application_header_contract_scan.log`.
- Boundary scan: `mesh_application_vtk_scan.log`, `mesh_application_singleton_scan.log`, `application_domain_vtk_emscripten_scan.log`, `application_domain_singleton_scan.log`, `application_domain_imgui_scan.log`, `ui_infrastructure_residual_scan.log`.
- Host/artifact contract scan: `host_contract_source_scan.log`, `artifact_contract_web_scan.log`, `artifact_contract_vscode_scan.log`, `artifact_contract_import_export_scan.log`, `artifact_contract_integrate_scan.log`, `artifact_contract_summary.log`.
- `git diff --check`: `git_diff_check.log`.
- web WASM build: `wasm_build_web.log`.
- vscode WASM build: `wasm_build_vscode.log`.

### 수동 게이트

- P12-M 단독 수동 게이트는 수행하지 않았다.
- 수동 기능검증은 남은 boundary package와 P12-R 최종 blocker close 이후 수행한다.

### 계획 보정 판단

- 판단: 계획 보정 필요.
- 남은 작업계획 수정 필요 여부: 있음.
- 보정 내용: `mesh_manager.h`가 더 이상 `mesh.h`를 transitive include하지 않으면서 `src/ui/windows/mesh_detail_window.cpp`의 concrete Mesh 의존이 명시 잔류로 드러났다. 다음 패키지 착수 전 계획서의 P12-N 범위에 MeshDetail UI boundary 해체를 추가했다.
- 다음 패키지: `P12-N: ModelTree/Mesh UI boundary 해체`.

## P12-N ModelTree/Mesh UI boundary 해체

패키지 ID: `P12-N`

착수 ID: `P12-BLOCKER-FINAL-BOUNDARY-001`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_n_model_tree_mesh_ui_boundary/`

### 소스 변경

- `src/mesh/application/mesh_ui_actions.h`, `src/mesh/infrastructure/mesh_ui_actions.cpp`를 추가해 ModelTree, MeshDetail, MeshGroupDetail에서 필요한 mesh tree snapshot, mesh detail snapshot, shared volume setting snapshot, mesh/group 표시 action을 application facade로 제공했다.
- `MeshTreeNodeSnapshot`, `MeshUiSnapshot`, `MeshVolumeDisplaySettingsSnapshot`, `MeshGroupSnapshot` DTO를 추가해 UI window가 concrete `Mesh`, `MeshGroup`, `TreeNode`, legacy volume gateway를 직접 참조하지 않도록 했다.
- `src/atoms/application/model_tree_structure_actions.h`, `src/atoms/infrastructure/model_tree_structure_actions.cpp`를 추가해 structure/atom/bond/unit cell visibility와 delete 동작을 ModelTree용 application facade 뒤로 이동했다.
- `src/ui/windows/model_tree_window.cpp`, `src/ui/windows/model_tree_window.h`에서 atoms/mesh infrastructure 직접 include를 제거하고 `ModelTreeStructureActions`, `MeshUiActions`, `MeshTreeNodeSnapshot` 기반 렌더링으로 변경했다.
- XSF/CHGCAR structure 아래 grid mesh는 Mesh tree snapshot에서 `hiddenInMeshTree`로 표시해 일반 Mesh Tree에서는 숨기고, Crystal Structure의 Grid data section에서는 기존처럼 `GetChildGridNodes()` 기반으로 surface/volume row를 표시하도록 유지했다.
- `src/ui/windows/mesh_detail_window.cpp`, `src/ui/windows/mesh_detail_window.h`에서 concrete `Mesh`, `MeshManager`, VTK actor 의존을 제거하고 mesh facade snapshot/action으로 edge/face/volume control을 갱신했다.
- `src/ui/windows/mesh_group_detail_window.cpp`, `src/ui/windows/mesh_group_detail_window.h`에서 concrete `Mesh`, `MeshGroup` 의존을 제거하고 `MeshGroupSnapshot`과 group action facade로 대체했다.
- `CMakeLists.txt`에 새 application header와 infrastructure implementation source를 추가했다.

### 완료 확인

- P12-N 완료 scan `rg -n "infrastructure/legacy_|/infrastructure/" src/ui/windows`: no match.
- P12-N 대상 include path scan: no match.
- ModelTree/MeshDetail/MeshGroupDetail dependency scan은 application facade/DTO 참조만 남고 concrete atoms/mesh infrastructure 참조가 제거되었다.
- CMake source list/source existence scan: PASS, missing 0.
- `src/mesh/application`, `src/mesh/domain`, `src/atoms/application`, `src/atoms/domain` VTK/Emscripten scan: no match.
- `src/mesh/application`, `src/mesh/domain`, `src/atoms/application`, `src/atoms/domain` legacy singleton scan: no match.
- `git diff --check`: PASS, `EXIT_CODE=0`. LF-to-CRLF warning만 보고되었다.
- web WASM build: PASS, `EXIT_CODE=0`.
- vscode WASM build: PASS, `EXIT_CODE=0`.
- source/artifact host contract scan을 기록했다.

### 계약 보존

- Browser/vscode build target split을 유지했다.
- `createViewer`, `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs` 계약 marker를 source 또는 build artifact에서 확인했다.
- embind file import/export bridge와 `/api/integrate-xsf` bridge source owner를 유지했다.
- XSF/CHGCAR child grid visibility propagation은 ModelTree에서 `MeshUiActions::GetChildGridNodes()`와 기존 `DataActions` visibility key를 계속 사용하도록 유지했다.
- MeshDetail volume control은 shared volume setting과 단일 grid mesh direct control 경로를 모두 `MeshUiActions`로 위임해 기존 적용 범위를 유지했다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않았다.

### 기대 잔류

- `src/ui/windows/model_tree_window.cpp`, `src/ui/windows/mesh_detail_window.cpp`, `src/ui/windows/mesh_group_detail_window.cpp`는 UI direct infrastructure 잔류 목록에서 제거된다.
- 현재 `src/ui` direct infrastructure residual 목록:
  - `src/ui/build/bravais_lattice_ui.cpp`
  - `src/ui/build/periodic_table_ui.cpp`
  - `src/ui/edit/atom_editor_ui.cpp`
  - `src/ui/edit/bond_ui.cpp`
  - `src/ui/edit/cell_info_ui.cpp`
  - `src/ui/data/charge_density_window.cpp`
  - `src/ui/data/charge_density_window.h`
  - `src/ui/viewer/toolbar.cpp`
  - `src/ui/app_shell/app_runtime.cpp`

### 검증

- Git/worktree snapshot: `git_status.log`.
- CMake scan: `cmake_source_list_scan.log`, `cmake_source_existence.log`.
- Include/dependency scan: `include_path_scan.log`, `dependency_scan.log`, `p12_n_facade_ownership_scan.log`.
- Boundary scan: `ui_windows_infrastructure_completion_scan.log`, `ui_infrastructure_residual_scan.log`, `application_domain_vtk_emscripten_scan.log`, `application_domain_singleton_scan.log`.
- Host/artifact contract scan: `host_contract_source_scan.log`, `artifact_contract_web_scan.log`, `artifact_contract_vscode_scan.log`.
- `git diff --check`: `git_diff_check.log`.
- web WASM build: `wasm_build_web.log`.
- vscode WASM build: `wasm_build_vscode.log`.

### 수동 게이트

- P12-N 단독 수동 게이트는 수행하지 않았다.
- 수동 기능검증은 남은 boundary package와 P12-R 최종 blocker close 이후 수행한다.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 보정 사유: P12-N 범위 안에서 ModelTree/MeshDetail/MeshGroupDetail UI boundary가 닫혔고, 남은 residual은 기존 계획의 P12-O/P12-P/P12-Q 범위와 일치한다.
- 다음 패키지: `P12-O: Build/Edit/Toolbar atoms UI boundary 해체`.

## P12-O Build/Edit/Toolbar atoms UI boundary 해체

패키지 ID: `P12-O`

착수 ID: `P12-BLOCKER-FINAL-BOUNDARY-001`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_o_build_edit_toolbar_boundary/`

### 소스 변경

- `src/build/application/build_atoms_view_model.h`, `src/atoms/infrastructure/build_atoms_view_model.cpp`를 추가해 Bravais lattice overlap 검사와 fractional-to-cartesian 변환을 build UI 밖 application facade 뒤로 이동했다.
- `src/edit/application/atom_edit_view_model.h`, `src/atoms/infrastructure/atom_edit_view_model.cpp`를 추가해 Atom Editor가 atom/bond/surrounding 상태를 직접 참조하지 않고 snapshot/action 기반으로 렌더링 및 편집하도록 변경했다.
- `src/edit/application/bond_edit_view_model.h`, `src/atoms/infrastructure/bond_edit_view_model.cpp`를 추가해 Bond UI의 bond 생성, 삭제, style, 거리/tolerance, performance 통계를 facade로 위임했다.
- `src/edit/application/cell_edit_view_model.h`, `src/atoms/infrastructure/cell_edit_view_model.cpp`를 추가해 Cell Info UI의 cell matrix 조회/수정/적용 경로를 facade로 분리했다.
- `src/ui/build/bravais_lattice_ui.cpp`, `src/ui/build/periodic_table_ui.cpp`에서 atoms infrastructure 직접 include와 `cellInfo` 직접 접근을 제거하고 `BuildAtomsViewModel`을 사용하도록 변경했다.
- `src/ui/edit/atom_editor_ui.cpp`, `src/ui/edit/bond_ui.cpp`, `src/ui/edit/cell_info_ui.cpp`에서 atoms infrastructure 직접 include와 전역 atom/bond/cell 상태 직접 접근을 제거했다.
- `src/ui/viewer/toolbar.cpp`에서 `cell_manager`, `mesh_manager` 직접 include를 제거하고 `ViewerActions::HasUnitCell()`, `ViewerActions::SetAllMeshDisplayMode(...)`로 위임했다.
- `src/viewer/application/viewer_actions.h`, `src/viewer/application/viewer_actions.cpp`에 toolbar용 unit cell 조회와 mesh display mode action을 추가했다.
- `CMakeLists.txt`에 새 build/edit application header와 atoms infrastructure implementation source를 추가했다.

### 완료 확인

- P12-O 완료 scan `rg -n "infrastructure/legacy_|/infrastructure/" src/ui/build src/ui/edit src/ui/viewer`: no match.
- P12-O 직접 상태 scan `rg -n "cellInfo|cell_manager|MeshManager|atoms::domain::hasUnitCell|createdAtoms|createdBonds|surroundingAtoms|surroundingBonds|atomGroups|bondGroups|AtomsSceneRuntime::createAllBonds|clearAllBonds" src/ui/build src/ui/edit src/ui/viewer`: no match.
- CMake source list와 새 파일 존재 scan: PASS.
- `git diff --check`: PASS, `EXIT_CODE=0`. LF-to-CRLF warning만 보고되었다.
- web WASM build: PASS, `EXIT_CODE=0`.
- vscode WASM build: PASS, `EXIT_CODE=0`.
- source/artifact host contract scan을 기록했다.

### 계약 보존

- Browser/vscode build target split을 유지했다.
- `createViewer`, `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs` 계약 marker를 source 또는 build artifact에서 확인했다.
- embind file import/export bridge와 `/api/integrate-xsf` bridge source owner를 유지했다.
- Build/Edit atom, bond, cell workflow는 application facade 호출로 바뀌었지만 기존 renderer update, batch guard, surrounding atom/bond 재생성 흐름을 유지했다.
- Toolbar의 Unit Cell, Surface, Wireframe action은 `ViewerActions`를 통해 기존 `cell_manager`/`mesh_manager` 동작으로 위임되어 표시 계약을 유지한다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않았다.

### 기대 잔류

- `src/ui/build/bravais_lattice_ui.cpp`, `src/ui/build/periodic_table_ui.cpp`, `src/ui/edit/atom_editor_ui.cpp`, `src/ui/edit/bond_ui.cpp`, `src/ui/edit/cell_info_ui.cpp`, `src/ui/viewer/toolbar.cpp`는 UI direct infrastructure 잔류 목록에서 제거된다.
- 현재 `src/ui` direct infrastructure residual 목록:
  - `src/ui/data/charge_density_window.cpp`
  - `src/ui/data/charge_density_window.h`
  - `src/ui/app_shell/app_runtime.cpp`

### 검증

- Git/worktree snapshot: `git_status_initial.log`, `git_status_after_scan.log`, `git_status_after_build.log`, `git_status_final.log`.
- CMake scan: `cmake_source_list.log`, `new_file_existence_scan.log`.
- Include/dependency scan: `ui_infrastructure_include_scan.log`, `ui_direct_state_scan.log`, `final_ui_infrastructure_include_scan.log`, `final_ui_direct_state_scan.log`, `final_ui_residual_scan.log`, `application_infra_boundary_scan.log`.
- Host/artifact contract scan: `host_contract_source_scan.log`, `build_target_contract_scan.log`, `web_artifact_contract_scan.log`, `vscode_artifact_contract_scan.log`.
- `git diff --check`: `git_diff_check.log`, `git_diff_check_final.log`.
- web WASM build: `build_web.log`.
- vscode WASM build: `build_vscode.log`.
- build artifact size snapshot: `build_artifacts.log`.

### 수동 게이트

- P12-O 단독 수동 게이트는 수행하지 않았다.
- 수동 기능검증은 남은 boundary package와 P12-R 최종 blocker close 이후 수행한다.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 보정 사유: P12-O 범위 안에서 Build/Edit/Toolbar UI boundary가 닫혔고, 남은 residual은 기존 계획의 P12-P/P12-Q 범위와 일치한다.
- 다음 패키지: `P12-P: Charge Density/Data UI boundary 해체`.

## P12-P Charge Density/Data UI boundary 해체

패키지 ID: `P12-P`

착수 ID: `P12-BLOCKER-FINAL-BOUNDARY-001`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_p_charge_density_data_ui_boundary/`

### 소스 변경

- `src/data/application/charge_density_window_controller.h`를 추가해 Charge Density UI가 사용하는 renderer session, magnetization arrow session, grid data DTO, grid mesh DTO, atom sample DTO를 application boundary로 선언했다.
- `src/data/infrastructure/charge_density_window_controller.cpp`를 추가해 CHGCAR parsing, `ChargeDensityRenderer` adapter, `MagnetizationArrowRenderer` adapter, PNG export bridge, mesh tree/volume visibility, atom sample snapshot 조회를 infrastructure 구현으로 이동했다.
- `src/ui/data/charge_density_window.h`에서 `chgcar_parser.h`, `magnetization_arrow_renderer.h` 직접 include와 infrastructure parser/renderer public type 노출을 제거했다.
- `src/ui/data/charge_density_window.cpp`에서 `AtomsSceneRuntime`, `MeshManager`, `Mesh`, `TreeNode`, `ChgcarParser::ParseResult`, `ChargeDensityRenderer`, `MagnetizationArrowRenderer`, PNG export bridge 직접 참조를 제거하고 `ChargeDensityWindowController` facade 호출로 대체했다.
- CHGCAR file load와 XSF/DATAGRID grid entry load는 `ChargeDensityGridData` DTO를 통해 renderer session에 적재하도록 변경했다.
- slice PNG export는 UI에서 platform bridge를 직접 호출하지 않고 `ChargeDensityWindowController::DownloadSlicePng(...)`로 위임했다.
- magnetization arrow sample 생성은 controller가 제공하는 atom snapshot DTO를 사용하도록 변경해 UI가 atoms 전역 container를 직접 순회하지 않도록 했다.
- grid mesh visibility와 volume colormap preset 조회는 controller 경유로 변경해 UI가 mesh infrastructure concrete를 직접 조회하지 않도록 했다.
- `CMakeLists.txt`에 새 application header와 infrastructure implementation source를 추가했다.

### 완료 확인

- P12-P 완료 scan `rg -n "infrastructure/legacy_|/infrastructure/" src/ui/data`: no match.
- P12-P Emscripten source scan `rg -n "EM_ASM|EM_JS|emscripten|HEAPU8" src/ui/data`: no match.
- UI data direct dependency scan: no match.
- CMake source list/source existence scan: PASS.
- `git diff --check`: PASS, `EXIT_CODE=0`. LF-to-CRLF warning만 보고되었다.
- web WASM build: PASS, `EXIT_CODE=0`.
- vscode WASM build: PASS, `EXIT_CODE=0`.
- source/artifact host contract scan을 기록했다.

### 계약 보존

- Browser/vscode build target split을 유지했다.
- `createViewer`, `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs` 계약 marker를 source 또는 build artifact에서 확인했다.
- embind file import/export bridge와 `/api/integrate-xsf` bridge source owner를 유지했다.
- CHGCAR file load, XSF/DATAGRID grid entry load, isosurface, multi-isosurface, 2D Slice preview/PNG export, Magnetization Arrow sample/render 경로는 기존 UI state를 유지하면서 facade 뒤로 이동했다.
- mesh volume visibility와 slice color preset 동기화는 controller가 기존 mesh application/infrastructure 경로를 호출하도록 유지했다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않았다.

### 기대 잔류

- `src/ui/data/charge_density_window.cpp`, `src/ui/data/charge_density_window.h`는 UI direct infrastructure 잔류 목록에서 제거된다.
- 현재 `src/ui` direct infrastructure residual 목록:
  - `src/ui/app_shell/app_runtime.cpp`

### 검증

- Git/worktree snapshot: `git_status_initial.log`, `git_status_final.log`.
- CMake scan: `cmake_source_list.log`, `source_existence.log`.
- Boundary scan: `ui_data_infrastructure_scan.log`, `ui_data_emscripten_scan.log`, `ui_data_dependency_scan.log`, `final_ui_data_infrastructure_scan.log`, `final_ui_data_emscripten_scan.log`, `final_ui_data_direct_dependency_scan.log`, `final_ui_residual_scan.log`.
- Host/artifact contract scan: `host_contract_source_scan.log`, `build_target_contract_scan.log`, `web_artifact_contract_scan.log`, `vscode_artifact_contract_scan.log`, `import_export_integrate_contract_scan.log`.
- `git diff --check`: `git_diff_check_prebuild.log`, `git_diff_check_final.log`.
- web WASM build: `build_web.log`.
- vscode WASM build: `build_vscode.log`.
- build artifact size snapshot: `build_artifacts.log`.

### 수동 게이트

- P12-P 단독 수동 게이트는 수행하지 않았다.
- 수동 기능검증은 남은 boundary package와 P12-R 최종 blocker close 이후 수행한다.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 보정 사유: P12-P 범위 안에서 Charge Density/Data UI boundary가 닫혔고, 남은 residual은 기존 계획의 P12-Q 범위와 일치한다.
- 다음 패키지: `P12-Q: App shell composition boundary 해체`.

## P12-Q App shell composition boundary 해체

패키지 ID: `P12-Q`

착수 ID: `P12-BLOCKER-FINAL-BOUNDARY-001`

결과: 완료.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_q_app_shell_composition_boundary/`

### 소스 변경

- `src/atoms/application/atom_scene_actions.h`, `src/atoms/infrastructure/atom_scene_actions.cpp`를 추가해 App shell과 Viewer-facing action이 atom scene runtime concrete를 직접 보지 않도록 application facade를 마련했다.
- `src/ui/app_shell/app_runtime.cpp`에서 `atoms/infrastructure/atoms_scene_runtime.h`, `mesh/application/mesh_manager.h`, `mesh/infrastructure/mesh.h` 직접 include와 직접 runtime 조회를 제거했다.
- App shell의 atom scene 초기화, node tooltip 설정, layout reset 요청은 `AtomSceneActions`를 통해 호출하도록 변경했다.
- Mesh group detail 렌더링 진입은 UI window 내부의 기존 guard에 맡기고, App shell에서 `MeshManager::Instance().GetMeshById(...)`로 concrete mesh를 선조회하던 경로를 제거했다.
- `src/ui/app_shell/app_runtime.h`의 App 설명과 legacy wrapper 이름을 concrete runtime-neutral 표현으로 정리했다.
- `src/viewer/application/viewer_actions.cpp`에서 atoms/mesh infrastructure 직접 include를 제거하고 boundary atoms, unit cell, mesh display mode 조작을 `AtomSceneActions`, `MeshUiActions` facade로 위임했다.
- `src/mesh/application/mesh_ui_actions.h`, `src/mesh/infrastructure/mesh_ui_actions.cpp`에 toolbar용 `SetAllDisplayMode(...)` action을 추가했다.
- `src/ui/dialogs/about_dialog.cpp`의 진행상황을 `Completed through P12-Q`, 다음 단계 `P12-R final blocker close validation`으로 갱신했다.
- `CMakeLists.txt`에 새 atom scene application header와 infrastructure implementation source를 추가했다.

### 완료 확인

- P12-Q 완료 scan `rg -n "infrastructure/legacy_|/infrastructure/" src/ui/app_shell`: no match.
- 전체 UI residual scan `rg -n "infrastructure/legacy_|/infrastructure/" src/ui`: no match.
- App shell dependency scan `rg -n "AtomsSceneRuntime|MeshManager|GetMeshById|atoms/infrastructure|mesh/infrastructure" src/ui/app_shell`: no match.
- legacy App shell API name scan `rg -n "ShowAtomsSceneRuntimeWindow" src`: no match.
- 전체 application/domain singleton refined scan: no match.
- 전체 application/domain VTK/Emscripten refined scan: no match.
- CMake source list와 source existence scan: PASS.
- `git diff --check`: PASS, `EXIT_CODE=0`. LF-to-CRLF warning만 보고되었다.
- web WASM build: PASS, `EXIT_CODE=0`.
- vscode WASM build: PASS, `EXIT_CODE=0`.
- source/artifact host contract scan을 기록했다.

### 계약 보존

- Browser/vscode build target split을 유지했다. web build는 `WB_USE_PTHREADS=ON`, vscode build는 `WB_USE_PTHREADS=OFF`로 확인했다.
- `createViewer`, `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs` 계약 marker를 source 또는 build artifact에서 확인했다.
- embind file import/export bridge와 `/api/integrate-xsf` bridge source owner 및 artifact marker를 유지했다.
- App frame loop, menu/window orchestration, focus/layout reset 흐름은 유지하면서 concrete atom scene runtime 접근만 application facade 뒤로 이동했다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않았다.

### 기대 잔류

- `src/ui/app_shell/app_runtime.cpp`는 UI direct infrastructure 잔류 목록에서 제거된다.
- 현재 `src/ui` direct infrastructure residual 목록: 없음.
- `P12-BLOCKER-FINAL-BOUNDARY-001`의 코드 수정 범위 잔류는 P12-Q 기준으로 제거되었으며, 최종 blocker close 판정은 P12-R 자동 검증에서 수행한다.

### 검증

- Git/worktree snapshot: `git_status_after_about_update.log`, `git_status_prebuild.log`.
- CMake scan: `cmake_source_list_scan.log`, `source_existence_scan.log`.
- Boundary scan: `ui_app_shell_infrastructure_scan.log`, `ui_app_shell_dependency_scan.log`, `legacy_app_shell_api_name_scan.log`, `final_ui_residual_scan.log`, `application_domain_singleton_scan.log`, `application_domain_vtk_emscripten_scan.log`.
- Host/artifact contract scan: `host_contract_source_scan.log`, `artifact_contract_scan_web.log`, `artifact_contract_scan_vscode.log`.
- `git diff --check`: `git_diff_check_prebuild.log`, `git_diff_check.log`.
- web WASM build: `build_web.log`.
- vscode WASM build: `build_vscode.log`.
- build artifact size snapshot: `build_artifacts.log`.

### 수동 게이트

- P12-Q 단독 수동 게이트는 수행하지 않았다.
- 수동 기능검증은 P12-R 최종 blocker close 자동 검증 이후 수행한다.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 보정 사유: P12-Q 범위 안에서 App shell composition boundary가 닫혔고, 최종 `src/ui` direct infrastructure residual scan이 no match 상태로 전환되었다.
- 다음 패키지: `P12-R: 최종 blocker close 검증`.

## P12-R 최종 blocker close 검증

패키지 ID: `P12-R`

착수 ID: `P12-BLOCKER-FINAL-BOUNDARY-001`

결과: 완료. `P12-BLOCKER-FINAL-BOUNDARY-001`은 scan/build/artifact 계약 기준 resolved이며, 수동 smoke에서 특이사항 없음이 확인되어 Phase 12 completed 상태로 전환한다.

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/`

### 소스 변경

- P12-Q에서 추가된 atoms-facing action header를 최종 구조 기준에 맞게 `src/atoms/application/atom_scene_actions.h`에서 `src/common/atom_scene_actions.h`로 이동했다.
- 기존 `src/atoms/application/model_tree_structure_actions.h`도 `src/common/model_tree_structure_actions.h`로 이동하고, `src/atoms/application` 디렉터리를 제거했다.
- 관련 include를 다음 파일에서 새 `src/common` 경로로 갱신했다.
  - `src/atoms/infrastructure/atom_scene_actions.cpp`
  - `src/atoms/infrastructure/model_tree_structure_actions.cpp`
  - `src/ui/app_shell/app_runtime.cpp`
  - `src/ui/windows/model_tree_window.cpp`
  - `src/viewer/application/viewer_actions.cpp`
- `CMakeLists.txt`에서 제거된 `atoms/application` header entry를 삭제하고, 새 `common` header entry를 추가했다.
- `src/platform/vscode_webview_bridge.cpp`의 VSCode resize window marker를 host 계약 문서의 이름과 맞게 `g_window`로 정리했다.
- `app/workbench/page.tsx`에 initialized module을 `window.VtkModule`로 노출하는 host 계약 주석을 명시했다.
- `src/ui/dialogs/about_dialog.cpp`는 수동 smoke 통과 후 상태를 `completed`, 진행상황을 `Phase 12 completed`로 표시하도록 갱신했다.

### 완료 확인

- Root 활성 source scan: PASS. `src/main.cpp`, `src/bind_function.cpp`만 host contract 예외로 남는다.
- Final path existence scan: PASS. `src/atoms/application`, `src/atoms/ui`, old root/non-target path는 존재하지 않는다.
- CMake source list/source existence scan: PASS.
- UI infrastructure residual scan `rg -n "infrastructure/legacy_|/infrastructure/" src/ui`: no match.
- application/domain singleton refined scan `FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance`: no match.
- application/domain VTK/Emscripten refined scan `#include <vtk|vtkSmartPointer|vtkActor|vtkTransform|EM_ASM|EM_JS|emscripten`: no match.
- application/domain ImGui refined scan `#include <imgui|ImGui::|DockBuilder|ImGuiID|ImGuiDock`: no match.
- `src/atoms/application` path scan: no match.
- web WASM build: PASS, `EXIT_CODE=0`.
- vscode WASM build: PASS, `EXIT_CODE=0`.
- artifact contract scan: PASS.
- `git diff --check`: PASS, `EXIT_CODE=0`. LF-to-CRLF warning만 보고되었다.

### 계약 보존

- Browser/vscode build target split은 유지됐다. web build는 `WB_USE_PTHREADS=ON`, vscode build는 `WB_USE_PTHREADS=OFF`로 확인했다.
- web artifact에서 `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`, About dialog P12-R 상태 문자열, `Open Structure File`을 확인했다.
- vscode artifact에서 `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, About dialog P12-R 상태 문자열을 확인했다.
- `DefaultFontSizePresetValue`, `ShouldShowBrowserStructureImport`, `/api/integrate-xsf`, `postMessage`, `parent`, `opener`는 source owner 또는 artifact scan에서 PASS로 확인했다.
- embind file import/export bridge marker는 source/artifact scan에서 유지됨을 확인했다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot은 수정하지 않았다.

### 기대 잔류

- 코드/소스 경계 기준 잔류 없음.
- 수동 smoke에서 특이사항 없음이 확인되어 `manual test pending` 잔류는 제거했다.

### 검증

- Git/worktree snapshot: `git_status_initial.log`, `git_status_prebuild.log`, `git_status_final.log`.
- Root/final path scan: `root_active_source_scan.log`, `final_path_existence_scan.log`, `atoms_application_path_scan.log`.
- CMake scan: `cmake_old_root_non_target_scan.log`, `cmake_source_list_scan.log`, `cmake_source_existence.log`.
- Boundary scan: `ui_infrastructure_residual_scan.log`, `application_domain_singleton_scan.log`, `application_domain_vtk_emscripten_scan.log`, `application_domain_imgui_scan.log`.
- Host/source scan: `host_contract_source_scan.log`, `host_contract_marker_source_scan.log`, `about_dialog_status_scan.log`.
- Artifact contract scan: `artifact_contract_web_scan.log`, `artifact_contract_vscode_scan.log`, `artifact_contract_import_export_scan.log`, `artifact_contract_integrate_scan.log`.
- web WASM build: `build_web.log`.
- vscode WASM build: `build_vscode.log`.
- build artifact size snapshot: `build_artifacts.log`.
- `git diff --check`: `git_diff_check.log`.
- 수동 smoke 통과 후 completed 상태 재검증: `build_web_completed.log`, `build_vscode_completed.log`, `artifact_contract_web_scan_completed.log`, `artifact_contract_vscode_scan_completed.log`, `artifact_contract_import_export_scan_completed.log`, `artifact_contract_integrate_scan_completed.log`, `host_contract_source_scan_completed.log`, `about_dialog_status_scan_completed.log`, `build_artifacts_completed.log`, `git_diff_check_completed.log`.

### 수동 게이트

- 수동 smoke 수행 결과: 특이사항 없음.
- 확인 항목:
  - About dialog가 `manual test pending`과 `P12-R automated validation passed`를 표시한다.
  - web build에서 `createViewer(config)`, `window.VtkModule`, `initIdbfs`, Large font preset, `Open Structure File` 표시가 유지된다.
  - vscode build에서 `callMain`, `_onBrowserResize`, Small font preset, `Open Structure File` 숨김이 유지된다.
  - Browser/MemFS direct import와 chunk import가 모두 동작한다.
  - XSF, XSF Grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF import routing이 기존과 동등하다.
  - export가 VSCode `exportFile` message 또는 browser `Blob` fallback으로 동작한다.
  - Build/Edit/Data/Viewer/Measurement/BZ/ModelTree/Mesh/Created Atoms 주요 조작이 특이사항 없이 동작한다.
- 수동 smoke 통과에 따라 About dialog와 결과서를 `completed` 상태로 갱신했다.

### 계획 보정 판단

- 판단: 계획 유지.
- 남은 작업계획 수정 필요 여부: 없음.
- 보정 사유: P12-R 자동 scan/build/artifact 계약 검증과 수동 smoke에서 blocker 잔류가 확인되지 않았다.
- 다음 단계: 없음. Phase 12 completed.
