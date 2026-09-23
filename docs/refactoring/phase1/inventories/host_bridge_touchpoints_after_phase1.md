# Phase 1 After Host Bridge Touchpoints

Command: `rg -n "EM_JS|EM_ASM|EMSCRIPTEN_KEEPALIVE|onBrowserResize|_onBrowserResize|vscodeApi|showOpenFilePicker|postMessage" src CMakeLists.txt`

```text
CMakeLists.txt:245:    "SHELL:-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize" #for vscode    
src\app.cpp:216:    EM_ASM({
src\app.cpp:396:    EM_ASM({
src\app.cpp:409:    EM_ASM({
src\app.cpp:452:    int colorStyle = EM_ASM_INT({
src\app.cpp:475:    int fontSizePreset = EM_ASM_INT({
src\app.cpp:918:                EM_ASM({
src\file_loader.cpp:1055:    EM_ASM({
src\file_loader.cpp:1108:    EM_ASM({
src\file_loader.cpp:1148:    EM_ASM({
src\file_loader.cpp:1362:    EM_ASM({
src\file_loader.cpp:1365:                const [fileHandle] = await window.showOpenFilePicker({
src\file_loader.cpp:2761:    EM_ASM({
src\file\infrastructure\host_export_bridge.h:7: * @details Phase 1 리팩터링에서 FileLoader가 생성한 text payload를 VSCode WebView postMessage,
src\file\infrastructure\host_export_bridge.h:25: * @post VSCode/WebView에서는 extension host postMessage를 우선 시도하고, 실패하거나 일반 browser이면
src\file\infrastructure\host_import_bridge.cpp:20:    EM_ASM({
src\file\infrastructure\host_export_bridge.cpp:6: * WebAssembly heap decoding, VSCode WebView postMessage 우선 경로, browser Blob download fallback,
src\file\infrastructure\host_export_bridge.cpp:19:EM_JS(void, download_text_file,
src\file\infrastructure\host_export_bridge.cpp:81:    // extension.js에서 window.vscodeApi로 노출한 객체를 사용한다.
src\file\infrastructure\host_export_bridge.cpp:82:    if (window.vscodeApi && typeof window.vscodeApi.postMessage === 'function') {
src\file\infrastructure\host_export_bridge.cpp:86:            window.vscodeApi.postMessage({
src\file\infrastructure\host_export_bridge.cpp:95:            console.error("[export] failed to postMessage to VS Code extension host.", e);
src\file\infrastructure\host_export_bridge.cpp:123:EM_JS(void, post_xsf_to_api,
src\atoms\ui\charge_density_ui.cpp:46:EM_JS(void, download_slice_png, (const uint8_t* data, int width, int height, const char* filename, int nameLength), {
src\platform\build_profile.h:12: * `_onBrowserResize` 계약, File menu visibility, default font preset smoke test를 함께 확인해야 한다.
src\platform\host_capabilities.h:29:    bool canUseVscodePostMessage = false; ///< `window.vscodeApi.postMessage` bridge 사용 가능 여부.
src\platform\host_capabilities.h:31:    bool canUseParentPostMessage = true;  ///< parent/opener `postMessage` bridge 사용 가능 여부.
src\platform\host_capabilities.h:32:    bool canUseResizeCallback = false;    ///< host가 `_onBrowserResize(w,h)` callback을 호출할 수 있는지 여부.
src\platform\vscode_webview_bridge.cpp:6: * 이 파일이 VSCode/WebView 전용 `_onBrowserResize` C symbol과 callback 구현을 소유한다.
src\platform\vscode_webview_bridge.cpp:27: * @details Emscripten은 C symbol `_onBrowserResize`를 export하므로 C++ 함수 이름은
src\platform\vscode_webview_bridge.cpp:28: * `onBrowserResize`로 유지한다. 기존 callback의 GLFW window resize, ImGui display state,
src\platform\vscode_webview_bridge.cpp:31:EMSCRIPTEN_KEEPALIVE
src\platform\vscode_webview_bridge.cpp:32:void onBrowserResize(int w, int h) {
src\platform\vscode_webview_bridge.cpp:33:    EM_ASM({
src\platform\vscode_webview_bridge.cpp:34:        console.log("onBrowserResize called:", $0, $1);
src\platform\vscode_webview_bridge.h:7: * @details Phase 1 리팩터링에서 `_onBrowserResize` export 계약과 GLFW/ImGui/OpenGL viewport
src\platform\vscode_webview_bridge.h:11: * @warning CMake의 `_onBrowserResize` export 이름, VSCode extension WebView script의 호출 이름,
src\platform\vscode_webview_bridge.h:25: * @post VSCode/WebView build에서는 `_onBrowserResize(w,h)` 호출 시 이 window 크기와 ImGui/OpenGL
src\vtk_viewer.cpp:2343:    EM_ASM({
src\vtk_viewer.cpp:2352:    EM_ASM({
```

## After Phase 1 Classification

- `src/platform/vscode_webview_bridge.cpp`: owns VSCode/WebView `onBrowserResize` / `_onBrowserResize` callback implementation and window registration state.
- `src/main.cpp`: only calls `platform::RegisterVscodeResizeWindow(window)` after `glfwCreateWindow()`; resize implementation details are no longer in bootstrap.
- `src/file/infrastructure/host_export_bridge.cpp`: owns `download_text_file`, `post_xsf_to_api`, VSCode `exportFile` postMessage, browser Blob download fallback, and `/api/integrate-xsf` fetch bridge.
- `src/file/infrastructure/host_import_bridge.cpp`: owns browser structure file picker, MemFS overwrite/unlink behavior, and `VtkModule.handleStructureFile(file.name)` call.
- `src/file_loader.cpp`: remains a transitional facade; `OpenStructureFileBrowser()`, `ExportStructure()`, and `IntegrateXSF()` now call file infrastructure adapters.

## Remaining Transitional Exceptions

- `src/file_loader.cpp`: `OpenFileBrowser()`, `OpenFileStreamingBrowser()`, `OpenXSFFileBrowser()`, `OpenXSFGridFileBrowser()`, and `OpenChgcarFileBrowser()` still contain legacy browser picker `EM_ASM` blocks. Phase 1 intentionally moved only the integrated structure picker.
- `src/app.cpp`: localStorage, IDBFS, fullscreen, and settings `EM_ASM` blocks remain in App and are outside Phase 1 Platform/Host adapter scope.
- `src/vtk_viewer.cpp` and `src/atoms/ui/charge_density_ui.cpp`: rendering/capture/download host touchpoints remain for later feature-specific phases.
- Existing singleton direct calls remain in legacy facade/UI/rendering code. New Phase 1 adapters do not call `App::Instance()`, `FileLoader::Instance()`, `AtomsTemplate::Instance()`, `MeshManager::Instance()`, or `VtkViewer::Instance()`.
