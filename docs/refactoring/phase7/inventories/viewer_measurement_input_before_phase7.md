# Viewer Measurement Input Before Phase 7

작성일: 2026-08-24

## Viewer direct coupling

| 위치 | 기준선 동작 |
| --- | --- |
| `src/vtk_viewer.cpp:1289` | `AtomsTemplate::IsMeasurementModeActive()` 직접 조회 |
| `src/vtk_viewer.cpp:1290-1291` | `AtomsTemplate::IsMeasurementDragSelectionEnabled()` 직접 조회 |
| `src/vtk_viewer.cpp:1411` | drag-selection 종료 후 picked actor를 measurement click workflow로 전달 |
| `src/vtk_viewer.cpp:1413` | drag-selection empty click을 measurement empty click으로 전달 |
| `src/vtk_viewer.cpp:1461` | click pick을 measurement workflow로 전달 |
| `src/vtk_viewer.cpp:1463` | click empty를 measurement empty click으로 전달 |
| `src/vtk_viewer.cpp:1810` | viewer render frame 안에서 measurement mode overlay를 직접 렌더링 |

## Phase 7 분리 방향

Viewer는 `measurement/application/MeasurementActions` 또는 service facade만 호출한다. AtomsTemplate singleton 접근은 `measurement/infrastructure/LegacyAtomsTemplateMeasurementGateway`로 제한한다.

