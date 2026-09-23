# Phase 3 작업 기록

작성일: 2026-08-13

## 목적

Phase 3는 `main.cpp` bootstrap 실행 순서와 web/vscode Emscripten export 계약을 이후 리팩터링의 기준선으로 고정하는 단계이다. 기능 이동, composition root 변경, runtime wiring 변경은 수행하지 않는다.

## 기준선

- 기준 결과 평가서: `docs/refactoring/phase2_detailed_work_result.md`
- 상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`
- 현재 작업트리에는 Phase 2 산출물로 보이는 `CMakeLists.txt`, `src/app.cpp`, 신규 architecture skeleton 디렉터리 변경이 존재한다. Phase 3에서는 이를 되돌리지 않고 기준선으로 삼는다.

## 보호 규칙

- `src/main.cpp`의 App, MeshManager, GLFW, ImGui, Emscripten main loop 실행 순서를 변경하지 않는다.
- `BUILD_TARGET=web`은 `createViewer` modularized bootstrap과 `FS`, `WORKERFS` runtime method 계약을 유지한다.
- `BUILD_TARGET=vscode`는 `callMain` runtime method와 `_onBrowserResize` exported function 계약을 유지한다.
- `src/platform/vscode_webview_bridge.*`의 C linkage, `EMSCRIPTEN_KEEPALIVE`, `WB_VSCODE_EXTENSION` guard, resize 갱신 순서를 변경하지 않는다.
- `src/bind_function.cpp` embind public API 이름을 변경하지 않는다.
- 필요한 경우 계약 보존 의도를 설명하는 한글 주석만 보강한다.

## 산출물

- `inventories/bootstrap_contract_before_phase3.md`
- `inventories/bootstrap_sequence_before_phase3.md`
- `inventories/cmake_export_contract_before_phase3.txt`
- `inventories/embind_api_before_phase3.txt`
- `inventories/host_bridge_touchpoints_before_phase3.md`
- `logs/static_scan_before_phase3.log`

after inventory, build/smoke 로그, 수동 체크리스트, 최종 결과 평가는 Phase 3 작업 완료 시점에 같은 디렉터리 아래에 추가한다.
