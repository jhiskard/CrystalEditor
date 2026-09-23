# Phase 11-5 Phase 1 Baseline Manual Checklist

작성일: 2026-08-28

기준: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md` 11.6 전체 기능 수동 확인 체크리스트.

## 11.6.1 수동 확인 공통 조건

- [x] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다.
- [x] Docker 테스트 서버를 실행하고 `/workbench` HTTP 200을 확인한다.
- [ ] 브라우저에서 `http://localhost:3000/workbench` 또는 Phase 11-5 테스트 포트에 접속해 실제 UI를 연다.
- [ ] 테스트에 사용할 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF.
- [ ] 브라우저 개발자 도구 Console에 치명적인 JavaScript error가 없는지 확인한다. FAIL: 일반 XSF import 중 `worker sent an error`, `Uncaught 37209904` 확인.

## 11.6.2 공통 UI 및 Viewer

- [ ] 앱이 기동되고 Viewer canvas가 표시된다.
- [ ] `About Crystal Viewer` 창이 열리고 `Phase 11-5`, `not completed; manual UI pending`, `Build target: web`이 표시된다.
- [ ] Viewer가 빈 scene 상태에서도 렌더링 오류 없이 유지된다.
- [ ] 구조 파일 로드 후 pan, rotate, zoom이 동작한다.
- [ ] Viewer resize 후 canvas, ImGui layout, viewport가 깨지지 않는다.
- [ ] toolbar의 display mode, projection mode, orientation 관련 조작이 기존처럼 동작한다.

## 11.6.3 File 메뉴

- [ ] web build에서 File 메뉴의 `Open Structure File` 항목이 표시된다.
- [ ] XSF structure import가 성공하고 Model Tree와 Viewer가 갱신된다. FAIL: 일반 XSF import 중 web worker error와 progress popup 정지 확인.
- [ ] CIF import가 성공하고 atom/cell 정보가 표시된다.
- [ ] MOL import가 성공한다.
- [ ] POSCAR 또는 CONTCAR import가 성공한다.
- [ ] FDF import가 성공한다.
- [ ] CHGCAR 또는 grid 포함 파일 import 시 관련 confirm/popup 흐름이 기존처럼 동작한다.
- [ ] import 실패 파일을 열었을 때 warning 또는 failure popup이 표시되고 앱이 계속 동작한다.
- [ ] Export Structure의 XSF export가 동작한다.
- [ ] Export Structure의 CIF export가 동작한다.
- [ ] Export Structure의 MOL export가 동작한다.
- [ ] browser download fallback으로 파일이 저장된다.

## 11.6.4 Build 메뉴

- [ ] Periodic Table 또는 Add atoms 관련 창이 열린다.
- [ ] 원자 추가, 선택, 삭제가 동작한다.
- [ ] Crystal Templates 창이 열린다.
- [ ] Bravais lattice template 생성이 동작한다.

## 11.6.5 Edit 메뉴

- [ ] Created Atoms 창이 열린다.
- [ ] Atom 편집 값 변경이 Viewer와 Model Tree에 반영된다.
- [ ] Bonds Management 창이 열린다.
- [ ] bond 생성, 갱신, 삭제 또는 visibility 조작이 동작한다.
- [ ] Cell Information 창이 열린다.
- [ ] cell parameter 변경 또는 표시값 갱신이 기존처럼 동작한다.

## 11.6.6 Measurement 메뉴

- [ ] Distance mode 진입과 측정 결과 표시가 동작한다.
- [ ] Angle mode 진입과 측정 결과 표시가 동작한다.
- [ ] Dihedral mode 진입과 측정 결과 표시가 동작한다.
- [ ] Geometric Center 측정이 동작한다.
- [ ] Center of Mass 측정이 동작한다.
- [ ] 측정 label, overlay actor, visibility toggle, clear 동작이 유지된다.
- [ ] 측정 mode 해제 후 Viewer 일반 interaction이 정상으로 돌아온다.

## 11.6.7 Data 메뉴

