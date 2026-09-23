# Phase 3 세부 작업 실행 결과 평가서

작성일: 2026-08-13
최종 업데이트: 2026-08-14
평가 대상 계획서: `docs/refactoring/phase3_detailed_work_plan.md`
평가 대상 실행일: 2026-08-13

## 1. 종합 평가

Phase 3의 핵심 목표인 `main.cpp` bootstrap 보호와 web/vscode Emscripten export 계약 고정은 수행되었다. Phase 2 결과 평가서를 기준선으로 삼아 P3-0/P3-1 inventory를 먼저 작성했고, `main.cpp` 실행 순서, web `createViewer` bootstrap, vscode `callMain`/`_onBrowserResize` 계약, embind public API 이름을 before/after 산출물로 문서화했다.

평가 결론은 "Phase 3 완료"이다. 기능 이동이나 runtime wiring 변경은 수행하지 않았고, 코드 변경은 About Phase 정보 갱신과 계약 보존 한글 주석 보강으로 제한했다. `BUILD_TARGET=web` 및 `BUILD_TARGET=vscode` WASM build, Docker `/workbench` HTTP 200 smoke, VSIX package 생성, VS Code extension 설치는 완료되었다. 이후 2026-08-14 사용자 수동 확인 중 콘솔 warning과 Brillouin Zone Plot 진입 시 반복 info 로그가 보고되었으나 기능상 이상은 없는 것으로 확인되었고, 해당 출력의 원인 분석과 후속 개선 방향을 참고사항으로 기록했다. 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인이 완료되었으며, 다른 특이사항은 없다.

## 2. 주요 산출물 평가

| 구분                           | 산출물                                                                        | 평가                                                                                  |
| ------------------------------ | ----------------------------------------------------------------------------- | ------------------------------------------------------------------------------------- |
| Phase 3 문서 디렉터리          | `docs/refactoring/phase3/`                                                  | 완료                                                                                  |
| Phase 3 README                 | `docs/refactoring/phase3/README.md`                                         | 완료                                                                                  |
| before bootstrap 계약          | `inventories/bootstrap_contract_before_phase3.md`                           | 완료                                                                                  |
| before bootstrap 순서          | `inventories/bootstrap_sequence_before_phase3.md`                           | 완료                                                                                  |
| before CMake export 계약       | `inventories/cmake_export_contract_before_phase3.txt`                       | 완료                                                                                  |
| before embind API              | `inventories/embind_api_before_phase3.txt`                                  | 완료                                                                                  |
| before host bridge touchpoints | `inventories/host_bridge_touchpoints_before_phase3.md`                      | 완료                                                                                  |
| after bootstrap 계약           | `inventories/bootstrap_contract_after_phase3.md`                            | 완료                                                                                  |
| after CMake export 계약        | `inventories/cmake_export_contract_after_phase3.txt`                        | 완료                                                                                  |
| after embind API               | `inventories/embind_api_after_phase3.txt`                                   | 완료                                                                                  |
| after host bridge touchpoints  | `inventories/host_bridge_touchpoints_after_phase3.md`                       | 완료                                                                                  |
| static scan 로그               | `logs/static_scan_before_phase3.log`, `logs/static_scan_after_phase3.log` | 완료                                                                                  |
| dependency boundary scan 로그  | `logs/dependency_boundary_scan_after_phase3.log`                            | 완료. 신규 application/domain 대상 결과는`(no matches)`                             |
| build 로그                     | `logs/build_web_phase3.log`, `logs/build_vscode_phase3.log`               | 완료                                                                                  |
| Docker smoke 로그              | `logs/docker_workbench_phase3.log`                                          | 완료                                                                                  |
| VSCode extension 로그          | `logs/vscode_extension_package_phase3.log`                                  | 완료                                                                                  |
| smoke checklist                | `smoke_tests/manual_checklist_phase3.md` 및 본 문서 8절                     | 작성 완료. 실제 UI 클릭 확인 완료. 콘솔 참고사항 원인 분석 기록. 추가 특이사항 없음   |
| Phase 3 결과 평가서            | `docs/refactoring/phase3_detailed_work_result.md`                           | 완료                                                                                  |

