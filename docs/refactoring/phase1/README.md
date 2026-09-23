# Phase 1 작업 산출물

작성일: 2026-08-11

Phase 1은 Phase 0 완료 평가서를 기준선으로 삼아 Platform/Host adapter를 선행 도입했다. 기존 사용자 변경과 Phase 0 helper 변경은 되돌리지 않았고, `FileLoader` public API와 embind 이름, web/vscode build 계약은 유지했다.

## 산출물

- `inventories/macro_usage_before_phase1.txt`
- `inventories/host_bridge_touchpoints_before_phase1.md`
- `inventories/singleton_usage_before_phase1.txt`
- `inventories/cmake_source_list_before_phase1.txt`
- `inventories/macro_usage_after_phase1.txt`
- `inventories/host_bridge_touchpoints_after_phase1.md`
- `logs/static_scan_before_phase1.log`
- `logs/static_scan_after_phase1.log`
- `logs/build_web_phase1.log`
- `logs/build_vscode_phase1.log`
- `logs/vscode_extension_package_phase1.log`
- `smoke_tests/manual_checklist_phase1.md`

## 검증 요약

- `BUILD_TARGET=web` WASM build 통과.
- Docker deploy image `crystalviewer-nextjs:0.0.4` build 통과.
- Docker `/workbench` smoke에서 `http://localhost:3001/workbench` HTTP 200 확인.
- `BUILD_TARGET=vscode` WASM build 통과.
- VSCode extension media 교체, VSIX package 생성, `code.cmd --install-extension --force` 설치 통과.
- UI 수동 클릭 smoke는 이 실행 환경에서 수행하지 않았고 체크리스트에 `미수행`으로 남겼다.
