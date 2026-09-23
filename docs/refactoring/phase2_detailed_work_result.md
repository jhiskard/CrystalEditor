# Phase 2 세부 작업 실행 결과 평가서

작성일: 2026-08-13
최종 업데이트: 2026-08-13
평가 대상 계획서: `docs/refactoring/phase2_detailed_work_plan.md`
평가 대상 실행일: 2026-08-13

## 1. 종합 평가

Phase 2의 핵심 목표인 아키텍처 골격 추가는 수행되었다. 이후 Phase에서 `main.cpp`, `App`, `FileLoader`, Viewer/File/UI 기능을 한 번에 옮기지 않도록, 목표 디렉터리 구조와 작은 application/domain interface, legacy singleton adapter를 먼저 추가했다.

평가 결론은 "Phase 2 완료"이다. `BUILD_TARGET=web` 및 `BUILD_TARGET=vscode` WASM build, Docker `/workbench` HTTP smoke, VSIX package 생성, VS Code extension 설치, 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인이 완료되었다. 수동 확인 결과 특이사항은 없었으며, Phase 2 아키텍처 골격 추가로 인한 신규 회귀는 발견되지 않았다.

## 2. 주요 산출물 평가

| 구분                                   | 산출물                                                                        | 평가                                                      |
| -------------------------------------- | ----------------------------------------------------------------------------- | --------------------------------------------------------- |
| Phase 2 문서 디렉터리                  | `docs/refactoring/phase2/`                                                  | 완료                                                      |
| before src inventory                   | `inventories/src_file_inventory_before_phase2.txt`                          | 완료                                                      |
| before target directory inventory      | `inventories/target_directory_inventory_before_phase2.md`                   | 완료                                                      |
| before architecture boundary inventory | `inventories/architecture_boundary_inventory_before_phase2.md`              | 완료                                                      |
| before singleton inventory             | `inventories/singleton_usage_before_phase2.txt`                             | 완료                                                      |
| before host bridge inventory           | `inventories/host_bridge_touchpoints_before_phase2.md`                      | 완료                                                      |
| before CMake source list               | `inventories/cmake_source_list_before_phase2.txt`                           | 완료                                                      |
| after interface inventory              | `inventories/interface_inventory_after_phase2.md`                           | 완료                                                      |
| after legacy adapter inventory         | `inventories/legacy_adapter_inventory_after_phase2.md`                      | 완료                                                      |
| after singleton inventory              | `inventories/singleton_usage_after_phase2.txt`                              | 완료                                                      |
| after CMake source list                | `inventories/cmake_source_list_after_phase2.txt`                            | 완료                                                      |
| after target directory inventory       | `inventories/target_directory_inventory_after_phase2.md`                    | 완료                                                      |
| 기준선 및 회귀 scan 로그               | `logs/static_scan_before_phase2.log`, `logs/static_scan_after_phase2.log` | 완료                                                      |
| dependency boundary scan 로그          | `logs/dependency_boundary_scan_after_phase2.log`                            | 완료. 신규 application/domain 대상 결과는`(no matches)` |
| build 로그                             | `logs/build_web_phase2.log`, `logs/build_vscode_phase2.log`               | 완료                                                      |
| Docker smoke 로그                      | `logs/docker_workbench_phase2.log`                                          | 완료                                                      |
| VSCode extension 로그                  | `logs/vscode_extension_package_phase2.log`                                  | 완료                                                      |
| smoke checklist                        | `smoke_tests/manual_checklist_phase2.md`                                    | 작성 완료. 실제 UI 클릭 확인 완료. 특이사항 없음          |
| Phase 2 결과 평가서                    | `docs/refactoring/phase2_detailed_work_result.md`                           | 완료                                                      |

## 3. 작업 패키지별 평가