## 3. 작업 패키지별 평가

| 작업  | 계획 내용                          | 결과                                                                                                                                                                          |
| ----- | ---------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| P3-0  | 기준선 준비 및 보호 규칙 확인      | 완료. 통합 계획의 Phase 3/11.5/11.6 기준과 Phase 2 결과 평가서를 확인했고 기존 사용자 변경은 되돌리지 않았다.                                                                 |
| P3-1  | Phase 3 시작 기준선 inventory 작성 | 완료. bootstrap 계약, 실행 순서, CMake export, embind API, host bridge touchpoint, static scan을 저장했다.                                                                    |
| P3-2  | bootstrap 실행 순서 문서화         | 완료.`bootstrap_sequence_before_phase3.md`에 `main.cpp` 순서를 단계별로 고정했다.                                                                                         |
| P3-3  | bootstrap/export 계약 주석 보강    | 완료.`main.cpp`, `vscode_webview_bridge.cpp`, `CMakeLists.txt`에 계약 보존 한글 주석만 추가했다.                                                                        |
| P3-4  | About Phase 정보 갱신              | 완료. About popup이 Phase 3, completed, Main Bootstrap Protection을 표시하도록 갱신했다.                                                                                      |
| P3-5  | after inventory 및 정적 scan       | 완료. before/after CMake export와 embind API가 동일함을 기록했고`git diff --check` exit code 0을 확인했다.                                                                  |
| P3-6  | web build smoke                    | 완료. web WASM build, artifact 문자열 확인, Docker image build,`/workbench` HTTP 200 확인을 수행했다.                                                                       |
| P3-7  | vscode build 및 extension smoke    | 완료. vscode WASM build,`callMain`/`onBrowserResize` 문자열 확인, extension media 복사, VSIX package 생성, VS Code 설치를 수행했다.                                       |
| P3-8  | 전체 기능 수동 확인 체크리스트     | 완료. Phase 1 기준 항목을 Phase 3용으로 반영했고 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인 완료 및 추가 특이사항 없음을 기록했다.                         |
| P3-9  | Phase 3 결과 평가서 작성           | 완료. 본 문서를 작성했다.                                                                                                                                                     |
| P3-10 | 최종 자체 평가                     | 완료.`git diff --check`, Phase 3 문자열, build/export 산출물을 확인했다.                                                                                                    |

## 4. 코드 변경 평가

수정 코드 파일:

- `CMakeLists.txt`
- `src/app.cpp`
- `src/main.cpp`
- `src/platform/vscode_webview_bridge.cpp`

평가:

- `src/app.cpp` About popup의 Phase 정보가 `Phase 3`, `completed`, `Main Bootstrap Protection`, `main.cpp bootstrap and Emscripten export contracts protected`로 갱신되었다.
- `src/main.cpp` 실행 순서와 runtime wiring은 변경하지 않았고, `RegisterVscodeResizeWindow(window)` 호출 위치와 main loop 순서 보호 주석만 보강했다.
- `src/platform/vscode_webview_bridge.cpp`는 C linkage, `EMSCRIPTEN_KEEPALIVE`, `WB_VSCODE_EXTENSION` guard, resize 갱신 순서를 변경하지 않았고 계약 주석만 보강했다.
- `CMakeLists.txt`는 web/vscode export option 값을 변경하지 않았고, 보호 계약 설명 주석만 추가했다.
- `src/bind_function.cpp`는 수정하지 않아 embind public API 이름을 유지했다.
- 기능 이동, 새 runtime wrapper, main loop 추출, host bootstrap 변경은 수행하지 않았다.
- `CMakeLists_0.0.4.txt`는 보존본이므로 수정하지 않았다.

## 5. 빌드 및 계약 검증 결과

`BUILD_TARGET=web` 최종 확인:

