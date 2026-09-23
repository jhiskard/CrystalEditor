# Phase 10-1 상세 작업 계획서 - Measurement Overlay Blocker Cleanup

작성일: 2026-08-27

상위 결과서: `docs/refactoring/phase10_detailed_work_result.md`  
기준 잔여부 문서: `docs/refactoring/transitional_residuals_tracking.md`  
대상 범위: Phase 10 결과서의 `Blockers` 섹션에 남은 `P7-MEAS-03`, `P7-MEAS-06`

> 이 문서의 Phase 10-1은 Phase 10 후속 blocker cleanup 단계이다. 기존 Phase 10 계획서 안의 `P10-1. 기준선 inventory 작성` 단계와 구분하기 위해 세부 작업 ID는 `P10.1-*` 형식으로 기록한다.

## 0. 실행 지시문

이 대화창에서 Phase 10-1 작업을 바로 이어서 수행할 때는 아래 지시문을 사용한다.

```text
docs/refactoring/phase10_1_detailed_work_plan.md를 기준으로 Phase 10-1 작업을 실행한다.

Phase 10 결과 평가서와 docs/refactoring/transitional_residuals_tracking.md를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며, 먼저 P10.1-0 baseline inventory를 작성한 뒤 Measurement actor factory/session과 Viewer overlay gateway 책임을 작게 분리한다.

Phase 10-1의 직접 종료 목표는 Phase 10 결과서의 Blockers로 기록된 P7-MEAS-03과 P7-MEAS-06을 닫는 것이다. P7-MEAS-03은 measurement actor factory/lifecycle이 AtomsTemplate에 남지 않게 하고, P7-MEAS-06은 Measurement 전용 VtkViewer public overlay API와 viewer scene gateway method가 남지 않게 한다.

기능 추가가 아니라 책임 분리만 수행한다. main.cpp bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름, web/vscode File menu 표시/숨김, progress popup, MemFS 파일 전달, window.vscodeApi exportFile postMessage 우선 동작, browser download fallback, /api/integrate-xsf 계약은 변경하지 않는다. Measurement 사용자 동작(distance, angle, dihedral, geometric center, center of mass picking/drag, visibility toggle, remove, style 반영), Viewer interaction, BZ mode 진입/종료 시 Data/Measurement visibility restore 동작도 보존한다.

Phase 10에서 Closed 처리한 P6-BE-07, P7-MEAS-05, P7-MEAS-07, P8-DATA-03, P8-DATA-04, P9-UTIL-02, P9-UTIL-03, P9-UTIL-04, P9-UTIL-06, P9-UTIL-08을 악화시키지 않는다. Phase 10-1에서 직접 건드린 P7-MEAS-03과 P7-MEAS-06은 실제 scan과 현재 라인번호 기준으로 Closed 또는 blocker로 정리한다. 불가피하게 남는 항목이 있으면 Phase 10-1 completed로 판정하지 말고 blocker와 현재 라인번호를 결과서에 기록한다.

신규/수정 C++ 코드에는 한글 Doxygen/계약 보존 주석을 남긴다. About Phase 정보를 Phase 10-1 completed로 갱신하되, blocker closure/build/smoke가 모두 끝나지 않으면 결과서에서는 completed로 판정하지 않는다. web/vscode build, artifact contract scan, About artifact string scan, Docker /workbench, VSCode extension package/install, Measurement overlay smoke matrix, Phase 1 기준 11.6 전체 수동 확인 체크리스트, phase10_1_detailed_work_result.md 작성, phase10_detailed_work_result.md addendum 또는 참조 갱신, transitional_residuals_tracking.md 갱신까지 진행한다.
```

## 1. 목표

Phase 10-1의 직접 목표는 Phase 10 결과서에서 blocker로 남은 Measurement/Viewer/VTK 결합을 제거해 Phase 10 완료 판정의 남은 조건을 충족시키는 것이다.

- `P7-MEAS-03` 닫기: measurement actor factory와 actor lifecycle을 `AtomsTemplate` 밖, Measurement infrastructure 또는 Viewer infrastructure 경계 뒤로 이동한다.
- `P7-MEAS-06` 닫기: Measurement 전용 `VtkViewer` public API와 viewer scene gateway method를 feature-neutral overlay/scene gateway로 일반화한다.
- Measurement application/domain public API에는 VTK raw pointer, VTK smart pointer, VTK renderer/camera type을 노출하지 않는다.
- Phase 10에서 닫은 Viewer, Mesh, Common UI, Data, Utilities/BZ 경계를 악화시키지 않는다.

