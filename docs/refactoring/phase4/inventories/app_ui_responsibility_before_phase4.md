# App UI responsibility inventory before Phase 4

기준 파일:

- `src/app.cpp`
- `src/app.h`

기준선 요약:

- `App`은 main loop 진입점 `Render()`에서 `renderDockSpaceAndMenu()`와 `renderImGuiWindows()`를 직접 호출한다.
- `renderDockSpaceAndMenu()`가 DockSpace parent window setup, DockBuilder layout preset 적용, menu bar 렌더링, layout button 렌더링을 모두 소유한다.
- `renderAboutPopup()`와 `renderProgressPopup()`가 About/progress modal UI를 `App` 구현부에 직접 둔다.
- `App` private field가 window visibility flag, debug popup flag, progress popup state, focus retry state, reset geometry pass state를 직접 보관한다.
- `SaveImGuiIniFile()`와 `LoadImGuiIniFile()`가 ImGui ini 파일 처리와 window visibility key 저장/복원을 함께 수행한다.
- `SetInitFontSize()`는 `platform::DefaultFontSizePresetValue()`를 통해 web/vscode default font preset을 결정하고 localStorage key `App-FontSize`를 우선한다.

분리 대상 책임:

| 책임 | before 위치 | Phase 4 분리 방향 |
| --- | --- | --- |
| DockSpace parent window | `App::renderDockSpaceAndMenu()` | `src/ui/app_shell/dockspace_shell.*` |
| Layout button UI | `App::renderDockSpaceAndMenu()` | `src/ui/app_shell/layout_bar.*` |
| Layout preset DockBuilder 적용 | `App::renderDockSpaceAndMenu()` | `src/windows/application/layout_preset_service.*` |
| Main menu rendering | `App::renderDockSpaceAndMenu()` | `src/ui/menu/main_menu_bar.*` |
| About dialog | `App::renderAboutPopup()` | `src/ui/dialogs/about_dialog.*` |
| Progress popup | `App::renderProgressPopup()` | `src/ui/dialogs/progress_popup.*` |
| Window visibility aggregate | `m_bShow...` fields | `src/windows/domain/window_state.h` |
| Focus target/title mapping | `App::renderImGuiWindows()` switch | `src/windows/application/focus_service.*` |
| Reset window geometry 계산 | anonymous `ResetWindowLayout` helper | `src/windows/application/layout_preset_service.*` |
| Window visibility persistence | `SaveImGuiIniFile()`/`LoadImGuiIniFile()` | `src/windows/application/window_visibility_store.*` |
| Build profile default UI 설정 | `SetInitFontSize()` local helper | `src/settings/application/default_ui_settings_provider.*` |

보존 메모:

- `FileLoader`, `AtomsTemplate`, `VtkViewer`, `ModelTree` 기능 호출 의미는 Phase 4에서 변경하지 않는다.
- menu label, window title, popup title, tooltip 문구는 기존 문자열을 유지한다.
- App public static wrapper 이름은 embind와 legacy adapter 계약이므로 유지한다.
