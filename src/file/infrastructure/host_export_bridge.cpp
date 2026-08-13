/**
 * @file host_export_bridge.cpp
 * @brief Export/download와 integrate host bridge의 Emscripten JavaScript 호출부를 구현한다.
 *
 * @details FileLoader의 transitional facade는 export text 생성 후 이 adapter만 호출한다. 이 파일은
 * WebAssembly heap decoding, VSCode WebView postMessage 우선 경로, browser Blob download fallback,
 * `/api/integrate-xsf` POST 계약을 소유한다.
 */
#include "host_export_bridge.h"

#include "../../config/log_config.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>

/**
 * @brief WebAssembly heap의 text buffer를 host 환경에 맞게 파일 download 요청으로 전달한다.
 */
EM_JS(void, download_text_file,
      (const char* filename, int nameLength, const char* content, int contentLength), {
    const heap = (typeof HEAPU8 !== 'undefined') ? HEAPU8 :
                 ((typeof Module !== 'undefined' && Module.HEAPU8) ? Module.HEAPU8 :
                 ((typeof VtkModule !== 'undefined' && VtkModule.HEAPU8) ? VtkModule.HEAPU8 : null));

    if (!heap) {
        console.error("HEAPU8 is not available for file download.");
        return;
    }

    const namePtr = (typeof filename === 'bigint') ? Number(filename) : filename;
    const nameLen = Number(nameLength);
    const dataPtr = (typeof content === 'bigint') ? Number(content) : content;
    const dataLen = Number(contentLength);

    if (!namePtr || !Number.isFinite(namePtr)) {
        console.error("Invalid filename for file download.");
        return;
    }

    if (!dataPtr || !Number.isFinite(dataPtr) || !Number.isFinite(dataLen) || dataLen <= 0) {
        console.error("Invalid content for file download.");
        return;
    }

    let nameEnd = namePtr;
    if (Number.isFinite(nameLen) && nameLen > 0) {
        nameEnd = Math.min(namePtr + nameLen, heap.length);
    } else {
        const maxScan = Math.min(namePtr + 1024, heap.length);
        while (nameEnd < maxScan && heap[nameEnd] !== 0) {
            nameEnd++;
        }
    }

    const dataEnd = Math.min(dataPtr + dataLen, heap.length);
    const nameBytes = heap.subarray(namePtr, nameEnd);
    const dataBytes = heap.subarray(dataPtr, dataEnd);

    let name = 'structure.txt';
    let decoded = "";

    try {
        decoded = new TextDecoder('utf-8').decode(nameBytes);
    } catch (e) {}

    if (!decoded && typeof UTF8ToString === 'function') {
        try {
            decoded = UTF8ToString(namePtr);
        } catch (e) {}
    }

    if (decoded) {
        name = decoded;
    }

    const dataCopy = new Uint8Array(dataBytes);
    console.log("[export] nameLength:", nameLength, "decodedName:", name, "bytes:", dataCopy.length);

    // VS Code Webview / code-server extension 환경
    // acquireVsCodeApi()를 여기서 다시 호출하지 말고,
    // extension.js에서 window.vscodeApi로 노출한 객체를 사용한다.
    if (window.vscodeApi && typeof window.vscodeApi.postMessage === 'function') {
        try {
            const text = new TextDecoder('utf-8').decode(dataCopy);

            window.vscodeApi.postMessage({
                type: 'exportFile',
                fileName: name,
                content: text
            });

            console.log("[export] sent to VS Code extension host:", name);
            return;
        } catch (e) {
            console.error("[export] failed to postMessage to VS Code extension host.", e);
        }
    }

    // 일반 브라우저 / Node.js web 배포 fallback
    try {
        const blob = new Blob([dataCopy], { type: 'text/plain;charset=utf-8' });
        const link = document.createElement('a');
        const url = URL.createObjectURL(blob);

        link.href = url;
        link.download = name;
        link.style.display = 'none';

        document.body.appendChild(link);
        link.click();
        document.body.removeChild(link);

        setTimeout(() => URL.revokeObjectURL(url), 1000);
        console.log("[export] browser download triggered:", name);
    } catch (e) {
        console.error("[export] browser download failed.", e);
    }
});