| 작업  | 계획 내용                              | 결과                                                                                                                                                |
| ----- | -------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------- |
| P2-0  | 기준선 준비 및 보호 규칙 확인          | 완료. Phase 1 결과 평가서, 통합 계획의 Phase 2/11.6 기준,`CMakeLists_0.0.4.txt` 보존 조건을 확인했고 기존 사용자 변경은 되돌리지 않았다.          |
| P2-1  | Phase 2 시작 기준선 inventory 작성     | 완료. src file, singleton, host bridge, CMake source list, architecture boundary inventory를 저장했다.                                              |
| P2-2  | 목표 디렉터리 골격 생성                | 완료. 목표`application`, `domain`, `infrastructure`, `ui` 디렉터리를 생성하고 before/after directory inventory에 기록했다.                  |
| P2-3  | 작은 application/domain interface 추가 | 완료. render, scene actor, window/progress, settings, file import/export 관련 interface와 domain enum을 추가했다.                                   |
| P2-4  | legacy singleton adapter 추가          | 완료. VtkViewer, App, FileLoader legacy adapter를 추가했다. 기존 caller는 아직 adapter로 wiring하지 않았다.                                         |
| P2-5  | CMake source list 갱신                 | 완료. 새`.cpp/.h` 파일을 `webassembly/src/...` 형식으로 `add_executable()` source list에 추가했고 build option/export 계약은 변경하지 않았다. |
| P2-6  | About Phase 정보 갱신                  | 완료. About popup의 phase 정보가 Phase 2, completed, Architecture Skeleton Introduction으로 갱신되었다.                                             |
| P2-7  | 정적 scan 및 dependency boundary 확인  | 완료. 신규 application/domain 대상 boundary scan 결과 concrete include와`::Instance()` 직접 호출이 발견되지 않았다.                               |
| P2-8  | web build smoke                        | 완료. web WASM build, Docker deploy image build,`/workbench` HTTP 200 확인을 수행했다.                                                            |
| P2-9  | vscode build 및 extension smoke        | 완료. vscode WASM build, extension media 복사, VSIX package 생성, VS Code extension 설치를 수행했다.                                                |
| P2-10 | 수동 확인 체크리스트 작성              | 완료. Phase 1 기준 수동 확인 항목을 반영했고 실제 UI 클릭 확인 완료로 갱신했다.                                                                    |
| P2-11 | Phase 2 결과 평가서 작성               | 완료. Phase 1 결과 평가서 형식에 맞춰 본 문서를 작성했다.                                                                                           |

## 4. 코드 변경 평가

신규 interface/domain 파일:

- `src/viewer/application/render_invalidator.h`
- `src/viewer/application/scene_actor_gateway.h`
- `src/windows/application/progress_reporter.h`
- `src/windows/application/window_controller.h`
- `src/windows/domain/window_id.h`
- `src/settings/application/settings_store.h`
- `src/file/domain/structure_export_format.h`
- `src/file/application/file_dialog.h`
- `src/file/application/structure_import_service.h`
- `src/file/application/structure_export_service.h`

신규 legacy adapter 파일:

- `src/viewer/infrastructure/legacy_vtk_viewer_adapter.h`
- `src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp`
- `src/windows/infrastructure/legacy_app_window_controller.h`
- `src/windows/infrastructure/legacy_app_window_controller.cpp`
- `src/file/infrastructure/legacy_file_loader_adapter.h`
- `src/file/infrastructure/legacy_file_loader_adapter.cpp`

수정 코드 파일:

- `CMakeLists.txt`
- `src/app.cpp`

평가:

- application/domain header는 ImGui, Emscripten, browser, VSCode concrete API를 include하지 않는다.
- `scene_actor_gateway.h`는 VTK header를 include하지 않고 `vtkSmartPointer`, `vtkActor`, `vtkActor2D`, `vtkVolume`을 forward declaration으로만 노출한다.
- 신규 `VtkViewer::Instance()`, `App::Instance()`, `FileLoader::Instance()` 직접 호출은 legacy adapter `.cpp` 내부로 제한했다.
- `FileLoader::ExportFormat` 신규 사용은 `legacy_file_loader_adapter.cpp`의 변환 함수 안에만 있다.
- `LegacyAppWindowController`는 현재 App public wrapper로 가능한 창만 구현한다. App public wrapper가 없는 WindowId는 `false`를 반환하도록 제한 사항을 명시했다.
- `IStructureImportService`는 현재 `HandleStructureFile(fileName)` 자동 판별 경로를 표현하므로 별도 `StructureImportFormat` domain enum은 추가하지 않았다.
- 신규/수정 코드 주석은 이전 Phase와 일관되도록 한글 Doxygen 스타일로 정리했다.
- embind 등록 파일인 `src/bind_function.cpp`는 수정하지 않아 외부 host가 호출하는 API 이름 계약을 유지했다.
- `App::renderAboutPopup()`에 Phase 2 완료 정보와 `platform::BuildProfileName()` 기반 build target 표시가 유지되었다.
- `CMakeLists.txt`에는 Phase 2 source/header path만 추가했고 `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION`, `createViewer`, `callMain`, `_onBrowserResize` 관련 option은 변경하지 않았다.
- `CMakeLists_0.0.4.txt`는 보존본이므로 수정하지 않았다.
- 작업 시작 전부터 존재하던 `docs/` ignore 상태는 Phase 2 코드 변경 평가 대상에 포함하지 않는다.

