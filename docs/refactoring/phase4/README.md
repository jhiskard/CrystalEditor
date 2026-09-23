# Phase 4 실행 기록

작성일: 2026-08-14

기준선:

- 기준 결과 평가서: `docs/refactoring/phase3_detailed_work_result.md`
- 기준 결론: Phase 3 완료
- 작업 시작 시 `git status --short`: 변경 없음
- Phase 3 참고사항인 `VTK-Workbench.js` preload warning과 Brillouin Zone Plot 반복 info 로그는 Phase 4 blocker가 아니다.
- 기존 사용자 변경은 되돌리지 않고, Phase 4는 기능 추가가 아니라 App UI shell 책임 분리만 수행한다.

보호 계약:

- `main.cpp` bootstrap 실행 순서 유지
- web `createViewer(moduleConfig)` 계약 유지
- vscode `callMain`, `_onBrowserResize`, resize export 계약 유지
- `src/bind_function.cpp` embind public API 이름 유지
- web File menu `Open Structure File` 표시 및 Large font default 유지
- vscode File menu browser import 숨김 및 Small font default 유지
- `/settings/window_visibility.ini` 경로와 Phase 3 기준 key 유지

산출물:

- before inventory: `inventories/*_before_phase4.*`
- after inventory: `inventories/*_after_phase4.*`
- scan/build/package log: `logs/*_phase4.log`
- 수동 확인 체크리스트: `smoke_tests/manual_checklist_phase4.md`
- 최종 평가서: `../phase4_detailed_work_result.md`