## 2. 보호 계약

Phase 10-1은 기능 추가가 아니라 책임 분리이다. 아래 계약은 변경하지 않는다.

- `main.cpp` bootstrap 순서
- web/vscode Emscripten export 계약
- embind public API 이름
- web/vscode File menu 표시/숨김
- progress popup
- MemFS 파일 전달
- `window.vscodeApi` `exportFile` postMessage 우선 동작
- browser download fallback
- `/api/integrate-xsf`
- Measurement 사용자 동작: distance, angle, dihedral, geometric center, center of mass picking/drag, visibility toggle, remove, style 반영
- Viewer interaction 동작: rotate, pan, zoom, reset, projection, toolbar camera align
- BZ mode 진입/종료 시 Data/Measurement visibility restore 동작

## 3. 현재 Blocker 기준선

### P7-MEAS-03

현재 measurement actor factory와 lifecycle이 `AtomsTemplate`에 남아 있다.

- `src/atoms/atoms_template.cpp:546-951`
- `src/atoms/atoms_template.cpp:4874-5093`
- `src/atoms/atoms_template.cpp:5184-5245`
- 추가 lifecycle 경로: `:5279-5324`, `:5337-5403`, `:5622-5688`

해결 조건:

- `AtomsTemplate`에서 `createMeasurement*Actor` helper를 제거한다.
- `AtomsTemplate`에서 `remove*MeasurementActors` helper를 제거하거나 Measurement infrastructure session 호출로 축소한다.
- Measurement actor handle storage를 measurement overlay session 또는 viewer overlay session으로 이동한다.
- `AtomsTemplate`에는 measurement domain state와 legacy compatibility wrapper만 남긴다.

### P7-MEAS-06

현재 Measurement overlay 전용 `VtkViewer` public surface가 남아 있다.

- `src/viewer/infrastructure/vtk_scene_gateway.h:31`, `:39`
- `src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp:16-38`
- `src/vtk_viewer.h:218`, `:288`, `:349`
- `src/vtk_viewer.cpp:2416`, `:2651`

해결 조건:

- `AddMeasurementOverlayActor`, `RemoveMeasurementOverlayActor`, `m_MeasurementOverlayRenderer`, `measurementOverlay` parameter 이름을 제거한다.
- Viewer public API와 viewer infrastructure gateway는 feature-neutral overlay layer 개념만 노출한다.
- Measurement overlay renderer/session은 viewer의 generic overlay gateway를 사용한다.

## 4. 산출물

문서 산출물:

- `docs/refactoring/phase10_1_detailed_work_result.md`
- `docs/refactoring/phase10_1/inventories/measurement_overlay_blocker_baseline_phase10_1.md`
- `docs/refactoring/phase10_1/logs/measurement_actor_boundary_scan_after_phase10_1.log`
- `docs/refactoring/phase10_1/logs/viewer_overlay_boundary_scan_after_phase10_1.log`
- `docs/refactoring/phase10_1/logs/host_contract_scan_after_phase10_1.log`
- `docs/refactoring/phase10_1/logs/artifact_contract_scan_after_phase10_1.log`
- `docs/refactoring/phase10_1/logs/about_strings_web_phase10_1.log`
- `docs/refactoring/phase10_1/logs/about_strings_vscode_phase10_1.log`
- `docs/refactoring/phase10_1/logs/build_web_phase10_1.log`
- `docs/refactoring/phase10_1/logs/build_vscode_phase10_1.log`
- `docs/refactoring/phase10_1/logs/docker_workbench_phase10_1.log`
- `docs/refactoring/phase10_1/logs/vscode_extension_package_phase10_1.log`
- `docs/refactoring/phase10_1/smoke_tests/measurement_overlay_smoke_matrix_phase10_1.md`
- `docs/refactoring/phase10_1/smoke_tests/phase1_manual_checklist_phase10_1.md`
- 갱신 또는 addendum: `docs/refactoring/phase10_detailed_work_result.md`
- 갱신: `docs/refactoring/transitional_residuals_tracking.md`

예상 코드 산출물:

- `src/measurement/domain/measurement_overlay_spec.h`
- `src/measurement/application/measurement_overlay_gateway.h`
- `src/measurement/application/measurement_overlay_service.h/.cpp`
- `src/measurement/infrastructure/vtk_measurement_actor_factory.h/.cpp`
- `src/measurement/infrastructure/vtk_measurement_overlay_session.h/.cpp`
- `src/viewer/infrastructure/vtk_overlay_scene_gateway.h` 또는 기존 `vtk_scene_gateway.h`의 feature-neutral 확장
- `src/viewer/infrastructure/legacy_vtk_viewer_adapter.h/.cpp` generic overlay method 반영
- `src/vtk_viewer.h/.cpp` generic overlay API 반영
- `CMakeLists.txt` source list 갱신

