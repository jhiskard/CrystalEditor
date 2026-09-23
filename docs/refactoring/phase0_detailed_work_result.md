# Phase 0 세부 작업 실행 결과 평가서

작성일: 2026-08-10
최종 업데이트: 2026-08-11
평가 대상 계획서: `docs/refactoring/phase0_detailed_work_plan.md`
평가 대상 실행일: 2026-08-07

## 1. 종합 평가

Phase 0의 핵심 목표인 기준선 확보, Build/Host 계약 문서화, 최소 helper 도입, web/vscode WASM 빌드 회귀 확인은 수행되었다. `src/platform`과 `src/ui/menu`에 build/host 조건을 감싸는 작은 helper가 추가되었고, `App::SetInitFontSize()`와 File menu import 표시 조건은 기존 동작을 유지한 채 helper 호출로 표현되었다.

평가 결론은 "Phase 0 완료"이다. 빌드와 산출물 문자열 검증이 완료되었고, Docker `/workbench` 및 VSCode Extension 환경에서 About 창, File menu, import/export, resize, font preset 흐름을 직접 확인하는 수동 smoke test도 2026/08/11 기준 완료되었다.

## 2. 주요 산출물 평가

| 구분                     | 산출물                                                                                                                    | 평가                                          |
| ------------------------ | ------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------- |
| Phase 0 문서 디렉터리    | `docs/refactoring/phase0/`                                                                                              | 완료                                          |
| 파일 inventory           | `inventories/src_file_inventory.txt`                                                                                    | 완료                                          |
| ImGui 사용 inventory     | `inventories/imgui_usage_inventory.txt`                                                                                 | 완료                                          |
| singleton 사용 inventory | `inventories/singleton_usage_inventory.txt`                                                                             | 완료                                          |
| Host/build contract      | `inventories/host_contract_inventory.md`, `inventories/cmake_build_contract_inventory.md`                             | 완료                                          |
| Embind API inventory     | `inventories/embind_api_inventory.md`                                                                                   | 완료                                          |
| 기준선 로그              | `logs/static_scan_baseline.log`, `logs/build_web_baseline.log`, `logs/build_vscode_baseline.log`                    | 완료                                          |
| helper 적용 후 로그      | `logs/regression_scan_after_helpers.log`, `logs/build_web_after_helpers.log`, `logs/build_vscode_after_helpers.log` | 완료                                          |
| smoke checklist          | `smoke_tests/web_smoke_test_checklist.md`, `smoke_tests/vscode_smoke_test_checklist.md`                               | 완료                                          |
| smoke 결과 기록          | `smoke_tests/smoke_test_results.md`                                                                                     | 자동 확인 및 수동 UI smoke 확인 완료          |

## 3. 작업 패키지별 평가

| 작업  | 계획 내용                              | 결과                                                                                                                                                       |
| ----- | -------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------- |
| P0-1  | 작업 디렉터리와 문서 틀 생성           | 완료. Phase 0 산출물 위치와 README가 생성되었다.                                                                                                           |
| P0-2  | 현재`src` 파일 inventory 작성        | 완료. 파일 목록과 CMake source path 계약이 기준선으로 남았다.                                                                                              |
| P0-3  | ImGui 사용 위치 inventory 작성         | 완료.`ImGui::` 직접 호출과 UI trigger 위치가 저장되었다.                                                                                                 |
| P0-4  | Singleton/concrete 의존 inventory 작성 | 완료.`::Instance()` 직접 호출 기준선이 저장되었다.                                                                                                       |
| P0-5  | Build/Host contract inventory 작성     | 완료.`BUILD_TARGET=web`과 `BUILD_TARGET=vscode` 차이가 표와 보존 규칙으로 정리되었다.                                                                  |
| P0-6  | Embind API inventory 작성              | 완료. 외부 host가 호출하는 embind 이름이 기준선으로 고정되었다.                                                                                            |
| P0-7  | 기준선 빌드 실행 및 로그 저장          | 완료. web/vscode 기준선 빌드 로그가 저장되었다. web 기준선은 PowerShell stderr 처리로 종료 코드 표시 이슈가 있었으나 산출물과 로그 기준 빌드는 완료되었다. |
| P0-8  | 수동 smoke test 시나리오 작성          | 완료. checklist와 결과 기록 양식이 작성되었고, 2026/08/11 기준 실제 브라우저/VSCode UI smoke가 수행되었다.                                                  |
| P0-9  | 13장 제안 사항 최소 코드 적용          | 완료.`BuildProfile`, `HostCapabilities`, `MenuVisibilityPolicy`, About Phase 표시가 적용되었다.                                                      |
| P0-10 | Phase 0 회귀 검증                      | 완료. web/vscode 빌드, 핵심 문자열 확인, Docker `/workbench`, VSCode Extension 수동 확인이 모두 수행되었다.                                                |

