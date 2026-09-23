# File Popup State Before Phase 5

작성일: 2026-08-21

## Structure Replace Popup

- state: `m_ShowStructureReplacePopup`, `m_ReplaceSceneOnNextStructureImport`, `m_DeferredStructureFileName`
- title: `Clear Current Data and Import?`
- body:
  - `Viewer is not empty.`
  - `Do you want to clear all current data and continue importing?`
- buttons: `Yes`, `No`

## Import Error Popup

- state: `m_ShowStructureImportErrorPopup`, `m_StructureImportErrorTitle`, `m_StructureImportErrorMessage`
- title: `Import Structure Failed`
- fallback body: `The selected structure file could not be imported.`
- button: `OK`

## XSF Grid Popup

- state: `m_ShowXsfGridReplacePopup`, `m_PendingXsfGridAtoms`
- title: `Replace Atoms and Cell?`
- body:
  - `Existing atoms or unit cell detected.`
  - `Replace them with ATOMS data from the XSF grid file?`
- buttons: `Yes`, `No`

## XSF Cell Warning

- state: `m_ShowXsfGridCellWarningPopup`, `m_XsfGridCellWarningText`
- title: `XSF Cell Warning`
- fallback body: `Cell vectors differ across DATAGRID_3D blocks.`
- button: `OK`

## Export Warning

- state: `m_ShowExportWarningPopup`, `m_ExportWarningText`
- title: `Export Warning`
- default body: `Export is available only when exactly one structure is loaded.`
- button: `OK`