## 5. 빌드 및 계약 검증 결과

`BUILD_TARGET=web` 최종 확인:

- 로그: `docs/refactoring/phase2/logs/build_web_phase2.log`
- `BUILD_TARGET=web`
- `WB_USE_PTHREADS=ON`
- `WASM build completed`
- `build-wasm-output/web/VTK-Workbench.js`: 284,249 bytes
- `build-wasm-output/web/VTK-Workbench.wasm`: 18,922,997 bytes
- `build-wasm-output/web/VTK-Workbench.data`: 18,374,950 bytes
- `VTK-Workbench.js`에 `createViewer` 문자열 존재
- `VTK-Workbench.wasm`에 `Phase 2`, `completed`, `Architecture Skeleton Introduction`, `Build target` 문자열 존재
- Docker image `crystalviewer-nextjs:0.0.4` build 완료
- `http://localhost:3001/workbench` HTTP 200 확인 후 test container 정리 완료

`BUILD_TARGET=vscode` 최종 확인:

- 로그: `docs/refactoring/phase2/logs/build_vscode_phase2.log`
- `BUILD_TARGET=vscode`
- `WB_USE_PTHREADS=OFF`
- `WASM build completed`
- `build-wasm-output/vscode/VTK-Workbench.js`: 255,227 bytes
- `build-wasm-output/vscode/VTK-Workbench.wasm`: 18,764,980 bytes
- `build-wasm-output/vscode/VTK-Workbench.data`: 18,374,950 bytes
- `VTK-Workbench.js`에 `callMain` 문자열 존재
- `VTK-Workbench.js`에 `onBrowserResize` 문자열 존재
- `VTK-Workbench.wasm`에 `Phase 2`, `completed`, `Architecture Skeleton Introduction`, `Build target` 문자열 존재

VSCode Extension 최종 확인:

