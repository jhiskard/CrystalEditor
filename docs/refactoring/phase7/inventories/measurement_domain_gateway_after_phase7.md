# Phase 7 Measurement Domain Gateway Inventory - After

작성일: 2026-08-24

## 계층별 의존

| 계층 | 허용 의존 | 확인 |
| --- | --- | --- |
| `measurement/domain` | STL only | ImGui/VTK/App/File/host 문자열 없음 |
| `measurement/application` | domain DTO, forward-declared picker/renderer port | concrete `AtomsTemplate` include 없음 |
| `measurement/infrastructure` | legacy `AtomsTemplate`, viewer adapter | legacy 연결 지점으로 한정 |
| `ui/measurement` | ImGui, App UI metrics, measurement domain DTO | UI 렌더링 전용 |

## Scan 근거

- `docs/refactoring/phase7/logs/measurement_boundary_scan_after_phase7.log`
- `docs/refactoring/phase7/logs/dependency_boundary_scan_after_phase7.log`
