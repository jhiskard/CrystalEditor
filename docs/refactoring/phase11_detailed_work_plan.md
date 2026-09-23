# Phase 11 상세 작업 계획서 - Legacy Facade 최종 정리 및 잔여부 종료

- 작성일: 2026-08-27
- 상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`
- 기준 결과서: `docs/refactoring/phase10_detailed_work_result.md`, `docs/refactoring/phase10_1_detailed_work_result.md`
- 기준 잔여부 문서: `docs/refactoring/transitional_residuals_tracking.md`
- 대상 범위: Phase 1~10.1에서 발생한 모든 `열림`/`인계` 전환기 잔여부와 Phase 11 계획상 legacy facade 축소/정리 대상

## 0. Phase 11 최종 목표

Phase 11은 전체 리팩토링 계획의 최종 단계이다. 따라서 Phase 11 종료 시점에는 전환기 잔여부 추적 관리 문서에 `열림` 또는 `인계` 상태의 항목이 남지 않는 것을 직접 완료 목표로 둔다.

Phase 11 completed 판정은 다음 조건을 모두 만족할 때만 가능하다.

- `docs/refactoring/transitional_residuals_tracking.md`의 모든 잔여부가 `종료`, `대체`, `기준선 제외`, `외부 의존/수동 검증 대기` 중 하나로 정리되어야 한다.
- `외부 의존/수동 검증 대기`는 코드 잔여부가 아니라 도구, 환경, 수동 검증 제약임을 현재 라인번호와 증거로 설명해야 한다.
- Phase 11에서 직접 수정한 코드 영역은 실제 scan 결과와 현재 라인번호 기준으로 문서화해야 한다.
- 하나라도 코드상 전환기 잔여부가 남으면 `phase11_detailed_work_result.md`에서 Phase 11을 completed로 판정하지 않고 blocker로 기록해야 한다.

## 1. 공통 보호 계약

Phase 11은 기능 추가가 아니라 책임 분리와 legacy facade 최종 정리만 수행한다. 다음 계약은 변경하지 않는다.

- `main.cpp` bootstrap 순서
- web/vscode Emscripten export 계약
- embind public API 이름
- web/vscode File menu 표시/숨김
- progress popup
- MemFS 파일 전달
- `window.vscodeApi` `exportFile` postMessage 우선 동작
- browser download fallback
- `/api/integrate-xsf` 계약
- `createViewer` 기반 web bootstrap
- VSCode `_onBrowserResize`, `callMain`, Small font, extension host bridge 동작
- File, Build/Edit, Measurement, Data, Utilities 사용자 동작과 기존 smoke 시나리오

신규/수정 C++ 코드에는 한글 Doxygen 또는 계약 보존 주석을 남긴다. 단, 단순 이동이나 명백한 private helper에는 과도한 주석을 추가하지 않는다.

기존 사용자 변경은 되돌리지 않는다. 작업 중 발견되는 무관한 변경은 유지하고, 동일 파일에서 충돌하는 변경은 먼저 읽어 의미를 확인한 뒤 함께 보존한다.

## 2. Phase 11 실행 단위

작업량을 줄이고 검증 경계를 분명히 하기 위해 Phase 11을 다음 실행 단위로 나눈다. 각 실행 단위는 별도 대화창에서 독립 실행할 수 있지만, 순서는 반드시 지킨다.

| 실행 단위  | 목적                                                   | 직접 종료 대상                                                                                                               |
| ---------- | ------------------------------------------------------ | ---------------------------------------------------------------------------------------------------------------------------- |
| Phase 11-0 | 최종 baseline inventory와 잔여부 closure matrix 작성   | 모든`열림`/`인계` 항목의 현재 위치와 담당 실행 단위 확정                                                                 |
| Phase 11-1 | App/Window/Web shell legacy 경계 정리                  | `P1-VAL-01`, `P2-WIN-01`, `P3-WEB-01`, `P3-UTIL-LOG-01`, `P4-WIN-01`, `P4-APP-01`, 관련 `P9-UTIL-05`           |
| Phase 11-2 | File feature legacy facade 정리                        | `P5-FILE-01`~`P5-FILE-10`, `CARRY-01`                                                                                  |
| Phase 11-3 | Build/Edit/Measurement AtomsTemplate 잔여 책임 정리    | `P6-BE-01`~`P6-BE-06`, `P6-BE-08`, `P7-MEAS-01`, `P7-MEAS-02`, `P7-MEAS-04`                                      |
| Phase 11-4 | Data/Utilities/ModelTree/cross-feature visibility 정리 | `P8-DATA-01`, `P8-DATA-02`, `P8-DATA-05`, `P8-DATA-06`, `P9-UTIL-01`, `P9-UTIL-05`, `P9-UTIL-07`, `CARRY-02` |
| Phase 11-5 | 최종 검증, About Phase 갱신, 결과서/잔여부 문서 종료   | 모든 잔여부의 최종 상태 확정                                                                                                 |

## 3. Phase 11-0 - 최종 Baseline Inventory

### 목표

Phase 11 시작 전 현재 코드와 문서의 기준선을 고정한다. 이 단계에서는 기능 코드 변경을 하지 않고, 모든 `열림`/`인계` 잔여부의 현재 파일/라인/scan 근거와 담당 실행 단위를 기록한다.

### 작업 내용

- `docs/refactoring/transitional_residuals_tracking.md`에서 모든 `열림`/`인계` 항목을 추출한다.
- Phase 10/10-1에서 `종료` 처리된 항목이 재발했는지 scan한다.
- 상위 계획서 Phase 11 완료 기준과 잔여부 항목을 매핑한다.
- 보호 계약 scan 기준을 작성한다.
- 실행 단위별 closure matrix를 작성한다.

### 산출물

- `docs/refactoring/phase11/inventories/final_residual_closure_matrix_before_phase11.md`
- `docs/refactoring/phase11/logs/phase11_baseline_contract_scan.txt`
- `docs/refactoring/phase11/logs/phase11_legacy_boundary_scan_before.txt`

### 권장 Scan

```powershell
rg -n "\| P.*\|.*열림|\| P.*\|.*인계|\| CARRY-.*\|.*열림|\| CARRY-.*\|.*인계" docs/refactoring/transitional_residuals_tracking.md
rg -n "#include <imgui.h>|ImGui::" src webassembly/src
rg -n "::Instance\(\)|Legacy.*Facade|Legacy.*Gateway|Legacy.*Controller" src webassembly/src
rg -n "FileLoader|AtomsTemplate|VtkViewer|App::|WB_VSCODE_EXTENSION" src webassembly/src app vscode-extension
```

### 완료 조건

- 모든 `열림`/`인계` 항목에 담당 실행 단위가 배정되어 있다.
- Phase 10/10-1 종료 항목의 재발 여부가 기록되어 있다.
- 이후 실행 단위가 수정해서는 안 되는 계약 scan 목록이 문서화되어 있다.

### 실행 지시문

```text
docs/refactoring/phase11_detailed_work_plan.md를 기준으로 Phase 11-0 작업을 실행한다.

