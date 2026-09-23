# App UI responsibility inventory after Phase 4

기준선:

- `docs/refactoring/phase4/inventories/app_ui_responsibility_before_phase4.md`
- `docs/refactoring/phase3_detailed_work_result.md`
- `docs/refactoring/phase4/logs/static_scan_after_phase4.log`

분리 결과:

| 책임 | Phase 4 이후 소유 위치 | 보존 계약 |
| --- | --- | --- |
| DockSpace parent window | `src/ui/app_shell/dockspace_shell.*` | App render loop 호출 순서 유지 |
| Layout button UI | `src/ui/app_shell/layout_bar.*` | `Layout 1`, `Layout 2`, `Layout 3`, `Reset` label/tooltip 유지 |
| Layout preset DockBuilder 적용 | `src/windows/application/layout_preset_service.*` | 기존 preset visibility, dock split, reset geometry 유지 |
| Main menu rendering | `src/ui/menu/main_menu_bar.*` | menu label, checked state, callback 동작 유지 |
| About dialog | `src/ui/dialogs/about_dialog.*` | About popup entry와 build profile 표시 유지 |
| Progress popup | `src/ui/dialogs/progress_popup.*` | modal title/text/progress bar 동작 유지 |
| Window visibility aggregate | `src/windows/domain/window_state.h` | 기존 default visibility와 메뉴 토글 의미 유지 |
| Focus target/title mapping | `src/windows/application/focus_service.*` | 기존 window title 문자열과 2-frame focus retry 유지 |
| Window visibility persistence | `src/windows/application/window_visibility_store.*` | Phase 3 key 이름과 load/save 순서 유지 |
| Build profile default UI 설정 | `src/settings/application/default_ui_settings_provider.*` | web large, vscode small default font preset 유지 |

`App`에 남긴 책임:

- main loop, bootstrap, ImGui frame 경계, 기존 public static wrapper는 보존했다.
- feature singleton 호출은 `MainMenuBarActions` callback으로 감싸되 호출 대상과 순서는 변경하지 않았다.
- demo/debug popup flag, background color popup flag, selected mesh detail flag는 기존 App-local debug/UI 상태로 남겼다.
- `renderAboutPopup()`와 `renderProgressPopup()`는 embind/legacy 호출면 보존용 facade로 남기고 실제 UI는 dialog 모듈로 위임했다.

정적 스캔 요약:

- `BeginMenu`/`MenuItem` 직접 렌더링은 `src/ui/menu/main_menu_bar.cpp`에 위치한다.
- `app.cpp`에는 menu item 렌더링 코드가 남지 않았다.
- `m_bShow...` scan 결과는 About/debug/background/mesh detail/font icon 등 App-local popup/debug 상태와 legacy comment뿐이며, 주요 업무 window visibility는 `WindowState`로 이동했다.