- 로그: `docs/refactoring/phase2/logs/vscode_extension_package_phase2.log`
- extension root: `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`
- vscode build 산출물을 extension `media/`에 복사 완료
- `vsce.cmd package` 성공
- VSIX: `crystal-viewer-0.0.4.vsix`, 129,677,468 bytes
- `code.cmd --install-extension ... --force` 성공
- 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4` 확인

## 6. 완료 정의 충족 여부

| 완료 조건                                                                                              | 평가                                      |
| ------------------------------------------------------------------------------------------------------ | ----------------------------------------- |
| Phase 2 기준선 inventory가`docs/refactoring/phase2/inventories/`에 작성되어 있음                     | 충족                                      |
| 목표 디렉터리 골격이 생성되어 있음                                                                     | 충족                                      |
| `IRenderInvalidator`, `IProgressReporter`, `IWindowController`, `ISettingsStore` 추가          | 충족                                      |
| `ISceneActorGateway`, `IFileDialog`, `IStructureImportService`, `IStructureExportService` 추가 | 충족                                      |
| `WindowId`, `StructureExportFormat` domain type 추가                                               | 충족                                      |
| legacy VtkViewer/App/FileLoader adapter 추가                                                           | 충족                                      |
| 신규 application/domain header가 concrete API를 include하지 않음                                       | 충족                                      |
| 신규`::Instance()` 직접 호출이 legacy adapter 내부로 제한됨                                          | 충족                                      |
| 기존 runtime wiring 변경 없음                                                                          | 충족                                      |
| `App::renderAboutPopup()`에서 Phase 2, completed, `BUILD_TARGET` 표시                              | 충족. 산출물 문자열 확인 완료             |
| `bind_function.cpp` embind 이름 변경 없음                                                            | 충족                                      |
| CMake source list에 신규 파일 누락 없음                                                                | 충족                                      |
| CMake build option/export 계약 변경 없음                                                               | 충족                                      |
| `BUILD_TARGET=web` build 성공                                                                        | 충족                                      |
| Docker`/workbench` host smoke 확인                                                                   | 충족. HTTP 200 확인                       |
| `BUILD_TARGET=vscode` build 성공                                                                     | 충족                                      |
| VSIX package 생성 및 VS Code 설치                                                                      | 충족                                      |
| 통합 계획 11.6 기준 전체 기능 수동 확인 체크리스트 기록                                                | 충족. 실제 UI 클릭 확인 완료. 특이사항 없음 |
| `phase2_detailed_work_result.md` 작성                                                                | 충족                                      |

## 7. 수동 확인 완료 및 참고 사항

- Docker image `crystalviewer-nextjs:0.0.4`를 빌드하고 `http://localhost:3001/workbench` HTTP 200 응답을 확인했다.
- VSCode extension `media/`에 vscode WASM 산출물을 복사하고 VSIX package를 생성한 뒤 VS Code에 설치했다.
- VS Code 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4`를 확인했다.
- 실제 브라우저에서 About popup, File menu, structure import/export 등 UI 클릭 기반 수동 smoke를 완료했고 특이사항은 없었다.
- 실제 VSCode UI에서 `Open in Crystal Viewer`, About popup, File menu 숨김, resize, VS Code Save Dialog 기반 export 클릭 확인을 완료했고 특이사항은 없었다.
- VS Code CLI 설치 중 Node `DEP0169 url.parse()` deprecation warning이 stderr로 출력되었으나 설치 명령 exit code는 0이었다.
- 최초 web build에서 신규 하위 디렉터리 파일의 include 기준 문제가 발견되었고, adapter/header include를 현재 CMake 구조에 맞는 상대 경로로 수정한 뒤 web/vscode build가 통과했다.
- 2026-08-13 Phase 1 기준선에 따라 `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 리팩터링 이전 `0.0.4` 기준본에서도 재현된 기존 오동작으로 계속 제외한다.
- `window visibility 저장/복원 key가 기존 설정과 호환된다` 항목은 `/settings/window_visibility.ini`에 직접 접근하거나 legacy key를 주입해 확인해야 하는데, 현재 수동 검증 환경에서는 접근 방법이 없으므로 제외한다.
- `docs/` 경로는 git ignore 상태로 보이며, Phase 2 문서 산출물은 파일시스템에는 생성되어 있으나 `git status --ignored`에서 `!! docs/`로 표시된다.

## 8. Phase 2 이후 전체 기능 수동 확인 체크리스트

목적은 Phase 2 작업 후 사용자-visible 기능이 기존처럼 동작하는지 확인하는 것이다. Phase 2는 아키텍처 골격과 legacy adapter를 추가하되 기존 runtime wiring을 변경하지 않는 단계이므로, 아래 항목에서 실패가 발생하면 CMake source list, About Phase 표시, build 산출물 교체, extension packaging 과정을 우선 확인한다.

8.1~8.12의 수동 테스트 항목 구성은 Phase 1 결과 평가서의 수동 테스트 항목을 그대로 반영하며, `About`의 Phase 번호와 수행 결과 기록만 Phase 2 기준으로 갱신한다.

제외 기준: `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 리팩터링 이전 `0.0.4` 기준본에서도 재현된 기존 오동작이므로, Phase 2 회귀 체크리스트와 향후 Phase 체크리스트에서는 제외한다.

추가 제외 기준: `window visibility 저장/복원 key가 기존 설정과 호환된다` 항목은 `/settings/window_visibility.ini`에 직접 접근하거나 legacy key를 주입해 확인해야 하는데, 현재 수동 검증 환경에서는 해당 파일에 접근할 방법이 없으므로 Phase 2 회귀 체크리스트와 향후 Phase 체크리스트에서는 제외한다.

### 8.1 수동 확인 공통 조건

- [X] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다.
- [X] Docker 테스트 서버를 실행하고 `/workbench` HTTP 200을 확인한다.

```powershell
docker run --rm -p 3000:3000 --name crystalviewer-test-phase2 crystalviewer-nextjs:0.0.4
```

- [X] 브라우저에서 `http://localhost:3000/workbench`에 접속해 실제 UI를 연다.
- [X] 테스트에 사용할 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF.
- [X] 브라우저 개발자 도구 Console에 치명적인 JavaScript error가 없는지 확인한다.