Phase 10 결과 평가서, Phase 10-1 결과 평가서, docs/refactoring/transitional_residuals_tracking.md, 전체 리팩토링 계획문서를 기준선으로 삼고 기존 사용자 변경은 되돌리지 않는다. 이 단계에서는 기능 코드 변경을 하지 말고 최종 baseline inventory만 작성한다.

모든 열림/인계 잔여부를 현재 코드 scan과 현재 라인번호 기준으로 추출하고, Phase 11-1~11-5 중 어느 실행 단위에서 처리할지 closure matrix로 작성한다. Phase 10/10-1에서 종료된 잔여부가 재발했는지도 scan한다.

산출물로 docs/refactoring/phase11/inventories/final_residual_closure_matrix_before_phase11.md, docs/refactoring/phase11/logs/phase11_baseline_contract_scan.txt, docs/refactoring/phase11/logs/phase11_legacy_boundary_scan_before.txt를 작성한다. Phase 11 completed 판정은 하지 않는다.
```

## 4. Phase 11-1 - App/Window/Web Shell 정리

### 직접 종료 대상

- `P1-VAL-01`
- `P2-WIN-01`
- `P3-WEB-01`
- `P3-UTIL-LOG-01`
- `P4-WIN-01`
- `P4-APP-01`
- `P9-UTIL-05` 중 App/Window shell 소유권 관련 부분

### 목표

App, Window, Web shell에 남은 legacy facade와 host 정책 분기를 정리한다. UI shell 책임은 예측 가능한 위치에 두고, application/domain 계층은 ImGui, Emscripten, VSCode host 세부 구현에 직접 의존하지 않게 한다.

### 작업 내용

- `WindowVisibilityStore` 또는 동등한 fixture/smoke 기준을 문서화하거나 자동 확인으로 고정한다.
- `LegacyAppWindowController` 잔여 기능을 새 App/Window shell 책임으로 이전하고, 남는 wrapper는 compatibility facade로 명명하거나 제거한다.
- window application 계층에 남은 직접 ImGui 호출, dock/focus 명령, parent pointer 의존을 UI adapter 또는 shell service로 이동한다.
- web workbench의 VTK script cache-busting 임시 처리와 host capability 분기를 안정 계약에 맞게 정리한다.
- BZ special point/lattice type 반복 detect/log 책임을 Utilities UI host나 domain cache로 이동한다.
- App window state 소유권을 window service/registry로 수렴시켜 `P9-UTIL-05`의 App/Window 관련 부분을 닫는다.

### 보호 계약

- Web/VScode bootstrap export 이름과 호출 순서를 변경하지 않는다.
- VSCode에서 File menu가 숨겨지는 동작을 보존한다.
- Browser에서 File menu와 browser download fallback을 보존한다.
- progress popup과 About popup 표시 동작을 보존한다.

### 권장 Scan

```powershell
rg -n "LegacyAppWindowController|Show.*Window|Focus.*Window|WindowVisibilityStore" src
rg -n "#include <imgui.h>|ImGui::|DockBuilder|SetWindowFocus" src/windows src/app src/application
rg -n "new Date\(\)\.getTime|VTK-Workbench\.js\?v=|WB_VSCODE_EXTENSION" app webassembly vscode-extension src
rg -n "detectLatticeType|Lattice Type Detection|special point|specialPoint" src/utilities src/ui src/atoms
```

### 완료 조건

- App/Window/Web shell 직접 대상 항목이 `종료` 또는 명확한 `대체`로 정리되어 있다.
- application/domain 계층에 host/UI concrete dependency가 새로 증가하지 않았다.
- 보호 계약 scan이 baseline 대비 악화되지 않았다.

### 실행 지시문

```text
docs/refactoring/phase11_detailed_work_plan.md를 기준으로 Phase 11-1 작업을 실행한다.