파일명은 기존 코드 구조와 충돌하면 조정한다. 새 C++ header/source에는 한국어 Doxygen/계약 보존 주석을 남긴다.

## 5. 작업 단계

### P10.1-0. 준비 및 baseline inventory

작업:

- `git status --short`로 기존 사용자 변경과 Phase 10 변경 상태를 확인한다.
- Phase 10 결과서와 blocker scan 로그를 기준으로 현재 line evidence를 재수집한다.
- `docs/refactoring/phase10_1/{inventories,logs,smoke_tests}` 디렉터리를 만든다.
- `measurement_overlay_blocker_baseline_phase10_1.md`에 actor factory, actor storage, overlay gateway, VtkViewer public API의 현재 위치를 기록한다.

권장 scan:

```powershell
rg -n "createMeasurement.*Actor|createSegmentedDistanceLineActor|createDistanceTextActor|createAngleArcActor|createDihedralHelperPlaneActor|createDihedralHelperArcActor|createPlusTextActor|createCircleTextActor|textPropertyFromActor2D|remove.*MeasurementActors|MeasurementOverlayRenderer|vtkSmartPointer<vtkActor|vtkSmartPointer<vtkActor2D>" src/atoms/atoms_template.* src/measurement > docs/refactoring/phase10_1/inventories/measurement_actor_boundary_before_phase10_1.txt
rg -n "AddMeasurementOverlayActor|RemoveMeasurementOverlayActor|m_MeasurementOverlayRenderer|measurementOverlay" src/vtk_viewer.* src/viewer src/measurement > docs/refactoring/phase10_1/inventories/viewer_overlay_boundary_before_phase10_1.txt
rg -n "MeasurementActions::|HandleFeaturePick|HandleFeatureDragSelection|RenderFeatureModeOverlay|vtkActor|vtkRenderer" src/vtk_viewer.* src/viewer src/measurement > docs/refactoring/phase10_1/inventories/measurement_input_boundary_before_phase10_1.txt
```

완료 기준:

- 현재 blocker 위치와 제거 대상이 문서화되어 있다.
- 작업 전 비교 가능한 scan 로그가 있다.

### P10.1-1. Feature-neutral viewer overlay gateway 설계

작업:

- Viewer infrastructure gateway에 feature-neutral overlay layer 개념을 도입한다.
- Measurement 전용 method 이름을 generic method로 대체한다.
- `measurementOverlay` boolean 대신 `VtkSceneLayer` 또는 `OverlayLayer` enum을 사용한다.
- `VtkViewer` public API에서도 Measurement라는 이름이 들어간 overlay method/member를 제거한다.

권장 API 방향:

```cpp
enum class VtkSceneLayer {
    Main3D,
    Overlay3D,
    Screen2D,
};

class IVtkSceneGateway {
public:
    virtual void AddActor(vtkSmartPointer<vtkActor> actor, VtkSceneLayer layer, bool resetCamera) = 0;
    virtual void RemoveActor(vtkSmartPointer<vtkActor> actor, VtkSceneLayer layer) = 0;
    virtual void AddActor2D(vtkSmartPointer<vtkActor2D> actor, VtkSceneLayer layer, bool resetCamera) = 0;
    virtual void RemoveActor2D(vtkSmartPointer<vtkActor2D> actor, VtkSceneLayer layer) = 0;
};
```

실제 signature는 기존 Data renderer와 BZ session 호출량을 최소화하도록 조정한다.

완료 기준:

- `rg -n "AddMeasurementOverlayActor|RemoveMeasurementOverlayActor|m_MeasurementOverlayRenderer|measurementOverlay" src/vtk_viewer.* src/viewer` 결과가 없다.
- Data renderer, BZ session, Toolbar, Viewer window의 기존 호출 계약이 유지된다.

### P10.1-2. Measurement overlay spec 정의

작업:

- Measurement actor 생성에 필요한 값을 VTK-free DTO로 정의한다.
- Distance/Angle/Dihedral/Center/Pick visual에 필요한 position, label, value text, visibility, style 정보를 분리한다.
- DTO는 `measurement/domain` 또는 `measurement/application`에 두되 VTK header를 include하지 않는다.

