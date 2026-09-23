# Phase 7 Detailed Work Result

작성일: 2026-08-24

## 1. 결론

Phase 7 작업은 `docs/refactoring/phase7_detailed_work_plan.md`와 Phase 6 결과 평가서를 기준선으로 수행했다. 기능 추가 없이 Measurement 책임을 작게 분리했고, 기존 bootstrap/export/embind/File/Build/Edit 계약은 변경하지 않았다.

완료된 검증:

- `BUILD_TARGET=web` WASM build 완료.
- `BUILD_TARGET=vscode` WASM build 완료.
- Docker `/workbench` HTTP 200 smoke 완료.
- VSCode extension VSIX package/install 완료.
- About Phase 정보는 `Phase 7`, `Measurement Feature Separation`, `completed`, `2026-08-24`로 갱신 완료.
- 사용자 수동 테스트 완료. 특이사항 없음.

수동 테스트:

- 2026-08-24 사용자 확인 기준, Phase 7 Measurement와 Phase 1 baseline 수동 테스트에서 특이사항 없음.

## 2. 수행 범위

### P7-0/P7-1 inventory

작성한 baseline/after inventory:

- `docs/refactoring/phase7/inventories/measurement_responsibility_before_phase7.md`
- `docs/refactoring/phase7/inventories/measurement_menu_wiring_before_phase7.md`
- `docs/refactoring/phase7/inventories/atoms_template_measurement_before_phase7.md`
- `docs/refactoring/phase7/inventories/viewer_measurement_input_before_phase7.md`
- `docs/refactoring/phase7/inventories/measurement_overlay_contract_before_phase7.md`
- `docs/refactoring/phase7/inventories/measurement_domain_gateway_before_phase7.md`
- `docs/refactoring/phase7/inventories/measurement_responsibility_after_phase7.md`
- `docs/refactoring/phase7/inventories/measurement_menu_wiring_after_phase7.md`
- `docs/refactoring/phase7/inventories/atoms_template_measurement_after_phase7.md`
- `docs/refactoring/phase7/inventories/viewer_measurement_input_after_phase7.md`
- `docs/refactoring/phase7/inventories/measurement_overlay_contract_after_phase7.md`
- `docs/refactoring/phase7/inventories/measurement_domain_gateway_after_phase7.md`

### Measurement 책임 분리

새 경계:

- `src/measurement/domain`
  - `MeasurementMode`, `MeasurementType`, list/style/geometry DTO.
  - Distance/Angle/Dihedral/Geometric Center/Center of Mass 계산과 format helper.
- `src/measurement/application`
  - `MeasurementActions`, `MeasurementService`, `MeasurementSceneGateway`.
  - App/Viewer/ModelTree가 legacy owner를 직접 호출하지 않도록 facade 제공.
- `src/measurement/infrastructure`
  - `LegacyAtomsTemplateMeasurementGateway`.
  - `VtkMeasurementOverlayRenderer`.
- `src/ui/measurement`
  - Measurement menu mapper.
  - Measurement mode overlay와 Preference style controls renderer.

상위 호출 변경:

- `src/app.cpp`
  - Measurement menu active/enter 흐름을 `MeasurementActions`와 `ui::measurement::ToMeasurementMode()`로 전환.
- `src/vtk_viewer.cpp`
  - Measurement mode 판정, click/empty click, center drag selection, overlay render entry를 `MeasurementActions`로 전환.
- `src/model_tree.cpp`
  - measurement list, visibility toggle, remove/clear를 `MeasurementActions`와 domain DTO로 전환.
- `src/atoms/atoms_template.*`
  - domain type alias, domain calculator, overlay renderer adapter, UI overlay panel을 사용하도록 축소.
  - state/actor ownership은 compatibility 잔여부로 보존.

## 3. 보존 계약 확인

| 계약 | 결과 | 근거 |
| --- | --- | --- |
| `main.cpp` bootstrap 순서 | 보존 | `src/main.cpp` 미수정, contract scan |
| web `createViewer(moduleConfig)` | 보존 | `web_export_embind_contract_phase7.log` |
| vscode `callMain` runtime | 보존 | `vscode_export_embind_contract_phase7.log` |
| vscode `_onBrowserResize` export | 보존 | `vscode_export_embind_contract_phase7.log` |
| embind public API 이름 | 보존 | `src/bind_function.cpp` scan |
| File menu 표시/숨김 | 보존 | `file_build_edit_contract_regression_scan_after_phase7.log` |
| progress popup | 보존 | `showProgressPopup`, `setProgressPopupText` scan |
| MemFS 파일 전달 | 보존 | `FS.createDataFile`, `writeChunk`, `closeFile` scan |
| `window.vscodeApi` `exportFile` 우선 | 보존 | vscode 산출물 scan |
| browser download fallback | 보존 | host export bridge scan |
| `/api/integrate-xsf` | 보존 | route scan, 미수정 |

