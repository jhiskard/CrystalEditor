# Phase 1 세부 작업 실행 결과 평가서

작성일: 2026-08-11
최종 업데이트: 2026-08-13
평가 대상 계획서: `docs/refactoring/phase1_detailed_work_plan.md`
평가 대상 실행일: 2026-08-11

## 1. 종합 평가

Phase 1의 핵심 목표인 Platform/Host adapter 선행 도입은 수행되었다. `src/main.cpp`에 있던 VSCode/WebView resize callback 구현은 `src/platform/vscode_webview_bridge.*`로 분리되었고, `src/file_loader.cpp`에 있던 export/integrate JS bridge와 통합 structure import browser picker는 `src/file/infrastructure/*` adapter로 이동되었다.

평가 결론은 "Phase 1 검증 기준 완료"이다. `BUILD_TARGET=web` 및 `BUILD_TARGET=vscode` WASM build, Docker `/workbench` HTTP smoke, VSIX package 생성, VS Code extension 설치는 완료되었다. 이후 2026-08-13 실제 브라우저와 VSCode UI 수동 smoke 결과를 반영했으며, 리팩터링 이전부터 존재한 기준선 결함과 수동 접근이 불가능한 항목은 제외로 분리해 기록한다.

## 2. 주요 산출물 평가

| 구분                         | 산출물                                                                        | 평가                                      |
| ---------------------------- | ----------------------------------------------------------------------------- | ----------------------------------------- |
| Phase 1 문서 디렉터리        | `docs/refactoring/phase1/`                                                  | 완료                                      |
| before macro inventory       | `inventories/macro_usage_before_phase1.txt`                                 | 완료                                      |
| before host bridge inventory | `inventories/host_bridge_touchpoints_before_phase1.md`                      | 완료                                      |
| before singleton inventory   | `inventories/singleton_usage_before_phase1.txt`                             | 완료                                      |
| before CMake source list     | `inventories/cmake_source_list_before_phase1.txt`                           | 완료                                      |
| after macro inventory        | `inventories/macro_usage_after_phase1.txt`                                  | 완료                                      |
| after host bridge inventory  | `inventories/host_bridge_touchpoints_after_phase1.md`                       | 완료                                      |
| 기준선 및 회귀 scan 로그     | `logs/static_scan_before_phase1.log`, `logs/static_scan_after_phase1.log` | 완료                                      |
| build 로그                   | `logs/build_web_phase1.log`, `logs/build_vscode_phase1.log`               | 완료                                      |
| VSCode extension 로그        | `logs/vscode_extension_package_phase1.log`                                  | 완료                                      |
| smoke checklist              | `smoke_tests/manual_checklist_phase1.md`                                    | 작성 완료. 수동 UI 결과는 본 평가서 8.12절에 반영 |
| Phase 1 결과 평가서          | `docs/refactoring/phase1_detailed_work_result.md`                           | 완료                                      |

## 3. 작업 패키지별 평가

