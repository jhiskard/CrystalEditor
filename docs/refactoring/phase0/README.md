# Phase 0 Artifacts

작성일: 2026-08-07

이 디렉터리는 기능 기반/SOLID 리팩터링 Phase 0의 기준선 산출물을 보관한다. Phase 0은 본격적인 파일 이동 전에 현재 코드 구조, UI 결합, singleton 결합, build/host contract, embind API, smoke test 절차를 고정하는 단계이다.

## 실행 순서

1. `inventories/src_file_inventory.txt`에 현재 `src` 파일 목록과 파일 크기 기준 주요 파일을 저장한다.
2. `inventories/imgui_usage_inventory.txt`에 ImGui 직접 호출 위치를 저장한다.
3. `inventories/singleton_usage_inventory.txt`에 singleton 직접 호출 위치를 저장한다.
4. `inventories/host_contract_inventory.md`에 Web/VSCode host 계약을 정리한다.
5. `inventories/embind_api_inventory.md`에 embind API 이름을 고정한다.
6. `inventories/cmake_build_contract_inventory.md`에 CMake/build target 계약을 정리한다.
7. `logs/static_scan_baseline.log`에 주요 static scan 결과를 모은다.
8. `logs/build_web_baseline.log`와 `logs/build_vscode_baseline.log`에 기준선 빌드 결과를 저장한다.
9. `smoke_tests/*` checklist에 수동 검증 결과를 기록한다.

## 실행 결과

- `src/platform/build_profile.h`를 추가하여 `WB_VSCODE_EXTENSION`, `WB_USE_PTHREADS`, build profile name, default font preset 결정을 한 곳으로 감쌌다.
- `src/platform/host_capabilities.h`를 추가하여 host별 기능 차이를 표현할 수 있는 기본 구조를 마련했다.
- `src/ui/menu/menu_visibility_policy.h/cpp`를 추가하여 File menu의 browser structure import 표시 조건을 UI menu policy로 분리했다.
- `src/app.cpp`의 `App::SetInitFontSize()`와 File menu import 표시 조건은 helper를 통해 표현하되, web/vscode에서 기존 결과가 유지되도록 했다.
- `src/app.cpp`의 `App::renderAboutPopup()`에 Phase 0 완료 정보와 현재 `BUILD_TARGET` 표시를 직접 추가했다.
- `CMakeLists.txt`에 신규 Phase 0 helper 파일을 `webassembly/src/...` 경로 기준으로 등록했다.
- 신규 helper 파일에는 `docs/doxygen_comment_guide.md` 기준의 Doxygen 주석을 추가했고, `src/app.cpp`와 `CMakeLists.txt` 수정 지점에는 Phase 0 리팩터링으로 인한 변경 의도를 명시했다.
- helper 적용 후 static scan 결과를 `logs/regression_scan_after_helpers.log`에 저장했다.
- helper 적용 후 `BUILD_TARGET=web` 빌드는 `logs/build_web_after_helpers.log`에 저장했고 성공했다.
- helper 적용 후 `BUILD_TARGET=vscode` 빌드는 `logs/build_vscode_after_helpers.log`에 저장했고 성공했다.
- 수동 브라우저/VSCode WebView smoke test는 실행하지 않았으며, 결과 문서에 미수행 항목으로 남겼다.

## Phase 0 완료 기준

- 기준선 scan 결과가 저장되어 있다.
- `BUILD_TARGET=web` build 결과가 저장되어 있다.
- 가능하면 `BUILD_TARGET=vscode` build 결과도 저장되어 있다.
- embind API 이름과 CMake export option이 문서화되어 있다.
- 첫 helper 도입 후에도 web/vscode build 및 menu/font 조건의 의미가 바뀌지 않았음을 기록한다.
- About 창에서 Phase 0, completed 상태, 현재 build target이 표시된다.
- 신규/수정 코드 파일의 주석이 `docs/doxygen_comment_guide.md`를 따르고 리팩터링 변경 의도를 설명한다.
