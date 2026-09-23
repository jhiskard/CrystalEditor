# Phase 2 Manual Smoke Checklist

작성일: 2026-08-13

목적은 Phase 2 아키텍처 골격 추가 후 사용자-visible 기능 회귀를 확인하는 것이다. 이번 실행에서는 build, Docker HTTP smoke, VSIX package/install, 산출물 문자열 계약을 자동/CLI로 확인했다. 실제 브라우저/VSCode UI 클릭 기반 전체 수동 확인은 수행하지 못했으므로 해당 항목은 `미수행`으로 남긴다.

제외 기준:

- `Add atoms`와 `Bravais lattice template` 생성 항목의 Model Tree 미등록은 리팩터링 이전 `0.0.4` 기준본에서도 재현된 기존 오동작이므로 회귀 판정에서 제외한다.
- `window_visibility.ini` key 호환성은 현재 수동 검증 환경에서 직접 접근/legacy key 주입 경로가 없어 제외한다.

## 1. 수동 확인 준비작업

### web

- [X] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다. 결과: `통과`
- [X] Docker 테스트 서버를 실행한다. 결과: `통과`
- [X] `/workbench` HTTP 200을 확인한다. 결과: `통과`
- [ ] 브라우저에서 실제 UI를 연다. 결과: `미수행`
- [ ] 테스트 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF. 결과: `미수행`
- [ ] 브라우저 개발자 도구 Console에 치명적인 JavaScript error가 없는지 확인한다. 결과: `미수행`

### vscode

- [X] `BUILD_TARGET=vscode` 산출물을 최신 상태로 준비한다. 결과: `통과`
- [X] vscode 산출물을 extension `media/`에 복사한다. 결과: `통과`
- [X] VSIX package를 생성한다. 결과: `통과`
- [X] VS Code에 extension을 설치한다. 결과: `통과`
- [ ] VS Code에서 실제 WebView UI를 연다. 결과: `미수행`
- [ ] 테스트 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF. 결과: `미수행`

## 2. 공통 UI 및 Viewer

- [ ] 앱이 기동되고 Viewer canvas가 표시된다. 결과: `미수행`
- [ ] `Crystal Viewer > About`에서 `Phase 2`, `completed`, build target이 표시된다. 결과: `미수행`
- [ ] Viewer가 빈 scene 상태에서도 렌더링 오류 없이 유지된다. 결과: `미수행`
- [ ] 구조 파일 로드 후 pan, rotate, zoom이 동작한다. 결과: `미수행`
- [ ] Viewer resize 또는 VSCode WebView resize 후 canvas, ImGui layout, viewport가 깨지지 않는다. 결과: `미수행`
- [ ] toolbar의 display mode, projection mode, orientation 조작이 기존처럼 동작한다. 결과: `미수행`

## 3. File 메뉴

- [ ] web build에서 File 메뉴의 `Open Structure File` 항목이 표시된다. 결과: `미수행`
- [ ] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다. 결과: `미수행`
- [ ] VS Code에서 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 Viewer와 Model Tree에 로드된다. 결과: `미수행`
- [ ] XSF structure import가 성공하고 Model Tree와 Viewer가 갱신된다. 결과: `미수행`
- [ ] CIF import가 성공하고 atom/cell 정보가 표시된다. 결과: `미수행`
- [ ] MOL import가 성공한다. 결과: `미수행`
- [ ] POSCAR 또는 CONTCAR import가 성공한다. 결과: `미수행`
- [ ] FDF import가 성공한다. 결과: `미수행`
- [ ] CHGCAR 또는 grid 포함 파일 import 시 confirm/popup 흐름이 기존처럼 동작한다. 결과: `미수행`
- [ ] import 실패 파일을 열었을 때 warning 또는 failure popup이 표시되고 앱이 계속 동작한다. 결과: `미수행`
- [ ] Export Structure의 XSF export가 동작한다. 결과: `미수행`
- [ ] Export Structure의 CIF export가 동작한다. 결과: `미수행`
- [ ] Export Structure의 MOL export가 동작한다. 결과: `미수행`
- [ ] browser download fallback으로 파일이 저장된다. 결과: `미수행`
- [ ] VSCode WebView에서 `Export XSF/CIF/MOL` 실행 시 VS Code Save Dialog가 열리고 저장 파일이 생성된다. 결과: `미수행`

## 4. Build 메뉴

- [ ] Periodic Table 또는 Add atoms 관련 창이 열린다. 결과: `미수행`
- [ ] 원자 추가, 선택, 삭제가 동작한다. 결과: `미수행`
- [ ] Crystal Templates 창이 열린다. 결과: `미수행`
- [ ] Bravais lattice template 생성이 동작한다. 결과: `제외`

## 5. Edit 메뉴

