# Measurement Responsibility Before Phase 7

작성일: 2026-08-24

## P7-0 기준선

Phase 7 진입 시점의 Measurement 책임은 대부분 `AtomsTemplate`와 `VtkViewer`에 남아 있다. 기능 추가 없이 책임 분리만 수행해야 하며, 아래 라인 번호는 코드 변경 전 기준선이다.

| 책임 | Phase 7 전 위치 | 평가 |
| --- | --- | --- |
| Measurement menu command type | `src/ui/menu/main_menu_bar.h:23-29` | UI menu enum이 feature domain type과 분리되지 않았다. |
| menu checked/enter callback | `src/ui/menu/main_menu_bar.h:68-69`, `src/ui/menu/main_menu_bar.cpp:145-160` | Menu renderer는 callback만 호출하지만 command mapping은 App에 남아 있다. |
| App menu mapping | `src/app.cpp:101-116`, `src/app.cpp:441-445` | App이 `AtomsTemplate::MeasurementMode`를 직접 알고 singleton을 호출한다. |
| mode/type/list public API | `src/atoms/atoms_template.h:217-341` | Measurement mode, type, list DTO, picking/list API가 AtomsTemplate public surface에 있다. |
| measurement state/actor ownership | `src/atoms/atoms_template.h:1115-1249` | item state와 VTK actor pointer가 같은 구조체에 섞여 있다. |
| calculation helpers | `src/atoms/atoms_template.cpp:535-1047`, `src/atoms/atoms_template.cpp:5237-5309` | Distance/Angle/Dihedral/Center 계산이 file-scope helper와 AtomsTemplate body에 남아 있다. |
| picking workflow | `src/atoms/atoms_template.cpp:4089-4561` | mode entry, empty click, click pick, center drag selection workflow가 AtomsTemplate에 있다. |
| overlay UI | `src/atoms/atoms_template.cpp:4555-4671`, `src/atoms/atoms_template.cpp:4968-5172` | mode overlay와 Preference style control이 AtomsTemplate ImGui code에 남아 있다. |
| actor add/remove/visibility | `src/atoms/atoms_template.cpp:4876-4935`, `src/atoms/atoms_template.cpp:5474-6281` | 계산, actor factory, viewer 등록/삭제, visibility가 한 경로에 묶여 있다. |
| Viewer input hook | `src/vtk_viewer.cpp:1289-1291`, `:1411-1413`, `:1461-1463`, `:1810` | Viewer가 AtomsTemplate measurement API를 직접 호출한다. |

## 보존 계약

- `src/main.cpp`, `src/bind_function.cpp`, CMake Emscripten export option은 Phase 7에서 변경하지 않는다.
- web/vscode File menu 표시/숨김, progress popup, MemFS 전달, VSCode export postMessage 우선 동작, browser download fallback, `/api/integrate-xsf` 계약은 변경하지 않는다.
- Phase 6 Build/Edit action/gateway/UI 경계는 되돌리거나 악화시키지 않는다.