Phase 11-0 baseline inventory와 docs/refactoring/transitional_residuals_tracking.md를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며 App/Window/Web shell legacy 경계를 작게 정리한다.

직접 종료 목표는 P1-VAL-01, P2-WIN-01, P3-WEB-01, P3-UTIL-LOG-01, P4-WIN-01, P4-APP-01, 그리고 P9-UTIL-05의 App/Window shell 관련 부분이다. 기능 추가가 아니라 책임 분리만 수행한다.

main.cpp bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름, File menu 표시/숨김, progress popup, MemFS 파일 전달, window.vscodeApi exportFile postMessage 우선 동작, browser download fallback, /api/integrate-xsf 계약은 변경하지 않는다.

수정 C++ 코드에는 한글 Doxygen/계약 보존 주석을 남긴다. 작업 후 권장 scan과 관련 smoke를 수행하고, 처리한 항목을 현재 라인번호 기준으로 docs/refactoring/transitional_residuals_tracking.md에 종료 또는 대체로 갱신한다. 닫지 못한 항목이 있으면 blocker로 기록하고 Phase 11 completed로 판정하지 않는다.
```

## 5. Phase 11-2 - File Feature Legacy Facade 정리

### 직접 종료 대상

- `P5-FILE-01`
- `P5-FILE-02`
- `P5-FILE-03`
- `P5-FILE-04`
- `P5-FILE-05`
- `P5-FILE-06`
- `P5-FILE-07`
- `P5-FILE-08`
- `P5-FILE-09`
- `P5-FILE-10`
- `CARRY-01`

### 목표

File feature의 import/export, parser, transaction, popup, host bridge 책임을 File application/service/port 경계로 수렴한다. `FileLoader`는 제거하거나 host compatibility facade로만 남기며, 새 기능 경로가 legacy singleton을 통하지 않게 한다.

### 작업 내용

- File menu action과 embind entry에서 사용하는 File application service 경계를 명확히 한다.
- `FileLoader::Instance()`와 legacy static wrapper 호출을 제거하거나 compatibility facade로 한정한다.
- parser detection/parse 책임을 File application port 또는 format registry로 정리한다.
- VASP/FDF/CIF/MOL parser callback, background parsing, apply callback 흐름을 import transaction service로 모은다.
- popup 상태와 deferred import 상태를 File UI state 또는 import transaction DTO로 이동한다.
- export scene snapshot과 host export bridge를 File export port로 분리한다.
- VSCode `exportFile` 우선 postMessage, browser fallback download, MemFS 전달 계약을 보존한다.

### 보호 계약

- embind public API 이름과 인자 계약을 변경하지 않는다.
- web/vscode host bridge message shape를 변경하지 않는다.
- `/api/integrate-xsf` 호출 계약을 변경하지 않는다.
- progress popup과 import/export 사용자 흐름을 보존한다.

### 권장 Scan

```powershell
rg -n "FileLoader::Instance|FileLoader::HandleStructureFile|FileLoader::ProcessFileInBackground|FileLoader::Export" src webassembly/src
rg -n "m_Show.*Popup|m_DeferredStructureFileName|m_ReplaceSceneImportTransactionActive|m_ImportTransaction" src
rg -n "VaspStructureParser|FdfStructureParser|CifParser|MolParser|atoms::infrastructure::.*Parser" src/file src/atoms src/ui
rg -n "exportFile|downloadFile|MEMFS|FS_createDataFile|/api/integrate-xsf" src webassembly app vscode-extension
```

### 완료 조건

- File feature 직접 대상 항목이 모두 `종료` 또는 `대체`로 정리되어 있다.
- 남는 `FileLoader`는 host compatibility facade로만 쓰이며 문서에 허용 라인이 명시되어 있다.
- File application 경계가 parser concrete, popup concrete, host concrete에 직접 묶이지 않는다.
- File import/export smoke가 web/vscode 양쪽에서 baseline과 동일하다.

### 실행 지시문

```text
docs/refactoring/phase11_detailed_work_plan.md를 기준으로 Phase 11-2 작업을 실행한다.

