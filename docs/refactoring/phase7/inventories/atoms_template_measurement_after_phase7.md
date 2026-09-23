# Phase 7 AtomsTemplate Measurement Inventory - After

작성일: 2026-08-24

## 축소된 책임

| 항목 | 변경 |
| --- | --- |
| mode/type/list/style type 정의 | `measurement/domain` 타입 alias로 전환 |
| mode helper | `measurement::domain::IsCenterMeasurementMode()`, `MeasurementTargetPickCount()` 등으로 전환 |
| 순수 계산 | `MeasurementCalculator`로 전환 |
| overlay actor add/remove/render request | `VtkMeasurementOverlayRenderer`로 전환 |
| overlay/style UI layout | `MeasurementOverlayPanel`로 전환 |

## 남은 책임

- measurement state container와 actor pointer ownership.
- picked atom workflow body와 legacy public wrapper.
- VTK actor factory, visibility sync, prune/remove body.
- style state 값과 actor 반영 body.

남은 항목은 `P7-MEAS-01` ~ `P7-MEAS-04`로 추적한다.