| 작업  | 계획 내용                               | 결과                                                                                                                                             |
| ----- | --------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------ |
| P1-0  | 기준선 준비 및 보호 규칙 확인           | 완료. dirty worktree, Phase 0 완료 평가서, Phase 0 helper 파일, Doxygen 가이드를 확인했고 기존 사용자 변경은 되돌리지 않았다.                    |
| P1-1  | Phase 1 시작 기준선 inventory 작성      | 완료. macro, host bridge touchpoint, singleton, CMake source list inventory가 저장되었다.                                                        |
| P1-2  | Phase 0 helper 재사용 경계 확정         | 완료.`build_profile.h`, `host_capabilities.h`를 중복 생성하지 않고 기존 helper를 유지했다.                                                   |
| P1-3  | VSCode/WebView resize bridge 분리       | 완료.`src/platform/vscode_webview_bridge.h/cpp`가 추가되었고 `main.cpp`는 `RegisterVscodeResizeWindow()` 호출만 남겼다.                    |
| P1-4  | File export host bridge 분리            | 완료.`download_text_file`, `post_xsf_to_api` 구현이 `host_export_bridge.cpp`로 이동했다.                                                   |
| P1-5  | File import host bridge 첫 adapter 도입 | 완료. 통합 structure picker`EM_ASM` 구현이 `host_import_bridge.cpp`로 이동했다.                                                              |
| P1-6  | legacy singleton adapter 범위 기록      | 완료. 신규 Phase 1 adapter에는`::Instance()` 직접 호출이 없고, 남은 singleton 직접 호출은 after inventory에 전환기 예외로 기록되었다.          |
| P1-7  | CMake source list 갱신                  | 완료. 새`.cpp/.h` 파일만 `add_executable()` source list에 추가했고 build option, export function, runtime method 계약은 변경하지 않았다.     |
| P1-8  | 코드 주석과 리팩터링 이력 표기          | 완료. 신규 adapter 파일에 Doxygen 파일/API 주석을 추가했고`main.cpp`, `file_loader.cpp`, `app.cpp`, `CMakeLists.txt` 수정 의도를 남겼다. |
| P1-9  | About Phase 정보 갱신                   | 완료. About popup의 phase 정보가 Phase 1, completed, Platform/Host Adapter Introduction으로 갱신되었다.                                          |
| P1-10 | 변경 후 정적 scan                       | 완료. macro/host bridge after inventory와 static scan after 로그가 작성되었다.                                                                   |
| P1-11 | web build smoke test                    | 완료. web WASM build, Docker deploy image build,`/workbench` HTTP 200 확인을 수행했다.                                                         |
| P1-12 | vscode build 및 extension smoke test    | 완료. vscode WASM build, extension media 복사, VSIX package 생성, VS Code extension 설치를 수행했다.                                             |

## 4. 코드 변경 평가

신규 코드 파일:

- `src/platform/vscode_webview_bridge.h`
- `src/platform/vscode_webview_bridge.cpp`
- `src/file/infrastructure/host_export_bridge.h`
- `src/file/infrastructure/host_export_bridge.cpp`
- `src/file/infrastructure/host_import_bridge.h`
- `src/file/infrastructure/host_import_bridge.cpp`

수정 코드 파일:

- `src/main.cpp`
- `src/file_loader.cpp`
- `src/file_loader.h`
- `src/app.cpp`
- `CMakeLists.txt`

평가:

- VSCode/WebView resize callback의 C symbol 이름 `onBrowserResize`와 CMake export 이름 `_onBrowserResize`가 보존되었다.
- `main.cpp`는 GLFW window 생성 직후 `platform::RegisterVscodeResizeWindow(window)`만 호출하고, resize 구현 세부사항은 platform adapter가 소유한다.
- `FileLoader::OpenStructureFileBrowser()`는 `file::infrastructure::OpenBrowserStructureFileDialog()` 호출로 축소되었다.
- `FileLoader::ExportStructure()`와 `FileLoader::IntegrateXSF()`는 text 생성 후 file infrastructure export adapter를 호출한다.
- VSCode export payload `{ type: 'exportFile', fileName, content }`, browser Blob download fallback, `/api/integrate-xsf` POST 계약은 유지되었다.
- embind 등록 파일인 `src/bind_function.cpp`는 수정하지 않아 외부 host가 호출하는 API 이름 계약을 유지했다.
- `App::renderAboutPopup()`에 Phase 1 완료 정보와 `platform::BuildProfileName()` 기반 build target 표시가 유지되었다.
- `CMakeLists.txt`에는 새 source/header path만 추가했고 `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION`, `createViewer`, `callMain`, `_onBrowserResize` 관련 option은 변경하지 않았다.
- 작업 시작 전부터 존재하던 `src/refactory*.md` 삭제 상태와 `examples/` untracked 파일은 Phase 1 코드 변경 평가 대상에 포함하지 않는다.

