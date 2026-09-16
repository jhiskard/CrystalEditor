#include "slice_png_export_bridge.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

namespace data::infrastructure {

#ifdef __EMSCRIPTEN__
EM_JS(void, download_slice_png, (const uint8_t* data, int width, int height, const char* filename, int nameLength), {
    const heap = (typeof HEAPU8 !== 'undefined') ? HEAPU8 :
                 ((typeof Module !== 'undefined' && Module.HEAPU8) ? Module.HEAPU8 :
                 ((typeof VtkModule !== 'undefined' && VtkModule.HEAPU8) ? VtkModule.HEAPU8 : null));
    if (!heap) {
        console.error("HEAPU8 is not available for PNG download.");
        return;
    }
    const w = Number(width);
    const h = Number(height);
    if (!Number.isFinite(w) || !Number.isFinite(h) || w <= 0 || h <= 0) {
        console.error("Invalid slice size for PNG download.");
        return;
    }
    const start = (typeof data === 'bigint') ? Number(data) : data;
    const size = w * h * 4;
    if (!start || !Number.isFinite(start) || !Number.isFinite(size) || size <= 0) {
        console.error("Invalid slice data for PNG download.");
        return;
    }
    const src = heap.subarray(start, start + size);
    const pixels = new Uint8ClampedArray(src);
    const canvas = document.createElement('canvas');
    canvas.width = w;
    canvas.height = h;
    const ctx = canvas.getContext('2d');
    if (!ctx) {
        console.error("Canvas 2D context is unavailable.");
        return;
    }
    const imageData = ctx.createImageData(w, h);
    imageData.data.set(pixels);
    ctx.putImageData(imageData, 0, 0);
    const name = (() => {
        if (!filename) {
            return 'slice.png';
        }
        const ptr = (typeof filename === 'bigint') ? Number(filename) : filename;
        if (!ptr || !Number.isFinite(ptr)) {
            return 'slice.png';
        }
        const len = Number(nameLength);
        if (!Number.isFinite(len) || len <= 0) {
            return 'slice.png';
        }
        const end = Math.min(ptr + len, heap.length);
        if (end <= ptr) {
            return 'slice.png';
        }
        try {
            return new TextDecoder('utf-8').decode(heap.subarray(ptr, end)) || 'slice.png';
        } catch (e) {
            return 'slice.png';
        }
    })();
    canvas.toBlob((blob) => {
        const link = document.createElement('a');
        link.href = URL.createObjectURL(blob);
        link.download = name || 'slice.png';
        document.body.appendChild(link);
        link.click();
        document.body.removeChild(link);
        setTimeout(() => URL.revokeObjectURL(link.href), 1000);
    }, 'image/png');
});
#endif

void DownloadSlicePng(
    const uint8_t* data,
    int width,
    int height,
    const char* filename,
    int nameLength) {
#ifdef __EMSCRIPTEN__
    download_slice_png(data, width, height, filename, nameLength);
#else
    (void)data;
    (void)width;
    (void)height;
    (void)filename;
    (void)nameLength;
#endif
}

} // namespace data::infrastructure
