# VSCode Build Smoke Test Checklist

대상: `BUILD_TARGET=vscode`
작성일: 2026-08-07

## 빌드 산출물

- [ ] `build-wasm-output/vscode/VTK-Workbench.js`
- [ ] `build-wasm-output/vscode/VTK-Workbench.wasm`
- [ ] `build-wasm-output/vscode/VTK-Workbench.data`

## Bootstrap/Resize

- [ ] `_onBrowserResize` export가 유지된다.
- [ ] host에서 resize 호출 시 GLFW window 크기가 갱신된다.
- [ ] ImGui `DisplaySize`가 갱신된다.
- [ ] OpenGL viewport가 갱신된다.
- [ ] `callMain` runtime method 계약이 유지된다.

## UI/Host Behavior

- [ ] File 메뉴에서 `Open Structure File`이 숨겨진다.
- [ ] 기본 font preset은 Small이다.
- [ ] `About Crystal Viewer` 창에 `Phase 0`, `completed`, `Build target: vscode`가 표시된다.
- [ ] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드된다.
- [ ] VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

## 결과

- 수행일:
- 수행자:
- 결과:
- 이슈:
