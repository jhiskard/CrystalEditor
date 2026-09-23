# AtomsTemplate Build/Edit 기준선 before Phase 6

작성일: 2026-08-21

## Public Build/Edit facade

| 위치 | API | 기준선 평가 |
| --- | --- | --- |
| `src/atoms/atoms_template.h:550-566` | `BuilderSectionRequest`, `EditorSectionRequest` | Build/Edit menu section enum이 `AtomsTemplate` public API 안에 있다. |
| `src/atoms/atoms_template.h:577` | `RequestBuilderSection()` | App Build menu callback에서 직접 호출한다. |
| `src/atoms/atoms_template.h:580` | `RequestEditorSection()` | App Edit menu callback에서 직접 호출한다. |
| `src/atoms/atoms_template.h:606-621` | Build/Edit 개별 window render wrapper | App render path가 직접 호출한다. |

## UI ownership과 friend

| 위치 | 내용 | 기준선 평가 |
| --- | --- | --- |
| `src/atoms/atoms_template.h:54-58` | Build/Edit UI forward declaration | `atoms::ui`에 Build/Edit UI class가 선언되어 있다. |
| `src/atoms/atoms_template.h:1656-1661` | Build/Edit UI `unique_ptr` 소유 | `AtomsTemplate`가 Build/Edit UI instance를 직접 소유한다. |
| `src/atoms/atoms_template.h:1669-1673` | Build/Edit UI friend | UI가 private helper와 상태에 접근할 수 있도록 열려 있다. |
| `src/atoms/atoms_template.cpp:1455-1462` | Build/Edit UI 생성 | 생성자에서 `atoms::ui::*UI(this)`를 생성한다. |

## Build/Edit 동작 구현 기준선

- `src/atoms/atoms_template.cpp:3032-3149`: Bravais lattice 적용, atom/bond/cell/renderer 동기화.
- `src/atoms/atoms_template.cpp:3460`: atom sphere 생성과 domain/renderer 등록.
- `src/atoms/atoms_template.cpp:3611-3639`: atom/cell 편집 적용.

## Phase 6 변경 목표

- menu action과 window render 호출은 Build/Edit feature 경계로 이동한다.
- `AtomsTemplate`는 Phase 6에서 legacy scene/editor gateway 대상 API로 유지한다.
- Measurement/Data/Utilities/File import apply 경로와 충돌하는 상태는 직접 제거하지 않는다.