- [ ] Created Atoms 창이 열린다. 결과: `미수행`
- [ ] Atom 편집 값 변경이 Viewer와 Model Tree에 반영된다. 결과: `미수행`
- [ ] Bonds Management 창이 열린다. 결과: `미수행`
- [ ] bond 생성, 갱신, 삭제 또는 visibility 조작이 동작한다. 결과: `미수행`
- [ ] Cell Information 창이 열린다. 결과: `미수행`
- [ ] cell parameter 변경 또는 표시값 갱신이 기존처럼 동작한다. 결과: `미수행`

## 6. Measurement 메뉴

- [ ] Distance mode 진입과 측정 결과 표시가 동작한다. 결과: `미수행`
- [ ] Angle mode 진입과 측정 결과 표시가 동작한다. 결과: `미수행`
- [ ] Dihedral mode 진입과 측정 결과 표시가 동작한다. 결과: `미수행`
- [ ] Geometric Center 측정이 동작한다. 결과: `미수행`
- [ ] Center of Mass 측정이 동작한다. 결과: `미수행`
- [ ] 측정 label, overlay actor, visibility toggle, clear 동작이 유지된다. 결과: `미수행`
- [ ] 측정 mode 해제 후 Viewer 일반 interaction이 정상으로 돌아온다. 결과: `미수행`

## 7. Data 메뉴

- [ ] Charge Density Viewer가 열린다. 결과: `미수행`
- [ ] CHGCAR grid load 후 Isosurface 표시가 동작한다. 결과: `미수행`
- [ ] Surface, Volumetric, Plane 표시 mode가 동작한다. 결과: `미수행`
- [ ] 2D Slice Viewer가 열린다. 결과: `미수행`
- [ ] Magnetization Arrow Viewer가 열린다. 결과: `미수행`
- [ ] volume window/level 또는 iso value 조작이 Viewer에 반영된다. 결과: `미수행`

## 8. Utilities 메뉴

- [ ] Brillouin Zone Plot 창이 열린다. 결과: `미수행`
- [ ] special point 선택 또는 path 입력 UI가 동작한다. 결과: `미수행`
- [ ] BZ actor 생성, 갱신, 삭제가 Viewer에 반영된다. 결과: `미수행`

## 9. Settings 메뉴

- [ ] Color style 변경이 즉시 적용된다. 결과: `미수행`
- [ ] Font Size 변경이 적용되고 localStorage 저장/복원 흐름이 유지된다. 결과: `미수행`
- [ ] web build의 초기 font preset이 Large인지 확인한다. 결과: `미수행`
- [ ] vscode build의 초기 font preset이 Small인지 확인한다. 결과: `미수행`
- [ ] node tooltip, FPS overlay, background color, full screen 설정이 기존처럼 동작한다. 결과: `미수행`

## 10. Windows 메뉴와 Layout

- [ ] Viewer, Model Tree, Mesh Detail, Mesh Group, Build/Edit/Data 계열 window visibility toggle이 동작한다. 결과: `미수행`
- [ ] layout preset 적용 후 주요 창 위치가 깨지지 않는다. 결과: `미수행`
- [ ] reset docking 또는 reset window geometry가 동작한다. 결과: `미수행`
- [ ] menu에서 창을 다시 열 때 focus 이동이 동작한다. 결과: `미수행`

## 11. VSCode Extension 수동 확인

- [X] `BUILD_TARGET=vscode` 산출물을 extension `media/`에 복사한다. 결과: `통과`
- [X] VSIX package를 생성하고 VS Code에 설치한다. 결과: `통과`
- [ ] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 연다. 결과: `미수행`
- [ ] `About Crystal Viewer` 창에 `Phase 2`, `completed`, `Build target: vscode`가 표시된다. 결과: `미수행`
- [ ] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다. 결과: `미수행`
- [ ] 기본 font preset이 Small인지 확인한다. 결과: `미수행`
- [ ] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다. 결과: `미수행`
- [ ] VSCode WebView에서 `Export XSF/CIF/MOL` 실행 시 VS Code Save Dialog가 열리고 저장 파일이 생성된다. 결과: `미수행`

## 12. 결과 기록란

| 항목 | 결과 | 비고 |
| --- | --- | --- |
| 수행일 | 2026-08-13 | CLI/build/HTTP/package 확인 |
| 수행자 | Codex | 실제 UI 클릭 확인은 미수행 |
| web `/workbench` HTTP smoke | 통과 | HTTP 200 |
| web `/workbench` 전체 기능 UI 확인 | 미수행 | 브라우저 수동 클릭 검증 필요 |
| VSCode Extension package/install 확인 | 통과 | `kisti-edison.crystal-viewer@0.0.4` 설치 확인 |
| VSCode Extension 전체 기능 UI 확인 | 미수행 | VS Code WebView 수동 클릭 검증 필요 |
| 제외 항목 | 제외 | 기존 Model Tree 미등록 오동작, window_visibility.ini key 직접 검증 |
| 발견 이슈 | 없음으로 판정 불가 | 실제 UI 클릭 검증 후 갱신 필요 |
| Phase 2 회귀 판정 | 자동/CLI 기준 없음 | build, HTTP, package/install 기준 신규 회귀 없음 |
