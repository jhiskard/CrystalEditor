# Phase 7 Viewer Measurement Input Inventory - After

작성일: 2026-08-24

## Viewer 입력 경계

| 입력 책임 | Phase 7 이후 호출 |
| --- | --- |
| mode 활성 여부 | `MeasurementActions::IsAnyModeActive()` |
| center drag 허용 여부 | `MeasurementActions::IsDragSelectionEnabled()` |
| click pick 성공 | `MeasurementActions::HandleClickByPicker()` |
| 빈 공간 click | `MeasurementActions::HandleEmptyClick()` |
| center 계열 drag rectangle | `MeasurementActions::HandleDragSelectionInScreenRect()` |
| mode overlay 렌더링 | `MeasurementActions::RenderModeOverlay()` |

## 유지 항목

- 일반 atom selection/created atom selection은 기존 `AtomsTemplate` 경로를 유지한다.
- `VtkViewer::AddMeasurementOverlayActor()`/`RemoveMeasurementOverlayActor()` public API는 overlay 계약 보존을 위해 유지한다.
