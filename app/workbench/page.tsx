"use client";

import Script from "next/script";
import { useEffect, useRef, useState } from "react";

type VtkWasmModule = {
  FS: {
    createDataFile: (
      parent: string,
      name: string,
      data: Uint8Array,
      canRead: boolean,
      canWrite: boolean,
      canOwn: boolean
    ) => void;
    unlink?: (path: string) => void;
  };
  loadArrayBuffer: (name: string, deleteFile?: boolean) => void;
  handleStructureFile?: (name: string) => void;
  writeChunk?: (name: string, offset: number, ptr: number, length: number) => void;
  closeFile?: (name: string) => void;
  _malloc?: (size: number) => number;
  _free?: (ptr: number) => void;
  HEAPU8?: Uint8Array;
  processFileInBackground?: (name: string, deleteFile?: boolean) => void;
  initIdbfs: () => void;
  exportXSF?: (fileName: string) => void;
  integrateXSF?: (fileName: string) => void;
  showProgressPopup?: (show: boolean) => void;
  setProgressPopupText?: (title: string, text: string) => void;
  resize?: (width: number, height: number) => void;
};
// 전역 보강 대신 안전한 캐스팅을 위한 로컬 인터페이스
interface WindowWithVtk {
  VtkModule?: unknown;
}

