src\app.cpp:95: * @brief localStorage에 저장된 정수 값을 FontSizePreset으로 변환한다.
src\app.cpp:97: * @param[in] value localStorage에서 읽은 정수 값.
src\app.cpp:216:    EM_ASM({
src\app.cpp:219:        VtkModule.FS.mount(IDBFS, {}, path);
src\app.cpp:220:        console.log(`IDBFS mounted on "${path}"`);
src\app.cpp:221:    }, Instance().IDBFS_MOUNT_PATH);
src\app.cpp:396:    EM_ASM({
src\app.cpp:399:        localStorage.setItem(styleKey, style);
src\app.cpp:409:    EM_ASM({
src\app.cpp:412:        localStorage.setItem(fontSizeKey, fontSizePreset);
src\app.cpp:452:    int colorStyle = EM_ASM_INT({
src\app.cpp:454:        const style = localStorage.getItem(styleKey);
src\app.cpp:475:    int fontSizePreset = EM_ASM_INT({
src\app.cpp:479:        const fontSize = localStorage.getItem(fontSizeKey);
src\app.cpp:918:                EM_ASM({
src\app.h:33:     * @details localStorage의 App-FontSize 값과 연결되며, setFontSizePreset()에서
src\app.h:43:     * @brief ImGui 설정 저장에 사용할 IDBFS 경로를 mount한다.
src\app.h:45:     * @details Emscripten FS에서 /settings를 IDBFS로 mount한다.
src\app.h:77:     * @brief localStorage에서 초기 color style을 읽어 적용한다.
src\app.h:85:     * @brief localStorage 또는 build target별 기본값에서 초기 font size preset을 읽어 적용한다.
src\app.h:96:     * @post m_ColorStyle이 갱신되고 브라우저 localStorage에 저장된다.
src\app.h:112:     * @post m_FontSizePreset과 m_kUiScale이 갱신되고 브라우저 localStorage에 저장된다.
src\app.h:350:    const char* IDBFS_MOUNT_PATH { "/settings" };                      ///< IDBFS mount 경로.
src\app.h:353:    const char* IMGUI_STYLE_KEY { "App-ColorStyle" };                  ///< localStorage color style key.
src\app.h:354:    const char* IMGUI_FONT_SIZE_KEY { "App-FontSize" };                ///< localStorage font size key.
src\app.h:427:     * @brief color style을 실제 ImGui style과 localStorage에 적용한다.
src\app.h:431:     * @post m_ColorStyle과 localStorage App-ColorStyle 값이 갱신된다.
src\app.h:443:     * @brief font size preset을 실제 scale과 localStorage에 적용한다.
app\workbench\page.tsx:299:      window.parent?.postMessage(req, "*");
app\workbench\page.tsx:300:      window.opener?.postMessage(req, "*");
app\workbench\page.tsx:412:      // Mount IDBFS
app\workbench\page.tsx:437:        window.parent?.postMessage(req, "*");
app\workbench\page.tsx:438:        window.opener?.postMessage(req, "*");
app\api\integrate-xsf\route.ts:10:        // Return HTML that sends postMessage to parent window
app\api\integrate-xsf\route.ts:36:          window.parent.postMessage(payload, '*');
app\api\integrate-xsf\route.ts:41:          window.opener.postMessage(payload, '*');
src\file_loader.cpp:67:// Phase 1 리팩터링: 이 위치에 있던 WebAssembly export/integrate EM_JS bridge
src\file_loader.cpp:1059:    EM_ASM({
src\file_loader.cpp:1112:    EM_ASM({
src\file_loader.cpp:1152:    EM_ASM({
src\file_loader.cpp:1366:    EM_ASM({
src\file_loader.cpp:2765:    EM_ASM({
src\file\infrastructure\host_export_bridge.cpp:6: * WebAssembly heap decoding, VSCode WebView postMessage 우선 경로, browser Blob download fallback,
src\file\infrastructure\host_export_bridge.cpp:19:EM_JS(void, download_text_file,
src\file\infrastructure\host_export_bridge.cpp:80:    // acquireVsCodeApi()를 여기서 다시 호출하지 말고,
src\file\infrastructure\host_export_bridge.cpp:81:    // extension.js에서 window.vscodeApi로 노출한 객체를 사용한다.
src\file\infrastructure\host_export_bridge.cpp:82:    if (window.vscodeApi && typeof window.vscodeApi.postMessage === 'function') {
src\file\infrastructure\host_export_bridge.cpp:86:            window.vscodeApi.postMessage({
src\file\infrastructure\host_export_bridge.cpp:95:            console.error("[export] failed to postMessage to VS Code extension host.", e);
src\file\infrastructure\host_export_bridge.cpp:123:EM_JS(void, post_xsf_to_api,
src\file\infrastructure\host_export_bridge.h:7: * @details Phase 1 리팩터링에서 FileLoader가 생성한 text payload를 VSCode WebView postMessage,
src\file\infrastructure\host_export_bridge.h:25: * @post VSCode/WebView에서는 extension host postMessage를 우선 시도하고, 실패하거나 일반 browser이면
src\file\infrastructure\host_import_bridge.cpp:20:    EM_ASM({
src\atoms\ui\charge_density_ui.cpp:46:EM_JS(void, download_slice_png, (const uint8_t* data, int width, int height, const char* filename, int nameLength), {
src\platform\build_profile.h:7: * @details Phase 0 리팩터링에서 `WB_VSCODE_EXTENSION`과 `WB_USE_PTHREADS` 분기의 의미를
src\platform\build_profile.h:20: * @return `WB_VSCODE_EXTENSION`이 true로 정의된 build이면 true, 일반 web build이면 false.
src\platform\build_profile.h:26:#if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
src\platform\build_profile.h:63: * @post `App::SetInitFontSize()`는 이 값을 localStorage fallback 기본값으로 사용한다.
src\platform\host_capabilities.h:29:    bool canUseVscodePostMessage = false; ///< `window.vscodeApi.postMessage` bridge 사용 가능 여부.
src\platform\host_capabilities.h:31:    bool canUseParentPostMessage = true;  ///< parent/opener `postMessage` bridge 사용 가능 여부.
src\platform\vscode_webview_bridge.cpp:18:#if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
src\platform\vscode_webview_bridge.cpp:31:EMSCRIPTEN_KEEPALIVE
src\platform\vscode_webview_bridge.cpp:33:    EM_ASM({
src\platform\vscode_webview_bridge.cpp:55:#if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
src\vtk_viewer.h:79:     * @post 색상이 변경되면 renderer background와 localStorage 값이 갱신되고 RequestRender()가 호출된다.
src\vtk_viewer.h:518:     * @brief background gradient 색상 배열을 browser localStorage에 저장한다.
src\vtk_viewer.h:526:     * @brief browser localStorage에서 background gradient 색상 배열을 읽는다.
src\vtk_viewer.cpp:2343:    EM_ASM({
src\vtk_viewer.cpp:2347:        localStorage.setItem(bgColorKey, JSON.stringify(color));
src\vtk_viewer.cpp:2352:    EM_ASM({
src\vtk_viewer.cpp:2354:        const color = JSON.parse(localStorage.getItem(bgColorKey));
src\ui\menu\menu_visibility_policy.h:7: * @details Phase 0 리팩터링에서 App menu 코드에 있던 `WB_VSCODE_EXTENSION` 직접 분기를
