# Phase 4 세부 작업 결과 평가서

작성일: 2026-08-14

수동 확인 반영일: 2026-08-19

## 1. 요약 평가

Phase 4의 핵심 목표인 App UI shell, menu, dialogs, window state, layout/focus, settings 책임 분리는 수행되었다. Phase 3 결과 평가서를 기준선으로 삼아 P4-0/P4-1 inventory를 먼저 작성했고, `main.cpp` bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름, web/vscode menu/font/resize 계약은 변경하지 않았다.

평가 결론은 "Phase 4 완료"이다. `BUILD_TARGET=web` 및 `BUILD_TARGET=vscode` WASM build, Docker `/workbench` HTTP 200 smoke, VSIX package 생성, VS Code extension 설치는 완료되었다. 이후 2026-08-19 사용자 수동 확인 완료 및 결과표 업데이트 사항을 반영했으며, 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 확인 기준 신규 회귀는 없는 것으로 기록한다.

## 2. 주요 산출물 평가

| 구분 | 산출물 | 평가 |
| --- | --- | --- |
| Phase 4 문서 디렉터리 | `docs/refactoring/phase4/` | 완료 |
| Phase 4 README | `docs/refactoring/phase4/README.md` | 완료 |
| before inventory | `docs/refactoring/phase4/inventories/*_before_phase4.md` | 완료 |
| after inventory | `docs/refactoring/phase4/inventories/*_after_phase4.md` | 완료 |
| 정적 scan 로그 | `docs/refactoring/phase4/logs/*_scan_*_phase4.log` | 완료 |
| build 로그 | `docs/refactoring/phase4/logs/build_web_phase4.log`, `build_vscode_phase4.log` | 완료 |
| Docker smoke 로그 | `docs/refactoring/phase4/logs/docker_workbench_phase4.log` | 완료 |
| VSCode extension 로그 | `docs/refactoring/phase4/logs/vscode_extension_package_phase4.log` | 완료 |
| About/export/embind 문자열 로그 | `about_strings_*_phase4.log`, `export_strings_phase4.log`, `embind_public_api_phase4.log` | 완료 |
| 수동 확인 체크리스트 | `docs/refactoring/phase4/smoke_tests/manual_checklist_phase4.md` | 완료. 사용자 수동 확인 완료 사항 반영 |

## 3. 작업 항목별 평가

| 항목 | 내용 | 결과 |
| --- | --- | --- |
| P4-0 | 기준선 준비 및 보호 규칙 확인 | 완료 |
| P4-1 | Phase 4 시작 기준선 inventory 작성 | 완료 |
| P4-2 | `WindowState` 도입 | 완료 |
| P4-3 | Dialog renderer 분리 | 완료 |
| P4-4 | Main menu renderer 분리 | 완료 |
| P4-5 | DockSpace shell과 layout bar 분리 | 완료 |
| P4-6 | `LayoutPresetService`와 `FocusService` 분리 | 완료 |
| P4-7 | Window visibility 저장/복원 분리 | 완료 |
| P4-8 | Default UI settings provider 정리 | 완료 |
| P4-9 | CMake source list 갱신 및 주석 점검 | 완료 |
| P4-10 | after inventory 및 정적 scan | 완료 |
| P4-11 | web build 및 Docker smoke | 완료 |
| P4-12 | vscode build 및 extension smoke | 완료 |
| P4-13 | 전체 기능 수동 확인 | 완료. 사용자 실제 UI 클릭 기반 수동 확인 완료 사항 반영 |
| P4-14 | Phase 4 결과 평가서 작성 | 완료 |

## 4. 코드 변경 평가

수정 코드 파일:

- `CMakeLists.txt`
- `src/app.cpp`
- `src/app.h`

추가 코드 파일:

- `src/windows/domain/window_state.h`
- `src/windows/application/focus_service.cpp`
- `src/windows/application/focus_service.h`
- `src/windows/application/layout_preset_service.cpp`
- `src/windows/application/layout_preset_service.h`
- `src/windows/application/window_visibility_store.cpp`
- `src/windows/application/window_visibility_store.h`
- `src/settings/application/default_ui_settings_provider.cpp`
- `src/settings/application/default_ui_settings_provider.h`
- `src/ui/dialogs/about_dialog.cpp`
- `src/ui/dialogs/about_dialog.h`
- `src/ui/dialogs/progress_popup.cpp`
- `src/ui/dialogs/progress_popup.h`
- `src/ui/app_shell/dockspace_shell.cpp`
- `src/ui/app_shell/dockspace_shell.h`
- `src/ui/app_shell/layout_bar.cpp`
- `src/ui/app_shell/layout_bar.h`
- `src/ui/menu/main_menu_bar.cpp`
- `src/ui/menu/main_menu_bar.h`

