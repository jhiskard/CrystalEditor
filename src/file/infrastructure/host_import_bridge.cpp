/**
 * @file host_import_bridge.cpp
 * @brief Structure import browser file picker의 Emscripten host bridge를 구현한다.
 *
 * @details adapter는 browser/wasm host API만 감싼다. 기존 scene 교체 확인, format routing,
 * parser thread, rollback 상태는 transitional facade인 FileLoader가 계속 소유한다.
 */
#include "host_import_bridge.h"

#include "../../config/log_config.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

namespace file::infrastructure {

void OpenBrowserStructureFileDialog() {
#ifdef __EMSCRIPTEN__
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        // accept attribute는 CHGCAR 같은 filename substring을 필터링할 수 없다.
        // 확장자가 없는 CHGCAR/POSCAR variants가 picker에 보이도록 비워 둔다.
        fileInput.accept = "";
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];

            VtkModule.setProgressPopupText("Loading structure file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);

            // 같은 이름의 MemFS 파일이 이미 있으면 unlink 후 새 bytes를 올려 stale data를 피한다.
            const reader = new FileReader();
            reader.readAsArrayBuffer(file);
            reader.onload = () => {
                try {
                    const data = new Uint8Array(reader.result);
                    const memfsPath = '/' + file.name;
                    try {
                        if (VtkModule.FS.analyzePath(memfsPath).exists) {
                            VtkModule.FS.unlink(memfsPath);
                        }
                    } catch (_) {
                    }
                    VtkModule.FS.createDataFile('/', file.name, data, true, false, true);
                    VtkModule.handleStructureFile(file.name);
                }
                catch (e) {
                    console.error("Structure file loading error", e);
                    VtkModule.showProgressPopup(false);
                }
            };
            reader.onerror = (e) => {
                console.error("File reading error", e);
                VtkModule.showProgressPopup(false);
            };
        };
        fileInput.click();
    });
#else
    SPDLOG_WARN("OpenStructureFileBrowser is only supported in WebAssembly builds");
#endif
}

} // namespace file::infrastructure