권장 DTO:

- `MeasurementLineSpec`
- `MeasurementTextSpec`
- `MeasurementArcSpec`
- `MeasurementPlaneSpec`
- `MeasurementCenterSpec`
- `MeasurementPickVisualSpec`
- `MeasurementOverlaySpec`

완료 기준:

- `measurement/domain`, `measurement/application` public header에 VTK concrete include가 없다.
- actor 생성 helper가 DTO 입력을 받도록 준비되어 있다.

### P10.1-3. VTK measurement actor factory 분리

작업:

- `AtomsTemplate` anonymous namespace의 `createMeasurementLineActor`, `createSegmentedDistanceLineActor`, `createDistanceTextActor`, `createAngleArcActor`, `createDihedralHelperPlaneActor`, `createDihedralHelperArcActor`, `createMeasurementValueTextActor`, `createPlusTextActor`, `createCircleTextActor`, `createMeasurementPickShellActor`, `createMeasurementOrderTextActor`, `textPropertyFromActor2D` 등을 `measurement/infrastructure/vtk_measurement_actor_factory.*`로 이동한다.
- text property, color, sphere/shell, arc, helper plane 생성은 factory 내부로 옮긴다.
- factory는 VTK type을 사용할 수 있지만 public application/domain header에는 노출하지 않는다.
- 기존 visual 결과가 바뀌지 않도록 numeric constant, label alignment, opacity, color, layer use를 보존한다.

완료 기준:

- `src/atoms/atoms_template.cpp`에 measurement overlay actor/text/arc/plane helper 구현이 없다.
- `rg -n "createMeasurement.*Actor|createSegmentedDistanceLineActor|createDistanceTextActor|createAngleArcActor|createDihedralHelperPlaneActor|createDihedralHelperArcActor|createPlusTextActor|createCircleTextActor|textPropertyFromActor2D" src/atoms/atoms_template.*` 결과가 없다.
- 새 factory 파일에는 한국어 Doxygen으로 “Phase 10-1 계약 보존: 기존 Measurement visual 생성값 보존”을 명시한다.

### P10.1-4. Measurement overlay session 도입

작업:

- measurement actor handle storage를 `AtomsTemplate` measurement struct 밖으로 이동한다.
- `VtkMeasurementOverlaySession`은 measurement id와 pick visual key 기준으로 VTK actor handles를 소유한다.
- session은 add/remove/show/hide/request render를 generic viewer overlay gateway로 수행한다.
- `AtomsTemplate`은 measurement domain state를 유지하되 actor pointer field를 직접 쓰지 않는다.

권장 session 책임:

- `UpsertDistance(uint32_t id, const MeasurementOverlaySpec& spec)`
- `UpsertAngle(uint32_t id, const MeasurementOverlaySpec& spec)`
- `UpsertDihedral(uint32_t id, const MeasurementOverlaySpec& spec)`
- `UpsertCenter(uint32_t id, const MeasurementOverlaySpec& spec)`
- `SetVisible(uint32_t id, bool visible)`
- `Remove(uint32_t id)`
- `RemoveByStructure(int32_t structureId, const std::vector<uint32_t>& ids)`
- `ClearPickVisuals()`

완료 기준:

- `DistanceMeasurement`, `AngleMeasurement`, `DihedralMeasurement`, `CenterMeasurement`, `MeasurementPickVisual`에 VTK actor smart pointer field가 남지 않는다.
- `removeDistanceMeasurementActors`, `removeAngleMeasurementActors`, `removeDihedralMeasurementActors`, `removeCenterMeasurementActors`가 삭제되거나 session remove 호출로 축소된다.

### P10.1-5. AtomsTemplate legacy wrapper 축소

작업:

- `AtomsTemplate::createDistanceMeasurement`, `createAngleMeasurement`, `createDihedralMeasurement`, `createCenterMeasurement`는 domain state 생성과 overlay spec 요청만 담당하게 줄인다.
- remove/visibility/style/update 경로는 Measurement overlay service/session에 measurement id와 DTO만 전달한다.
- `MeasurementOverlayRenderer` alias와 직접 호출을 `AtomsTemplate`에서 제거한다.
- public compatibility API 이름은 유지한다.

완료 기준:

