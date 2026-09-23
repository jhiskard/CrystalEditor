# Phase 7 Measurement Responsibility Inventory - After

작성일: 2026-08-24

## 분리 결과

| 책임 | Phase 7 이후 위치 | 계약 보존 메모 |
| --- | --- | --- |
| Measurement menu command to mode mapping | `src/ui/measurement/measurement_menu_mapper.*` | 기존 menu item 이름과 선택 흐름 유지 |
| Measurement mode/type/list/style DTO | `src/measurement/domain/measurement_mode.*`, `measurement_type.*`, `measurement_item.h`, `measurement_style.h` | `AtomsTemplate` public alias로 기존 호출부 ABI/소스 호환 유지 |
| Distance/Angle/Dihedral/Center 계산과 format | `src/measurement/domain/measurement_calculator.*`, `measurement_geometry.h` | 표시 precision과 degree/unit 문자열 유지 |
| App/Viewer/ModelTree entry facade | `src/measurement/application/measurement_actions.*`, `measurement_service.*` | 상위 UI가 `AtomsTemplate` Measurement API를 직접 호출하지 않도록 얇은 facade 도입 |
| legacy scene owner 연결 | `src/measurement/infrastructure/legacy_atoms_template_measurement_gateway.*` | 기존 `AtomsTemplate` 동작 본문을 유지하는 호환 gateway |
| overlay actor add/remove/render request | `src/measurement/infrastructure/vtk_measurement_overlay_renderer.*` | 기존 `VtkViewer` layer 선택 계약 유지 |
| mode overlay/style controls UI | `src/ui/measurement/measurement_overlay_panel.*` | UI 렌더링만 분리하고 style state는 compatibility 잔여부로 추적 |

## 남은 의도적 잔여부

- `AtomsTemplate`는 measurement state container와 actor factory를 아직 소유한다.
- `measurement/application` port는 picking 계약 보존을 위해 `vtkActor*`/`vtkRenderer*`를 forward declaration으로 통과시킨다.
- `VtkMeasurementOverlayRenderer`는 legacy `VtkViewer` overlay API를 최종 target으로 사용한다.
- 제거 예정 Phase와 현재 라인번호는 `docs/refactoring/transitional_residuals_tracking.md`의 `P7-MEAS-01` ~ `P7-MEAS-06`에 등록했다.