## 5. 빌드 및 계약 검증 결과

`BUILD_TARGET=web` 최종 확인:

- 로그: `docs/refactoring/phase1/logs/build_web_phase1.log`
- `BUILD_TARGET=web`
- `WB_USE_PTHREADS=ON`
- `WASM build completed`
- `build-wasm-output/web/VTK-Workbench.js`: 284,249 bytes
- `build-wasm-output/web/VTK-Workbench.wasm`: 18,923,000 bytes
- `build-wasm-output/web/VTK-Workbench.data`: 18,374,950 bytes
- `VTK-Workbench.js`에 `createViewer` 문자열 존재
- `VTK-Workbench.wasm`에 `Phase 1`, `completed`, `Platform/Host Adapter Introduction`, `Build target` 문자열 존재
- Docker image `crystalviewer-nextjs:0.0.4` build 완료
- `http://localhost:3001/workbench` HTTP 200 확인 후 test container 정리 완료

`BUILD_TARGET=vscode` 최종 확인:

- 로그: `docs/refactoring/phase1/logs/build_vscode_phase1.log`
- `BUILD_TARGET=vscode`
- `WB_USE_PTHREADS=OFF`
- `WASM build completed`
- `build-wasm-output/vscode/VTK-Workbench.js`: 255,227 bytes
- `build-wasm-output/vscode/VTK-Workbench.wasm`: 18,764,952 bytes
- `build-wasm-output/vscode/VTK-Workbench.data`: 18,374,950 bytes
- `VTK-Workbench.js`에 `callMain` 문자열 존재
- `VTK-Workbench.js`에 `onBrowserResize` 문자열 존재
- `VTK-Workbench.wasm`에 `Phase 1`, `completed`, `Platform/Host Adapter Introduction`, `Build target` 문자열 존재

VSCode Extension 최종 확인:

