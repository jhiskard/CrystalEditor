# Phase 7 Measurement Menu Wiring Inventory - After

작성일: 2026-08-24

## App/Menu 흐름

| 단계 | 현재 위치 | 확인 |
| --- | --- | --- |
| Main menu Measurement item | `src/ui/menu/main_menu_bar.*` | menu label/command enum 변경 없음 |
| menu command to domain mode | `src/ui/measurement/measurement_menu_mapper.*` | `ui::measurement::ToMeasurementMode()` 추가 |
| active mode 표시 | `src/app.cpp:424-427` | `MeasurementActions::IsModeActive()` 경유 |
| mode 진입 | `src/app.cpp:428-431` | `MeasurementActions::EnterMode()` 경유 |
| legacy owner 호출 | `src/measurement/infrastructure/legacy_atoms_template_measurement_gateway.cpp:19-75` | 기존 `AtomsTemplate::EnterMeasurementMode()` target 보존 |

## 보존 계약

- `main.cpp` bootstrap 순서 변경 없음.
- web `createViewer` export 계약 변경 없음.
- vscode `callMain`, `_onBrowserResize` 계약 변경 없음.
- File menu 표시/숨김 정책 변경 없음.
