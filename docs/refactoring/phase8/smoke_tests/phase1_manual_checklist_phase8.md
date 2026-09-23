# Phase 8 Phase 1 Baseline Manual Checklist

작성일: 2026-08-25

수동 확인일: 2026-08-25

결과 값은 `PASS`, `FAIL`, `미수행`, `해당 없음` 중 하나로 기록한다. Phase 8 실행에서는 CLI/Docker/문자열/패키징 검증을 수행했고, 후속 사용자 수동 테스트에서 실제 브라우저와 VSCode UI 조작 항목도 특이사항 없음으로 확인했다.

## 공통 조건

| 항목 | 결과 | 근거 |
| --- | --- | --- |
| Phase 7 결과 평가서 기준선 확인 | PASS | `docs/refactoring/phase7_detailed_work_result.md` |
| P8-0/P8-1 before inventory 작성 | PASS | `docs/refactoring/phase8/inventories/data_baseline_inventory_phase8.md` |
| P8 after inventory 작성 | PASS | `docs/refactoring/phase8/inventories/data_responsibility_inventory_after_phase8.txt` |
| Data boundary scan | PASS | `docs/refactoring/phase8/logs/data_boundary_scan_after_phase8.log` |
| File/Build/Edit/Measurement contract scan | PASS | `docs/refactoring/phase8/logs/file_build_edit_measurement_contract_scan_after_phase8.log` |

## Web Build 및 Workbench

| 항목 | 결과 | 근거 |
| --- | --- | --- |
| `BUILD_TARGET=web` WASM build | PASS | `docs/refactoring/phase8/logs/build_web_phase8.log` |
| web 산출물 `.js/.wasm/.data` 생성 | PASS | `build-wasm-output/web/VTK-Workbench.{js,wasm,data}` |
| `VTK-Workbench.js`에 `createViewer` 문자열 존재 | PASS | `docs/refactoring/phase8/logs/export_host_bridge_strings_phase8.log` |
| `VTK-Workbench.wasm`에 `Phase 8`, `completed`, `Data Feature Separation`, `Build target` 문자열 존재 | PASS | `docs/refactoring/phase8/logs/about_strings_web_phase8.log` |
| Docker deploy image build | PASS | `docs/refactoring/phase8/logs/docker_workbench_phase8.log` |
| Docker `/workbench` HTTP smoke | PASS | `http://localhost:3008/workbench` HTTP 200, length 5787 |
| 브라우저에서 About popup Phase 8 표시 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| web File menu `Open Structure File` 표시 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| structure import 성공 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| browser download fallback export 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| web 기본 font preset Large 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Data menu 5개 entry 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| Charge Density Viewer simple/advanced view 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| CHGCAR/XSF grid load 후 ModelTree/Data window 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |

## VSCode Build 및 Extension

| 항목 | 결과 | 근거 |
| --- | --- | --- |
| `BUILD_TARGET=vscode` WASM build | PASS | `docs/refactoring/phase8/logs/build_vscode_phase8.log` |
| vscode 산출물 `.js/.wasm/.data` 생성 | PASS | `build-wasm-output/vscode/VTK-Workbench.{js,wasm,data}` |
| `VTK-Workbench.js`에 `callMain` 문자열 존재 | PASS | `docs/refactoring/phase8/logs/export_host_bridge_strings_phase8.log` |
| `VTK-Workbench.js`에 `_onBrowserResize`/`onBrowserResize` 문자열 존재 | PASS | `docs/refactoring/phase8/logs/export_host_bridge_strings_phase8.log` |
| `VTK-Workbench.js`에 `window.vscodeApi`, `exportFile` 문자열 존재 | PASS | `docs/refactoring/phase8/logs/export_host_bridge_strings_phase8.log` |
| `VTK-Workbench.wasm`에 `Phase 8`, `completed`, `Data Feature Separation`, `Build target` 문자열 존재 | PASS | `docs/refactoring/phase8/logs/about_strings_vscode_phase8.log` |
| extension `media/` 산출물 교체 | PASS | `docs/refactoring/phase8/logs/vscode_extension_media_copy_phase8.log` |
| VSIX package 생성 | PASS | `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main\crystal-viewer-0.0.4.vsix` |
| VS Code extension 설치 | PASS | `kisti-edison.crystal-viewer@0.0.4` 설치 목록 확인 |
| 지원 구조 파일 `Open in Crystal Viewer` 열기 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| VSCode About popup Phase 8/build target 표시 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| VSCode File menu `Open Structure File` 숨김 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| VSCode 기본 font preset Small 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| WebView resize 후 canvas/viewport 갱신 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |
| VSCode WebView에서 `Export XSF/CIF/MOL`이 `exportFile` postMessage 우선 경로를 쓰는지 확인 | PASS | 사용자 수동 테스트 완료, 특이사항 없음 |

## 참고

- VS Code CLI 설치 중 Node `DEP0169 url.parse()` deprecation warning이 stderr로 출력되었지만 command exit code는 0이었다.
- 설치 목록에는 기존 `undefined_publisher.crystal-viewer@0.0.1`도 함께 남아 있었다. Phase 8 범위에서는 제거하지 않았다.
- 사용자 수동 테스트 결과 특이사항 없음으로 확인했다.
