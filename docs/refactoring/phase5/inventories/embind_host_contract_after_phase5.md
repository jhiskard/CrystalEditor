# Embind And Host Contract After Phase 5

작성일: 2026-08-21

## Embind API

`src/bind_function.cpp`는 public name 변경 없이 유지된다.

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

근거 로그: `docs/refactoring/phase5/logs/embind_public_api_phase5.log`

## Emscripten/Web Contract

- web artifact에서 `createViewer` 확인.
- vscode artifact에서 `callMain`, `_onBrowserResize`, `onBrowserResize` 확인.
- `CMakeLists.txt` export/link option block은 Phase 4 의미를 유지한다.
- `main.cpp` bootstrap은 수정하지 않았다.

## Host Import Contract

`file/infrastructure/host_import_bridge.*`가 host JS boundary를 소유한다. callback 이름은 그대로다.

- structure import: `VtkModule.handleStructureFile(file.name)`
- XSF grid import: `VtkModule.handleXSFGridFile(file.name)`
- CHGCAR import: `VtkModule.loadChgcarFile(file.name)`
- mesh import: `VtkModule.loadArrayBuffer(file.name, true)` 또는 `VtkModule.processFileInBackground(file.name, true)`
- streaming mesh: `VtkModule.writeChunk(...)`, `VtkModule._malloc`, `VtkModule._free`

## Host Export Contract

- `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })` 우선.
- 일반 browser Blob download fallback 유지.
- `/api/integrate-xsf` POST 유지.
- 근거 로그: `docs/refactoring/phase5/logs/export_host_bridge_strings_phase5.log`

