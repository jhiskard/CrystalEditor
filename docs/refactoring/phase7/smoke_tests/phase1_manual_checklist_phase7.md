# Phase 7 Phase 1 Baseline Manual Checklist

작성일: 2026-08-24

## 공통 조건

| 항목 | 결과 | 근거 |
| --- | --- | --- |
| web build 산출물 생성 | PASS | `build-wasm-output/web/VTK-Workbench.{js,wasm,data}` |
| vscode build 산출물 생성 | PASS | `build-wasm-output/vscode/VTK-Workbench.{js,wasm,data}` |
| Docker `/workbench` route 응답 | PASS | HTTP 200, length 5787 |
| VSIX package/install | PASS | `crystal-viewer-0.0.4.vsix` install 성공 |

## Phase 1 기준 계약 체크

| 계약 | 결과 | 근거 |
| --- | --- | --- |
| `main.cpp` bootstrap 순서 | PASS | 파일 미수정, contract scan 확인 |
| web `createViewer(moduleConfig)` | PASS | `build-wasm-output/web/VTK-Workbench.js` 문자열 확인 |
| vscode `callMain` runtime | PASS | `build-wasm-output/vscode/VTK-Workbench.js` 문자열 확인 |
| vscode `_onBrowserResize` export | PASS | `build-wasm-output/vscode/VTK-Workbench.js`, CMake scan |
| embind public API 이름 | PASS | `src/bind_function.cpp` scan |
| File menu web/vscode 표시/숨김 | PASS | menu visibility source scan, 관련 파일 미수정 |
| progress popup API | PASS | `showProgressPopup`, `setProgressPopupText` scan |
| MemFS 파일 전달 | PASS | `FS.createDataFile`, `writeChunk`, `closeFile` scan |
| VSCode exportFile postMessage 우선 | PASS | `window.vscodeApi`, `exportFile` scan |
| browser download fallback | PASS | host export bridge source scan |
| `/api/integrate-xsf` route | PASS | app route scan, 관련 파일 미수정 |

## 실제 UI 클릭 체크

| UI 항목 | 결과 |
| --- | --- |
| web workbench canvas load/render | PASS, 특이사항 없음 |
| web File import/export 클릭 | PASS, 특이사항 없음 |
| web Measurement menu 전체 클릭 | PASS, 특이사항 없음 |
| VSCode WebView load/render | PASS, 특이사항 없음 |
| VSCode File import/export/exportFile 수동 확인 | PASS, 특이사항 없음 |

수동 테스트 결과: 2026-08-24 사용자 확인 기준, Phase 1 baseline 전체 수동 확인에서 특이사항 없음.