- `rg -n "MeasurementOverlayRenderer|createMeasurement.*Actor|createSegmentedDistanceLineActor|createDistanceTextActor|createAngleArcActor|createDihedralHelperPlaneActor|createDihedralHelperArcActor|createPlusTextActor|createCircleTextActor|textPropertyFromActor2D|remove.*MeasurementActors|vtkSmartPointer<vtkActor|vtkSmartPointer<vtkActor2D>" src/atoms/atoms_template.*` 결과가 없다.
- `AtomsTemplate` public Measurement wrapper는 남더라도 VTK actor lifecycle을 소유하지 않는다.

### P10.1-6. Measurement overlay renderer adapter 정리

작업:

- 기존 `measurement/infrastructure/vtk_measurement_overlay_renderer.*`가 있다면 generic viewer overlay gateway 호출만 수행하도록 정리하거나 `VtkMeasurementOverlaySession`으로 흡수한다.
- Measurement infrastructure는 viewer infrastructure generic overlay API만 알고, `VtkViewer` 전용 Measurement method를 알지 않는다.
- `LegacyVtkViewerAdapter`는 generic overlay method 구현만 제공한다.

완료 기준:

- `viewer/infrastructure`에는 Measurement 전용 method 이름이 없다.
- `measurement/infrastructure`에서 `VtkViewer::Instance().AddMeasurementOverlayActor()` 류 호출이 없다.

### P10.1-7. CMake/include/namespace 정리

작업:

- 새 파일을 `CMakeLists.txt`의 `webassembly/src/...` source list에 추가한다.
- 삭제/이동된 helper include를 정리한다.
- namespace를 기존 구조에 맞춘다.
  - `measurement::domain`
  - `measurement::application`
  - `measurement::infrastructure`
  - `viewer::infrastructure`

완료 기준:

- CMake source/header existence scan이 PASS이다.
- 삭제된 파일이나 old symbol include가 남지 않는다.

### P10.1-8. Zero sweep 및 잔여부 문서 갱신

작업:

- `P7-MEAS-03`, `P7-MEAS-06` closure scan을 수행한다.
- `docs/refactoring/transitional_residuals_tracking.md`에서 두 항목을 Closed로 갱신한다.
- `docs/refactoring/phase10_detailed_work_result.md`에는 Phase 10-1 addendum 또는 참조를 남긴다.
- `docs/refactoring/phase10_1_detailed_work_result.md`를 작성한다.

권장 scan:

```powershell
rg -n "createMeasurement.*Actor|createSegmentedDistanceLineActor|createDistanceTextActor|createAngleArcActor|createDihedralHelperPlaneActor|createDihedralHelperArcActor|createPlusTextActor|createCircleTextActor|textPropertyFromActor2D|remove.*MeasurementActors|MeasurementOverlayRenderer|vtkSmartPointer<vtkActor|vtkSmartPointer<vtkActor2D>" src/atoms/atoms_template.* > docs/refactoring/phase10_1/logs/measurement_actor_boundary_scan_after_phase10_1.log
rg -n "AddMeasurementOverlayActor|RemoveMeasurementOverlayActor|m_MeasurementOverlayRenderer|measurementOverlay" src/vtk_viewer.* src/viewer src/measurement >> docs/refactoring/phase10_1/logs/viewer_overlay_boundary_scan_after_phase10_1.log
rg -n "vtkActor|vtkRenderer|vtkSmartPointer|vtkCamera" src/measurement/application src/measurement/domain src/viewer/application >> docs/refactoring/phase10_1/logs/measurement_actor_boundary_scan_after_phase10_1.log
```

완료 기준:

- 두 blocker scan이 no match 또는 허용된 infrastructure-only match로 정리된다.
- 잔여부 문서에서 `P7-MEAS-03`, `P7-MEAS-06`이 Closed가 된다.
- 새 `P10.1-*` open residual을 만들지 않는다.

### P10.1-9. Build 및 smoke

작업:

- About Phase 정보를 Phase 10-1 기준으로 갱신한다.
  - Phase: `Phase 10-1`
  - Title: `Measurement Overlay Blocker Cleanup`
  - Status: `completed`
  - 단, build/smoke/blocker closure가 모두 끝나지 않으면 결과서에서는 completed로 판정하지 않는다.
- web WASM build를 실행하고 로그를 저장한다.
- vscode WASM build를 실행하고 로그를 저장한다.
- web/vscode artifact에서 host/bootstrap/export/About 문자열을 확인한다.
- Docker `/workbench` HTTP smoke를 실행한다.
- VSCode extension package/install smoke를 실행한다.
- Measurement runtime smoke matrix를 작성한다.
- Phase 1 기준 11.6 전체 기능 수동 확인 체크리스트를 `phase1_manual_checklist_phase10_1.md` 또는 결과서 본문에 반영한다.

