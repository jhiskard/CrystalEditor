# Phase 3 host bridge touchpoints after

작성일: 2026-08-13

## before/after 판정

- web `createViewer` bootstrap 계약 유지
- vscode `callMain` runtime method 계약 유지
- vscode `_onBrowserResize` exported function 계약 유지
- `RegisterVscodeResizeWindow(window)` 호출 위치 유지
- `g_vscodeResizeWindow` compile guard 유지
- `bind_function.cpp` embind API 이름 유지
- Phase 3 변경은 보호 계약 주석과 About 표시 갱신으로 제한됨

## web / Next.js workbench

| 위치 | touchpoint | after 계약 |
| ---- | ---------- | ---------- |
| `CMakeLists.txt` | `-sMODULARIZE=1`, `-sEXPORT_NAME='createViewer'` | 변경 없음 |
| `CMakeLists.txt` | `EXPORTED_RUNTIME_METHODS=['FS','WORKERFS']` | 변경 없음. `callMain` 추가 없음 |
| `app/workbench/page.tsx` | `createViewer(moduleConfig).then(...)` | 변경 없음 |
| `app/workbench/page.tsx` | `module.initIdbfs()` | 변경 없음 |
| `app/workbench/page.tsx` | embind loader API | 변경 없음 |

## vscode / WebView

| 위치 | touchpoint | after 계약 |
| ---- | ---------- | ---------- |
| `CMakeLists.txt` | `EXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize` | 변경 없음 |
| `CMakeLists.txt` | `EXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain` | 변경 없음 |
| `src/main.cpp` | `platform::RegisterVscodeResizeWindow(window)` | 호출 순서 변경 없음. Phase 3 보호 주석 추가 |
| `src/platform/vscode_webview_bridge.cpp` | `extern "C"`, `EMSCRIPTEN_KEEPALIVE`, `onBrowserResize` | 구현 변경 없음. Phase 3 보호 주석 추가 |
| `src/platform/vscode_webview_bridge.cpp` | `g_vscodeResizeWindow` | `WB_VSCODE_EXTENSION` build guard 유지 |

## dependency boundary scan

`dependency_boundary_scan_after_phase3.log` 기준:

- 신규 application/domain boundary concrete dependency scan: `(no matches)`
- `WB_VSCODE_EXTENSION`, `WB_USE_PTHREADS` touchpoint는 CMake, platform helper, menu visibility policy, vscode bridge로 제한
- `git diff --check`: exit code 0

## 주의

`static_scan_before_phase3.log`와 `static_scan_after_phase3.log`의 resize callback scan은 `extern` 패턴에서 `src/atoms/domain/cell_manager.h`의 `extern CellInfo`를 함께 표시한다. 이는 `_onBrowserResize` executable touchpoint가 아니며 Phase 3 계약 판정에서는 제외한다.
