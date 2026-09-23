# Phase 5 이후 전체 기능 수동 확인 체크리스트

작성일: 2026-08-21
수동 확인 완료일: 2026-08-21

목적은 Phase 5 File 기능 책임 분리 이후 사용자-visible 기능이 Phase 4 기준과 동일하게 동작하는지 확인하는 것이다. 8.1~8.12 항목 구성은 Phase 1 결과 평가서의 수동 테스트 항목을 따르며, About Phase 번호와 File 기능 세부 확인만 Phase 5 기준으로 갱신한다.

수동 확인 결과: 2026-08-21 사용자 실제 web `/workbench` 및 VSCode Extension UI 클릭 확인을 완료했다. 특이사항 및 신규 이슈는 없다.

제외 기준: `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 Phase 4 결과 평가서에서 기존 오동작으로 분리되어 있으므로 Phase 5 회귀로 판정하지 않는다.

## 8.1 수동 확인 공통 조건

- [X] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다.
- [X] Docker 테스트 서버를 실행하고 `/workbench` HTTP 200을 확인한다.
- [X] `BUILD_TARGET=vscode` 산출물을 최신 상태로 준비한다.
- [X] vscode 산출물을 VSCode extension `media/`에 복사한다.
- [X] VSIX package를 생성하고 VS Code에 설치한다.

확인 로그:

- `docs/refactoring/phase5/logs/build_web_phase5.log`
- `docs/refactoring/phase5/logs/build_vscode_phase5.log`
- `docs/refactoring/phase5/logs/docker_workbench_phase5.log`
- `docs/refactoring/phase5/logs/vscode_extension_package_phase5.log`

## 8.2 공통 UI 및 Viewer

- [X] web/vscode WASM 산출물에 `Phase 5`, `completed`, `File Feature Separation`, `Build target` 문자열이 포함된다.
- [X] 앱이 기동되고 Viewer canvas가 표시된다.
- [X] `About Crystal Viewer` 창이 열리고 `Phase 5`, `completed`, `Build target: web`이 표시된다.
- [X] Viewer가 빈 scene 상태에서도 렌더링 오류 없이 유지된다.
- [X] 구조 파일 로드 후 pan, rotate, zoom이 동작한다.
- [X] Viewer resize 후 canvas, ImGui layout, viewport가 깨지지 않는다.
- [X] toolbar의 display mode, projection mode, orientation 관련 조작이 기존처럼 동작한다.

## 8.3 File 메뉴

- [X] web build에서 File 메뉴의 `Open Structure File` 항목이 표시되는 조건이 유지된다.
- [X] VSCode/WebView build에서 File 메뉴의 browser import 항목이 숨겨지는 조건이 유지된다.
- [X] generated/source scan에서 `handleStructureFile`, `handleXSFGridFile`, `loadArrayBuffer`, `writeChunk`, `download_text_file`, `exportFile` 계약 문자열을 확인했다.
- [X] XSF structure import가 성공하고 Model Tree와 Viewer가 갱신된다.
- [X] XSF `DATAGRID_3D` import가 성공하고 Charge Density/Volume entry와 ATOMS/cell popup 흐름이 유지된다.
- [X] CIF import가 성공하고 atom/cell 정보가 표시된다.
- [X] MOL import가 성공한다.
- [X] POSCAR 또는 CONTCAR import가 성공한다.
- [X] FDF import가 성공한다.
- [X] CHGCAR import 시 관련 confirm/popup 흐름이 기존처럼 동작한다.
- [X] unsupported file import 실패 popup과 cleanup이 동작한다.
- [X] `Export XSF/CIF/MOL` browser download fallback이 기존처럼 동작한다.
- [X] web export 저장 위치 동작은 리팩토링 이전 버전과 동일하다. Chrome 시크릿 모드는 저장 위치 선택 popup이 표시되고, 기본 Chrome profile은 Downloads 폴더로 자동 저장된다.

## 8.4 Build 메뉴

- [X] Periodic Table 또는 Add atoms 관련 창이 열린다.
- [X] 원자 추가, 선택, 삭제가 동작한다.
- [X] Crystal Templates 창이 열린다.
- [X] Bravais lattice template 생성이 동작한다.

## 8.5 Edit 메뉴

- [X] Created Atoms 창이 열린다.
- [X] Atom 편집 값 변경이 Viewer와 Model Tree에 반영된다.
- [X] Bonds Management 창이 열린다.
- [X] bond 생성, 갱신, 삭제 또는 visibility 조작이 동작한다.
- [X] Cell Information 창이 열린다.
- [X] cell parameter 변경 또는 표시값 갱신이 기존처럼 동작한다.

## 8.6 Measurement 메뉴

- [X] Distance mode 진입과 측정 결과 표시가 동작한다.
- [X] Angle mode 진입과 측정 결과 표시가 동작한다.
- [X] Dihedral mode 진입과 측정 결과 표시가 동작한다.
- [X] Geometric Center 측정이 동작한다.
- [X] Center of Mass 측정이 동작한다.
- [X] 측정 label, overlay actor, visibility toggle, clear 동작이 유지된다.
- [X] 측정 mode 해제 후 Viewer 일반 interaction이 정상으로 돌아온다.

## 8.7 Data 메뉴

- [X] Charge Density Viewer가 열린다.
- [X] CHGCAR grid load 후 Isosurface 표시가 동작한다.
- [X] Surface, Volumetric, Plane 표시 mode가 동작한다.
- [X] 2D Slice Viewer가 열린다.
- [X] Magnetization Arrow Viewer가 열린다.
- [X] volume window/level 또는 iso value 조작이 Viewer에 반영된다.

## 8.8 Utilities 메뉴

- [X] Brillouin Zone Plot 창이 열린다.
- [X] special point 선택 또는 path 입력 UI가 동작한다.
- [X] BZ actor 생성, 갱신, 삭제가 Viewer에 반영된다.

Phase 3 참고사항: Brillouin Zone Plot 창 진입 시 lattice type/cell parameter `[info]` 로그가 반복 출력될 수 있다. 이는 Phase 5 범위 밖 참고사항이며 기능상 이상으로 판정하지 않는다.

## 8.9 Settings 메뉴

- [X] Color style 변경이 즉시 적용된다.
- [X] Font Size 변경이 적용되고 localStorage 저장/복원 흐름이 유지된다.
- [X] web build의 초기 font preset이 Large인지 확인한다.
- [X] node tooltip, FPS overlay, background color, full screen 관련 설정이 기존처럼 동작한다.

## 8.10 Windows 메뉴와 Layout

- [X] Viewer, Model Tree, Build/Edit/Data 계열 window visibility toggle이 동작한다.
- [X] layout preset 적용 후 주요 창 위치가 깨지지 않는다.
- [X] reset docking 또는 reset window geometry가 동작한다.
- [X] menu에서 창을 다시 열 때 focus 이동이 동작한다.

## 8.11 VSCode Extension 수동 확인

- [X] `BUILD_TARGET=vscode` 산출물을 extension `media/`에 복사한다.
- [X] VSIX package를 생성하고 VS Code에 설치한다.
- [X] VS Code 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4`를 확인한다.
- [X] vscode WASM 산출물에 `Phase 5`, `completed`, `File Feature Separation`, `Build target` 문자열이 포함된다.
- [X] vscode generated JS 산출물에 `callMain`, `_onBrowserResize`, `onBrowserResize`, `window.vscodeApi`, `exportFile` 문자열이 포함된다.
- [X] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 연다.
- [X] `About Crystal Viewer` 창에 `Phase 5`, `completed`, `Build target: vscode`가 표시된다.
- [X] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다.
- [X] 기본 font preset이 Small인지 확인한다.
- [X] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다.
- [X] VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

