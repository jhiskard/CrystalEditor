# Phase 1 Before Host Bridge Touchpoints

Command: `rg -n "EM_JS|EM_ASM|EMSCRIPTEN_KEEPALIVE|onBrowserResize|_onBrowserResize|vscodeApi|showOpenFilePicker|postMessage" src CMakeLists.txt`

```text
CMakeLists.txt:238:    "SHELL:-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize" #for vscode    
src\app.cpp:216:    EM_ASM({
src\app.cpp:396:    EM_ASM({
src\app.cpp:409:    EM_ASM({
src\app.cpp:452:    int colorStyle = EM_ASM_INT({
src\app.cpp:475:    int fontSizePreset = EM_ASM_INT({
src\app.cpp:918:                EM_ASM({
src\file_loader.cpp:69: * @details VS Code WebView에서는 extension host가 저장 dialog를 처리할 수 있도록 window.vscodeApi에
src\file_loader.cpp:70: * postMessage를 우선 보내고, 일반 browser/Next.js host에서는 Blob URL과 download link fallback을
src\file_loader.cpp:73:EM_JS(void, download_text_file,
src\file_loader.cpp:135:    // extension.js에서 window.vscodeApi로 노출한 객체를 사용한다.
src\file_loader.cpp:136:    if (window.vscodeApi && typeof window.vscodeApi.postMessage === 'function') {
src\file_loader.cpp:140:            window.vscodeApi.postMessage({
src\file_loader.cpp:149:            console.error("[export] failed to postMessage to VS Code extension host.", e);
src\file_loader.cpp:178: * postMessage할 수 있게 한다. 실제 route와 message origin 정책은 Next.js 쪽 구현과 함께 맞춰야 한다.
src\file_loader.cpp:180:EM_JS(void, post_xsf_to_api,
src\file_loader.cpp:1242:    EM_ASM({
src\file_loader.cpp:1288:    EM_ASM({
src\file_loader.cpp:1336:    EM_ASM({
src\file_loader.cpp:1376:    EM_ASM({
src\file_loader.cpp:1590:    EM_ASM({
src\file_loader.cpp:1593:                const [fileHandle] = await window.showOpenFilePicker({
src\file_loader.cpp:2989:    EM_ASM({
src\main.cpp:47:    EMSCRIPTEN_KEEPALIVE
src\main.cpp:48:    void onBrowserResize(int w, int h) {
src\main.cpp:50:        EM_ASM({
src\main.cpp:51:            console.log("onBrowserResize called:", $0, $1);
src\atoms\ui\charge_density_ui.cpp:46:EM_JS(void, download_slice_png, (const uint8_t* data, int width, int height, const char* filename, int nameLength), {
src\platform\build_profile.h:12: * `_onBrowserResize` 계약, File menu visibility, default font preset smoke test를 함께 확인해야 한다.
src\platform\host_capabilities.h:29:    bool canUseVscodePostMessage = false; ///< `window.vscodeApi.postMessage` bridge 사용 가능 여부.
src\platform\host_capabilities.h:31:    bool canUseParentPostMessage = true;  ///< parent/opener `postMessage` bridge 사용 가능 여부.
src\platform\host_capabilities.h:32:    bool canUseResizeCallback = false;    ///< host가 `_onBrowserResize(w,h)` callback을 호출할 수 있는지 여부.
src\vtk_viewer.cpp:2343:    EM_ASM({
src\vtk_viewer.cpp:2352:    EM_ASM({
```

## Before Phase 1 Classification

- `src/main.cpp`: VSCode/WebView `_onBrowserResize` callback and GLFW/ImGui/OpenGL viewport resize implementation are still in the bootstrap file.
- `src/file_loader.cpp`: export/download and integrate API `EM_JS` bridges are still implemented directly in the transitional FileLoader facade.
- `src/file_loader.cpp`: browser file picker `EM_ASM` blocks remain in FileLoader, including the structure import picker targeted by Phase 1.
- `CMakeLists.txt`: `_onBrowserResize`, `createViewer`, and `callMain` export/runtime contracts are present and must be preserved.
