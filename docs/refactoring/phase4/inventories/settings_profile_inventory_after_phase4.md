# Settings/profile inventory after Phase 4

기준선:

- `docs/refactoring/phase4/inventories/settings_profile_inventory_before_phase4.md`
- `src/settings/application/default_ui_settings_provider.*`
- `src/platform/build_profile.h`

Phase 4 이후 owner:

| Setting | Key/path | Owner after Phase 4 |
| --- | --- | --- |
| ImGui ini | `/settings/imgui.ini` | `App::SaveImGuiIniFile()`/`LoadImGuiIniFile()` |
| Window visibility | `/settings/window_visibility.ini` | `windows::application::WindowVisibilityStore` |
| Color style | `App-ColorStyle` localStorage | `App::SetInitColorStyle()`/`setColorStyle()` |
| Font size preset | `App-FontSize` localStorage | `settings::application::DefaultUiSettingsProvider` + `App::SetInitFontSize()` |

Build profile 계약:

| Build target | `platform::BuildProfileName()` | Default font preset | File import menu |
| --- | --- | --- | --- |
| web | `web` | `Large` (`2`) | 표시 |
| vscode | `vscode` | `Small` (`0`) | 숨김 |

보존 메모:

- `DefaultUiSettingsProvider`는 build profile default font preset에 이름을 붙이는 얇은 settings application 경계다.
- `App-FontSize` localStorage 값이 있으면 기존처럼 build profile default보다 우선 적용된다.
- `platform::BuildProfileName()`, `platform::DefaultFontSizePresetValue()`, `MenuVisibilityPolicy`의 web/vscode 계약은 변경하지 않았다.
