# File Import Contract After Phase 5

작성일: 2026-08-21

## 보존된 Public Flow

- web File menu `Open Structure File` label과 표시 조건을 유지한다.
- VSCode/WebView File menu에서는 browser import item을 계속 숨긴다.
- embind `handleStructureFile(file.name)`, `handleXSFGridFile(file.name)`, `loadChgcarFile(file.name)`, `loadArrayBuffer(file.name, true)`, `processFileInBackground(file.name, true)` 이름을 유지한다.

## 분리된 Dialog Adapter

`file/infrastructure/host_import_bridge.*`가 아래 browser/host dialog를 소유한다.

- `OpenBrowserStructureFileDialog()`
- `OpenBrowserMeshFileDialog(bool)`
- `OpenBrowserMeshStreamingFileDialog(bool)`
- `OpenBrowserXsfFileDialog()`
- `OpenBrowserXsfGridFileDialog()`
- `OpenBrowserChgcarFileDialog()`

MemFS create, progress popup, streaming `writeChunk`, structure file stale data unlink, embind callback 이름은 Phase 4와 동일하다.

## 분리된 Import Coordinator

`StructureImportCoordinator`가 다음 결정을 담당한다.

- scene empty면 structure dialog를 바로 연다.
- scene non-empty면 `Clear Current Data and Import?` popup state를 연다.
- MemFS 파일이 먼저 들어온 경우 deferred file name을 저장하고 progress popup을 닫는다.
- replace import 확정 시 legacy rollback snapshot을 시작하고 parser routing을 시작한다.
- routing 실패는 `ImportError` payload로 main runtime popup/apply path에 전달한다.

## 보존된 Apply/Progress/Cleanup

- parser apply callback은 기존 `FileLoader::Apply*ParseResult`를 유지한다.
- success/failure 시 progress popup close, temp file cleanup, rollback/finalize path를 유지한다.
- XSF grid ATOMS/cell confirm popup과 cell warning popup text를 유지한다.

