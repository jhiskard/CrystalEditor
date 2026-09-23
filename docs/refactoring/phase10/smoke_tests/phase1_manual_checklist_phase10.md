# Phase 10 Phase 1 Baseline Manual Checklist

작성일: 2026-08-27

## 판정 요약

Phase 1 기준 전체 수동 확인 체크리스트는 작성했지만, 실제 web `/workbench` 및 VSCode WebView 수동 확인은 fresh artifacts가 없어 수행하지 못했다.

| 기준 영역 | 확인 항목 | Phase 10 상태 |
| --- | --- | --- |
| Bootstrap/host | `main.cpp` bootstrap 순서, web `createViewer`, vscode `callMain` | Source scan only. No intentional source contract change |
| Emscripten exports | `_onBrowserResize`, exported runtime/functions, embind public API 이름 | Source scan only. Artifact check BLOCKED |
| File menu | web Open Structure File 표시, vscode 숨김 | Source scan only. Runtime BLOCKED |
| File import | MemFS chunk/file delivery, progress popup, background processing | Not run. Contract files not intentionally changed |
| File export | `window.vscodeApi` `exportFile` postMessage 우선, browser Blob fallback | Source scan only. Runtime BLOCKED |
| `/api/integrate-xsf` | request/response contract | Source scan only. Runtime BLOCKED |
| Viewer | canvas render, resize, rotate/pan/zoom/reset, projection | Runtime BLOCKED |
| Toolbar | position, icon buttons, camera align, arrow step | Source PASS, runtime BLOCKED |
| Build/Edit | Bravais lattice UI sizing, periodic/edit smoke | Source PASS for common metrics, runtime BLOCKED |
| Measurement | distance/angle/dihedral/center click/drag/overlay | Source partial PASS, blocker remains, runtime BLOCKED |
| Data | CHGCAR/XSF load, surface/slice/magnetization, slice capture | Source PASS for scene gateway, runtime BLOCKED |
| Mesh | volume controls, shared settings, model tree visibility | Source PASS for Mesh service boundary, runtime BLOCKED |
| Utilities | Brillouin Zone window, BZ mode enter/exit/clear/options | Source PASS for BZ folder/session cleanup, runtime BLOCKED |
| Windows/Layout | docking/window visibility keys | Source scan only. Runtime BLOCKED |
| About | modal title `About Crystal Viewer`, Phase 10 strings | Source PASS, artifact/runtime BLOCKED |
| Docker `/workbench` | HTTP 200 | BLOCKED by Docker daemon |
| VSCode extension | package/install/WebView smoke | BLOCKED by Docker daemon and no fresh package |

## 차단 사유

- Docker Desktop daemon endpoint unavailable: `npipe:////./pipe/dockerDesktopLinuxEngine`
- web/vscode WASM builds failed before artifacts were produced.
- Therefore runtime/manual checks must remain not run for Phase 10.
