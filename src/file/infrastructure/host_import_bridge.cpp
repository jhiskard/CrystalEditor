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

void OpenBrowserMeshFileDialog(bool useMainThread) {
#ifdef __EMSCRIPTEN__
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        fileInput.accept = '.vtk, .vtu, .unv';
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];

            VtkModule.setProgressPopupText("Loading file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);

            // 선택 파일은 먼저 MemFS root에 올린 뒤 C++ loader에 파일명만 전달한다.
            const reader = new FileReader();
            reader.readAsArrayBuffer(file);
            reader.onload = () => {
                try {
                    const data = new Uint8Array(reader.result);
                    VtkModule.FS.createDataFile('/', file.name, data, true, false, true);

                    const useMainThread = $0;
                    if (useMainThread === 1) {
                        VtkModule.loadArrayBuffer(file.name, true);
                        VtkModule.showProgressPopup(false);
                    }
                    else if (useMainThread === 0) {
                        VtkModule.processFileInBackground(file.name, true);
                    }
                }
                catch (e) {
                    console.error("File loading error", e);
                }
            };
            reader.onerror = (e) => {
                console.error("File reading error", e);
            };
        };
        fileInput.click();
    }, useMainThread);
#else
    (void)useMainThread;
    SPDLOG_WARN("OpenFileBrowser is only supported in WebAssembly builds");
#endif
}

void OpenBrowserMeshStreamingFileDialog(bool useMainThread) {
#ifdef __EMSCRIPTEN__
    EM_ASM({
        (async () => {
            try {
                const [fileHandle] = await window.showOpenFilePicker({
                    types: [
                      {
                        description: "Mesh files",
                        accept: {
                          "application/octet-stream": [".vtk", ".vtu", ".unv"],
                          "text/plain": [".vtk", ".vtu", ".unv"]
                        }
                      }
                    ],
                    excludeAcceptAllOption: true,
                    multiple: false
                });
                const file = await fileHandle.getFile();
                const stream = file.stream();
                const reader = stream.getReader();

                VtkModule.setProgressPopupText("Loading file", `File(${file.name}) is loading, please wait...`);
                VtkModule.showProgressPopup(true);

                // JS chunk -> WASM heap -> C FILE* 순서로 복사한 뒤 즉시 heap buffer를 해제한다.
                let offset = 0;
                while (true) {
                    const { done, value } = await reader.read();
                    if (done) {
                        break;
                    }

                    const buffer = VtkModule._malloc(value.length);
                    VtkModule.HEAPU8.set(value, buffer);
                    VtkModule.writeChunk(file.name, offset, buffer, value.length);
                    VtkModule._free(buffer);

                    offset += value.length;
                    console.log(`Read ${offset} bytes from file: ${file.name} - ${(offset/file.size * 100).toFixed(2)}%`);
                }

                const useMainThread = $0;
                if (useMainThread === 1) {
                    VtkModule.loadArrayBuffer(file.name, true);
                    VtkModule.showProgressPopup(false);
                }
                else if (useMainThread === 0) {
                    VtkModule.processFileInBackground(file.name, true);
                }
            } catch (e) {
                console.error("File reading error:", e);
            }
        })();
    }, useMainThread);
#else
    (void)useMainThread;
    SPDLOG_WARN("OpenFileStreamingBrowser is only supported in WebAssembly builds");
#endif
}

void OpenBrowserXsfFileDialog() {
#ifdef __EMSCRIPTEN__
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        fileInput.accept = '.xsf';
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];

            VtkModule.setProgressPopupText("Loading XSF file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);

            // 현재 구현은 .xsf를 LoadArrayBuffer()로 넘기고, C++에서 다시 XSF structure 경로로 분기한다.
            const reader = new FileReader();
            reader.readAsArrayBuffer(file);
            reader.onload = () => {
                try {
                    const data = new Uint8Array(reader.result);
                    VtkModule.FS.createDataFile('/', file.name, data, true, false, true);
                    VtkModule.loadArrayBuffer(file.name, true);
                }
                catch (e) {
                    console.error("XSF file loading error", e);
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
    SPDLOG_WARN("OpenXSFFileBrowser is only supported in WebAssembly builds");
#endif
}

void OpenBrowserXsfGridFileDialog() {
#ifdef __EMSCRIPTEN__
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        fileInput.accept = '.xsf';
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];

            VtkModule.setProgressPopupText("Loading XSF grid file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);

            const reader = new FileReader();
            reader.readAsArrayBuffer(file);
            reader.onload = () => {
                try {
                    const data = new Uint8Array(reader.result);
                    VtkModule.FS.createDataFile('/', file.name, data, true, false, true);
                    VtkModule.handleXSFGridFile(file.name);
                }
                catch (e) {
                    console.error("XSF grid file loading error", e);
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
    SPDLOG_WARN("OpenXSFGridFileBrowser is only supported in WebAssembly builds");
#endif
}

void OpenBrowserChgcarFileDialog() {
#ifdef __EMSCRIPTEN__
    EM_ASM({
        let fileInput = document.createElement('input');
        fileInput.type = 'file';
        fileInput.multiple = false;
        fileInput.accept = '.vasp,*CHGCAR*,*';
        fileInput.onchange = () => {
            if (fileInput.files.length == 0) {
                return;
            }
            const file = fileInput.files[0];

            VtkModule.setProgressPopupText("Loading CHGCAR file", `File(${file.name}) is loading, please wait...`);
            VtkModule.showProgressPopup(true);

            // 선택 파일을 MemFS에 올린 뒤 CHGCAR parser wrapper로 전달한다.
            const reader = new FileReader();
            reader.readAsArrayBuffer(file);
            reader.onload = () => {
                try {
                    const data = new Uint8Array(reader.result);
                    VtkModule.FS.createDataFile('/', file.name, data, true, false, true);
                    VtkModule.loadChgcarFile(file.name);
                }
                catch (e) {
                    console.error("CHGCAR file loading error", e);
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
    SPDLOG_WARN("OpenChgcarFileBrowser is only supported in WebAssembly builds");
#endif
}

} // namespace file::infrastructure