- 로그: `docs/refactoring/phase3/logs/build_web_phase3.log`
- `BUILD_TARGET=web`
- `WB_USE_PTHREADS=ON`
- `WASM build completed`
- `build-wasm-output/web/VTK-Workbench.js`: 284,249 bytes
- `build-wasm-output/web/VTK-Workbench.wasm`: 18,922,932 bytes
- `build-wasm-output/web/VTK-Workbench.data`: 18,374,950 bytes
- `VTK-Workbench.js`에 `createViewer` 문자열 존재
- CMake web branch에 `EXPORTED_RUNTIME_METHODS=['FS','WORKERFS']`, `EXPORT_NAME='createViewer'` 존재
- `VTK-Workbench.wasm`에 `Phase 3`, `completed`, `Main Bootstrap Protection`, `Build target`, `main.cpp bootstrap and Emscripten export contracts protected` 문자열 존재
- Docker image `crystalviewer-nextjs:0.0.4` build 완료
- `http://localhost:3000/workbench` HTTP 200 확인 후 test container 정리 완료

`BUILD_TARGET=vscode` 최종 확인:

- 로그: `docs/refactoring/phase3/logs/build_vscode_phase3.log`
- `BUILD_TARGET=vscode`
- `WB_USE_PTHREADS=OFF`
- `WASM build completed`
- `build-wasm-output/vscode/VTK-Workbench.js`: 255,227 bytes
- `build-wasm-output/vscode/VTK-Workbench.wasm`: 18,764,921 bytes
- `build-wasm-output/vscode/VTK-Workbench.data`: 18,374,950 bytes
- `VTK-Workbench.js`에 `callMain` 문자열 존재
- `VTK-Workbench.js`에 `onBrowserResize` 문자열 존재
- CMake vscode branch에 `_onBrowserResize`, `EXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain` 존재
- `VTK-Workbench.wasm`에 `Phase 3`, `completed`, `Main Bootstrap Protection`, `Build target`, `main.cpp bootstrap and Emscripten export contracts protected` 문자열 존재

VSCode Extension 최종 확인:

