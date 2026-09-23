# Phase 0 Smoke Test Results

작성일: 2026-08-07

## Web Build

- 수행 여부: 자동 빌드/계약 확인 완료, 수동 브라우저 UI smoke 미수행
- 기준선 빌드 로그: `../logs/build_web_baseline.log`
- helper 적용 후 빌드 로그: `../logs/build_web_after_helpers.log`
- 결과: 성공
- 확인한 산출물:
  - `build-wasm-output/web/VTK-Workbench.data` 18,374,950 bytes
  - `build-wasm-output/web/VTK-Workbench.js` 284,249 bytes
  - `build-wasm-output/web/VTK-Workbench.wasm` 18,922,992 bytes
- 계약 확인:
  - `BUILD_TARGET=web`
  - `WB_USE_PTHREADS=ON`
  - `VTK-Workbench.js`에 `createViewer` 문자열 존재
  - `VTK-Workbench.wasm`에 `Phase 0` 문자열 존재
  - `VTK-Workbench.wasm`에 `Baseline and Build/Host Contract Freeze` 문자열 존재
  - `VTK-Workbench.wasm`에 `Build target` 문자열 존재
  - `platform::DefaultFontSizePresetValue()`는 web build에서 Large에 해당하는 `2`를 반환하도록 유지
  - `ui::menu::MenuVisibilityPolicy::ShouldShowBrowserStructureImport()`는 web build에서 `true`를 반환하도록 유지
- 이슈: PowerShell에서 기준선 web build 로그 명령의 종료 코드가 stderr 처리 때문에 `1`로 표시된 적이 있으나, 로그와 산출물 기준으로 WASM build는 완료됨. helper 적용 후 web build는 종료 코드 `0`.

## VSCode Build

- 수행 여부: 자동 빌드/계약 확인 완료, 수동 VSCode extension UI smoke 미수행
- 기준선 빌드 로그: `../logs/build_vscode_baseline.log`
- helper 적용 후 빌드 로그: `../logs/build_vscode_after_helpers.log`
- 결과: 성공
- 확인한 산출물:
  - `build-wasm-output/vscode/VTK-Workbench.data` 18,374,950 bytes
  - `build-wasm-output/vscode/VTK-Workbench.js` 255,226 bytes
  - `build-wasm-output/vscode/VTK-Workbench.wasm` 18,764,928 bytes
- 계약 확인:
  - `BUILD_TARGET=vscode`
  - `WB_USE_PTHREADS=OFF`
  - `VTK-Workbench.js`에 `callMain` 문자열 존재
  - `VTK-Workbench.js`에 `onBrowserResize` 문자열 존재
  - `VTK-Workbench.wasm`에 `Phase 0` 문자열 존재
  - `VTK-Workbench.wasm`에 `Baseline and Build/Host Contract Freeze` 문자열 존재
  - `VTK-Workbench.wasm`에 `Build target` 문자열 존재
  - `platform::DefaultFontSizePresetValue()`는 vscode build에서 Small에 해당하는 `0`을 반환하도록 유지
  - `ui::menu::MenuVisibilityPolicy::ShouldShowBrowserStructureImport()`는 vscode build에서 `false`를 반환하도록 유지
- 이슈: 없음

## 비고

- 브라우저 클릭, 실제 파일 import/export, VSCode WebView resize 동작은 수동 smoke checklist에 따라 별도 수행해야 한다.
- `About Crystal Viewer` 창의 실제 화면 표시 확인은 Docker `/workbench` 수동 smoke test에서 수행해야 한다.
- helper 적용 후 static scan 결과는 `../logs/regression_scan_after_helpers.log`에 저장했다.