### 8.2 공통 UI 및 Viewer

- [X] 앱이 기동되고 Viewer canvas가 표시된다.
- [X] `About Crystal Viewer` 창이 열리고 `Phase 2`, `completed`, `Build target: web`이 표시된다.
- [X] Viewer가 빈 scene 상태에서도 렌더링 오류 없이 유지된다.
- [X] 구조 파일 로드 후 pan, rotate, zoom이 동작한다.
- [X] Viewer resize 후 canvas, ImGui layout, viewport가 깨지지 않는다.
- [X] toolbar의 display mode, projection mode, orientation 관련 조작이 기존처럼 동작한다.

### 8.3 File 메뉴

- [X] web build에서 File 메뉴의 `Open Structure File` 항목이 표시된다.
- [X] XSF structure import가 성공하고 Model Tree와 Viewer가 갱신된다.
- [X] CIF import가 성공하고 atom/cell 정보가 표시된다.
- [X] MOL import가 성공한다.
- [X] POSCAR 또는 CONTCAR import가 성공한다.
- [X] FDF import가 성공한다.
- [X] CHGCAR 또는 grid 포함 파일 import 시 관련 confirm/popup 흐름이 기존처럼 동작한다.
- [X] import 실패 파일을 열었을 때 warning 또는 failure popup이 표시되고 앱이 계속 동작한다.
- [X] Export Structure의 XSF export가 동작한다.
- [X] Export Structure의 CIF export가 동작한다.
- [X] Export Structure의 MOL export가 동작한다.
- [X] browser download fallback으로 파일이 저장된다.

### 8.4 Build 메뉴

- [X] Periodic Table 또는 Add atoms 관련 창이 열린다.
- [X] 원자 추가, 선택, 삭제가 동작한다.
- [X] Crystal Templates 창이 열린다.
- [X] Bravais lattice template 생성이 동작한다.

### 8.5 Edit 메뉴

- [X] Created Atoms 창이 열린다.
- [X] Atom 편집 값 변경이 Viewer와 Model Tree에 반영된다.
- [X] Bonds Management 창이 열린다.
- [X] bond 생성, 갱신, 삭제 또는 visibility 조작이 동작한다.
- [X] Cell Information 창이 열린다.
- [X] cell parameter 변경 또는 표시값 갱신이 기존처럼 동작한다.

### 8.6 Measurement 메뉴

- [X] Distance mode 진입과 측정 결과 표시가 동작한다.
- [X] Angle mode 진입과 측정 결과 표시가 동작한다.
- [X] Dihedral mode 진입과 측정 결과 표시가 동작한다.
- [X] Geometric Center 측정이 동작한다.
- [X] Center of Mass 측정이 동작한다.
- [X] 측정 label, overlay actor, visibility toggle, clear 동작이 유지된다.
- [X] 측정 mode 해제 후 Viewer 일반 interaction이 정상으로 돌아온다.

### 8.7 Data 메뉴

- [X] Charge Density Viewer가 열린다.
- [X] CHGCAR grid load 후 Isosurface 표시가 동작한다.
- [X] Surface, Volumetric, Plane 표시 mode가 동작한다.
- [X] 2D Slice Viewer가 열린다.
- [X] Magnetization Arrow Viewer가 열린다.
- [X] volume window/level 또는 iso value 조작이 Viewer에 반영된다.

### 8.8 Utilities 메뉴

- [X] Brillouin Zone Plot 창이 열린다.
- [X] special point 선택 또는 path 입력 UI가 동작한다.
- [X] BZ actor 생성, 갱신, 삭제가 Viewer에 반영된다.

### 8.9 Settings 메뉴

- [X] Color style 변경이 즉시 적용된다.
- [X] Font Size 변경이 적용되고 localStorage 저장/복원 흐름이 유지된다.
- [X] web build의 초기 font preset이 Large인지 확인한다.
- [X] node tooltip, FPS overlay, background color, full screen 관련 설정이 기존처럼 동작한다.

### 8.10 Windows 메뉴와 Layout