## 4. 코드 변경 평가

신규 코드 파일:

- `src/platform/build_profile.h`
- `src/platform/host_capabilities.h`
- `src/ui/menu/menu_visibility_policy.h`
- `src/ui/menu/menu_visibility_policy.cpp`

수정 코드 파일:

- `src/app.cpp`
- `CMakeLists.txt`

평가:

- `WB_VSCODE_EXTENSION`과 `WB_USE_PTHREADS` 의미를 `platform` helper로 감쌌다.
- File menu의 browser import 표시 조건을 `ui::menu::MenuVisibilityPolicy`로 분리했다.
- `App::renderAboutPopup()`에 Phase 0 완료 정보와 `platform::BuildProfileName()` 기반 build target 표시가 직접 추가되었다.
- 신규 helper 파일에는 `docs/doxygen_comment_guide.md` 기준의 Doxygen 주석이 추가되었다.
- `src/app.cpp`와 `CMakeLists.txt` 수정 지점에는 Phase 0 리팩터링 의도가 주석으로 남았다.
- 기능 모듈의 본격 이동, embind API 이름 변경, CMake build target 정책 변경은 수행하지 않아 Phase 0 제외 범위를 지켰다.

## 5. 빌드 및 계약 검증 결과

`BUILD_TARGET=web` 최종 확인:

- 로그: `docs/refactoring/phase0/logs/build_web_after_helpers.log`
- `BUILD_TARGET=web`
- `WB_USE_PTHREADS=ON`
- `WASM build completed`
- `build-wasm-output/web/VTK-Workbench.js`: 284,249 bytes
- `build-wasm-output/web/VTK-Workbench.wasm`: 18,922,992 bytes
- `build-wasm-output/web/VTK-Workbench.data`: 18,374,950 bytes
- `VTK-Workbench.js`에 `createViewer` 문자열 존재
- `VTK-Workbench.wasm`에 `Phase 0`, `completed`, `Baseline and Build/Host Contract Freeze`, `Build target` 문자열 존재

`BUILD_TARGET=vscode` 최종 확인:

- 로그: `docs/refactoring/phase0/logs/build_vscode_after_helpers.log`
- `BUILD_TARGET=vscode`
- `WB_USE_PTHREADS=OFF`
- `WASM build completed`
- `build-wasm-output/vscode/VTK-Workbench.js`: 255,226 bytes
- `build-wasm-output/vscode/VTK-Workbench.wasm`: 18,764,928 bytes
- `build-wasm-output/vscode/VTK-Workbench.data`: 18,374,950 bytes
- `VTK-Workbench.js`에 `callMain` 문자열 존재
- `VTK-Workbench.js`에 `onBrowserResize` 문자열 존재
- `VTK-Workbench.wasm`에 `Phase 0`, `completed`, `Baseline and Build/Host Contract Freeze`, `Build target` 문자열 존재

## 6. 완료 정의 충족 여부

| 완료 조건                                                                             | 평가                                                 |
| ------------------------------------------------------------------------------------- | ---------------------------------------------------- |
| `src` 파일 목록, ImGui 사용 위치, singleton 직접 참조 위치 inventory 저장           | 충족                                                 |
| Web/VSCode build target 차이와 host contract 문서화                                   | 충족                                                 |
| embind API 이름 목록 기준선 고정                                                      | 충족                                                 |
| `BUILD_TARGET=web` 빌드 로그 저장                                                   | 충족                                                 |
| `BUILD_TARGET=vscode` 빌드 로그 저장                                                | 충족                                                 |
| web/vscode smoke test checklist와 결과 기록 양식 작성                                 | 충족                                                 |
| `BuildProfile`, `HostCapabilities`, `MenuVisibilityPolicy` 적용                 | 충족                                                 |
| `App::SetInitFontSize()`와 File menu import 표시 조건 helper 적용 및 기존 결과 유지 | 충족                                                 |
| `App::renderAboutPopup()`에서 Phase 0, completed, `BUILD_TARGET` 표시             | 충족. web/vscode 수동 확인에서 표시 확인              |
| 신규/수정 코드 주석 정책 준수                                                         | 충족                                                 |
| P0-9 이후 web 회귀 검증                                                               | 충족                                                 |

