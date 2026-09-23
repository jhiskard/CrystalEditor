# Phase 11 Redefined Host Contract Baseline

Date: 2026-09-03
Baseline: Phase 10-1 completed state.

## Contract Rule

Phase 11 source cleanup must be blocked immediately if it changes public host/API names, bootstrap style, target-specific export/runtime methods, or File import/export host behavior without a separate explicit redesign. Contract-sensitive work must use adapters or be deferred.

## Build Target Contract

| Item | `BUILD_TARGET=web` | `BUILD_TARGET=vscode` |
| --- | --- | --- |
| Script pthread option | `PTHREADS_OPT=ON` | `PTHREADS_OPT=OFF` |
| CMake definitions | `WB_USE_PTHREADS=1`, `WB_VSCODE_EXTENSION=0` | `WB_USE_PTHREADS=0`, `WB_VSCODE_EXTENSION=1` |
| Emscripten pthread flags | `-sUSE_PTHREADS=1`, `-sSHARED_MEMORY=1`, `-pthread` | `-sUSE_PTHREADS=0` |
| JS bootstrap | `-sMODULARIZE=1`, `-sEXPORT_NAME='createViewer'` | non-modular JS with `callMain` runtime method |
| Exported functions | `_main`, `_malloc`, `_free` | `_main`, `_malloc`, `_free`, `_onBrowserResize` |
| Runtime methods | `FS`, `WORKERFS` | `FS`, `WORKERFS`, `callMain` |
| Default font preset | Large | Small |
| `Open Structure File` | visible | hidden |
| Resize bridge | existing web frame/canvas resize flow | `_onBrowserResize(w,h)` callable by host |

## Web/Next.js Host Contract

- `/wasm/VTK-Workbench.js` exposes global `createViewer(config)`.
- `createViewer(config)` returns a Promise for the module instance.
- The module instance exposes `FS`, `WORKERFS`, `_malloc`, `_free`, and `HEAPU8`.
- `app/workbench/page.tsx` stores `window.VtkModule = module` and then calls `module.initIdbfs()`.
- Parent/opener import messages must continue to support XSF text, URL, and ArrayBuffer payloads.
- Web File menu keeps `Open Structure File` visible.

## VSCode/WebView Host Contract

- `_onBrowserResize` keeps C linkage, `EMSCRIPTEN_KEEPALIVE`, and the public export name.
- VSCode build remains non-modular and keeps `callMain`.
- `g_window` in `src/main.cpp` remains the VSCode resize callback bridge state.
- VSCode File menu keeps `Open Structure File` hidden.
- Export uses `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })` before browser Blob fallback.

## Embind/API Names To Preserve

- `initIdbfs`
- `saveImGuiIniFile`
- `loadImGuiIniFile`
- `loadArrayBuffer`
- `loadChgcarFile`
- `handleXSFGridFile`
- `handleStructureFile`
- `writeChunk`
- `closeFile`
- `processFileInBackground`
- `showProgressPopup`
- `setProgressPopupText`

## File Import/Export Contract

- Browser and host import write files into MemFS and call the existing embind entry points.
- `writeChunk`/`closeFile`, direct `handleStructureFile(fileName)`, and `loadArrayBuffer(fileName, true)` remain compatible.
- Progress popup show/text/hide ordering is preserved.
- XSF integrate continues through Next.js `/api/integrate-xsf` and parent/opener `postMessage`.
- Export tries VSCode `exportFile` postMessage first, then browser Blob download fallback.

## Protected Files

- `CMakeLists.txt`
- `build-wasm-windows.bat`
- `build-wasm-linux.sh`
- `src/main.cpp`
- `src/bind_function.cpp`
- `src/platform/build_profile.h`
- `src/platform/host_capabilities.h`
- `src/platform/vscode_webview_bridge.*`
- `src/ui/menu/menu_visibility_policy.*`
- `src/file/infrastructure/host_import_bridge.*`
- `src/file/infrastructure/host_export_bridge.*`
- `app/workbench/page.tsx`
- `app/api/integrate-xsf/route.ts`

## Repeated Scan Patterns

```powershell
rg -n "PTHREADS_OPT|WB_USE_PTHREADS|WB_VSCODE_EXTENSION|-sUSE_PTHREADS|-sSHARED_MEMORY|-pthread|-sMODULARIZE|-sEXPORT_NAME='createViewer'|EXPORTED_FUNCTIONS|EXPORTED_RUNTIME_METHODS" CMakeLists.txt build-wasm-windows.bat build-wasm-linux.sh
rg -n "createViewer|callMain|_onBrowserResize|EMSCRIPTEN_KEEPALIVE|g_window|FS|WORKERFS|HEAPU8|window\\.VtkModule|initIdbfs" src app CMakeLists.txt
rg -n "handleStructureFile|loadArrayBuffer|writeChunk|closeFile|processFileInBackground|showProgressPopup|setProgressPopupText|Open Structure File" src app CMakeLists.txt
rg -n "exportFile|window\\.vscodeApi|Blob|/api/integrate-xsf|postMessage|parent|opener" src app CMakeLists.txt
```