변경 요약:

- `App`가 직접 보유하던 주요 window visibility flag를 `windows::domain::WindowState`로 이동했다.
- About dialog와 progress popup 렌더링을 `src/ui/dialogs/`로 이동하고, `App`에는 legacy facade만 남겼다.
- DockSpace parent window와 layout bar button 렌더링을 `src/ui/app_shell/`로 이동했다.
- menu bar rendering을 `src/ui/menu/main_menu_bar.*`로 이동하고, feature 실행은 callback 구조로 `App`에서 연결했다.
- layout preset 적용과 reset floating geometry 계산을 `LayoutPresetService`로 이동했다.
- focus target, window title mapping, 2-frame focus retry를 `FocusService`로 이동했다.
- `/settings/window_visibility.ini` 저장/복원을 `WindowVisibilityStore`로 이동했다.
- build profile 기반 default font preset을 `DefaultUiSettingsProvider`로 이름 붙여 분리했다.
- About Phase 정보는 `Phase 4`, `App UI Shell Separation`, `completed`, `2026-08-14`로 갱신했다.

## 5. 보호 계약 평가

| 계약 | 결과 | 근거 |
| --- | --- | --- |
| `main.cpp` bootstrap 순서 | 보존 | `src/main.cpp` 미수정 |
| web `createViewer(moduleConfig)` bootstrap | 보존 | `CMakeLists.txt` export option 유지, `export_strings_phase4.log` 확인 |
| vscode `callMain` runtime method | 보존 | `CMakeLists.txt` runtime method 유지, `export_strings_phase4.log` 확인 |
| vscode `_onBrowserResize` export | 보존 | `CMakeLists.txt`, `src/platform/vscode_webview_bridge.*` 미변경, scan 확인 |
| embind public API 이름 | 보존 | `src/bind_function.cpp` 미수정, `embind_public_api_phase4.log` 확인 |
| web File import menu 표시 | 보존 | `MenuVisibilityPolicy::ShouldShowBrowserStructureImport()` 호출 유지 |
| vscode File import menu 숨김 | 보존 | `MenuVisibilityPolicy` 계약 유지 |
| web default font Large | 보존 | `DefaultUiSettingsProvider`가 `platform::DefaultFontSizePresetValue()` 위임 |
| vscode default font Small | 보존 | build profile default provider 위임 |
| window visibility key | 보존 | `WindowVisibilityStore`가 Phase 3 실제 key 유지 |

## 6. 검증 결과

`BUILD_TARGET=web` 최종 확인:

- 로그: `docs/refactoring/phase4/logs/build_web_phase4.log`
- `BUILD_TARGET=web`
- `WB_USE_PTHREADS=ON`
- `WASM build completed`
- web WASM About 문자열 확인: `Phase 4`, `completed`, `App UI Shell Separation`, `Build target`

Docker `/workbench` 최종 확인:

- 로그: `docs/refactoring/phase4/logs/docker_workbench_phase4.log`
- image: `crystalviewer-nextjs:0.0.4`
- 확인 URL: `http://localhost:3004/workbench`
- 결과: HTTP 200, response length 5787
- container는 확인 후 중지했다.

`BUILD_TARGET=vscode` 최종 확인:

- 로그: `docs/refactoring/phase4/logs/build_vscode_phase4.log`
- `BUILD_TARGET=vscode`
- `WB_USE_PTHREADS=OFF`
- `WASM build completed`
- vscode WASM About 문자열 확인: `Phase 4`, `completed`, `App UI Shell Separation`, `Build target`

VSCode Extension 최종 확인:

- 로그: `docs/refactoring/phase4/logs/vscode_extension_package_phase4.log`
- extension root: `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`
- vscode build 산출물을 extension `media/`에 복사 완료
- `vsce.cmd package` 성공
- VSIX: `crystal-viewer-0.0.4.vsix`, 129,681,423 bytes
- `code.cmd --install-extension crystal-viewer-0.0.4.vsix --force` 성공
- 설치 확인: `kisti-edison.crystal-viewer@0.0.4`
- 참고: 설치 목록에 기존 `undefined_publisher.crystal-viewer@0.0.1`도 함께 표시되었다. Phase 4 작업에서는 제거하지 않았다.
- VS Code CLI 실행 중 Node `DEP0169 url.parse()` deprecation warning이 출력되었으나 install command exit code는 0이었다.

