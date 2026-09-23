# File Import Contract Before Phase 5

작성일: 2026-08-21

## Menu Entry

- web build: File menu에 `Open Structure File`이 표시된다.
- VSCode/WebView build: File menu의 browser import 항목은 숨겨진다.
- label과 tooltip 의미는 Phase 4와 동일하다.

## Browser/MemFS Contract

- structure picker는 선택 파일을 `VtkModule.FS.createDataFile('/', file.name, data, true, false, true)`로 MemFS root에 올린다.
- 같은 파일명이 이미 있으면 structure picker에서 unlink 후 새 bytes를 올려 stale data를 피한다.
- structure picker는 `VtkModule.handleStructureFile(file.name)`을 호출한다.
- progress popup은 `VtkModule.setProgressPopupText(...)` 후 `VtkModule.showProgressPopup(true)`로 열린다.
- legacy mesh picker는 `loadArrayBuffer(file.name, true)` 또는 `processFileInBackground(file.name, true)`를 호출한다.
- streaming mesh picker는 `_malloc`, `HEAPU8`, `writeChunk`, `_free`, `loadArrayBuffer`/`processFileInBackground` 순서를 사용한다.
- XSF grid picker는 `handleXSFGridFile(file.name)`을 호출한다.
- CHGCAR picker는 `loadChgcarFile(file.name)`을 호출한다.

## Structure Import Request/Handle

- scene이 비어 있으면 file dialog를 바로 연다.
- scene에 mesh, structure, atom, cell, charge density가 있으면 `Clear Current Data and Import?` popup을 연다.
- 이미 MemFS에 올라온 파일을 import하려다 scene이 비어 있지 않으면 파일명을 `m_DeferredStructureFileName`에 보관하고 progress popup을 닫는다.
- `Yes` 선택 시 replace transaction snapshot을 만들고 parser routing을 시작한다.
- `No` 선택 시 deferred MemFS 파일을 `std::remove("/" + fileName)`로 정리하고 progress popup을 닫는다.
- parser/apply 실패 시 `Import Structure Failed` popup, rollback, temp file cleanup, progress popup close 경로를 유지한다.

## Parser Apply Contract

- background parser는 `runInMainRuntimeThreadAsync()`로 apply callback을 예약한다.
- non-pthread vscode build에서는 parser 실행과 apply callback 진입 의미를 유지한다.
- apply callback은 Model Tree, Viewer, AtomsTemplate, ChargeDensityUI 갱신과 progress popup close를 담당한다.

