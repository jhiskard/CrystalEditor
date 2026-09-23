# FileLoader Responsibility Before Phase 5

작성일: 2026-08-21

기준선: `docs/refactoring/phase4_detailed_work_result.md`

## 시작 상태

- Phase 4 완료 후 `git status --short` 기준 작업 시작 전 변경은 없었다.
- 기존 사용자 변경은 되돌리지 않는 것을 Phase 5 보호 원칙으로 둔다.
- `docs/doxygen_comment_guide.md`가 존재하며 신규/수정 코드 주석 기준으로 사용한다.

## Phase 4 기준 FileLoader 책임

| 책임 | 위치 | 비고 |
| --- | --- | --- |
| File menu action 실행 | `App::renderDockSpaceAndMenu()` -> `FileLoader::Instance()` | `Open Structure File`, `Export XSF/CIF/MOL` callback이 직접 singleton을 호출했다. |
| browser/host file dialog | `FileLoader::OpenFileBrowser`, `OpenXSFFileBrowser`, `OpenXSFGridFileBrowser`, `OpenChgcarFileBrowser`, `OpenFileStreamingBrowser`, `OpenStructureFileBrowser` | 통합 structure picker만 `host_import_bridge`에 있었고 legacy picker JavaScript는 FileLoader에 남아 있었다. |
| structure import 요청/handle | `RequestOpenStructureImport`, `HandleStructureFile`, `handleStructureFile` | scene 비어 있음 여부, replace popup, deferred MemFS 파일명을 함께 처리했다. |
| format detector/routing | `file_loader.cpp` anonymous helper와 `routeStructureFileInBackground()` | extension/content marker 기반 판별과 parser switch를 FileLoader가 소유했다. |
| parser thread/apply callback | `process*InBackground`, `Apply*ParseResult` | XSF, XSF grid, CHGCAR, POSCAR, CIF, MOL, FDF parser와 main runtime apply callback을 직접 소유했다. |
| popup rendering | `RenderXsfGridImportPopups`, `RenderExportWarningPopup` | ImGui modal title, button label, popup state를 FileLoader가 직접 렌더링했다. |
| export/integrate | `ExportStructure`, `IntegrateXSF`, 내부 formatter helper | 단일 structure 선택, XSF/CIF/MOL text 생성, host bridge 호출을 함께 처리했다. |
| embind/static compatibility | `LoadArrayBuffer`, `WriteChunk`, `CloseFile`, `ProcessFileInBackground`, `HandleXSFGridFile`, `HandleStructureFile`, `LoadChgcarFile` | 외부 public API 이름을 유지해야 하는 facade이다. |

## 보호 계약

- `main.cpp` bootstrap 순서 미변경.
- CMake web `createViewer` export와 vscode `_onBrowserResize`, `callMain` 계약 미변경.
- `bind_function.cpp` embind public function name 미변경.
- web build에서는 File menu `Open Structure File` 표시, VSCode/WebView build에서는 숨김.
- progress popup text/show/hide, MemFS root 파일명 전달, parser apply callback의 main runtime 진입 유지.