export default function Workbench() {
  const vtkCanvasRef = useRef<HTMLCanvasElement>(null);
  const pendingImportRef = useRef<{ bytes: Uint8Array; fileName: string } | null>(null);
  const [ready, setReady] = useState(false);

  const handleContextMenu = (e: React.FormEvent<HTMLCanvasElement>) => {
    e.preventDefault(); // To prevent the browser context menu
  };

  const handleResize = () => {
    if (vtkCanvasRef.current) {
      // iframe 내부에서는 window.innerWidth가 정확하지 않을 수 있으므로
      // document.documentElement.clientWidth 등을 함께 고려하거나
      // 단순히 100%로 설정하고 부모 컨테이너에 맞깁니다.

      const width = window.innerWidth;
      const height = window.innerHeight;

      // Set canvas display size
      vtkCanvasRef.current.style.width = "100%";
      vtkCanvasRef.current.style.height = "100%";

      // Set canvas buffer size (considering device pixel ratio)
      const pixelRatio = window.devicePixelRatio || 1;
      vtkCanvasRef.current.width = width * pixelRatio;
      vtkCanvasRef.current.height = height * pixelRatio;

      console.log(`Canvas resized: ${width}x${height} (display), ${vtkCanvasRef.current.width}x${vtkCanvasRef.current.height} (buffer)`);

      // Notify WASM module if it's ready and has a resize function
      const vm = (window as unknown as WindowWithVtk).VtkModule as VtkWasmModule | undefined;
      if (vm && typeof vm.resize === "function") {
        vm.resize(vtkCanvasRef.current.width, vtkCanvasRef.current.height);
      }
    }
  };



  const normalizeFileName = (name: string, fallbackExt: string) => {
    if (!name || name.trim().length === 0) {
      return `structure.${fallbackExt}`;
    }
    const lower = name.toLowerCase();
    if (!lower.includes(".") && !lower.includes("chgcar")) {
      return `${name}.${fallbackExt}`;
    }
    return name;
  };

  const streamBytesToFile = async (vm: VtkWasmModule, fileName: string, bytes: Uint8Array) => {
    if (!vm.writeChunk || !vm._malloc || !vm._free || !vm.HEAPU8) {
      throw new Error("Streaming helpers are not available");
    }
    const safeName = fileName && fileName.trim().length > 0 ? fileName : "structure.xsf";
    const total = bytes.length;
    const chunkSize = 4 * 1024 * 1024;
    let offset = 0;

    while (offset < total) {
      const end = Math.min(offset + chunkSize, total);
      const chunk = bytes.subarray(offset, end);
      const ptr = vm._malloc(chunk.length);
      vm.HEAPU8.set(chunk, ptr);
      vm.writeChunk(safeName, offset, ptr, chunk.length);
      vm._free(ptr);
      offset = end;

      const percent = Math.floor((offset / total) * 100);
      vm.setProgressPopupText?.("Loading structure file", `File(${safeName}) is loading... ${percent}%`);
      await new Promise((resolve) => setTimeout(resolve, 0));
    }

    vm.closeFile?.(safeName);
  };

  const fetchArrayBufferWithProxy = async (url: string) => {
    let parsed: URL;
    try {
      parsed = new URL(url, window.location.href);
    } catch (err) {
      parsed = new URL(window.location.href);
    }

    const useProxyFirst = parsed.origin !== window.location.origin;
    if (useProxyFirst) {
      const proxyUrl = `/api/fetch-file?url=${encodeURIComponent(url)}`;
      const res = await fetch(proxyUrl, { cache: "no-cache" });
      if (!res.ok) {
        throw new Error(`Proxy HTTP ${res.status}`);
      }
      const buffer = await res.arrayBuffer();
      return new Uint8Array(buffer);
    }

    try {
      const res = await fetch(url, { cache: "no-cache" });
      if (!res.ok) {
        throw new Error(`HTTP ${res.status}`);
      }
      const buffer = await res.arrayBuffer();
      return new Uint8Array(buffer);
    } catch (err) {
      const proxyUrl = `/api/fetch-file?url=${encodeURIComponent(url)}`;
      const res = await fetch(proxyUrl, { cache: "no-cache" });
      if (!res.ok) {
        throw new Error(`Proxy HTTP ${res.status}`);
      }
      const buffer = await res.arrayBuffer();
      return new Uint8Array(buffer);
    }
  };

  const importBytesIntoModule = async (vm: VtkWasmModule, fileName: string, bytes: Uint8Array) => {
    if (!vm?.FS || !vm.FS.createDataFile) {
      throw new Error("VtkModule FS is not ready");
    }
    const safeName = fileName && fileName.trim().length > 0 ? fileName : "structure.xsf";
    try {
      vm.FS.unlink?.(`/${safeName}`);
    } catch (err) {
      // ??? ?? ? ???? ??
    }

    vm.setProgressPopupText?.("Loading structure file", `File(${safeName}) is loading, please wait...`);
    vm.showProgressPopup?.(true);

    const streamThreshold = 16 * 1024 * 1024;
    if (bytes.length >= streamThreshold && vm.writeChunk && vm._malloc && vm._free && vm.HEAPU8) {
      await streamBytesToFile(vm, safeName, bytes);
    } else {
      vm.FS.createDataFile("/", safeName, bytes, true, false, true);
    }

    if (typeof vm.handleStructureFile === "function") {
      vm.handleStructureFile(safeName);
      return;
    }
    if (typeof vm.loadArrayBuffer === "function") {
      vm.loadArrayBuffer(safeName, true);
      return;
    }
    throw new Error("No available loader in VtkModule");
  };

  // Workbench
  useEffect(() => {
    handleResize();
    window.addEventListener("resize", handleResize);
    document.addEventListener("fullscreenchange", handleResize);

    // 메시지 핸들러: 부모/오프너로부터 전달되는 XSF를 수신하여 즉시 임포트
    const handleMessage = async (e: MessageEvent<unknown>) => {
      const data = e.data as unknown;
      // ???? ?? origin ??? ??????.

      try {
        const typeLabel =
          typeof data === "object" && data !== null && "type" in data
            ? String((data as Record<string, unknown>).type)
            : typeof data;
        console.debug('[WorkbenchBridge][child] message received from', (e as MessageEvent).origin, 'type=', typeLabel);
        let bytes: Uint8Array | null = null;
        let fileName = "structure.xsf";

        if (typeof data === "string") {
          console.debug('[WorkbenchBridge][child] fetching XSF from url');
          const url = data;
          try {
            const parsed = new URL(url, window.location.href);
            const last = parsed.pathname.split("/").pop();
            if (last && last.trim().length > 0) {
              fileName = decodeURIComponent(last);
            }
          } catch (err) {
            const last = url.split("/").pop();
            if (last && last.trim().length > 0) {
              fileName = decodeURIComponent(last);
            }
          }
          fileName = normalizeFileName(fileName, "xsf");
          bytes = await fetchArrayBufferWithProxy(url);
        } else if (data && typeof data === "object") {
          const obj = data as Record<string, unknown>;
          if (obj.type === "integrate_xsf_text" && typeof obj.text === "string") {
            if (typeof obj.fileName === "string" && obj.fileName) {
              fileName = normalizeFileName(obj.fileName as string, "xsf");
            }
            const te = new TextEncoder();
            bytes = te.encode(obj.text as string);
            console.debug('[WorkbenchBridge][child] received integrate_xsf_text, fileName=', fileName, 'length=', bytes.length);
          } else if (typeof obj.url === "string") {
            if (typeof obj.fileName === "string" && obj.fileName) {
              fileName = obj.fileName as string;
            } else {
              try {
                const parsed = new URL(obj.url as string, window.location.href);
                const urlName = parsed.pathname.split("/").pop();
                if (urlName && urlName.trim().length > 0) {
                  fileName = decodeURIComponent(urlName);
                }
              } catch (err) {
                const urlName = (obj.url as string).split("/").pop();
                if (urlName && urlName.trim().length > 0) {
                  fileName = decodeURIComponent(urlName);
                }
              }
            }
            fileName = normalizeFileName(fileName, "xsf");
            console.debug('[WorkbenchBridge][child] fetching structure from url object, fileName=', fileName);
            bytes = await fetchArrayBufferWithProxy(obj.url as string);
          } else if (obj.data instanceof ArrayBuffer) {
            if (typeof obj.fileName === "string" && obj.fileName) {
              fileName = normalizeFileName(obj.fileName as string, "xsf");
            }
            bytes = new Uint8Array(obj.data);
            console.debug('[WorkbenchBridge][child] received ArrayBuffer payload, fileName=', fileName, 'length=', bytes.length);
          } else if (obj.arrayBuffer instanceof ArrayBuffer) {
            if (typeof obj.fileName === "string" && obj.fileName) {
              fileName = normalizeFileName(obj.fileName as string, "xsf");
            }
            bytes = new Uint8Array(obj.arrayBuffer);
            console.debug('[WorkbenchBridge][child] received arrayBuffer payload, fileName=', fileName, 'length=', bytes.length);
          }
        }

        if (bytes && bytes.length > 0) {
          const doImport = async () => {
            try {
              const vm = (window as unknown as WindowWithVtk).VtkModule as VtkWasmModule;
              await importBytesIntoModule(vm, fileName, bytes as Uint8Array);
              console.debug('[WorkbenchBridge][child] structure imported via MemFS', fileName, 'bytes=', bytes.length);
            } catch (err) {
              console.error("Failed to import structure into VtkModule", err);
            }
          };

          if ((window as unknown as WindowWithVtk).VtkModule) {
            void doImport();
          } else {
            pendingImportRef.current = { bytes, fileName };
            console.debug('[WorkbenchBridge][child] VtkModule not ready, pending structure stored', fileName, 'length=', bytes.length);
          }
        }
      } catch (err) {
        console.error("Workbench message handler error", err);
      }
    };
    window.addEventListener("message", handleMessage);

    const params = new URLSearchParams(window.location.search);
    const autoUrl = params.get("file");
    const autoName = params.get("name");
    if (autoUrl) {
      const payload = autoName ? { url: autoUrl, fileName: autoName } : autoUrl;
      handleMessage(new MessageEvent("message", { data: payload }));
    }

    // 부모/오프너에게 XSF 데이터를 요청
    try {
      const req = { type: "request_xsf" };
      window.parent?.postMessage(req, "*");
      window.opener?.postMessage(req, "*");
      console.debug('[WorkbenchBridge][child] request_xsf sent (on mount)');
    } catch (err) {
      console.error("Failed to request XSF from parent/opener", err);
    }

    return () => {
      window.removeEventListener("resize", handleResize);
      document.removeEventListener("fullscreenchange", handleResize);
      window.removeEventListener("message", handleMessage);
    };
  }, []);

  const handleLoad = () => {
    console.log("Success to find VTK wasm");

    const moduleConfig = {
      print: (function () {
        return function (...args: string[]) {
          const text = args.join(" ");
          console.log(text);
        };
      })(),
      printErr: function (...args: string[]) {
        const text = args.join(" ");
        console.error(text);
      },
      canvas: (function () {
        const canvas = document.getElementById("canvas") as HTMLCanvasElement;

        // Set initial canvas size before creating WebGL context
        if (canvas.width === 0 || canvas.height === 0) {
          canvas.width = Math.max(window.innerWidth, 800);
          canvas.height = Math.max(window.innerHeight - 56, 600);
        }

        canvas.addEventListener(
          "webglcontextlost",
          function (e) {
            alert("WebGL context lost, please reload the page");
            e.preventDefault();
          },
          false
        );

        // Try to create WebGL2 context first, fallback to WebGL1
        let gl: WebGLRenderingContext | WebGL2RenderingContext | null = canvas.getContext("webgl2", {
          alpha: false,
          depth: true,
          antialias: false,
          preserveDrawingBuffer: true,
        });

        let webglVersion = "WebGL2";

        if (!gl) {
          console.warn("WebGL2 not supported, trying WebGL1...");
          gl = canvas.getContext("webgl", {
            alpha: false,
            depth: true,
            antialias: false,
            preserveDrawingBuffer: true,
          });
          webglVersion = "WebGL1";
        }

        if (!gl) {
          console.error("Neither WebGL2 nor WebGL1 is supported");
          alert("WebGL is not supported. Please use a browser that supports WebGL.");
          // Return a dummy canvas to satisfy TypeScript, VTK will handle the error
          const dummyCanvas = document.createElement('canvas');
          dummyCanvas.width = 800;
          dummyCanvas.height = 600;
          return dummyCanvas;
        }

        console.log(`${webglVersion} context created successfully`);
        console.log("WebGL Version:", gl.getParameter(gl.VERSION));
        console.log("WebGL Renderer:", gl.getParameter(gl.RENDERER));

        return canvas;
      })(),
      setStatus: function (text: string) {
        if (text.length) {
          console.log("Status:", text);
        }
      },
      onRuntimeInitialized: function () {
        console.log("VtkModule runtime initialized.");

        const canvas = document.getElementById("canvas") as HTMLCanvasElement;

        // focus on the canvas to grab keyboard inputs.
        canvas.setAttribute("tabindex", "0");

        // grab focus when the render window region receives mouse clicks.
        canvas.addEventListener("click", () => canvas.focus());
      },
      locateFile: function (path: string) {
        if (path.endsWith(".wasm")) {
          return `/wasm/${path}?v=${new Date().getTime()}`;
        }
        return `/wasm/${path}`;
      },
    };

    createViewer(moduleConfig).then((module) => {
      console.log("VtkModule instance initialized.");

      // Host contract: expose the initialized module as window.VtkModule.
      (window as unknown as WindowWithVtk).VtkModule = module as unknown;

      // Mount IDBFS
      module.initIdbfs();

      handleResize();

      // Module ready
      setReady(true);

      // 모듈 초기화 이후, 대기 중이던 XSF가 있으면 즉시 임포트
      if (pendingImportRef.current) {
        try {
          const vm2 = module as unknown as VtkWasmModule;
                    void importBytesIntoModule(vm2, pendingImportRef.current.fileName, pendingImportRef.current.bytes);
          console.debug('[WorkbenchBridge][child] pending structure imported after init', pendingImportRef.current.fileName, 'bytes=', pendingImportRef.current.bytes.length);
        } catch (e) {
          console.error("Failed to import pending structure", e);
        } finally {
          pendingImportRef.current = null;
        }
      }


      // 혹시 부모가 아직 응답하지 않았다면, 모듈 초기화 후 한 번 더 요청
      try {
        const req = { type: "request_xsf" };
        window.parent?.postMessage(req, "*");
        window.opener?.postMessage(req, "*");
        console.debug('[WorkbenchBridge][child] request_xsf sent (after init)');
      } catch (err) {
        console.error("Failed to request XSF after init", err);
      }
    });

    //! Check browser support.
    function isWasmSupported() {
      try {
        if (
          typeof WebAssembly === "object" &&
          typeof WebAssembly.instantiate === "function"
        ) {
          const aDummyModule = new WebAssembly.Module(
            Uint8Array.of(0x0, 0x61, 0x73, 0x6d, 0x01, 0x00, 0x00, 0x00)
          );
          if (aDummyModule instanceof WebAssembly.Module) {
            return (
              new WebAssembly.Instance(aDummyModule) instanceof
              WebAssembly.Instance
            );
          }
        }
      } catch (e) {
        console.error(e);
      }
      return false;
    }

    if (!isWasmSupported()) {
      alert(
        "Your browser cannot support WebAssembly! Please install a modern browser."
      );
    }
  };

  return (
  <div className="relative h-full">

    <canvas
      ref={vtkCanvasRef}
      onContextMenu={handleContextMenu}
      id="canvas"
      className="outline-none block"
      style={{
        width: "100%",
        height: "100%",
        minWidth: "400px",
        minHeight: "300px",
      }}
    ></canvas>

    <Script
      src={`/wasm/VTK-Workbench.js?v=${new Date().getTime()}`}
      strategy="afterInteractive"
      onLoad={handleLoad}
      onError={(e) => {
        console.error("Failed to find VTK wasm", e);
      }}
    />
  </div>
  );
}
