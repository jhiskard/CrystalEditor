# Phase 6 전체 수동 확인 체크리스트

작성일: 2026-08-21

## 공통 조건

- 기준선: Phase 1/5 결과서의 전체 기능 수동 확인 항목.
- Phase 6 변경 범위: Build/Edit 책임 분리.
- 자동 검증과 2026-08-24 사용자 실제 브라우저 및 VS Code WebView 클릭 기반 확인을 완료했다.

## Web `/workbench`

| 구분 | 항목 | Phase 6 상태 |
| --- | --- | --- |
| 8.1 bootstrap/layout | `/workbench` 진입, canvas/layout 초기 표시, progress popup 표시/숨김 | 완료. HTTP smoke 및 사용자 UI 확인 통과 |
| 8.2 File import | POSCAR/XSF/CHGCAR 대표 import, MemFS/file loader flow | 완료. 계약 scan 및 사용자 UI 확인 통과 |
| 8.3 File export | POSCAR/XSF/CIF export, browser download fallback | 완료. 계약 scan 및 사용자 UI 확인 통과 |
| 8.4 Build Add atoms | Periodic Table open, filter/selection/coordinate mode/atom 생성 | 완료. compile path 및 사용자 UI 확인 통과 |
| 8.5 Build Bravais | Crystal Templates open, parameter edit, overlap warning, apply | 완료. compile path 및 사용자 UI 확인 통과 |
| 8.6 Edit Atoms | Created Atoms open, selection/edit/apply/delete/duplicate | 완료. compile path 및 사용자 UI 확인 통과 |
| 8.7 Edit Bonds | Bonds Management open, create/clear/style/tolerance/statistics | 완료. compile path 및 사용자 UI 확인 통과 |
| 8.8 Edit Cell | Cell Information open, edit mode, matrix apply | 완료. compile path 및 사용자 UI 확인 통과 |
| 8.9 Measurement | measurement mode 진입/해제와 overlay | 완료. 사용자 UI 확인 통과 |
| 8.10 Data | Charge density/slice/magnetization window open | 완료. 사용자 UI 확인 통과 |
| 8.11 Utilities/Settings | Brillouin Zone, node tooltip, style/font/localStorage | 완료. 사용자 UI 확인 통과 |

## VSCode Extension

| 구분 | 항목 | Phase 6 상태 |
| --- | --- | --- |
| Extension package/install | VSIX package, force install, extension list 확인 | 통과 |
| WebView bootstrap | `callMain`, `_onBrowserResize`, WASM/data/js artifact load | artifact 문자열 및 사용자 WebView 확인 통과 |
| File menu visibility | VSCode profile에서 File menu 표시/숨김 계약 유지 | 계약 scan 및 사용자 WebView 확인 통과 |
| VSCode export | `window.vscodeApi.exportFile` postMessage 우선, fallback 보존 | source/artifact 문자열 및 사용자 WebView 확인 통과 |
| Resize | VSCode WebView resize callback 유지 | artifact 문자열 및 사용자 WebView 확인 통과 |

## 수동 확인 결과 기록란

- 발견 이슈: 없음.
- Phase 6 신규 회귀 판정: 자동/CLI 및 사용자 실제 UI 확인 기준 없음.
- 실제 UI 클릭 확인: 2026-08-24 완료.
- 후속 필요 작업: 없음.