/**
 * @brief 생성된 XSF text를 Next.js integrate bridge route로 POST한다.
 */
EM_JS(void, post_xsf_to_api,
      (const char* filename, int nameLength, const char* content, int contentLength), {
    const heap = (typeof HEAPU8 !== 'undefined') ? HEAPU8 :
                 ((typeof Module !== 'undefined' && Module.HEAPU8) ? Module.HEAPU8 :
                 ((typeof VtkModule !== 'undefined' && VtkModule.HEAPU8) ? VtkModule.HEAPU8 : null));
    if (!heap) {
        console.error("HEAPU8 is not available for integrate request.");
        return;
    }
    const namePtr = (typeof filename === 'bigint') ? Number(filename) : filename;
    const nameLen = Number(nameLength);
    const dataPtr = (typeof content === 'bigint') ? Number(content) : content;
    const dataLen = Number(contentLength);
    if (!dataPtr || !Number.isFinite(dataPtr) || !Number.isFinite(dataLen) || dataLen <= 0) {
        console.error("Invalid XSF content for integrate request.");
        return;
    }
    let nameEnd = namePtr;
    if (Number.isFinite(nameLen) && nameLen > 0 && namePtr) {
        nameEnd = Math.min(namePtr + nameLen, heap.length);
    } else if (namePtr) {
        const maxScan = Math.min(namePtr + 1024, heap.length);
        while (nameEnd < maxScan && heap[nameEnd] !== 0) {
            nameEnd++;
        }
    }
    const dataEnd = Math.min(dataPtr + dataLen, heap.length);
    const nameBytes = (namePtr && nameEnd > namePtr) ? heap.subarray(namePtr, nameEnd) : null;
    const dataBytes = heap.subarray(dataPtr, dataEnd);
    let name = "structure.xsf";
    let decodedName = "";
    if (nameBytes) {
        try {
            decodedName = new TextDecoder('utf-8').decode(nameBytes);
        } catch (e) {}
    }
    if (!decodedName && typeof UTF8ToString === 'function' && namePtr) {
        try {
            decodedName = UTF8ToString(namePtr);
        } catch (e) {}
    }
    if (decodedName) {
        name = decodedName;
    }
    let text = "";
    try {
        const dataCopy = new Uint8Array(dataBytes);
        text = new TextDecoder('utf-8').decode(dataCopy);
    } catch (e) {
        console.error("Failed to decode XSF text for integrate request.", e);
        return;
    }
    console.log("[integrate] POST /api/integrate-xsf name=", name, "bytes=", dataLen);
    fetch("/api/integrate-xsf", {
        method: "POST",
        headers: {
            "Content-Type": "text/plain; charset=utf-8",
            "X-File-Name": name
        },
        body: text
    }).then((res) => {
        if (!res.ok) {
            throw new Error(`HTTP ${res.status}`);
        }
        return res.text();
    }).then((body) => {
        console.log("[integrate] success", body);
    }).catch((err) => {
        console.error("[integrate] failed", err);
    });
});
#endif

namespace file::infrastructure {

void DownloadTextFileToHost(const std::string& fileName, const std::string& content) {
#ifdef __EMSCRIPTEN__
    download_text_file(fileName.c_str(),
                       static_cast<int>(fileName.size()),
                       content.c_str(),
                       static_cast<int>(content.size()));
#else
    (void)fileName;
    (void)content;
    SPDLOG_WARN("ExportStructure is only supported in WebAssembly builds");
#endif
}

void PostXsfToIntegrateApi(const std::string& fileName, const std::string& content) {
#ifdef __EMSCRIPTEN__
    post_xsf_to_api(fileName.c_str(),
                    static_cast<int>(fileName.size()),
                    content.c_str(),
                    static_cast<int>(content.size()));
#else
    (void)fileName;
    (void)content;
    SPDLOG_WARN("IntegrateXSF is only supported in WebAssembly builds");
#endif
}

} // namespace file::infrastructure