권장 artifact scan:

```powershell
rg -a --no-filename --no-line-number -o "createViewer|initIdbfs|handleStructureFile|handleXSFGridFile|loadChgcarFile|writeChunk|closeFile|processFileInBackground|showProgressPopup|setProgressPopupText" build-wasm-output/web/VTK-Workbench.js > docs/refactoring/phase10_1/logs/artifact_contract_scan_after_phase10_1.log
rg -a --no-filename --no-line-number -o "callMain|_onBrowserResize|onBrowserResize|window.vscodeApi|exportFile" build-wasm-output/vscode/VTK-Workbench.js >> docs/refactoring/phase10_1/logs/artifact_contract_scan_after_phase10_1.log
rg -a --no-filename --no-line-number -o "Phase 10-1|Measurement Overlay Blocker Cleanup|completed|Build target" build-wasm-output/web/VTK-Workbench.wasm > docs/refactoring/phase10_1/logs/about_strings_web_phase10_1.log
rg -a --no-filename --no-line-number -o "Phase 10-1|Measurement Overlay Blocker Cleanup|completed|Build target" build-wasm-output/vscode/VTK-Workbench.wasm > docs/refactoring/phase10_1/logs/about_strings_vscode_phase10_1.log
```

필수 smoke:

- Distance measurement pick/create/remove
- Angle measurement pick/create/remove
- Dihedral measurement pick/create/remove
- Geometric center drag selection/create/remove
- Center of mass drag selection/create/remove
- Pick order shell/text visual 표시
- Measurement value text 위치와 visibility toggle
- Measurement style/font/color/opacity 반영
- Structure 삭제/import 후 stale actor 없음
- BZ mode 진입/종료 후 Measurement visibility restore
- Viewer reset/projection/toolbar camera align regression
- Data renderer and Mesh volume setting regression

Docker daemon 또는 build 환경이 unavailable이면:

- Phase 10-1 completed로 판정하지 않는다.
- blocked result와 exact error를 result 문서와 로그에 기록한다.

## 6. 완료 정의

Phase 10-1은 아래 조건을 모두 만족해야 completed로 판정한다.

- `P7-MEAS-03`이 Closed이다.
- `P7-MEAS-06`이 Closed이다.
- `AtomsTemplate`에 measurement actor factory/lifecycle ownership이 남지 않는다.
- `VtkViewer`와 viewer infrastructure gateway에 Measurement 전용 overlay public API가 남지 않는다.
- Measurement application/domain public API에 VTK concrete type이 없다.
- Phase 10에서 닫은 `P6-BE-07`, `P7-MEAS-05`, `P7-MEAS-07`, `P8-DATA-03`, `P8-DATA-04`, `P9-UTIL-02`, `P9-UTIL-03`, `P9-UTIL-04`, `P9-UTIL-06`, `P9-UTIL-08`을 악화시키지 않는다.
- protected host/bootstrap/export/File/Data/Utilities contracts가 유지된다.
- About source string과 web/vscode artifact 문자열이 Phase 10-1 completed 상태와 일치한다.
- web/vscode build가 성공한다.
- Docker `/workbench` smoke가 성공한다.
- VSCode extension package/install smoke가 성공한다.
- Measurement overlay smoke matrix가 작성되고 핵심 runtime smoke가 PASS이다.
- Phase 1 기준 11.6 전체 기능 수동 확인 체크리스트가 결과서 또는 `phase1_manual_checklist_phase10_1.md`에 포함되고, 미수행 항목은 삭제하지 않고 `미수행`으로 기록된다.
- `phase10_1_detailed_work_result.md`와 `transitional_residuals_tracking.md`가 현재 line number 기준으로 갱신된다.

## 7. Phase 11 진입 조건

Phase 10-1이 completed가 되면 Phase 11은 legacy facade 축소 범위만 받는다.

Phase 11로 넘기면 안 되는 범위:

- Measurement actor factory/session의 `AtomsTemplate` ownership
- Measurement 전용 `VtkViewer` public overlay method
- Measurement 전용 viewer scene gateway method
- Phase 10-1에서 새로 만든 임시 compatibility wrapper

Phase 11로 넘길 수 있는 범위:

- `AtomsTemplate` public Measurement compatibility wrapper 자체의 최종 제거
- Measurement state repository owner 축소
- Measurement overlay presenter/state의 추가 application화
- File/Data/Utilities/App window legacy facade 축소