- 로그: `docs/refactoring/phase3/logs/vscode_extension_package_phase3.log`
- extension root: `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`
- vscode build 산출물을 extension `media/`에 복사 완료
- `vsce.cmd package` 성공
- VSIX: `crystal-viewer-0.0.4.vsix`, 129,677,622 bytes
- `code.cmd --install-extension ... --force` 성공
- 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4` 확인

## 6. 완료 정의 충족 여부

| 완료 조건                                                                          | 평가                                                                                                                      |
| ---------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------- |
| Phase 3 기준선 inventory가`docs/refactoring/phase3/inventories/`에 작성되어 있음 | 충족                                                                                                                      |
| `main.cpp` bootstrap 실행 순서가 문서화되어 있음                                 | 충족                                                                                                                      |
| Phase 3 후`main.cpp` 실행 순서가 Phase 3 전과 동일함                             | 충족                                                                                                                      |
| web/vscode CMake export option before/after가 동일함                               | 충족                                                                                                                      |
| embind public 함수 이름 before/after가 동일함                                      | 충족                                                                                                                      |
| `_onBrowserResize` C linkage, `EMSCRIPTEN_KEEPALIVE`, export 이름 유지         | 충족                                                                                                                      |
| resize window pointer가 VSCode build에서만 컴파일됨                                | 충족                                                                                                                      |
| web build`createViewer` 계약 유지                                                | 충족                                                                                                                      |
| vscode build`callMain` 계약 유지                                                 | 충족                                                                                                                      |
| About popup에 Phase 3 completed 정보 반영                                          | 충족. 산출물 문자열 확인 완료                                                                                             |
| `BUILD_TARGET=web` build 성공                                                    | 충족                                                                                                                      |
| Docker`/workbench` HTTP smoke 성공                                               | 충족                                                                                                                      |
| `BUILD_TARGET=vscode` build 성공                                                 | 충족                                                                                                                      |
| VSIX package 생성 및 VS Code 설치 성공                                             | 충족                                                                                                                      |
| Phase 1 기준 전체 기능 수동 확인 체크리스트 반영                                   | 충족                                                                                                                      |
| 실제 web/vscode UI 수동 확인 완료                                                  | 충족. 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인 완료. 다른 특이사항 없음                        |
| `phase3_detailed_work_result.md` 작성                                            | 충족                                                                                                                      |

## 7. 수동 확인 완료 및 참고 사항

- Docker image `crystalviewer-nextjs:0.0.4`를 빌드하고 `http://localhost:3000/workbench` HTTP 200 응답을 확인했다.
- VSCode extension `media/`에 vscode WASM 산출물을 복사하고 VSIX package를 생성한 뒤 VS Code에 설치했다.
- VS Code 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4`를 확인했다.
- 2026-08-14 사용자 수동 확인 중 Crystal Viewer 진입 초반에 `VTK-Workbench.js` preload resource가 window load 이후 몇 초 내 사용되지 않았다는 브라우저 console warning이 보고되었다. 기능상 이상은 없었다.
  - Crystal Viewer 진입 초반 preload warning의 원인은 `app/workbench/page.tsx`의 Next.js `Script`가 `src={`/wasm/VTK-Workbench.js?v=${new Date().getTime()}`}` 형태로 render 시점마다 새 URL을 생성하는 구조로 분석된다. `strategy="afterInteractive"` script preload 대상 URL과 실제 실행/재렌더 이후 URL이 서로 다른 query string을 가질 수 있고, 브라우저는 이를 별개 resource로 취급하므로 먼저 preload된 `VTK-Workbench.js?v=...`가 window load 이후 곧바로 사용되지 않았다는 warning을 출력할 수 있다.
  - preload warning은 WASM bootstrap 실패가 아니라 cache-busting URL 생성 방식과 Next.js script preload timing이 맞물린 console warning이다. 실제 `createViewer(moduleConfig)`가 최종적으로 호출되어 module이 초기화되므로 기능상 이상은 없었다. 권장 해결방안은 render 중 `new Date().getTime()`을 직접 호출하지 않고 페이지 생명주기 동안 고정된 script URL을 사용하거나, runtime timestamp query 대신 build version/file hash 기반 cache invalidation으로 전환하는 것이다.
- 2026-08-14 사용자 수동 확인 중 Brillouin Zone Plot 창 진입 시 `Lattice Type Detection - Cell Parameters`, lattice vectors, cell parameters 관련 `[info]` 로그가 console에 반복 출력되는 현상이 보고되었다. 기능상 이상은 없었다.
  - 반복 로그 원인은 `BZPlotUI::render()`가 Brillouin Zone Plot 창이 열린 동안 매 frame `renderSpecialPointsTable()`을 호출하고, 해당 함수가 매번 `SpecialPointsDatabase::detectLatticeType(cellInfo.matrix)`를 호출하는 구조이다. `detectLatticeType()` 내부에는 lattice vector와 cell parameter를 출력하는 진단용 `SPDLOG_INFO`가 포함되어 있으므로, 창 렌더링 주기마다 동일한 `[info]` 로그가 반복된다.
  - 해결방안은 로그 억제가 아니라 Brillouin Zone Plot 창 생명주기 기준으로 lattice type과 special points를 cache하는 것이다. 창 진입 또는 첫 render 시 `detectLatticeType()`을 1회만 실행해 `m_cachedLatticeType`, `m_cachedSpecialPoints`, `m_latticeTypeCacheValid` 같은 상태에 보관하고, 이후 table 렌더링과 `All` band path 해석은 cache 값을 재사용한다. 창 close/reopen 시 cache를 무효화하고, 향후 cell matrix 변경 기능이 추가되면 구조 파일 load, Bravais lattice 적용, cell 직접 편집 같은 변경 이벤트에서 별도 invalidation 함수를 호출하도록 확장한다.
- 본 원인 분석과 해결방안 기록은 문서 보강만 수행한 것이다. Phase 3 산출 코드에는 기능 이동, runtime wiring 변경, `VTK-Workbench.js` script URL 안정화, Brillouin Zone Plot cache 구현을 적용하지 않았다.
- 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인이 완료되었고, 위 콘솔 참고사항 외 다른 특이사항은 없다.
- VS Code CLI 설치 중 Node `DEP0169 url.parse()` deprecation warning이 stderr로 출력되었으나 설치 명령 exit code는 0이었다.
- Docker Next.js build 중 `npm audit`가 high severity vulnerability 3건을 보고했다. 이는 Phase 3 bootstrap 보호 범위 밖이므로 수정하지 않았다.
- `git diff --check`는 exit code 0이었다. 출력은 Windows line ending 변환 경고만 포함했다.
- `static_scan_*`의 resize callback scan은 `extern` 패턴 때문에 `src/atoms/domain/cell_manager.h`의 `extern CellInfo`를 함께 표시한다. 이는 `_onBrowserResize` executable touchpoint가 아니며 회귀로 보지 않는다.

## 8. Phase 3 이후 전체 기능 수동 확인 체크리스트

목적은 Phase 3 작업 후 사용자-visible 기능이 기존처럼 동작하는지 확인하는 것이다. Phase 3는 기능 이동 없이 `main.cpp` bootstrap과 Emscripten export 계약을 문서화/보호하는 단계이므로, 아래 항목에서 실패가 발생하면 About Phase 표시, build 산출물 교체, Docker/VSCode extension packaging 과정을 우선 확인한다.

8.1~8.12의 수동 테스트 항목 구성은 Phase 1 결과 평가서의 수동 테스트 항목을 그대로 반영하며, `About`의 Phase 번호와 수행 결과 기록만 Phase 3 기준으로 갱신한다.

제외 기준: `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 리팩터링 이전 `0.0.4` 기준본에서도 재현된 기존 오동작이므로, Phase 3 회귀 체크리스트와 향후 Phase 체크리스트에서는 제외한다.