Phase 11-0 baseline inventory와 docs/refactoring/transitional_residuals_tracking.md를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며 File feature legacy facade를 정리한다.

직접 종료 목표는 P5-FILE-01부터 P5-FILE-10까지와 CARRY-01이다. FileLoader singleton/static wrapper, parser concrete dependency, import transaction/popup/export bridge 잔여 책임을 File application/service/port 경계로 작게 분리한다. 기능 추가는 하지 않는다.

main.cpp bootstrap 순서, web/vscode Emscripten export 계약, embind public API 이름, File menu 표시/숨김, progress popup, MemFS 파일 전달, window.vscodeApi exportFile postMessage 우선 동작, browser download fallback, /api/integrate-xsf 계약은 변경하지 않는다.

수정 C++ 코드에는 한글 Doxygen/계약 보존 주석을 남긴다. web/vscode File import/export smoke와 artifact contract scan을 수행하고, 처리한 항목을 현재 라인번호 기준으로 docs/refactoring/transitional_residuals_tracking.md에 종료 또는 대체로 갱신한다. 닫지 못한 항목이 있으면 blocker로 기록하고 Phase 11 completed로 판정하지 않는다.
```

## 6. Phase 11-3 - Build/Edit/Measurement AtomsTemplate 잔여 정리

### 직접 종료 대상

- `P6-BE-01`
- `P6-BE-02`
- `P6-BE-03`
- `P6-BE-04`
- `P6-BE-05`
- `P6-BE-06`
- `P6-BE-08`
- `P7-MEAS-01`
- `P7-MEAS-02`
- `P7-MEAS-04`

### 목표

Build/Edit/Measurement 기능이 `AtomsTemplate` 내부 상태와 broad parent pointer에 의존하는 잔여 구조를 제거한다. Phase 10-1에서 닫은 Measurement actor factory/session과 overlay gateway 항목이 재발하지 않게 하며, 남은 Measurement 상태/렌더/presenter 책임을 Measurement feature 경계로 수렴한다.

### 작업 내용

- Build/Edit command, selection, mutation 책임을 feature service/gateway로 정리한다.
- `LegacyAtomsTemplateBuildGateway`, `LegacyAtomsTemplateEditGateway`가 남아 있으면 제거하거나 compatibility facade로 한정하고 허용 라인을 문서화한다.
- broad `friend` 선언과 parent pointer 의존을 command interface 또는 explicit gateway로 대체한다.
- Measurement repository/state owner를 Measurement feature로 이동한다.
- Measurement overlay panel/render state/style state를 Measurement UI/presenter 경계로 정리한다.
- Phase 10-1에서 닫은 `P7-MEAS-03`, `P7-MEAS-06`이 재발하지 않았음을 scan으로 확인한다.

### 보호 계약

- Build/Edit 사용자 동작을 변경하지 않는다.
- Measurement distance, angle, dihedral, geometric center, center of mass picking/drag, visibility toggle, remove, style 반영 동작을 보존한다.
- Viewer interaction과 BZ mode 진입/종료 시 Data/Measurement visibility restore 동작을 보존한다.

### 권장 Scan

```powershell
rg -n "LegacyAtomsTemplateBuildGateway|LegacyAtomsTemplateEditGateway|friend class|parent.*AtomsTemplate|AtomsTemplate.*parent" src/atoms src/build src/edit src/ui
rg -n "m_Build|m_Edit|BuildActions|EditActions|Select.*Atom|Apply.*Atom|Remove.*Atom" src/atoms src/build src/edit src/ui
rg -n "m_MeasurementMode|m_MeasurementPickedAtomIds|m_DistanceMeasurements|m_AngleMeasurements|m_DihedralMeasurements|m_CenterMeasurements" src/atoms src/measurement src/ui
rg -n "MeasurementActorFactory|MeasurementOverlayGateway|RenderMeasurementModeOverlay|MeasurementOverlayPanel|VtkViewer.*Measurement" src/atoms src/measurement src/viewer src/ui
```

### 완료 조건

- Build/Edit/Measurement 직접 대상 항목이 모두 `종료` 또는 `대체`로 정리되어 있다.
- `AtomsTemplate`이 feature별 state owner와 actor/presenter lifecycle을 다시 흡수하지 않는다.
- Phase 10-1 종료 항목 `P7-MEAS-03`, `P7-MEAS-06`이 재발하지 않았다.
- Measurement overlay smoke matrix가 PASS이다.

### 실행 지시문

```text
docs/refactoring/phase11_detailed_work_plan.md를 기준으로 Phase 11-3 작업을 실행한다.

