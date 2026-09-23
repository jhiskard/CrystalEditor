# Measurement Domain/Gateway Before Phase 7

작성일: 2026-08-24

## 기준선

Phase 7 진입 시점에는 `src/measurement/domain`, `src/measurement/application`, `src/measurement/infrastructure`, `src/ui/measurement` 디렉터리가 존재하지 않는다. Measurement 계산, workflow, actor 등록, overlay UI는 `AtomsTemplate`와 `VtkViewer`에 직접 결합되어 있다.

## 이미 존재하는 관련 gateway

| 위치 | 내용 |
| --- | --- |
| `src/viewer/application/scene_actor_gateway.h:21-33` | VTK actor add/remove/request render port |
| `src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp:8-51` | `VtkViewer::Instance()`로 위임하는 legacy adapter |

## Phase 7 분리 방향

- `measurement/domain`: mode/type/list/style/geometry/calculator
- `measurement/application`: service/action facade와 gateway interface
- `measurement/infrastructure`: AtomsTemplate compatibility gateway와 VTK overlay actor adapter
- `ui/measurement`: menu mapper, overlay panel, style controls

