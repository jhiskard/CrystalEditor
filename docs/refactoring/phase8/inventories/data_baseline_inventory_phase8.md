# Phase 8 Data Baseline Inventory

작성일: 2026-08-25

## 기준선

Phase 8은 `docs/refactoring/phase7_detailed_work_result.md`의 Phase 7 완료 상태를 기준선으로 삼는다. 작업 시작 시 `git status --short` 결과는 비어 있었고, 기존 사용자 변경을 되돌릴 대상은 없었다.

## P8-0 보호 계약 기준선

- `src/main.cpp` bootstrap 순서와 Emscripten export 계약은 Phase 8 범위에서 제외한다.
- `src/bind_function.cpp`의 embind public API 이름은 변경하지 않는다.
- web/vscode File menu 표시/숨김, progress popup, MemFS 파일 전달, `window.vscodeApi` `exportFile` 우선 경로, browser download fallback, `/api/integrate-xsf` 계약은 변경하지 않는다.
- Phase 5 File, Phase 6 Build/Edit, Phase 7 Measurement 잔여부는 직접 정리하지 않는 한 상태를 유지한다.

## P8-1 Data 책임 기준선

원본 scan:

- `docs/refactoring/phase8/inventories/data_responsibility_inventory_before_phase8.txt`
- `docs/refactoring/phase8/inventories/data_menu_wiring_before_phase8.txt`
- `docs/refactoring/phase8/inventories/data_callers_before_phase8.txt`
- `docs/refactoring/phase8/inventories/data_renderer_inventory_before_phase8.txt`
- `docs/refactoring/phase8/logs/file_build_edit_measurement_contract_scan_before_phase8.log`

주요 직접 결합:

- `src/app.cpp:437`, `:443`, `:449`, `:455`, `:461`에서 App Data menu callback이 `AtomsTemplate::DataMenuRequest`와 `RequestDataMenu()`를 직접 호출한다.
- `src/app.cpp:586`, `:589`, `:592`에서 App window render loop가 Data viewer window를 `AtomsTemplate` public wrapper로 직접 렌더링한다.
- `src/model_tree.cpp:250-282`에서 Data tree 진입, structure context, grid activation이 `AtomsTemplate`/`ChargeDensityUI`로 직접 연결된다.
- `src/model_tree.cpp:1234-1670` 및 이후 magnetization arrow tree 구간에서 grid list DTO, visibility action, surface/volume/plane/magnetization arrow toggle이 legacy state host를 직접 읽고 쓴다.
- `src/toolbar.cpp:107-138`, `:203-273`에서 simple charge density toolbar가 `AtomsTemplate::chargeDensityUI()`를 직접 호출한다.
- `src/atoms/atoms_template.cpp:1442-1716`, `:1868-2056`, `:2319-2441`, `:5819-6016`에서 Data menu request, view type, advanced grid visibility, CHGCAR/XSF grid 전달, BZ suppression, window body가 legacy owner에 남아 있다.
- `src/atoms/ui/charge_density_ui.h:51-409`, `:466-574`와 `src/atoms/ui/charge_density_ui.cpp` 다수 구간에서 UI state, renderer cache, slice/magnetization arrow orchestration이 한 클래스에 함께 남아 있다.
- `src/atoms/infrastructure/charge_density_renderer.*`와 `src/atoms/infrastructure/magnetization_arrow_renderer.*`는 Data renderer 소유권 후보이며, `VtkViewer::Instance()` 직접 actor 등록/삭제 경로를 보유한다.
- `src/mesh_detail.cpp:880-1459`와 `src/mesh_manager.*`에는 Data viewer가 재사용하는 volume window/level, color curve, quality, sample distance shared setting 경로가 남아 있다.

## Phase 8 1차 분리 목표

- Data menu request와 tree/toolbar DTO를 `src/data/domain`에 둔다.
- App/Menu/ModelTree/Toolbar의 Data action은 `data/application/DataActions` facade를 통한다.
- legacy `AtomsTemplate`/`ChargeDensityUI` 호출은 `data/infrastructure/LegacyAtomsTemplateDataGateway` 뒤로 모은다.
- renderer 파일 소유 위치를 `src/data/infrastructure`로 옮긴다.
- viewer panel body와 `ChargeDensityUI` 내부 state host는 기능 회귀 위험이 크므로, 이번 Phase에서 직접 이동하지 못한 범위는 결과서와 잔여부 추적 문서에 라인번호로 남긴다.
