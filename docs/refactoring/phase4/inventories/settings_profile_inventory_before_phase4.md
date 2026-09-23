# Settings/profile inventory before Phase 4

before storage keys:

| Setting | Key/path | Owner before Phase 4 |
| --- | --- | --- |
| ImGui ini | `/settings/imgui.ini` | `App::SaveImGuiIniFile()`/`LoadImGuiIniFile()` |
| Window visibility | `/settings/window_visibility.ini` | `App::SaveImGuiIniFile()`/`LoadImGuiIniFile()` |
| Color style | `App-ColorStyle` localStorage | `App::SetInitColorStyle()`/`setColorStyle()` |
| Font size preset | `App-FontSize` localStorage | `App::SetInitFontSize()`/`setFontSizePreset()` |

build profile 계약:

| Build target | `platform::BuildProfileName()` | `DefaultFontSizePresetValue()` | File import menu |
| --- | --- | --- | --- |
| web | `web` | `2` (`Large`) | 표시 |
| vscode | `vscode` | `0` (`Small`) | 숨김 |

before dependency notes:

- `SetInitFontSize()`는 이미 `platform::DefaultFontSizePresetValue()`를 사용하므로 `WB_VSCODE_EXTENSION` 직접 분기는 App에 없다.
- Phase 4에서는 default font 의미를 `DefaultUiSettingsProvider`로 이름 붙여 settings application 경계로 이동한다.
- localStorage에 저장된 font preset이 있으면 build profile default보다 우선 적용한다.