## 8.12 수동 확인 결과 기록란

| 항목                                  | 결과       | 비고                                                                                   |
| ------------------------------------- | ---------- | -------------------------------------------------------------------------------------- |
| 수행일                                | 2026-08-21 | Codex 자동/CLI/Docker/VSIX 검증 및 사용자 실제 UI 확인 완료                            |
| 수행자                                | 사용자, Codex | 사용자가 실제 browser/VS Code WebView 클릭 확인을 완료함                              |
| web `/workbench` HTTP smoke           | 수행       | Docker container에서 `http://localhost:3005/workbench` HTTP 200 확인                   |
| web `/workbench` 전체 기능 UI 확인    | 수행       | 8.2~8.10 항목 통과, 특이사항 없음                                                      |
| VSCode Extension package/install 확인 | 수행       | VSIX 생성 및 설치 완료, `kisti-edison.crystal-viewer@0.0.4` 확인                       |
| VSCode Extension 전체 기능 UI 확인    | 수행       | 8.11 항목 통과, 특이사항 없음                                                          |
| File import/export 상세 UI 확인       | 수행       | smoke matrix 항목 통과, web export 저장 위치 동작은 Chrome profile 설정 차이로 판정    |
| 제외 항목                             | 제외       | `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 기존 오동작     |
| 발견 이슈                             | 없음       | 특이사항 없음                                                                          |
| Phase 5 회귀 판정                     | 없음       | 자동/CLI 및 실제 UI 기준 신규 회귀 없음                                                |