## 4. 검증 로그

| 검증 | 결과 | 로그 |
| --- | --- | --- |
| web WASM build | PASS | `docs/refactoring/phase7/logs/build_web_phase7.log` |
| vscode WASM build | PASS | `docs/refactoring/phase7/logs/build_vscode_phase7.log` |
| Docker `/workbench` | PASS | `docs/refactoring/phase7/logs/docker_workbench_phase7.log` |
| VSCode extension package/install | PASS | `docs/refactoring/phase7/logs/vscode_extension_package_phase7.log` |
| About strings web | PASS | `docs/refactoring/phase7/logs/about_strings_web_phase7.log` |
| About strings vscode | PASS | `docs/refactoring/phase7/logs/about_strings_vscode_phase7.log` |
| export/embind web | PASS | `docs/refactoring/phase7/logs/web_export_embind_contract_phase7.log` |
| export/embind vscode | PASS | `docs/refactoring/phase7/logs/vscode_export_embind_contract_phase7.log` |
| boundary scan | PASS | `docs/refactoring/phase7/logs/measurement_boundary_scan_after_phase7.log` |
| diff check | PASS | `docs/refactoring/phase7/logs/git_diff_check_phase7.log`; CRLF 경고만 존재 |

Docker smoke 결과:

- image: `crystalviewer-nextjs:0.0.4`
- URL: `http://localhost:3007/workbench`
- HTTP status: `200`
- response length: `5787`

VSCode extension 결과:

- VSIX: `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main\crystal-viewer-0.0.4.vsix`
- install: 성공
- installed extension: `kisti-edison.crystal-viewer@0.0.4`

## 5. Measurement smoke matrix

작성 위치:

- `docs/refactoring/phase7/smoke_tests/measurement_smoke_matrix_phase7.md`
- `docs/refactoring/phase7/smoke_tests/phase1_manual_checklist_phase7.md`

요약:

- build/static/contract smoke는 PASS.
- web canvas/VSCode WebView 클릭 기반 수동 테스트 완료. 특이사항 없음.

## 6. 전환기 잔여부 및 후속 Phase 제거 예정 항목

`docs/refactoring/transitional_residuals_tracking.md`에 Phase 7 항목을 추가했다.

| ID | 요약 | 제거 예정 Phase |
| --- | --- | --- |
| P7-MEAS-01 | AtomsTemplate public Measurement wrapper와 legacy gateway target | Phase 11 |
| P7-MEAS-02 | AtomsTemplate measurement state container와 actor pointer ownership | Phase 11 |
| P7-MEAS-03 | VTK measurement actor factory body | Phase 10 |
| P7-MEAS-04 | style state와 overlay callback wiring | Phase 11 |
| P7-MEAS-05 | application port의 `vtkActor*`/`vtkRenderer*` forward-declared picker contract | Phase 10 |
| P7-MEAS-06 | VtkViewer overlay public method와 legacy scene actor gateway target | Phase 10 |

Phase 5 File 잔여부와 Phase 6 Build/Edit 잔여부는 직접 변경하지 않았고 악화시키지 않았다.

## 7. 변경 파일 요약

주요 수정:

- `CMakeLists.txt`
- `src/app.cpp`
- `src/vtk_viewer.cpp`
- `src/model_tree.cpp`
- `src/atoms/atoms_template.cpp`
- `src/atoms/atoms_template.h`
- `src/ui/dialogs/about_dialog.cpp`
- `docs/refactoring/transitional_residuals_tracking.md`

주요 추가:

- `src/measurement/domain/*`
- `src/measurement/application/*`
- `src/measurement/infrastructure/*`
- `src/ui/measurement/*`
- `docs/refactoring/phase7/inventories/*after_phase7.md`
- `docs/refactoring/phase7/smoke_tests/*phase7.md`

## 8. 수동 테스트 반영

- 사용자 수동 테스트 결과 Phase 7 관련 특이사항이 없음을 확인했다.
- Docker/VSIX raw 로그 일부는 PowerShell pipe 특성상 콘솔 warning wrapper나 UTF-16 형태의 출력이 섞여 있으나, 성공 결과와 수동 테스트 결과는 본 결과서와 smoke 문서에 별도 요약했다.