Phase 11-0 baseline inventory, Phase 10-1 결과 평가서, docs/refactoring/transitional_residuals_tracking.md를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며 Build/Edit/Measurement의 AtomsTemplate 잔여 책임을 작게 분리한다.

직접 종료 목표는 P6-BE-01, P6-BE-02, P6-BE-03, P6-BE-04, P6-BE-05, P6-BE-06, P6-BE-08, P7-MEAS-01, P7-MEAS-02, P7-MEAS-04이다. Phase 10-1에서 종료한 P7-MEAS-03과 P7-MEAS-06이 재발하지 않게 한다.

기능 추가가 아니라 책임 분리만 수행한다. Measurement 사용자 동작(distance, angle, dihedral, geometric center, center of mass picking/drag, visibility toggle, remove, style 반영), Viewer interaction, BZ mode 진입/종료 시 Data/Measurement visibility restore 동작을 보존한다.

수정 C++ 코드에는 한글 Doxygen/계약 보존 주석을 남긴다. Measurement overlay smoke matrix와 Build/Edit regression smoke를 수행하고, 처리한 항목을 현재 라인번호 기준으로 docs/refactoring/transitional_residuals_tracking.md에 종료 또는 대체로 갱신한다. 닫지 못한 항목이 있으면 blocker로 기록하고 Phase 11 completed로 판정하지 않는다.
```

## 7. Phase 11-4 - Data/Utilities/ModelTree/Cross Visibility 정리

### 직접 종료 대상

- `P8-DATA-01`
- `P8-DATA-02`
- `P8-DATA-05`
- `P8-DATA-06`
- `P9-UTIL-01`
- `P9-UTIL-05` 중 Utilities/Data/BZ 소유권 관련 부분
- `P9-UTIL-07`
- `CARRY-02`

### 목표

Data, Utilities, ModelTree, cross-feature visibility suppression에 남은 legacy 경계를 제거한다. BZ mode 진입/종료 시 Data/Measurement visibility restore 동작은 유지하되, 상태 소유권과 restore 정책은 feature 간 명시적 service/gateway로 정리한다.

### 작업 내용

- ChargeDensity/Magnetization/Slice UI 상태와 renderer session/cache 책임을 Data feature 경계로 정리한다.
- ModelTree provider와 render/action dispatch 책임을 분리한다.
- BZ plot/window host, BZ scene mode, lattice/special point 표시 책임을 Utilities feature 경계로 정리한다.
- `P8-DATA-06`과 `P9-UTIL-07`에 걸친 visibility suppression/restore 상태를 cross-feature service 또는 명시적 gateway로 통합한다.
- `CARRY-02`가 더 이상 다음 Phase로 이월되지 않게 종료 또는 대체 처리한다.
- `P9-UTIL-01`은 직접 종료하고, Phase 10에서 닫은 `P8-DATA-03`, `P8-DATA-04`, `P9-UTIL-02`, `P9-UTIL-03`, `P9-UTIL-04`, `P9-UTIL-06`, `P9-UTIL-08` 관련 하위 책임이 재발하지 않았는지 확인한다.

### 보호 계약

- Data visibility toggle과 model tree 동작을 보존한다.
- Charge density, slice, magnetization arrow 표시/숨김, reload, remove 동작을 보존한다.
- BZ mode 진입/종료와 Data/Measurement visibility restore 동작을 보존한다.
- Utilities folder/domain 정규화 결과를 악화시키지 않는다.

### 권장 Scan

```powershell
rg -n "chargeDensityUI\(|m_chargeDensityUI|RenderChargeDensityViewerWindow|RenderSliceViewerWindow|RenderMagnetizationArrowViewerWindow" src/atoms src/data src/ui
rg -n "DataActions::|MagnetizationArrow|ChargeDensity|SliceViewer|ModelTree" src/model_tree.cpp src/data src/ui src/atoms
rg -n "setChargeDensityGridDataSuppressedForBZ|setMeasurementVisibilitySuppressedByBZ|SuppressedByBZ|EnterBrillouinZoneSceneMode|ExitBrillouinZoneSceneMode" src
rg -n "RenderBrillouinZonePlotWindow|BZPlot|BrillouinZone|brillouin_zone" src
```

### 완료 조건

- Data/Utilities/ModelTree/cross visibility 직접 대상 항목이 모두 `종료` 또는 `대체`로 정리되어 있다.
- `P8-DATA-06`, `P9-UTIL-07`, `CARRY-02`가 별도 Phase로 이월되지 않는다.
- Utilities/Data/Measurement regression smoke가 PASS이다.
- `src/utilities/brillouin_zone` 임시 폴더와 Phase 10 정규화 결과가 악화되지 않았다.

### 실행 지시문

```text
docs/refactoring/phase11_detailed_work_plan.md를 기준으로 Phase 11-4 작업을 실행한다.

