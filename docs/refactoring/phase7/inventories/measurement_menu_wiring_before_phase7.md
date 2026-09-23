# Measurement Menu Wiring Before Phase 7

작성일: 2026-08-24

## 메뉴 라벨 계약

보존 대상 라벨은 `Measurement`, `Distance`, `Angle`, `Dihedral`, `Geometric Center`, `Center of Mass`다.

## Phase 7 전 wiring

| 항목 | 위치 | 기준선 평가 |
| --- | --- | --- |
| Measurement menu enum | `src/ui/menu/main_menu_bar.h:23-29` | UI command enum이 존재한다. |
| checked state callback | `src/ui/menu/main_menu_bar.cpp:145-160` | `isMeasurementModeActive` callback 결과를 checked state로 사용한다. |
| enter callback | `src/ui/menu/main_menu_bar.cpp:146-158` | menu item click 시 `enterMeasurementMode` callback을 호출한다. |
| command -> mode mapping | `src/app.cpp:101-116` | App file-scope helper가 `AtomsTemplate::MeasurementMode`로 변환한다. |
| singleton call | `src/app.cpp:441-445` | App callback이 `AtomsTemplate::Instance()`를 직접 호출한다. |

## Phase 7 분리 방향

`ui/measurement`에는 menu command mapper를 두고, `measurement/application`에는 MeasurementActions facade를 둔다. App은 AtomsTemplate concrete enum/API 대신 facade만 호출하도록 변경한다.