- [ ] Charge Density Viewer가 열린다.
- [ ] CHGCAR grid load 후 Isosurface 표시가 동작한다.
- [ ] Surface, Volumetric, Plane 표시 mode가 동작한다.
- [ ] 2D Slice Viewer가 열린다.
- [ ] Magnetization Arrow Viewer가 열린다.
- [ ] volume window/level 또는 iso value 조작이 Viewer에 반영된다.

## 11.6.8 Utilities 메뉴

- [ ] Brillouin Zone Plot 창이 열린다.
- [ ] special point 선택 또는 path 입력 UI가 동작한다.
- [ ] BZ actor 생성, 갱신, 삭제가 Viewer에 반영된다. FAIL: BZ mode에서 Crystal Mode 복귀 시 Unit Cell이 다시 표시되지 않음.

## 11.6.9 Settings 메뉴

- [ ] Color style 변경이 즉시 적용된다.
- [ ] Font Size 변경이 적용되고 localStorage 저장/복원 흐름이 유지된다.
- [ ] web build의 초기 font preset이 Large인지 확인한다.
- [ ] node tooltip, FPS overlay, background color, full screen 관련 설정이 기존처럼 동작한다.

## 11.6.10 Windows 메뉴와 Layout

- [ ] Viewer, Model Tree, Mesh Detail, Mesh Group, Build/Edit/Data 계열 window visibility toggle이 동작한다.
- [ ] layout preset 적용 후 주요 창 위치가 깨지지 않는다.
- [ ] reset docking 또는 reset window geometry가 동작한다.
- [ ] menu에서 창을 다시 열 때 focus 이동이 동작한다.

## 11.6.11 VSCode Extension 수동 확인

- [x] `BUILD_TARGET=vscode` 산출물을 extension `media/`에 복사한다.
- [x] VSIX package를 생성하고 VS Code에 설치한다.
- [ ] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 연다.
- [ ] `About Crystal Viewer` 창에 `Phase 11-5`, `not completed; manual UI pending`, `Build target: vscode`가 표시된다.
- [ ] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다.
- [ ] 기본 font preset이 Small인지 확인한다.
- [ ] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다.
- [ ] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드된다.
- [ ] VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

## 11.6.12 수동 확인 결과 기록란

| 항목 | 결과 | 비고 |
| --- | --- | --- |
| 수행일 | 2026-08-28 | 자동/계약 검증 수행일 |
| 수행자 | Codex | 실제 Browser/VSCode WebView 클릭은 수행하지 못함 |
| web `/workbench` HTTP smoke | 통과 | `docs/refactoring/phase11/logs/phase11_5_docker_workbench_smoke_after_about_update.txt` |
| web `/workbench` 전체 기능 UI 확인 | 실패 | 일반 XSF import worker error/progress 정지와 BZ->Crystal Unit Cell 미표시 확인 |
| VSCode Extension package/install 확인 | 통과 | `docs/refactoring/phase11/logs/phase11_5_vscode_extension_package_after_about_update.txt`, `phase11_5_vscode_extension_install_after_about_update.txt`, `phase11_5_vscode_extension_list_after_about_update.txt` |
| VSCode Extension 전체 기능 UI 확인 | 미수행 | VSCode WebView 실제 조작 필요 |
| 제외 항목 | 제외 | `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 기존 오동작. `window_visibility.ini` key 직접 주입은 source-level registry 확인으로 대체 |
| 발견 이슈 | 있음 | `P11-BLOCKER-FILE-XSF-01`, `P11-BLOCKER-BZ-01` |
| Phase 회귀 판정 | blocked | 두 blocker 종료 전 Phase 11 completed 판정 불가 |

## Phase 11-5 판정 영향

자동/계약 검증은 통과했고 About은 `Phase 11-5` 수행 및 수동 UI 검증 대기 상태를 표시한다. 다만 실제 Browser 수동 확인에서 일반 XSF import worker/progress 실패와 BZ->Crystal Unit Cell restore 실패가 발견됐다. 두 blocker 종료 전에는 Phase 11 completed 및 About `Phase 11 completed` 갱신을 수행하지 않는다.
