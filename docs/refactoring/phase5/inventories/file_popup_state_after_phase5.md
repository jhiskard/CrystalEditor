# File Popup State After Phase 5

작성일: 2026-08-21

## State Ownership

popup state field는 transitional compatibility를 위해 `FileLoader`에 남겼다. rendering만 `ui/file`로 이동했다.

| Popup | State | Renderer |
| --- | --- | --- |
| `Clear Current Data and Import?` | `m_ShowStructureReplacePopup`, `m_ReplaceSceneOnNextStructureImport`, `m_DeferredStructureFileName` | `ui::file::RenderStructureImportDialogs` |
| `Import Structure Failed` | `m_ShowStructureImportErrorPopup`, title/message | `ui::file::RenderStructureImportDialogs` |
| `Replace Atoms and Cell?` | `m_ShowXsfGridReplacePopup`, `m_PendingXsfGridAtoms` | `ui::file::RenderStructureImportDialogs` |
| `XSF Cell Warning` | `m_ShowXsfGridCellWarningPopup`, warning text | `ui::file::RenderStructureImportDialogs` |
| `Export Warning` | `m_ShowExportWarningPopup`, warning text | `ui::file::RenderExportWarningDialog` |

## Label Contract

아래 title/button/body text는 변경하지 않았다.

- `Clear Current Data and Import?`, `Yes`, `No`
- `Import Structure Failed`, `OK`
- `Replace Atoms and Cell?`, `Yes`, `No`
- `XSF Cell Warning`, `OK`
- `Export Warning`, `OK`

## Render Order

`App` render loop의 기존 progress popup 이후 위치에서 `FileActions::RenderFileDialogs()`를 호출한다. 내부에서 legacy state facade가 `RenderXsfGridImportPopups()`와 `RenderExportWarningPopup()`를 호출하고, 실제 ImGui drawing은 `ui/file` renderer가 수행한다.