추가 제외 기준: `window visibility 저장/복원 key가 기존 설정과 호환된다` 항목은 `/settings/window_visibility.ini`에 직접 접근하거나 legacy key를 주입해 확인해야 하는데, 현재 수동 검증 환경에서는 해당 파일에 접근할 방법이 없으므로 Phase 3 회귀 체크리스트와 향후 Phase 체크리스트에서는 제외한다.

### 8.1 수동 확인 공통 조건

- [X] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다.
- [X] Docker 테스트 서버를 실행하고 `/workbench` HTTP 200을 확인한다.

```powershell
docker run --rm -p 3000:3000 --name crystalviewer-test-phase3 crystalviewer-nextjs:0.0.4
```

- [X] 브라우저에서 `http://localhost:3000/workbench`에 접속해 실제 UI를 연다.
- [X] 테스트에 사용할 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF. (`examples/` 하위 파일 확인)
- [X] 브라우저 개발자 도구 Console에 치명적인 JavaScript error가 없는지 확인한다. `VTK-Workbench.js` preload warning과 Brillouin Zone Plot 진입 시 반복 `[info]` 로그는 7절에 원인 분석을 남긴 참고사항이며, 기능상 이상 및 추가 특이사항은 없다.

### 8.2 공통 UI 및 Viewer

- [X] 앱이 기동되고 Viewer canvas가 표시된다.
- [X] `About Crystal Viewer` 창이 열리고 `Phase 3`, `completed`, `Build target: web`이 표시된다. 산출물 문자열 확인은 완료했다.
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

- [X] Brillouin Zone Plot 창이 열린다. 진입 시 lattice type/cell parameter `[info]` 로그 반복 출력은 7절에 원인 분석을 남긴 참고사항이며, 기능상 이상은 없다.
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
- [X] `About Crystal Viewer` 창에 `Phase 3`, `completed`, `Build target: vscode`가 표시된다. 산출물 문자열 확인은 완료했다.
- [X] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다.
- [X] 기본 font preset이 Small인지 확인한다.
- [X] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다.
- [X] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드된다.
- [X] VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