정적 검증:

- `git diff --check`: exit code 0. Windows line ending 변환 경고만 출력되었다.
- `static_scan_after_phase4.log`: `BeginMenu`/`MenuItem` 렌더링은 `src/ui/menu/main_menu_bar.cpp`에 위치한다.
- `dependency_boundary_scan_after_phase4.log`: embind/export/bootstrap touchpoint가 기존 파일에 유지된다.
- `export_strings_phase4.log`: `createViewer`, `callMain`, `_onBrowserResize`, `onBrowserResize` 문자열을 확인했다.

## 7. 수동 확인 완료 및 참고 사항

- Docker image `crystalviewer-nextjs:0.0.4`를 빌드하고 `/workbench` HTTP 200 응답을 확인했다.
- VSCode extension `media/`에 vscode WASM 산출물을 복사하고 VSIX package를 생성한 뒤 VS Code에 설치했다.
- 2026-08-19 사용자 수동 확인 완료 및 결과표 업데이트 사항을 반영했다.
- Phase 3 참고사항인 `VTK-Workbench.js` preload warning과 Brillouin Zone Plot 반복 `[info]` 로그는 Phase 4에서 수정하지 않았다.

## 8. Phase 4 이후 전체 기능 수동 확인 체크리스트

상세 체크리스트 파일: `docs/refactoring/phase4/smoke_tests/manual_checklist_phase4.md`

| 항목 | 결과 | 비고 |
| --- | --- | --- |
| 8.1 공통 조건 | 수행 | web/vscode build, Docker HTTP smoke, VSIX package/install 완료 |
| 8.2 공통 UI 및 Viewer | 수행 | About 문자열 확인과 실제 Viewer/UI 클릭 확인 완료 |
| 8.3 File 메뉴 | 수행 | 실제 web UI import/export 확인 완료 |
| 8.4 Build 메뉴 | 수행 | 실제 UI 클릭 확인 완료 |
| 8.5 Edit 메뉴 | 수행 | 실제 UI 클릭 확인 완료 |
| 8.6 Measurement 메뉴 | 수행 | 실제 UI 클릭 확인 완료 |
| 8.7 Data 메뉴 | 수행 | 실제 UI 클릭 확인 완료 |
| 8.8 Utilities 메뉴 | 수행 | 실제 UI 클릭 확인 완료 |
| 8.9 Settings 메뉴 | 수행 | 실제 UI 클릭 확인 완료 |
| 8.10 Windows 메뉴와 Layout | 수행 | 실제 UI 클릭 확인 완료 |
| 8.11 VSCode Extension | 수행 | package/install, 문자열 확인, 실제 WebView 클릭 확인 완료 |
| 8.12 결과 기록 | 완료 | 자동/CLI 및 실제 UI 확인 기준 신규 회귀 없음 |

제외 항목:

- `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 기존 오동작으로 제외한다.
- `/settings/window_visibility.ini` legacy key 직접 수동 주입 확인은 현재 수동 검증 환경에서 제외하고, inventory와 코드 검증으로 대체했다.

## 9. Phase 5 진입 조건 확인

아래 항목은 Phase 5 시작 전 권고 확인 항목이다.

1. Phase 4 결과 평가서가 작성되었다.
2. Phase 4 before/after inventory가 작성되었다.
3. App UI shell 책임이 `ui/app_shell`, `ui/menu`, `ui/dialogs`, `windows/application`, `settings/application` 경계로 분리되었다.
4. `main.cpp`, `bind_function.cpp`, `platform/vscode_webview_bridge.*`의 runtime wiring과 public API 이름은 변경되지 않았다.
5. web/vscode WASM build가 완료되었다.
6. Docker `/workbench` HTTP smoke가 완료되었다.
7. VSCode extension package/install이 완료되었다.
8. Phase 1 기준 전체 기능 수동 확인 체크리스트가 Phase 4 결과서에 반영되었다.
9. 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인이 완료되었다.

## 10. 최종 판정

Phase 4는 코드, 문서, inventory, 정적 scan, web/vscode WASM build, Docker `/workbench` HTTP smoke, VSCode Extension package/install, 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인 기준으로 완료되었다. 기존 실행 경로와 host/export/embind 계약은 보존되었고, About popup 정보는 Phase 4 completed를 포함한다. 기능 추가는 수행하지 않았으며, 책임 분리와 계약 보존 주석 보강만 적용했다. 자동/CLI 검증과 사용자 실제 UI 확인 기준 Phase 4 변경으로 인한 신규 회귀는 발견되지 않았다.