- 로그: `docs/refactoring/phase1/logs/vscode_extension_package_phase1.log`
- extension root: `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`
- vscode build 산출물을 extension `media/`에 복사 완료
- `vsce.cmd package` 성공
- VSIX: `crystal-viewer-0.0.4.vsix`, 129,677,432 bytes
- `code.cmd --install-extension ... --force` 성공
- 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4` 확인

## 6. 완료 정의 충족 여부

| 완료 조건                                                                                                          | 평가                                                      |
| ------------------------------------------------------------------------------------------------------------------ | --------------------------------------------------------- |
| `src/platform/vscode_webview_bridge.h/cpp` 추가 및 resize callback 구현 소유                                     | 충족                                                      |
| `src/file/infrastructure/host_export_bridge.h/cpp` 추가 및 export/integrate bridge 소유                          | 충족                                                      |
| `src/file/infrastructure/host_import_bridge.h/cpp` 추가 및 structure picker adapter 소유                         | 충족                                                      |
| `src/main.cpp`에서 resize 구현 제거 후 platform bridge 등록 호출만 유지                                          | 충족                                                      |
| `src/file_loader.cpp`에서 `ExportStructure()`, `IntegrateXSF()`, `OpenStructureFileBrowser()` adapter 호출 | 충족                                                      |
| `bind_function.cpp` embind 이름 변경 없음                                                                        | 충족                                                      |
| CMake source list에 신규 파일 누락 없음                                                                            | 충족                                                      |
| 신규/수정 코드 주석 정책 준수                                                                                      | 충족                                                      |
| `App::renderAboutPopup()`에서 Phase 1, completed, `BUILD_TARGET` 표시                                          | 충족. 산출물 문자열 및 실제 UI 클릭 확인 완료 |
| `BUILD_TARGET=web` build 성공                                                                                    | 충족                                                      |
| Docker`/workbench` host smoke 확인                                                                               | 충족. HTTP 200 확인                                       |
| `BUILD_TARGET=vscode` build 성공                                                                                 | 충족                                                      |
| VSIX package 생성 및 VS Code 설치                                                                                  | 충족                                                      |
| 통합 계획 11.6 기준 전체 기능 수동 확인 체크리스트 기록                                                            | 충족. 수행, 제외, 기존 오동작 여부를 구분해 기록      |

## 7. 수동 확인 완료 및 참고 사항

- Docker image `crystalviewer-nextjs:0.0.4`를 빌드하고 `http://localhost:3001/workbench` HTTP 200 응답을 확인했다.
- VSCode extension `media/`에 vscode WASM 산출물을 복사하고 VSIX package를 생성한 뒤 VS Code에 설치했다.
- VS Code 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4`를 확인했다.
- 2026-08-13 실제 브라우저에서 About popup, File menu, structure import, export fallback을 포함한 수동 UI smoke를 수행했다.
- 2026-08-13 실제 VSCode UI에서 `Open in Crystal Viewer`, About popup, File menu 숨김, resize, VS Code Save Dialog 기반 export를 클릭 확인했다.
- VS Code CLI 설치 중 Node `DEP0169 url.parse()` deprecation warning이 stderr로 출력되었으나 설치 명령 exit code는 0이었다.
- Docker Next.js build 중 `npm audit`가 high severity vulnerability 3건을 보고했다. 이는 Phase 1 adapter 분리 범위 밖이므로 수정하지 않았다.
- 2026-08-13 수동 비교 검증에서 `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 리팩터링 이전 `0.0.4` 기준본에서도 재현되어, Phase 1 회귀가 아니라 최초 버전부터 존재한 기존 오동작으로 판정했다. 해당 기준선 결함은 Phase 1 이후 수동 체크리스트와 향후 Phase 체크리스트의 회귀 확인 항목에서 제외한다.
- 현재 작업 트리에는 Phase 1 작업과 무관하게 기존 삭제 상태의 `src/refactory*.md` 파일들과 untracked `examples/`가 있다. 이 평가에서는 해당 항목을 Phase 1 결과로 보지 않는다.
- `docs/` 경로는 git ignore 상태로 보이며, Phase 1 문서 산출물은 파일시스템에는 생성되어 있으나 `git status --ignored`에서 `!! docs/`로 표시된다.

## 8. Phase 1 이후 전체 기능 수동 확인 체크리스트

목적은 Phase 1 작업 후 사용자-visible 기능이 기존처럼 동작하는지 확인하는 것이다. Phase 1은 Platform/Host adapter를 선행 도입했으므로, 아래 항목에서 실패가 발생하면 resize bridge 이동, FileLoader에서 file infrastructure adapter 호출, About Phase 표시, build 산출물 교체, host packaging 과정을 우선 확인한다.

제외 기준: `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 리팩터링 이전 `0.0.4` 기준본에서도 재현된 기존 오동작이므로, Phase 1 회귀 체크리스트와 향후 Phase 체크리스트에서는 제외한다.

추가 제외 기준: `window visibility 저장/복원 key가 기존 설정과 호환된다` 항목은 `/settings/window_visibility.ini`에 직접 접근하거나 legacy key를 주입해 확인해야 하는데, 현재 수동 검증 환경에서는 해당 파일에 접근할 방법이 없으므로 Phase 1 회귀 체크리스트와 향후 Phase 체크리스트에서는 제외한다.

### 8.1 수동 확인 공통 조건

- [X] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다.
- [X] Docker 테스트 서버를 실행하고 `/workbench` HTTP 200을 확인한다.

```powershell
docker run --rm -p 3000:3000 --name crystalviewer-test-phase1 crystalviewer-nextjs:0.0.4
```

- [X] 브라우저에서 `http://localhost:3000/workbench`에 접속해 실제 UI를 연다.
- [X] 테스트에 사용할 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF.
- [X] 브라우저 개발자 도구 Console에 치명적인 JavaScript error가 없는지 확인한다.

### 8.2 공통 UI 및 Viewer