### 8.12 수동 확인 결과 기록란

| 항목                                  | 결과                               | 비고                                                                                                                                                 |
| ------------------------------------- | ---------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------- |
| 수행일                                | 2026/08/13, 2026/08/14             | 2026/08/13 Phase 3 자동/CLI/Docker/VSIX 검증 수행. 2026/08/14 실제 web/vscode UI 클릭 기반 전체 수동 확인 완료                                       |
| 수행자                                | 사용자, Codex                      | 사용자가 전체 수동 확인 완료 및 다른 특이사항 없음을 확인했고, Codex가 결과 평가서를 갱신                                                            |
| web`/workbench` HTTP smoke          | 수행                               | Docker container에서`http://localhost:3000/workbench` HTTP 200 확인                                                                                |
| web`/workbench` 전체 기능 UI 확인   | 수행                               | 8.1~8.10 항목 통과. 콘솔 참고사항 외 추가 특이사항 없음                                                                                              |
| VSCode Extension package/install 확인 | 수행                               | VSIX 생성 및 설치 완료.`kisti-edison.crystal-viewer@0.0.4` 확인                                                                                    |
| VSCode Extension 전체 기능 UI 확인    | 수행                               | 8.11 항목 통과. 특이사항 없음                                                                                                                        |
| 제외 항목                             | 제외                               | `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 기존 오동작. `window_visibility.ini` key 호환성은 접근 경로가 없어 제외 |
| 발견 이슈                             | 없음                               | 수동 확인 기준 기능 이상 및 추가 특이사항 없음. 콘솔 warning/info 로그는 7절에 원인 분석과 후속 개선 후보로 기록                                    |
| Phase 3 회귀 판정                     | 없음                               | 계약 scan, web/vscode build, Docker HTTP, VSIX package/install 및 실제 UI 확인 기준 Phase 3 변경으로 인한 신규 회귀는 발견되지 않음                 |

## 9. Phase 4 진입 조건 확인

아래 항목은 Phase 4 시작 전 권고 확인 항목이다.

1. Phase 3 결과 평가서가 작성되었다.
2. `main.cpp` bootstrap 실행 순서 before/after가 동일하다.
3. web build의 `createViewer` 계약이 유지된다.
4. vscode build의 `callMain`, `_onBrowserResize` 계약이 유지된다.
5. `bind_function.cpp` embind 함수 이름이 유지된다.
6. About popup은 Phase 3 completed를 표시한다.
7. web/vscode build, Docker `/workbench`, VSIX package/install이 완료되었다.
8. Phase 1 기준 전체 기능 수동 확인 체크리스트가 Phase 3 결과에 반영되었다.
9. 실제 브라우저와 VS Code WebView의 전체 기능 수동 클릭 검증을 완료했고 다른 특이사항은 없다. 콘솔 warning/info 로그는 기능 회귀가 아닌 참고사항으로 원인 분석과 후속 개선 후보를 기록했다.

## 10. 최종 판정

Phase 3는 코드, 문서, inventory, 정적 scan, web/vscode WASM build, Docker `/workbench` HTTP smoke, VSCode Extension package/install, 실제 브라우저와 VS Code WebView UI 수동 확인 기준으로 완료되었다. 기존 실행 경로와 host/export/embind 계약은 보존되었다. 기능 이동이나 runtime wiring 변경은 수행하지 않았으며, About popup은 Phase 3 completed 정보를 포함한다. 2026-08-14 사용자 수동 확인에서 기능상 이상 및 다른 특이사항은 없었다. Crystal Viewer 진입 초반 preload warning과 Brillouin Zone Plot 진입 시 반복 info 로그는 기능 회귀가 아닌 참고사항으로 원인 분석과 후속 개선 후보를 기록했다.