Phase 11-0 baseline inventory, Phase 10 결과 평가서, Phase 10-1 결과 평가서, docs/refactoring/transitional_residuals_tracking.md를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며 Data/Utilities/ModelTree/cross-feature visibility 잔여 책임을 작게 분리한다.

직접 종료 목표는 P8-DATA-01, P8-DATA-02, P8-DATA-05, P8-DATA-06, P9-UTIL-01, P9-UTIL-05의 Utilities/Data/BZ 관련 부분, P9-UTIL-07, CARRY-02이다. P8-DATA-06과 P9-UTIL-07은 visibility suppression/restore 소유권을 명확히 하여 더 이상 이월하지 않는다.

기능 추가가 아니라 책임 분리만 수행한다. Data visibility toggle, ChargeDensity/Slice/Magnetization 표시/숨김, ModelTree action, BZ mode 진입/종료 시 Data/Measurement visibility restore 동작을 보존한다.

수정 C++ 코드에는 한글 Doxygen/계약 보존 주석을 남긴다. Utilities/Data/Measurement regression smoke를 수행하고, 처리한 항목을 현재 라인번호 기준으로 docs/refactoring/transitional_residuals_tracking.md에 종료 또는 대체로 갱신한다. 닫지 못한 항목이 있으면 blocker로 기록하고 Phase 11 completed로 판정하지 않는다.
```

## 8. Phase 11-5 - 최종 검증 및 문서 종료

### 직접 종료 대상

- Phase 11-0~11-4에서 처리한 모든 잔여부
- `docs/refactoring/transitional_residuals_tracking.md`에 남은 모든 `열림`/`인계` 상태
- Phase 11 completed 판정과 About Phase 정보

### 목표

Phase 11 전체 작업을 최종 검증하고, 전환기 잔여부가 남지 않는 상태로 문서를 종료한다. 코드상 잔여부가 남으면 completed 판정을 하지 않고 blocker로 기록한다.

### 작업 내용

- 모든 잔여부 항목에 대해 최종 scan과 현재 라인번호를 기록한다.
- `docs/refactoring/transitional_residuals_tracking.md`에서 `열림`/`인계` 상태를 모두 제거한다.
- About Phase 정보를 `Phase 11 completed`로 갱신한다. 단, blocker closure/build/smoke가 모두 끝난 경우에만 적용한다.
- web/vscode build를 수행한다.
- artifact contract scan과 About artifact string scan을 수행한다.
- Docker `/workbench` 검증을 수행한다.
- VSCode extension package/install 검증을 수행한다.
- Viewer/Mesh/Common UI, File, Build/Edit, Measurement, Data, Utilities smoke matrix를 수행한다.
- Phase 1 기준 11.6 전체 수동 확인 체크리스트를 수행하거나, 수행 불가 시 외부/수동 검증 대기 사유로 별도 기록한다.
- `docs/refactoring/phase11_detailed_work_result.md`를 작성한다.
- Phase 10/10-1 결과서에 Phase 11 종료 참조가 필요하면 addendum 또는 참조를 추가한다.

### 최종 Scan

```powershell
rg -n "\| P.*\|.*열림|\| P.*\|.*인계|\| CARRY-.*\|.*열림|\| CARRY-.*\|.*인계" docs/refactoring/transitional_residuals_tracking.md
rg -n "#include <imgui.h>" src
rg -n "::Instance\(\)" src
rg -n "Legacy.*Facade|Legacy.*Gateway|Legacy.*Controller|TODO.*Phase|transitional|임시|Phase 12" src docs/refactoring
rg -n "Phase 11 completed|Phase 10-1 completed|About" src webassembly app vscode-extension docs/refactoring
```

### 필수 검증

- web build
- vscode build
- wasm artifact contract scan
- About artifact string scan
- Docker `/workbench`
- VSCode extension package/install
- Viewer/Mesh/Common UI smoke
- File import/export smoke
- Build/Edit smoke
- Measurement overlay smoke
- Data/Utilities/BZ visibility restore smoke
- Phase 1 기준 11.6 전체 수동 확인 체크리스트

### 완료 조건

- 전환기 잔여부 문서에 `열림`/`인계` 상태가 남지 않는다.
- 모든 Phase 11 직접 대상이 `종료`, `대체`, `기준선 제외`, `외부 의존/수동 검증 대기` 중 하나로 정리되어 있다.
- 코드상 전환기 잔여부가 남지 않는다.
- build와 smoke matrix가 PASS이거나, 외부 환경 제약만 명확히 분리되어 있다.
- `phase11_detailed_work_result.md`가 completed 판정 근거와 blocker 부재를 포함한다.

### 실행 지시문

```text
docs/refactoring/phase11_detailed_work_plan.md를 기준으로 Phase 11-5 최종 검증 및 문서 종료 작업을 실행한다.