- [X] 앱이 기동되고 Viewer canvas가 표시된다.
- [X] `About Crystal Viewer` 창이 열리고 `Phase 1`, `completed`, `Build target: web`이 표시된다.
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
- [X] `About Crystal Viewer` 창에 `Phase 1`, `completed`, `Build target: vscode`가 표시된다.
- [X] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다.
- [X] 기본 font preset이 Small인지 확인한다.
- [X] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다.
- [X] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드된다.
- [X] VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

### 8.12 수동 확인 결과 기록란

| 항목                                  | 결과        | 비고                                                                                                                           |
| ------------------------------------- | ----------- | ------------------------------------------------------------------------------------------------------------------------------ |
| 수행일                                | 2026/08/11, 2026/08/13 | 2026/08/11 자동/CLI/Docker 검증, 2026/08/13 web/vscode 수동 UI 확인 및 `0.0.4` 기준본 비교 |
| 수행자                                | 미기록      |                                                                                                                                |
| web`/workbench` HTTP smoke            | 수행        | HTTP 200                                                                                                                       |
| web`/workbench` 전체 기능 UI 확인     | 수행        | 8.2~8.10 항목 통과. 단, 아래 제외 항목은 Phase 1 회귀 체크 대상에서 제외                                                       |
| VSCode Extension package/install 확인 | 수행        | VSIX 생성 및 설치 완료                                                                                                         |
| VSCode Extension 전체 기능 UI 확인    | 수행        | `Open in Crystal Viewer`, About, File menu 숨김, Small font, WebView resize, 구조 파일 자동 로드, Save Dialog export 확인      |
| 제외 항목                             | 제외        | `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 `0.0.4` 기준본에서도 재현된 기존 오동작. `window_visibility.ini` key 호환성은 수동 접근 경로가 없어 제외 |
| 발견 이슈                             | 기존 오동작 | `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 Phase 1 회귀가 아님                                    |
| Phase 1 회귀 판정                     | 없음        | 수행한 수동 검증 항목 기준 Phase 1 adapter 분리로 인한 신규 회귀는 발견되지 않음                                                |

## 9. Phase 2 진입 조건 확인

아래 항목은 Phase 2 시작 전 권고 확인 항목이며, 2026/08/13 기준 자동 검증과 실제 UI 수동 확인 범위는 완료되었다. 단, 8.12절의 제외 항목은 Phase 1 회귀 판정 대상에서 제외한다.

1. `BUILD_TARGET=web` WASM build 완료.
2. Docker image `crystalviewer-nextjs:0.0.4` build 완료.
3. `http://localhost:3001/workbench` HTTP 200 확인 완료.
4. `BUILD_TARGET=vscode` WASM build 완료.
5. VSIX package 생성 및 VS Code 설치 완료.
6. About Phase 1 문자열이 web/vscode wasm 산출물에 포함되어 있음을 확인 완료.
7. `onBrowserResize`, `callMain`, `createViewer` 문자열 계약 확인 완료.
8. 실제 브라우저 UI에서 structure import/export와 About 표시 확인 완료.
9. 실제 VSCode UI에서 `Open in Crystal Viewer`, resize, VS Code Save Dialog 기반 export 확인 완료.

## 10. 최종 판정

Phase 1은 코드, 문서, 정적 scan, web/vscode WASM build, Docker `/workbench` HTTP smoke, VSCode Extension package/install, 실제 브라우저와 VSCode UI 수동 확인 기준으로 완료되었다. `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 최초 버전부터 존재한 기준선 결함으로 확인되었으므로 Phase 1 회귀 평가와 향후 체크리스트 대상에서 제외한다. `/settings/window_visibility.ini` key 호환성은 현재 수동 검증 환경에서 접근 방법이 없어 제외한다. 수행한 검증 항목 기준으로 Phase 1 adapter 분리로 인한 신규 회귀는 발견되지 않았다.
