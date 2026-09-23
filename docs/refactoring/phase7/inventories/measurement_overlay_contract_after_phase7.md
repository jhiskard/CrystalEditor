# Phase 7 Measurement Overlay Contract Inventory - After

작성일: 2026-08-24

## Overlay 경계

| 책임 | 현재 위치 |
| --- | --- |
| actor layer 선택 facade | `measurement/infrastructure/vtk_measurement_overlay_renderer.*` |
| legacy viewer gateway | `viewer/infrastructure/legacy_vtk_viewer_adapter.*` |
| measurement overlay renderer | `VtkViewer::AddMeasurementOverlayActor()`, `RemoveMeasurementOverlayActor()` |
| screen actor measurement overlay flag | `VtkViewer::AddActor2D(..., measurementOverlay=true)` |
| render invalidation | `VtkMeasurementOverlayRenderer::RequestRender()` |

## 보존 계약

- 기존 measurement overlay renderer layer에 추가/삭제한다.
- actor visibility set/get 의미 변경 없음.
- resetCamera 기본값과 measurementOverlay flag 사용 의미 변경 없음.
