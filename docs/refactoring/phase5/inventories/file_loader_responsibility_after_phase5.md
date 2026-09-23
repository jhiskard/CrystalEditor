# FileLoader Responsibility After Phase 5

작성일: 2026-08-21

## 최종 책임 배치

| 책임 | Phase 5 위치 | 결과 |
| --- | --- | --- |
| File menu entry | `file/application/file_actions.*` | `App`와 `ui/menu`는 `FileLoader::Instance()`를 직접 호출하지 않는다. |
| browser/host dialog JavaScript | `file/infrastructure/host_import_bridge.*` | mesh, streaming mesh, structure, XSF, XSF grid, CHGCAR picker JavaScript가 infrastructure로 이동했다. |
| import request/handle | `file/application/structure_import_coordinator.*` | replace 확인, deferred file, routing 시작 결정이 application coordinator로 이동했다. |
| format detector/routing kind | `file/domain/structure_file_kind.h`, `file/application/file_format_registry.*` | content/extension 기반 판별 규칙이 FileLoader에서 분리되었다. |
| format별 parser dispatch | `file/application/structure_import_coordinator.*` | switch와 error reporting 경계가 coordinator로 이동했다. |
| popup rendering | `ui/file/structure_import_dialogs.*`, `ui/file/export_warning_dialog.*` | FileLoader는 state/callback만 전달한다. |
| export/integrate use case | `file/application/structure_export_coordinator.*` | 단일 structure 선택, data snapshot, host bridge 호출이 application service로 이동했다. |
| export formatter | `file/application/structure_export_formatter.*` | XSF/CIF/MOL text 생성과 export file name 규칙이 분리되었다. |
| host export bridge | `file/infrastructure/host_export_bridge.*` | VSCode postMessage 우선, browser download fallback, `/api/integrate-xsf` POST 계약 유지. |

## FileLoader에 남긴 책임

- embind/static public wrapper 이름 보존.
- legacy parser thread lifecycle과 `Apply*ParseResult` main runtime callback.
- replace transaction snapshot 필드와 rollback/finalize 구현. 이 상태는 MeshManager, AtomsTemplate, parser apply callback과 강하게 결합되어 있어 Phase 5에서는 compatibility facade로 남겼다.
- legacy mesh reader `.vtk/.vtu/.unv` dispatch와 `WriteChunk`/`CloseFile` FILE handle map.

## 감소한 직접 의존

- `FileLoader`에는 더 이상 직접 `ImGui::` popup rendering이 없다.
- `FileLoader`에는 더 이상 직접 `EM_ASM` browser dialog 구현이 없다.
- `FileLoader`에는 더 이상 XSF/CIF/MOL formatter helper와 format detector helper가 없다.
- App/menu는 File 기능 concrete singleton 대신 `FileActions` facade만 호출한다.

