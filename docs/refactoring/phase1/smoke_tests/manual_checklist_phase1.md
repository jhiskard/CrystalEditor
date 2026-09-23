# Phase 1 수동 확인 체크리스트

작성일: 2026-08-11

결과 값은 `통과`, `실패`, `미수행`, `해당 없음` 중 하나로 기록한다. 이 실행에서는 CLI/Docker/문자열 검증은 수행했고, 실제 브라우저와 VSCode UI를 사람이 열어 조작해야 하는 항목은 `미수행`으로 남겼다.

## 1. 공통 준비

| 항목 | 결과 | 비고 |
| --- | --- | --- |
| Phase 0 완료 평가서 기준선 확인 | 통과 | `phase0_detailed_work_result.md`에서 Phase 0 완료, web/vscode 수동 확인 완료, 발견 이슈 없음 확인 |
| P1-0 dirty worktree 기록 | 통과 | `logs/static_scan_before_phase1.log` |
| P1-1 before inventory 작성 | 통과 | macro, host bridge, singleton, CMake source list 저장 |
| P1 after inventory 작성 | 통과 | macro, host bridge after inventory 저장 |

## 2. Web Build 및 Workbench

| 항목 | 결과 | 비고 |
| --- | --- | --- |
| `BUILD_TARGET=web` WASM build | 통과 | `logs/build_web_phase1.log` |
| web 산출물 `.js/.wasm/.data` 생성 | 통과 | `build-wasm-output/web/` |
| `VTK-Workbench.js`에 `createViewer` 문자열 존재 | 통과 | `rg -o createViewer` |
| `VTK-Workbench.wasm`에 `Phase 1`, `completed`, `Build target` 문자열 존재 | 통과 | `rg -a -o` |
| Docker deploy image build | 통과 | `crystalviewer-nextjs:0.0.4` |
| Docker `/workbench` HTTP smoke | 통과 | `http://localhost:3001/workbench` HTTP 200 |
| 브라우저에서 About popup 표시 확인 | 미수행 | 실제 UI 조작 필요 |
| web File menu `Open Structure File` 표시 확인 | 미수행 | 실제 UI 조작 필요 |
| structure import 성공 확인 | 미수행 | 실제 UI 조작 필요 |
| browser download fallback export 확인 | 미수행 | 실제 UI 조작 필요 |
| web 기본 font preset Large 확인 | 미수행 | 실제 UI 조작 필요 |

## 3. VSCode Build 및 Extension

| 항목 | 결과 | 비고 |
| --- | --- | --- |
| `BUILD_TARGET=vscode` WASM build | 통과 | `logs/build_vscode_phase1.log` |
| vscode 산출물 `.js/.wasm/.data` 생성 | 통과 | `build-wasm-output/vscode/` |
| `VTK-Workbench.js`에 `callMain` 문자열 존재 | 통과 | `rg -o callMain` |
| `VTK-Workbench.js`에 `onBrowserResize` 문자열 존재 | 통과 | `rg -o onBrowserResize` |
| `VTK-Workbench.wasm`에 `Phase 1`, `completed`, `Build target` 문자열 존재 | 통과 | `rg -a -o` |
| extension `media/` 산출물 교체 | 통과 | `logs/vscode_extension_package_phase1.log` |
| VSIX package 생성 | 통과 | `crystal-viewer-0.0.4.vsix` |
| VS Code extension 설치 | 통과 | `kisti-edison.crystal-viewer@0.0.4` 설치 목록 확인 |
| 지원 구조 파일 `Open in Crystal Viewer` 열기 | 미수행 | 실제 VSCode UI 조작 필요 |
| VSCode About popup Phase 1/build target 표시 확인 | 미수행 | 실제 VSCode UI 조작 필요 |
| VSCode File menu `Open Structure File` 숨김 확인 | 미수행 | 실제 VSCode UI 조작 필요 |
| VSCode 기본 font preset Small 확인 | 미수행 | 실제 VSCode UI 조작 필요 |
| WebView resize 후 canvas/viewport 갱신 확인 | 미수행 | 실제 VSCode UI 조작 필요 |
| VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드되는지 확인 | 미수행 | 실제 VSCode UI 조작 필요 |
| VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성되는지 확인 | 미수행 | 실제 VSCode UI 조작 필요 |

## 4. 참고

- VS Code CLI 설치 중 Node `DEP0169 url.parse()` deprecation warning이 stderr로 출력되었지만 command exit code는 0이었다.
- Docker Next.js build 중 `npm audit`가 high severity vulnerability 3건을 보고했다. Phase 1 adapter 분리 범위 밖이며 build는 성공했다.
