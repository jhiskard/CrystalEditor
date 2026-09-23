# File Export Contract After Phase 5

작성일: 2026-08-21

## 분리된 Export 흐름

| 단계 | 위치 | 보존 계약 |
| --- | --- | --- |
| menu action | `file/application/FileActions` | `Export XSF`, `Export CIF`, `Export MOL` label 유지 |
| legacy facade | `FileLoader::ExportStructure`, `FileLoader::IntegrateXSF` | public enum wrapper와 warning state 유지 |
| use case | `StructureExportCoordinator` | 단일 structure 조건과 warning text 유지 |
| formatter | `StructureExportFormatter` | XSF/CIF/MOL text format과 file extension 유지 |
| host bridge | `host_export_bridge` | VSCode postMessage 우선, Blob fallback, integrate API 유지 |

## Warning Contract

- export warning title: `Export Warning`
- export default body: `Export is available only when exactly one structure is loaded.`
- integrate warning body: `Integrate requires exactly one structure to be loaded.`
- button: `OK`

## Host Contract

- `download_text_file` JS bridge name 유지.
- VSCode payload `{ type: 'exportFile', fileName, content }` 유지.
- browser download fallback 유지.
- `/api/integrate-xsf` POST route, `Content-Type`, `X-File-Name` header 유지.

## Scope

Phase 5는 export file format 개선, bond export, integrate UI 노출 추가를 수행하지 않았다.

