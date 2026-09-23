# Phase 3 전체 기능 수동 확인 체크리스트

작성일: 2026-08-13

목적은 Phase 3 작업 후 사용자-visible 기능이 기존처럼 동작하는지 확인하는 것이다. Phase 3는 기능 이동 없이 `main.cpp` bootstrap과 Emscripten export 계약을 문서화/보호하는 단계이므로, 실제 UI 클릭 확인에서 문제가 발생하면 About Phase 표시, build 산출물 교체, Docker/VSCode extension packaging 과정을 우선 확인한다.

제외 기준: `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 리팩터링 이전 `0.0.4` 기준본에서도 재현된 기존 오동작이므로 Phase 3 회귀 체크리스트에서도 제외한다.

추가 제외 기준: `window visibility 저장/복원 key가 기존 설정과 호환된다` 항목은 `/settings/window_visibility.ini`에 직접 접근하거나 legacy key를 주입해 확인해야 하는데, 현재 수동 검증 환경에서는 접근 방법이 없으므로 Phase 3 회귀 체크리스트에서도 제외한다.

## 8.1 수동 확인 공통 조건

- [X] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다.
- [X] Docker 테스트 서버를 실행하고 `/workbench` HTTP 200을 확인한다.

```powershell
docker run --rm -p 3000:3000 --name crystalviewer-test-phase3 crystalviewer-nextjs:0.0.4
```

- [X] 브라우저에서 `http://localhost:3000/workbench`에 접속해 실제 UI를 연다.
- [X] 테스트에 사용할 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF. (`examples/` 하위 파일 확인)
- [X] 브라우저 개발자 도구 Console에 치명적인 JavaScript error가 없는지 확인한다. `VTK-Workbench.js` preload warning과 Brillouin Zone Plot 진입 시 반복 `[info]` 로그는 결과 평가서 7절에 원인 분석을 남긴 참고사항이며, 기능상 이상 및 추가 특이사항은 없다.

## 8.2 공통 UI 및 Viewer

- [X] 앱이 기동되고 Viewer canvas가 표시된다.
- [X] `About Crystal Viewer` 창이 열리고 `Phase 3`, `completed`, `Build target: web`이 표시된다. 산출물 문자열 확인은 완료했다.
- [X] Viewer가 빈 scene 상태에서도 렌더링 오류 없이 유지된다.
- [X] 구조 파일 로드 후 pan, rotate, zoom이 동작한다.
- [X] Viewer resize 후 canvas, ImGui layout, viewport가 깨지지 않는다.
- [X] toolbar의 display mode, projection mode, orientation 관련 조작이 기존처럼 동작한다.

## 8.3 File 메뉴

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

- [X] Brillouin Zone Plot 창이 열린다. 진입 시 lattice type/cell parameter `[info]` 로그 반복 출력은 결과 평가서 7절에 원인 분석을 남긴 참고사항이며, 기능상 이상은 없다.
- [X] special point 선택 또는 path 입력 UI가 동작한다.
- [X] BZ actor 생성, 갱신, 삭제가 Viewer에 반영된다.

## 8.9 Settings 메뉴

- [X] Color style 변경이 즉시 적용된다.
- [X] Font Size 변경이 적용되고 localStorage 저장/복원 흐름이 유지된다.
- [X] web build의 초기 font preset이 Large인지 확인한다.
- [X] node tooltip, FPS overlay, background color, full screen 관련 설정이 기존처럼 동작한다.

## 8.10 Windows 메뉴와 Layout

- [X] Viewer, Model Tree, Mesh Detail, Mesh Group, Build/Edit/Data 계열 window visibility toggle이 동작한다.
- [X] layout preset 적용 후 주요 창 위치가 깨지지 않는다.
- [X] reset docking 또는 reset window geometry가 동작한다.
- [X] menu에서 창을 다시 열 때 focus 이동이 동작한다.

## 8.11 VSCode Extension 수동 확인

- [X] `BUILD_TARGET=vscode` 산출물을 extension `media/`에 복사한다.
- [X] VSIX package를 생성하고 VS Code에 설치한다.
- [X] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 연다.
- [X] `About Crystal Viewer` 창에 `Phase 3`, `completed`, `Build target: vscode`가 표시된다. 산출물 문자열 확인은 완료했다.
- [X] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다.
- [X] 기본 font preset이 Small인지 확인한다.
- [X] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다.
- [X] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드된다.
- [X] VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

## 8.12 수동 확인 결과 기록란

| 항목                                  | 결과        | 비고 |
| ------------------------------------- | ----------- | ---- |
| 수행일                                | 2026/08/13, 2026/08/14 | 2026/08/13 Phase 3 자동/CLI/Docker/VSIX 검증 수행. 2026/08/14 실제 web/vscode UI 클릭 기반 전체 수동 확인 완료 |
| 수행자                                | 사용자, Codex | 사용자가 전체 수동 확인 완료 및 다른 특이사항 없음을 확인했고, Codex가 체크리스트를 갱신 |
| web`/workbench` HTTP smoke            | 수행        | Docker container에서 `http://localhost:3000/workbench` HTTP 200 확인 |
| web`/workbench` 전체 기능 UI 확인     | 수행        | 8.1~8.10 항목 통과. 콘솔 참고사항 외 추가 특이사항 없음 |
| VSCode Extension package/install 확인 | 수행        | VSIX 생성 및 설치 완료. `kisti-edison.crystal-viewer@0.0.4` 확인 |
| VSCode Extension 전체 기능 UI 확인    | 수행        | 8.11 항목 통과. 특이사항 없음 |
| 제외 항목                             | 제외        | `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 기존 오동작. `window_visibility.ini` key 호환성은 접근 경로가 없어 제외 |
| 발견 이슈                             | 없음        | 수동 확인 기준 기능 이상 및 추가 특이사항 없음. 콘솔 warning/info 로그는 결과 평가서 7절에 원인 분석과 후속 개선 후보로 기록 |
| Phase 3 회귀 판정                     | 없음        | 계약 scan, web/vscode build, Docker HTTP, VSIX package/install 및 실제 UI 확인 기준 Phase 3 변경으로 인한 신규 회귀는 발견되지 않음 |
