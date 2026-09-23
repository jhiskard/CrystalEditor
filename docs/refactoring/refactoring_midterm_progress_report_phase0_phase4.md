# CrystalViewer 기능 기반 SOLID 리팩터링 중간보고서

작성일: 2026-08-19

검토 범위: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`, Phase 0~4 세부 작업계획서/결과 평가서, Phase별 inventory/log, 현 작업트리의 `src/` 코드 구조

## 1. 종합 판정

Phase 0부터 Phase 4까지의 리팩터링은 통합 계획서의 초기 의도와 대체로 일치하게 진행되었다. 현재 상태는 "Phase 4 코드 및 자동/CLI 검증 완료, 실제 UI 클릭 검증 보류"로 정리할 수 있다.

가장 중요한 성과는 다음과 같다.

- Phase 0에서 build/host/embind/UI smoke 기준선이 문서화되었고, `BuildProfile`, `HostCapabilities`, `MenuVisibilityPolicy`가 도입되었다.
- Phase 1에서 VSCode resize bridge와 File host import/export bridge가 `platform` 및 `file/infrastructure`로 이동했다.
- Phase 2에서 `application`, `domain`, `infrastructure` 골격과 작은 interface/legacy adapter가 추가되었다.
- Phase 3에서 `main.cpp`, CMake export option, embind public API, web/vscode bootstrap 계약이 보호 대상으로 고정되었다.
- Phase 4에서 `App`의 menu, dialog, dockspace shell, window state, layout/focus, default UI settings 책임이 별도 모듈로 분리되었다.

의존관계 방향성은 "전환기 기준으로 양호, 최종 SOLID/DIP 기준으로는 일부 잔여 의존 존재"로 판정한다. 특히 UI menu가 concrete singleton을 직접 모르고 callback으로 기능을 호출하게 된 점, File host bridge가 infrastructure로 이동한 점, 신규 application/domain interface 대부분이 ImGui/Emscripten/VTK concrete include를 피한 점은 계획의 방향과 맞다. 다만 `windows/application`의 `LayoutPresetService`, `FocusService`는 아직 ImGui concrete API에 직접 의존하므로, 통합 계획 6장의 엄격한 application 계층 규칙 대비 후속 정리가 필요하다.

## 2. Phase별 진행 현황

| Phase | 계획상 목표 | 현재 판정 | 주요 근거 및 메모 |
| --- | --- | --- | --- |
| Phase 0 | 기준선 확보, build/host 계약 문서화, 최소 helper 도입 | 완료 | `src`/ImGui/singleton/host/embind inventory, web/vscode build log, 실제 web/VSCode UI smoke 완료. `BuildProfile`, `HostCapabilities`, `MenuVisibilityPolicy` 도입. |
| Phase 1 | Platform/Host adapter 선행 도입 | 완료 | VSCode resize callback은 `src/platform/vscode_webview_bridge.*`, File export/import JS bridge는 `src/file/infrastructure/*`로 이동. `bind_function.cpp`, CMake export 계약은 보존. |
| Phase 2 | 아키텍처 골격 및 작은 interface/legacy adapter 추가 | 완료 | viewer/windows/settings/file application interface와 domain type, legacy adapter 추가. 결과서 기준 신규 application/domain boundary scan은 concrete include 및 신규 `::Instance()` 직접 호출 없음. |
| Phase 3 | `main.cpp` bootstrap 및 Emscripten export 계약 보호 | 완료 | 기능 이동 없이 주석/문서/Phase 표시 갱신 중심. web `createViewer`, vscode `callMain`/`_onBrowserResize`, embind public API 이름 before/after 동일. |
| Phase 4 | App UI shell, Windows, Settings 책임 분리 | 코드/자동 검증 완료, UI 검증 보류 | `main_menu_bar`, `about_dialog`, `progress_popup`, `dockspace_shell`, `WindowState`, `LayoutPresetService`, `FocusService`, `WindowVisibilityStore`, `DefaultUiSettingsProvider` 추가. web/vscode build, Docker HTTP smoke, VSIX package/install 완료. 실제 브라우저/VS Code WebView 클릭 검증은 미수행. |

## 3. 의존관계 방향성 검토

통합 계획서의 기본 방향은 runtime 흐름 `UI -> Application -> Domain -> Infrastructure adapter`, compile-time include 방향 `UI -> Application`, `Application -> Domain`, `Infrastructure -> Application/Domain contract`이다. 현재 Phase 4까지의 구현은 이 목표를 완전히 달성한 상태라기보다, 기존 `App` 중심 구조를 점진적으로 분해하는 중간 상태이다.

잘 구현된 부분:

- `src/ui/menu/main_menu_bar.*`는 menu rendering을 소유하고, `FileLoader`, `AtomsTemplate`, `VtkViewer`를 직접 include하지 않는다. 기능 실행은 `MainMenuBarActions` callback으로 `App`에서 주입한다.
- `src/app.cpp`에는 `ImGui::BeginMenu`, `ImGui::MenuItem` 직접 호출이 남아 있지 않다. 메뉴 렌더링 책임은 Phase 4 목표대로 `src/ui/menu`로 이동했다.
- File host bridge의 `EM_JS`, `EM_ASM` 사용은 `src/file/infrastructure/host_export_bridge.*`, `host_import_bridge.*`로 이동해 browser/VSCode concrete 처리가 infrastructure에 갇히는 방향으로 개선되었다.
- `src/file/application`, `src/file/domain`, `src/viewer/application`, `src/windows/domain`의 신규 interface/domain 축은 대체로 ImGui/Emscripten/browser/VSCode concrete API를 직접 include하지 않는다.
- CMake source list에는 Phase 4 신규 `.cpp/.h`가 `webassembly/src/...` 형태로 반영되어 source 누락 위험을 줄였다.
- `main.cpp`, `bind_function.cpp`, `platform/vscode_webview_bridge.*`의 host/bootstrap 계약은 Phase 3 이후 보존되었다.

잔여 의존 및 주의점:

- `src/windows/application/layout_preset_service.h/cpp`는 `imgui.h`/`imgui_internal.h`와 `ImGuiID`, `ImGuiDockNodeFlags`, DockBuilder API에 직접 의존한다. Phase 4 세부계획서는 layout/focus 분리를 `src/ui/app_shell` 또는 `src/windows/application` 경계로 허용했지만, 통합 계획의 엄격한 Application 규칙에는 아직 맞지 않는다.
- `src/windows/application/focus_service.cpp`도 `ImGui::SetWindowFocus()`에 직접 의존한다. Header는 concrete type 노출을 피하지만 implementation은 UI toolkit에 묶여 있다.
- `src/settings/application/default_ui_settings_provider.cpp`는 `src/platform/build_profile.h`에 의존한다. Phase 4 계획의 "BuildProfile 또는 DefaultUiSettingsProvider로 이동" 조건에는 맞지만, 최종 DIP 관점에서는 build profile policy를 주입하거나 platform/policy 계층으로 위치를 재검토할 여지가 있다.
- `App`은 아직 composition root와 legacy facade 역할을 동시에 수행한다. `renderDockSpaceAndMenu()`의 callback wiring과 `renderImGuiWindows()`에는 `FileLoader::Instance()`, `AtomsTemplate::Instance()`, `VtkViewer::Instance()` 등 concrete singleton 호출이 남아 있다. 이는 Phase 5 이후 기능별 service wiring 전까지의 전환기 상태로 보아야 한다.
- `MainMenuBarState`가 `WindowState`의 mutable reference를 UI에 넘겨 menu item이 window flag를 직접 바꾸는 구조다. 현재는 App shell 분리 범위에서는 실용적인 방식이나, 최종 구조에서는 Windows application action/facade를 통해 상태 변경을 모으는 편이 계획의 방향과 더 잘 맞는다.

## 4. 계획 대비 변경사항 및 누락사항

계획 대비 의미 있는 변경 또는 해석 차이는 다음과 같다.

- Phase 4 window visibility legacy group key는 세부계획서 예시의 `_window` suffix key가 아니라 Phase 3 실제 기준선인 `crystal_builder`, `crystal_editor`, `advanced_view`를 보존하는 쪽으로 정리되었다. 이는 계획 문구보다 실제 호환성을 우선한 변경으로 보이며, after inventory에 근거가 기록되어 있다.
- Phase 2의 legacy adapter는 추가되었지만 기존 caller에 본격 wiring되지는 않았다. 이는 누락이 아니라 Phase 2 계획의 "골격 추가, 기존 runtime wiring 유지" 조건에 부합한다.
- Phase 4 결과서에는 통합 계획 11.6 기준 전체 기능 수동 확인 체크리스트가 반영되었으나, 실제 web/VSCode UI 클릭 기반 검증은 완료되지 않았다. 이 항목은 Phase 4의 유일한 주요 보류 사항이다.
- Phase 3에서 기록된 `VTK-Workbench.js` preload warning과 Brillouin Zone Plot 반복 info log는 Phase 4 범위 밖으로 유지되었다. 기능 회귀로 판정되지는 않았지만, 후속 개선 후보로 남아 있다.
- `Add atoms`와 `Bravais lattice template` 생성 항목의 Model Tree 미등록은 리팩터링 이전 `0.0.4` 기준본에서도 재현된 기존 오동작으로 Phase별 회귀 판정에서 제외되었다.
- `/settings/window_visibility.ini` legacy key 직접 주입 수동 검증은 현재 수동 환경에서 접근 방법이 없어 제외되고, inventory와 코드 검증으로 대체되었다.

아직 착수하지 않은 항목은 대부분 계획상 Phase 5 이후 범위이다.

- `FileLoader` UI popup과 import/export service 본격 분리
- `StructureImportService`, `StructureExportService`, `EmscriptenFileDialog`, format registry wiring
- Build/Edit/Measurement/Data/Utilities 기능별 UI/application/domain 분리
- Viewer, Mesh, 공통 UI 정리
- `App`, `FileLoader`, `AtomsTemplate`, `VtkViewer` legacy facade 축소

## 5. 검증 상태

| 검증 항목 | Phase 0 | Phase 1 | Phase 2 | Phase 3 | Phase 4 |
| --- | --- | --- | --- | --- | --- |
| web WASM build | 완료 | 완료 | 완료 | 완료 | 완료 |
| vscode WASM build | 완료 | 완료 | 완료 | 완료 | 완료 |
| Docker `/workbench` HTTP smoke | 완료 | 완료 | 완료 | 완료 | 완료 |
| VSIX package/install | 완료 | 완료 | 완료 | 완료 | 완료 |
| embind public API 이름 보존 | 기준선 확보 | 보존 | 보존 | 보존 | 보존 |
| web/vscode bootstrap/export 계약 | 기준선 확보 | 보존 | 보존 | 보존 | 보존 |
| 전체 기능 실제 UI 클릭 검증 | 완료 | 완료 | 완료 | 완료 | 보류 |

Phase 4는 자동/CLI 기준 신규 회귀가 발견되지 않았지만, 사용자-visible 전체 회귀 최종 판정은 실제 UI 클릭 검증 완료 전까지 보류해야 한다.

## 6. 리스크와 권고

1. Phase 5 착수 전 또는 Phase 5 초반 gate에서 Phase 4의 실제 브라우저/VS Code WebView UI 클릭 검증을 먼저 완료하는 것이 좋다. 특히 File import/export, Settings font/style, Windows/Layout focus는 Phase 4가 직접 건드린 영역이므로 우선순위가 높다.
2. `windows/application`의 ImGui 의존을 명시적으로 추적해야 한다. 후속 Phase에서 `LayoutPresetService`와 `FocusService`를 `ui/app_shell` 또는 ImGui adapter 쪽으로 이동하거나, application service는 순수 요청/DTO만 만들고 concrete 적용은 UI/infrastructure adapter가 수행하도록 나누는 방안을 검토한다.
3. Phase 5 File 분리에서는 현재 `App` callback에 남아 있는 `FileLoader::Instance()` 호출을 `file/application` facade 또는 service로 옮기는 것을 핵심 완료 기준으로 삼아야 한다.
4. window visibility key 호환성은 수동 UI가 아니라 파일 주입 기반의 작은 회귀 테스트 또는 fixture 검증으로 보강하는 편이 좋다. 현재처럼 접근 불가로 계속 제외하면 Settings/Windows 분리의 장기 리스크가 남는다.
5. 매 Phase 후 boundary scan을 고정 명령으로 반복하는 것이 좋다. 예: application/domain의 `ImGui`, `EM_ASM`, `EM_JS`, concrete singleton include, `::Instance()` 직접 호출 여부를 자동 로그로 남긴다.

## 7. 결론

최초 통합 계획 대비 Phase 4까지의 진행은 순서와 범위 면에서 잘 통제되어 있다. 리팩터링은 아직 최종 SOLID 구조에 도달한 상태가 아니라, host/build 계약을 고정하고 `App` 중심 UI 책임을 분리하는 중간 단계이다.

의존관계 방향성은 핵심 외부 의존을 platform/infrastructure로 모으고, UI menu를 callback 기반으로 분리하는 데 성공했다. 반면 `windows/application`의 ImGui 의존과 `App`의 legacy singleton wiring은 후속 Phase에서 반드시 줄여야 할 잔여 결합이다. Phase 4의 실제 UI 클릭 검증만 완료하면, Phase 5 File 기능 분리로 진입할 수 있는 문서/코드 기반은 충분히 마련되어 있다.
