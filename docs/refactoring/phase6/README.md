# Phase 6 Build/Edit 기능 분리 작업 기록

작성일: 2026-08-21

## 기준선

- 기준 결과 평가서: `docs/refactoring/phase5_detailed_work_result.md`
- 실행 계획서: `docs/refactoring/phase6_detailed_work_plan.md`
- 작업 원칙: 기존 사용자 변경을 되돌리지 않고, P6-0/P6-1 inventory 작성 후 책임 분리를 수행한다.

## 보호 계약

- `src/main.cpp` bootstrap 순서, CMake export/link option, `src/bind_function.cpp` embind public API 이름은 변경하지 않는다.
- web/vscode File menu 표시/숨김, progress popup, MemFS 전달, VSCode `exportFile` postMessage 우선 경로, browser download fallback, `/api/integrate-xsf` 계약은 유지한다.
- Phase 5 File 전환기 잔여부는 Phase 6 범위에서 직접 건드리지 않으며 악화 여부만 결과서에 기록한다.

## 산출물 구조

- `inventories/*_before_phase6.*`: 코드 변경 전 Build/Edit 기준선 inventory.
- `inventories/*_after_phase6.*`: 코드 변경 후 Build/Edit 책임 분리 inventory.
- `logs/*_phase6.log`: 정적 scan, build, Docker, VSIX package/install 결과.
- `smoke_tests/*_phase6.md`: Build/Edit smoke matrix와 Phase 1 기준 수동 확인 체크리스트.

## 수동테스트 완료

- 2026-08-24 사용자 실제 browser 및 VS Code WebView UI 클릭 기반 수동 확인을 완료했으며, 특이사항과 신규 회귀는 확인되지 않았다.