## 7. 수동 확인 완료 및 참고 사항

- Docker `/workbench`에서 `About Crystal Viewer` 창을 직접 열어 Phase 표시를 확인했다.
- 실제 브라우저에서 File import 표시, 기본 font preset, import/export host bridge를 클릭 smoke test로 검증했다.
- VSCode/WebView host에서 `_onBrowserResize`, File menu 숨김, extension host file 전달, exportFile postMessage를 수동 확인했다.
- 현재 작업 트리에는 Phase 0 작업과 무관한 기존 삭제 상태의 `src/refactory*.md` 파일들이 있다. 이 평가에서는 해당 삭제 항목을 Phase 0 결과로 보지 않는다.

## 8. Phase 0 이후 전체 기능 수동 확인 체크리스트

목적은 Phase 0 작업 후 사용자-visible 기능이 기존처럼 동작하는지 확인하는 것이다. Phase 0은 기능 구조 이동을 하지 않았으므로, 아래 항목에서 실패가 발생하면 helper 도입, About Phase 표시, build 산출물 교체, host packaging 과정의 회귀 가능성을 우선 확인한다.

### 8.1 수동 확인 공통 조건

- [X] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다.
- [X] Docker 테스트 서버를 실행한다.

```powershell
docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

- [X] 브라우저에서 `http://localhost:3000/workbench`에 접속한다.
- [X] 테스트에 사용할 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF.
- [X] 브라우저 개발자 도구 Console에 치명적인 JavaScript error가 없는지 확인한다.

### 8.2 공통 UI 및 Viewer

- [X] 앱이 기동되고 Viewer canvas가 표시된다.
- [X] `About Crystal Viewer` 창이 열리고 `Phase 0`, `completed`, `Build target: web`이 표시된다.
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
- [X] 생성 후 Viewer, Model Tree, atom list가 서로 동기화된다.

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
- [X] window visibility 저장/복원 key가 기존 설정과 호환된다.

### 8.11 VSCode Extension 수동 확인

- [X] `BUILD_TARGET=vscode` 산출물을 extension `media/`에 복사한다.
- [X] VSIX package를 생성하고 VS Code에 설치한다.
- [X] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 연다.
- [X] `About Crystal Viewer` 창에 `Phase 0`, `completed`, `Build target: vscode`가 표시된다.
- [X] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다.
- [X] 기본 font preset이 Small인지 확인한다.
- [X] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다.
- [X] extension host file 전달 path로 구조 파일이 로드된다.
- [X] export 시 `window.vscodeApi.postMessage({ type: 'exportFile', ... })` 경로가 동작한다.

### 8.12 수동 확인 결과 기록란

| 항목                             | 결과       | 비고 |
| -------------------------------- | ---------- | ---- |
| 수행일                           | 2026/08/11 |      |
| 수행자                           | 미기록     |      |
| web `/workbench` 전체 기능 확인  | 수행       |      |
| VSCode Extension 전체 기능 확인  | 수행       |      |
| 발견 이슈                        | 없음       |      |

## 9. Phase 1 진입 조건 확인

아래 항목은 Phase 1 시작 전 권고 확인 항목이었으며, 2026/08/11 기준 완료되었다.

1. `docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4` 실행 완료.
2. `http://localhost:3000/workbench` 접속 완료.
3. `About Crystal Viewer` 창에서 Phase 0, completed, Build target 표시 확인 완료.
4. web build에서 File menu의 `Open Structure File` 표시 확인 완료.
5. 기본 font preset이 web에서는 Large로 시작하는지 확인 완료.
6. VSCode/WebView build에서 File import menu 숨김, Small font, resize/export bridge 확인 완료.

## 10. 최종 판정

Phase 0은 코드, 문서, 자동 빌드 검증, web `/workbench` 수동 확인, VSCode Extension 수동 확인 기준으로 완료되었다. Phase 1은 본 평가서의 완료 상태와 통합 계획서 11.6절 체크리스트를 기준선으로 착수할 수 있다.
