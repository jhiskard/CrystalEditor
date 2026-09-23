# Embind And Host Contract Before Phase 5

작성일: 2026-08-21

## Embind Public API Names

`src/bind_function.cpp` 기준 public 이름:

- `initIdbfs`
- `saveImGuiIniFile`
- `loadImGuiIniFile`
- `loadArrayBuffer`
- `loadChgcarFile`
- `handleXSFGridFile`
- `handleStructureFile`
- `printMeshTree` (`DEBUG_BUILD`)
- `writeChunk`
- `closeFile`
- `processFileInBackground`
- `showProgressPopup`
- `setProgressPopupText`

Phase 5에서는 위 이름과 인자 의미를 변경하지 않는다.

## Emscripten Export Contract

- web build: `EXPORT_NAME='createViewer'`, modularize, FS/WORKERFS runtime method 계약 유지.
- vscode build: `_onBrowserResize` C symbol export와 `callMain` runtime method 계약 유지.
- `main.cpp` bootstrap 순서와 `emscripten_set_main_loop` 진입 순서는 변경하지 않는다.

## Host Import Contract

- Next.js workbench는 `createViewer(moduleConfig).then(...)` 후 module instance를 `window.VtkModule`로 사용한다.
- host import는 MemFS root에 파일을 올리고 `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground` 중 기존 embind 이름으로 진입한다.
- VSCode/WebView import는 extension host가 파일 선택과 전달을 담당하므로 web browser import menu는 숨겨진다.

## Host Export Contract

- VSCode/WebView export는 `window.vscodeApi.postMessage`와 `type: 'exportFile'` payload를 우선 사용한다.
- 일반 web export는 Blob download fallback을 사용한다.
- XSF integrate는 `/api/integrate-xsf` POST route를 사용한다.

