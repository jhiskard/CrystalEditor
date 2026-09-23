# AtomsTemplate Measurement Before Phase 7

작성일: 2026-08-24

## Public surface

| 범위 | 위치 | 내용 |
| --- | --- | --- |
| drag selection query | `src/atoms/atoms_template.h:217` | center 계열 drag selection 허용 여부 |
| mode/type/list DTO | `src/atoms/atoms_template.h:228-266` | `MeasurementMode`, `MeasurementType`, list item DTO |
| workflow API | `src/atoms/atoms_template.h:273-320` | mode entry/exit, click/empty click, drag selection, overlay render |
| list API | `src/atoms/atoms_template.h:323-341` | list 조회, visibility, remove, distance legacy API |

## Private state and helpers

| 범위 | 위치 | 내용 |
| --- | --- | --- |
| saved measurement actor state | `src/atoms/atoms_template.h:1115-1189` | Distance/Angle/Dihedral/Center actor pointer와 value state |
| style state | `src/atoms/atoms_template.h:1192-1249` | mode별 style과 panel expanded flag |
| workflow helpers | `src/atoms/atoms_template.h:1389-1437` | center mode 판단, pick count, create workflow, style overlay |
| actor/style/list helpers | `src/atoms/atoms_template.h:1440-1538` | style 적용, visibility, actor 제거, prune, BZ suppression |
| drag selection helpers | `src/atoms/atoms_template.h:1550-1557` | rectangle collect/apply helper |

## Phase 7 분리 방향

도메인 enum/DTO/style/calculation은 `src/measurement/domain`으로 이동한다. AtomsTemplate public 이름은 embind/host 계약이 아니지만 기존 내부 caller 보존을 위해 compatibility alias로 유지하고, 실제 타입 소유권은 measurement domain으로 넘긴다.

