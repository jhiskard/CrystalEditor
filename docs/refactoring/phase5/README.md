# Phase 5 File Feature Separation

작성일: 2026-08-21

## 기준선

Phase 5 기준선은 `docs/refactoring/phase4_detailed_work_result.md`이다. Phase 4 평가서는 web/vscode WASM build, Docker `/workbench` HTTP 200, VSIX package/install, Phase 1 기준 수동 확인 완료를 Phase 5 진입 조건으로 제공한다.

작업 시작 시 원칙:

- 기존 사용자 변경을 되돌리지 않는다.
- 먼저 P5-0/P5-1 inventory와 scan log를 작성한 뒤 책임 분리를 수행한다.
- 기능 추가 없이 File 기능 책임만 `ui/file`, `file/application`, `file/domain`, `file/infrastructure` 경계로 나눈다.
- `main.cpp` bootstrap, CMake Emscripten export option, embind public API 이름, File menu 표시/숨김, progress popup, MemFS 파일 전달, `window.vscodeApi` export 우선 경로, browser download fallback, `/api/integrate-xsf` 계약을 보존한다.

## 산출물

- inventories: `docs/refactoring/phase5/inventories/`
- logs: `docs/refactoring/phase5/logs/`
- smoke tests: `docs/refactoring/phase5/smoke_tests/`
- result: `docs/refactoring/phase5_detailed_work_result.md`

## 책임 분리 요약

| 경계 | Phase 5 책임 |
| --- | --- |
| `file/domain` | structure import/export 요청 값과 format enum |
| `file/application` | File menu facade, import request/handle/routing coordinator, format registry, export coordinator/formatter |
| `file/infrastructure` | browser/host file dialog JavaScript, MemFS 전달, export/download/integrate host bridge |
| `ui/file` | structure import popup과 export warning popup ImGui 렌더링 |
| `FileLoader` | embind/static 호환 facade, legacy parser thread, main runtime apply callback, 전환기 transaction state |

## 검증 로그

- `build_web_phase5.log`: `BUILD_TARGET=web`, `WASM build completed`
- `build_vscode_phase5.log`: `BUILD_TARGET=vscode`, `WASM build completed`
- `docker_workbench_phase5.log`: `http://localhost:3005/workbench` HTTP 200
- `vscode_extension_package_phase5.log`: VSIX package/install 성공, `kisti-edison.crystal-viewer@0.0.4` 확인
- `export_host_bridge_strings_phase5.log`: `createViewer`, `callMain`, `_onBrowserResize`, `handleStructureFile`, `exportFile`, `download_text_file` 확인
- `about_strings_web_phase5.log`, `about_strings_vscode_phase5.log`: `Phase 5`, `File Feature Separation`, `completed`, `Build target` 확인

## 최종 확인

- 2026-08-21 사용자 실제 web `/workbench` 및 VSCode Extension UI 클릭 확인을 완료했다.
- Phase 5 전체 수동 확인 결과 특이사항 및 신규 이슈는 없다.
- web export 저장 위치 동작은 Chrome profile download 설정 차이이며, 리팩토링 이전 버전과 동일하게 확인되었다.
