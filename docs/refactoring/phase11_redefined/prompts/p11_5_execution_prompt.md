# Phase 11 Redefined Stage 2 Execution Prompt - P11-5

현재 작업공간은 `C:\Users\user\Downloads\CrystalViewer-master`이다.

Phase 11 2단계, 즉 P11-5만 수행한다. P11-5 완료 후 자동 검증을 수행하고 수동 테스트 체크리스트를 제시한 뒤 멈춘다. 사용자가 수동 테스트 완료를 확인하기 전에는 P11-6으로 진행하지 않는다.

반드시 먼저 다음 문서를 읽고, 그 문서의 계약과 보정된 P11-5 작업 기준을 따른다.

- `docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md`
- `docs/refactoring/phase11_redefined/results/stage1_p11_0_to_p11_4_result.md`

중요 전제:

- 이전 Phase 11 수행분은 복원되어 실제 진행되지 않은 것으로 본다.
- 현재 유효 기준선은 Phase 10-1 완료 상태에 P11-0~P11-4 Stage 1 변경이 적용된 dirty worktree 상태이다.
- 기존 `docs/refactoring/phase11_detailed_work_plan.md`, `docs/refactoring/phase11_detailed_work_result.md`는 historical reference로만 취급한다.
- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen`은 reference snapshot이므로 삭제하거나 이동하지 않는다.
- 사용자 변경으로 보이는 dirty worktree 변경은 되돌리지 않는다.
- 수동 코드 수정은 `apply_patch`를 사용한다.
- 실제 소스 수정 전에는 관련 파일을 읽고 현재 의존관계를 확인한다.

Build Target 및 Host 계약은 절대 깨면 안 된다. 특히 다음 계약을 유지한다.

- web/vscode build 차이
- `createViewer(config)`
- `callMain`
- `_onBrowserResize`
- `FS`/`WORKERFS`
- `_malloc`/`_free`
- `HEAPU8`
- `window.VtkModule`
- `initIdbfs`
- embind public API 이름
- File import/export bridge
- `/api/integrate-xsf`

P11-5 보정된 실행 기준:

- `src/build/infrastructure/legacy_atoms_template_build_gateway.*`는 `AtomsTemplate` concrete adapter 성격이므로 `src/atoms/infrastructure`로 이동한다.
- `src/edit/infrastructure/legacy_atoms_template_edit_gateway.*`는 `AtomsTemplate` concrete adapter 성격이므로 `src/atoms/infrastructure`로 이동한다.
- Build/Edit application 계층은 Data/Utilities의 `Default*Gateway()` 패턴을 따른다.
- `BuildActions`와 `EditActions`는 `../infrastructure/legacy_*`를 직접 include하지 않고 `DefaultBuildAtomsGateway()`, `DefaultEditAtomsGateway()` 같은 application-level factory 함수만 사용한다.
- concrete legacy adapter 생성은 infrastructure 구현 파일에 숨긴다.
- gateway namespace를 이동하는 경우 `src/atoms/atoms_template.h`의 forward declaration과 friend 선언을 함께 갱신한다. friend 접근이 필요한 private legacy API를 public으로 넓히지 않는다.
- `src/windows/infrastructure/legacy_app_window_controller.*`는 현재 실제 생성/호출 경로가 없으면 삭제한다.
- `src/windows/application/window_controller.h`, `src/windows/application/progress_reporter.h`는 legacy controller 삭제 후 미사용이면 함께 삭제한다. 유지가 필요하면 명확한 Phase 12 인계 항목으로 결과 문서에 기록한다.
- `CMakeLists.txt` source list를 실제 이동/삭제 상태와 일치시킨다.
- About 창의 Phase 정보는 P11-5 진행 상태와 수동 검증 대기 상태를 반영하도록 갱신한다.

필수 사전 확인:

```powershell
rg -n "build/infrastructure|edit/infrastructure|windows/infrastructure|legacy_atoms_template_build_gateway|legacy_atoms_template_edit_gateway|legacy_app_window_controller|window_controller.h|progress_reporter.h" src CMakeLists.txt
rg -n "infrastructure/legacy_|/infrastructure/" src/ui src/build/application src/edit/application src/windows/application
rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src/build src/edit src/windows
rg -n "#include <imgui|ImGui::|DockBuilder|ImGuiID|ImGuiDock" src/build/application src/build/domain src/edit/application src/edit/domain src/windows/application src/windows/domain
```

수행 후 필수 검증과 로그 기록:

각 주요 작업 후 CMake source list, include path, dependency scan, host contract scan을 수행하고 `docs/refactoring/phase11_redefined/logs/` 아래에 기록한다. P11-5 완료 시 최소 다음 로그를 남긴다.

- `docs/refactoring/phase11_redefined/logs/cmake_source_entries_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/include_path_scan_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/dependency_boundary_scan_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/host_contract_scan_after_p11_5.log`
- `docs/refactoring/phase11_redefined/logs/git_diff_check_after_p11_5.log`
- 가능한 경우 `docs/refactoring/phase11_redefined/logs/wasm_build_web_after_p11_5.log`
- 가능한 경우 `docs/refactoring/phase11_redefined/logs/wasm_build_vscode_after_p11_5.log`

반복 scan:

```powershell
rg -n "FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance" src
rg -n "#include <imgui|ImGui::|DockBuilder|ImGuiID|ImGuiDock" src/*/application src/*/domain src/windows/application
rg -n "infrastructure/legacy_|/infrastructure/" src/ui src/build/application src/edit/application src/windows/application
rg -n "EM_ASM|EM_JS|emscripten" src
rg -n "createViewer|callMain|_onBrowserResize|EMSCRIPTEN_KEEPALIVE|g_window|FS|WORKERFS|HEAPU8|window\\.VtkModule|initIdbfs" src app CMakeLists.txt
rg -n "handleStructureFile|loadArrayBuffer|writeChunk|closeFile|processFileInBackground|showProgressPopup|setProgressPopupText|Open Structure File" src app CMakeLists.txt
rg -n "exportFile|window\\.vscodeApi|Blob|/api/integrate-xsf|postMessage|parent|opener" src app CMakeLists.txt
rg -n "build/infrastructure|edit/infrastructure|windows/infrastructure" src CMakeLists.txt
rg -n "IWindowController|IProgressReporter|LegacyAppWindowController|window_controller.h|progress_reporter.h" src CMakeLists.txt
git diff --check
```

완료 기준:

- `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`가 제거되거나 명확한 Phase 12 인계 대상으로 문서화되어 있다.
- UI 및 Build/Edit/Windows application 계층에서 concrete infrastructure include가 사라져 있다.
- Build/Edit adapter의 singleton 접근은 `src/atoms/infrastructure`로 이동한 concrete adapter 내부로만 제한된다.
- host contract scan에서 web/vscode bootstrap, embind API, file import/export bridge 관련 public 문자열과 경로가 유지된다.
- 가능한 경우 web/vscode WASM build가 통과한다.
- `docs/refactoring/phase11_redefined/results/stage2_p11_5_result.md`에 변경 파일, 삭제 파일, 이동 파일, 남은 위험, 검증 결과, 수동 테스트 체크리스트를 기록한다.
- 완료 후 수동 테스트 대기 상태에서 멈춘다.