Phase 11-0~11-4 산출물, Phase 10/10-1 결과 평가서, docs/refactoring/transitional_residuals_tracking.md, 전체 리팩토링 계획문서를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 않는다.

직접 목표는 Phase 11에서 전환기 잔여부가 남지 않는 상태를 확정하는 것이다. docs/refactoring/transitional_residuals_tracking.md에 열림 또는 인계 상태가 하나라도 남으면 Phase 11 completed로 판정하지 않는다.

About Phase 정보는 blocker closure, web/vscode build, artifact contract scan, About artifact string scan, Docker /workbench, VSCode extension package/install, Viewer/Mesh/Common UI smoke, File/Build/Edit/Measurement/Data/Utilities regression smoke, Phase 1 기준 11.6 전체 수동 확인 체크리스트가 완료된 뒤에만 Phase 11 completed로 갱신한다.

최종 결과서 docs/refactoring/phase11_detailed_work_result.md를 작성하고, transitional_residuals_tracking.md를 현재 코드 라인번호와 scan 근거 기준으로 갱신한다. 불가피하게 남는 코드 잔여부가 있으면 blocker와 현재 라인번호를 결과서에 기록하고 completed로 판정하지 않는다.
```

## 9. 최종 결과서 필수 목차

`docs/refactoring/phase11_detailed_work_result.md`는 다음 항목을 포함한다.

- Phase 11 상태 판정: `completed` 또는 `blocked`
- 기준 문서와 기준 commit/worktree 상태
- 실행 단위별 변경 요약
- 잔여부 항목별 최종 상태 표
- 보호 계약 보존 결과
- build/verification 결과
- smoke matrix 결과
- Phase 1 기준 11.6 전체 수동 확인 체크리스트 결과
- About Phase 갱신 결과
- blocker 목록. blocker가 없으면 `없음`으로 명시
- 후속 Phase 인계 메모. Phase 11이 최종 단계이므로 코드 잔여부 인계는 `없음`이어야 한다.

## 10. Phase 11 완료 판정 규칙

Phase 11은 최종 단계이므로 "다음 Phase에서 처리"라는 상태를 사용할 수 없다. 남는 항목은 다음 중 하나로만 정리한다.

- `종료`: 코드상 잔여부가 제거되었고 scan/라인번호 근거가 있다.
- `대체`: 더 적절한 새 구조가 잔여 책임을 흡수했으며 legacy 경로가 남지 않는다.
- `기준선 제외`: 현재 전체 리팩토링 계획의 잔여부가 아님을 근거와 함께 설명한다.
- `외부 의존/수동 검증 대기`: 코드 잔여부가 아니라 환경, 도구, 수동 검증 제약으로 남은 항목이다.

다음 상태가 하나라도 남으면 Phase 11은 `blocked`이다.

- `열림`
- `인계`
- `Phase 12 예정`
- `추후 처리`
- 코드상 legacy facade가 남아 있으나 compatibility 계약 또는 제거 계획이 문서화되지 않은 상태