- [X] Viewer, Model Tree, Mesh Detail, Mesh Group, Build/Edit/Data 계열 window visibility toggle이 동작한다.
- [X] layout preset 적용 후 주요 창 위치가 깨지지 않는다.
- [X] reset docking 또는 reset window geometry가 동작한다.
- [X] menu에서 창을 다시 열 때 focus 이동이 동작한다.

### 8.11 VSCode Extension 수동 확인

- [X] `BUILD_TARGET=vscode` 산출물을 extension `media/`에 복사한다.
- [X] VSIX package를 생성하고 VS Code에 설치한다.
- [X] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 연다.
- [X] `About Crystal Viewer` 창에 `Phase 2`, `completed`, `Build target: vscode`가 표시된다.
- [X] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다.
- [X] 기본 font preset이 Small인지 확인한다.
- [X] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다.
- [X] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드된다.
- [X] VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

### 8.12 수동 확인 결과 기록란

| 항목                                  | 결과               | 비고                                                                                                                                                 |
| ------------------------------------- | ------------------ | ---------------------------------------------------------------------------------------------------------------------------------------------------- |
| 수행일                                | 2026/08/13         | Phase 2 자동/CLI/Docker/VSIX 검증과 실제 web/vscode UI 클릭 검증 완료                                                                               |
| 수행자                                | 사용자, Codex      | 사용자가 수동 확인 완료 및 특이사항 없음을 확인했고, Codex가 결과 평가서를 갱신했다.                                                               |
| web`/workbench` HTTP smoke            | 수행               | HTTP 200                                                                                                                                             |
| web`/workbench` 전체 기능 UI 확인     | 수행               | 8.1~8.10 항목 통과. 특이사항 없음                                                                                                                    |
| VSCode Extension package/install 확인 | 수행               | VSIX 생성 및 설치 완료. `kisti-edison.crystal-viewer@0.0.4` 확인                                                                                    |
| VSCode Extension 전체 기능 UI 확인    | 수행               | 8.11 항목 통과. 특이사항 없음                                                                                                                        |
| 제외 항목                             | 제외               | `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 기존 오동작. `window_visibility.ini` key 호환성은 접근 경로가 없어 제외 |
| 발견 이슈                             | 없음               | 수동 확인 기준 특이사항 없음                                                                                                                         |
| Phase 2 회귀 판정                     | 없음               | build, HTTP smoke, package/install, 실제 UI 확인 기준 Phase 2 adapter 추가로 인한 신규 회귀는 발견되지 않음                                         |

## 9. Phase 3 진입 조건 확인

아래 항목은 Phase 3 시작 전 권고 확인 항목이며, 2026/08/13 기준 자동 검증, CLI 검증, 실제 브라우저와 VS Code WebView UI 수동 확인이 완료되었다.

1. Phase 2 interface와 legacy adapter가 compile된다.
2. 기존 runtime wiring은 변경하지 않았다.
3. web/vscode build 계약은 Phase 1과 동일하게 유지했다.
4. `_onBrowserResize`, `callMain`, `createViewer` 문자열 계약 확인 완료.
5. About Phase 2 문자열이 web/vscode wasm 산출물에 포함되어 있음을 확인 완료.
6. `bind_function.cpp` embind 이름 변경 없음.
7. CMake build option/export runtime method 계약 변경 없음.
8. Phase 2 결과 평가서에 제외 항목과 기존 오동작을 분리 기록했다.
9. 실제 브라우저와 VS Code WebView의 전체 기능 수동 클릭 검증을 완료했고 특이사항은 없다.

## 10. 최종 판정

Phase 2는 코드, 문서, inventory, 정적 scan, web/vscode WASM build, Docker `/workbench` HTTP smoke, VSCode Extension package/install, 실제 브라우저와 VS Code WebView UI 수동 확인 기준으로 완료되었다. 기존 실행 경로와 host/export/embind 계약은 보존되었다. `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 최초 버전부터 존재한 기준선 결함으로 확인되었으므로 Phase 2 회귀 평가와 향후 체크리스트 대상에서 제외한다. `/settings/window_visibility.ini` key 호환성은 현재 수동 검증 환경에서 접근 방법이 없어 제외한다. 수행한 검증 항목 기준으로 Phase 2 아키텍처 골격 추가로 인한 신규 회귀와 특이사항은 발견되지 않았다.
