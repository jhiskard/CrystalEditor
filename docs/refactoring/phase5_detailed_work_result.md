# Phase 5 세부 작업 결과 평가서

작성일: 2026-08-21

## 1. 요약 평가

Phase 5의 핵심 목표인 File 기능 책임 분리는 수행되었다. Phase 4 결과 평가서를 기준선으로 삼아 P5-0/P5-1 inventory를 먼저 작성했고, 기존 사용자 변경을 되돌리지 않는 원칙을 유지했다.

평가 결론은 "Phase 5 완료"이다. `BUILD_TARGET=web` 및 `BUILD_TARGET=vscode` WASM build, Docker `/workbench` HTTP 200 smoke, VSIX package 생성, VS Code extension 설치를 완료했고, 2026-08-21 사용자 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인도 완료되었다. 수동 확인 결과 특이사항 및 신규 이슈는 없다.

About Phase 정보는 `Phase 5`, `File Feature Separation`, `completed`, `2026-08-21`로 갱신했다.

## 2. 주요 산출물 평가

| 구분 | 산출물 | 평가 |
| --- | --- | --- |
| Phase 5 문서 디렉터리 | `docs/refactoring/phase5/` | 완료 |
| Phase 5 README | `docs/refactoring/phase5/README.md` | 완료 |
| before inventory | `docs/refactoring/phase5/inventories/*_before_phase5.md` | 완료 |
| after inventory | `docs/refactoring/phase5/inventories/*_after_phase5.md` | 완료 |
| 정적 scan 로그 | `docs/refactoring/phase5/logs/*_scan_*_phase5.log` | 완료 |
| build 로그 | `build_web_phase5.log`, `build_vscode_phase5.log` | 완료 |
| Docker smoke 로그 | `docker_workbench_phase5.log` | 완료 |
| VSCode extension 로그 | `vscode_extension_package_phase5.log` | 완료 |
| About/export/embind 문자열 로그 | `about_strings_*_phase5.log`, `export_host_bridge_strings_phase5.log`, `embind_public_api_phase5.log` | 완료 |
| File smoke matrix | `docs/refactoring/phase5/smoke_tests/file_import_export_smoke_matrix_phase5.md` | 완료. 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 수동 확인 체크리스트 | `docs/refactoring/phase5/smoke_tests/manual_checklist_phase5.md` | 완료. 자동/CLI 및 실제 UI 클릭 항목 수행 완료 |

## 3. 작업 항목별 평가

| 항목 | 내용 | 결과 |
| --- | --- | --- |
| P5-0 | 기준선 준비 및 보호 규칙 확인 | 완료 |
| P5-1 | Phase 5 시작 기준선 inventory 작성 | 완료 |
| P5-2 | File domain type과 format registry 분리 | 완료 |
| P5-3 | File action facade 도입 및 menu wiring 정리 | 완료 |
| P5-4 | Browser/host file dialog adapter 정리 | 완료 |
| P5-5 | Structure import transaction service 분리 | 부분 완료. 결정 흐름은 coordinator로 분리, legacy snapshot/rollback state는 FileLoader에 전환기 보존 |
| P5-6 | File import popup UI 분리 | 완료 |
| P5-7 | Structure import routing coordinator 분리 | 완료 |
| P5-8 | Structure export/integrate service 분리 | 완료 |
| P5-9 | Export warning popup UI 분리 | 완료 |
| P5-10 | Legacy facade 축소와 embind wrapper 보존 | 완료 |
| P5-11 | CMake source list 갱신 및 주석 점검 | 완료 |
| P5-12 | after inventory 및 정적 scan | 완료 |
| P5-13 | web build 및 Docker smoke | 완료 |
| P5-14 | vscode build 및 extension smoke | 완료 |
| P5-15 | File import/export smoke matrix 작성 | 완료 |
| P5-16 | 전체 기능 수동 확인 | 완료. 사용자 실제 UI 클릭 확인 완료, 특이사항 없음 |
| P5-17 | Phase 5 결과 평가서 작성 | 완료 |

## 4. 코드 변경 평가

수정 코드 파일:

- `CMakeLists.txt`
- `src/app.cpp`
- `src/file_loader.cpp`
- `src/file_loader.h`
- `src/file/infrastructure/host_import_bridge.cpp`
- `src/file/infrastructure/host_import_bridge.h`
- `src/ui/dialogs/about_dialog.cpp`

추가 코드 파일:

- `src/file/domain/structure_file_kind.h`
- `src/file/domain/import_request.h`
- `src/file/domain/import_error.h`
- `src/file/domain/export_request.h`
- `src/file/application/file_actions.cpp`
- `src/file/application/file_actions.h`
- `src/file/application/file_format_registry.cpp`
- `src/file/application/file_format_registry.h`
- `src/file/application/structure_import_coordinator.cpp`
- `src/file/application/structure_import_coordinator.h`
- `src/file/application/structure_export_coordinator.cpp`
- `src/file/application/structure_export_coordinator.h`
- `src/file/application/structure_export_formatter.cpp`
- `src/file/application/structure_export_formatter.h`
- `src/ui/file/structure_import_dialogs.cpp`
- `src/ui/file/structure_import_dialogs.h`
- `src/ui/file/export_warning_dialog.cpp`
- `src/ui/file/export_warning_dialog.h`

변경 요약:

- App/File menu wiring이 `FileActions` facade를 통해 File 기능을 호출하도록 변경했다.
- browser/host file dialog JavaScript를 `host_import_bridge`로 이동했다.
- structure import request/handle/routing 결정을 `StructureImportCoordinator`로 이동했다.
- structure file kind enum과 detector를 `file/domain`, `file/application`으로 분리했다.
- XSF/CIF/MOL export formatter와 single structure export/integrate use case를 분리했다.
- structure import popup과 export warning popup 렌더링을 `ui/file`로 이동했다.
- `FileLoader`는 embind/static API, legacy parser thread, main runtime apply callback, rollback state facade로 축소했다.
- About popup Phase 정보를 Phase 5 completed로 갱신했다.

전환기 잔여부 및 후속 Phase 제거 예정 항목:

라인번호는 2026-08-21 현재 작업 트리 기준이다.

| 위치 | 현재 남은 이유 | 후속 Phase 정리 방향 |
| --- | --- | --- |
| `src/file/application/file_actions.cpp:10`, `:15`, `:19`, `:23`, `:27`, `:31`, `:35-36`의 `#include "../../file_loader.h"`와 `FileLoader::Instance()` 호출 | Phase 5에서는 App/menu가 `FileLoader`를 직접 알지 않게 하는 facade를 우선 도입했고, embind/static compatibility wrapper는 보존했다. | 완료형 구조에서는 `file/application`이 `file_loader.h`를 include하지 않는다. `FileActions`는 `IStructureImportService`, `IStructureExportService`, `IFileDialog` 같은 port 또는 완성된 application service를 호출하도록 재연결한다. |
| `src/file/infrastructure/legacy_file_loader_adapter.h:16-24`, `src/file/infrastructure/legacy_file_loader_adapter.cpp:8`, `:13-24`, `:28-41` | Phase 2부터 존재한 legacy adapter로, application port를 아직 `FileLoader` singleton에 연결한다. | parser/apply/transaction gateway가 분리되면 이 adapter의 `FileLoader` 위임을 제거하거나 adapter 자체를 삭제한다. |
| `src/file/application/structure_import_coordinator.h:21-30`, `src/file_loader.cpp:401-418`, `:650-668`의 `StructureImportRuntime` 참조/callback 묶음 | replace popup state, deferred MemFS filename, parser thread 시작점이 아직 `FileLoader`에 남아 있어 참조 기반 runtime으로 연결했다. | `ImportTransaction`/scene gateway/parser gateway를 도입해 state 소유권을 application 쪽으로 옮기고 `FileLoader` 참조 기반 runtime을 제거한다. |
| `src/ui/file/structure_import_dialogs.h:18-25`, `src/ui/file/export_warning_dialog.h:17-19`, `src/file_loader.cpp:1988-2046`, `:2061-2065`의 File dialog state reference 구조 | Phase 5 범위는 popup drawing 이동이었고, popup state ownership 변경은 parser apply/rollback 경로와 함께 움직여야 한다. | dialog state/action object를 application state로 옮기고 `FileLoader::RenderXsfGridImportPopups()`/`RenderExportWarningPopup()` facade를 제거한다. |
| `src/file_loader.h:286-292`, `:350-449`, `src/file_loader.cpp:842-1192`, `:1201-1935`의 parser thread, `process*InBackground()`, `Apply*ParseResult()` | embind public API, pthread/non-pthread apply callback, Model Tree/Viewer/AtomsTemplate 갱신 경로를 안전하게 보존하기 위해 남겼다. | parser 실행과 main runtime apply를 file application/infrastructure gateway로 분리하고, `FileLoader` static wrapper는 얇은 host entry 또는 별도 host adapter로 축소한다. |
| `src/file_loader.h:297-306`, `:481-496`, `src/file_loader.cpp:472-540`의 replace transaction snapshot/rollback/finalize helper | scene snapshot은 MeshManager, AtomsTemplate, ChargeDensity 상태와 강하게 결합되어 있어 Phase 5에서는 변경하지 않았다. | `ImportTransaction`과 `legacy_structure_scene_gateway` 성격의 adapter로 이동해 rollback/finalize state를 `FileLoader`에서 제거한다. |
| `src/file/infrastructure/host_import_bridge.cpp:50`, `:95`, `:99`, `:153`, `:162`, `:166`, `:202`, `:243`, `:285`의 host embind callback 호출 | 이 이름들은 web/VSCode host와 embind public API 계약이므로 Phase 5에서 반드시 보존해야 했다. | public 이름 자체는 계약으로 유지하되, 해당 embind wrapper의 내부 연결 대상은 `FileLoader`가 아니라 완성된 file application service가 되도록 재연결한다. |
| `src/file_loader.h:291`, `:386-388`, `:393-395`, `:430`, `:435-437`, `:442-444`, `src/file_loader.cpp:1071-1088`, `:1091-1122`, `:1125-1157`의 CIF/MOL 공통 POSCAR apply/thread 공유 구조 | Phase 5는 routing 책임 분리가 목표였고 parser algorithm/apply callback 의미를 바꾸지 않았다. | parser gateway 정리 시 CIF/MOL 전용 callback을 활성화하거나 미사용 callback을 정리해 thread/apply 명칭과 실제 책임을 맞춘다. |

위 항목은 Phase 5 완료 판정을 막는 결함이 아니라, 계약 보존을 위해 남긴 전환기 연결부이다. 다만 리팩터링 완료 상태에서는 `file/application`에서 `file_loader.h`를 직접 include하는 구조가 남지 않아야 하므로, 다음 Phase의 cleanup 기준으로 추적한다.

## 5. 보호 계약 평가

| 계약 | 결과 | 근거 |
| --- | --- | --- |
| `main.cpp` bootstrap 순서 | 보존 | `src/main.cpp` 미수정 |
| web `createViewer(moduleConfig)` bootstrap | 보존 | `CMakeLists.txt` export option 유지, generated JS string 확인 |
| vscode `callMain` runtime method | 보존 | `export_host_bridge_strings_phase5.log` 확인 |
| vscode `_onBrowserResize` export | 보존 | `dependency_boundary_scan_after_phase5.log` 확인 |
| embind public API 이름 | 보존 | `embind_public_api_phase5.log` 확인 |
| web File import menu 표시 | 보존 | `MenuVisibilityPolicy::ShouldShowBrowserStructureImport()` 호출 유지 |
| vscode File import menu 숨김 | 보존 | 동일 policy 유지 |
| progress popup | 보존 | host import bridge와 legacy apply callback에서 기존 이름 유지 |
| MemFS file 전달 | 보존 | `createDataFile('/', file.name, ...)`와 streaming `writeChunk` 유지 |
| VSCode export 우선 경로 | 보존 | `window.vscodeApi.postMessage({ type: 'exportFile', ... })` 유지 |
| browser download fallback | 보존 | Blob download fallback 유지 |
| `/api/integrate-xsf` | 보존 | `PostXsfToIntegrateApi()` host bridge 유지 |

## 6. 검증 결과

`BUILD_TARGET=web` 최종 확인:

- 로그: `docs/refactoring/phase5/logs/build_web_phase5.log`
- `BUILD_TARGET=web`
- `WB_USE_PTHREADS=ON`
- `WASM build completed`
- web WASM About 문자열 확인: `Phase 5`, `completed`, `File Feature Separation`, `Build target`

Docker `/workbench` 최종 확인:

- 로그: `docs/refactoring/phase5/logs/docker_workbench_phase5.log`
- image: `crystalviewer-nextjs:0.0.4`
- 확인 URL: `http://localhost:3005/workbench`
- 결과: HTTP 200, response length 5787
- container는 확인 후 중지했다.

`BUILD_TARGET=vscode` 최종 확인:

- 로그: `docs/refactoring/phase5/logs/build_vscode_phase5.log`
- `BUILD_TARGET=vscode`
- `WB_USE_PTHREADS=OFF`
- `WASM build completed`
- vscode WASM About 문자열 확인: `Phase 5`, `completed`, `File Feature Separation`, `Build target`

VSCode Extension 최종 확인:

- 로그: `docs/refactoring/phase5/logs/vscode_extension_package_phase5.log`
- extension root: `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`
- vscode build 산출물을 extension `media/`에 복사 완료
- `vsce.cmd package` 성공
- VSIX: `crystal-viewer-0.0.4.vsix`, 123.68 MB
- `code.cmd --install-extension crystal-viewer-0.0.4.vsix --force` 성공
- 설치 확인: `kisti-edison.crystal-viewer@0.0.4`
- 참고: 설치 목록에 기존 `undefined_publisher.crystal-viewer@0.0.1`도 함께 표시되었다. Phase 5 작업에서는 제거하지 않았다.
- VS Code CLI 실행 중 Node `DEP0169 url.parse()` deprecation warning이 출력되었으나 install command exit code는 0이었다.

정적 검증:

- `git diff --check`: exit code 0. Windows line ending 변환 경고만 출력되었다.
- `static_scan_after_phase5.log`: `FileLoader` 직접 popup rendering과 direct `EM_ASM` dialog 구현이 제거되고 `ui/file`, `file/infrastructure`로 이동했음을 확인했다.
- `dependency_boundary_scan_after_phase5.log`: embind/export/bootstrap touchpoint가 기존 파일에 유지된다.
- `export_host_bridge_strings_phase5.log`: `createViewer`, `callMain`, `_onBrowserResize`, `handleStructureFile`, `window.vscodeApi`, `exportFile`, `download_text_file` 문자열을 확인했다.

## 7. File import/export smoke matrix 결과

상세 matrix 파일: `docs/refactoring/phase5/smoke_tests/file_import_export_smoke_matrix_phase5.md`

| 항목 | 결과 | 비고 |
| --- | --- | --- |
| format routing 계약 | 완료 | `.xsf`, `DATAGRID_3D`, `.cif`, `.mol`, `POSCAR/CONTCAR`, `.fdf`, `CHGCAR`, unknown 순서 기록 및 build 확인 |
| browser/host dialog 계약 | 완료 | MemFS create/unlink, progress popup, embind callback 이름 유지 |
| export/integrate 계약 | 완료 | VSCode postMessage 우선, browser fallback, `/api/integrate-xsf` 유지 |
| web export 저장 위치 동작 | 확인 | 리팩토링 이전 버전 대조 결과, Chrome 시크릿 모드는 저장 위치 선택 popup이 뜨고 기본 Chrome은 Downloads 폴더로 자동 저장된다. Phase 5 회귀가 아니라 browser profile download 설정 차이로 판정한다. |
| 실제 import UI 및 VSCode export UI | 수행 | 사용자 수동 확인 완료, 특이사항 없음 |

## 8. 수동 확인 완료 및 참고 사항

- Docker image `crystalviewer-nextjs:0.0.4`를 빌드하고 `/workbench` HTTP 200 응답을 확인했다.
- VSCode extension `media/`에 vscode WASM 산출물을 복사하고 VSIX package를 생성한 뒤 VS Code에 설치했다.
- web export 저장 위치 동작은 리팩토링 이전 버전과 Phase 5 버전을 대조해 확인했다. Chrome 시크릿 모드에서는 파일 저장 위치 선택 popup이 표시되고, 기본 Chrome profile에서는 기본 Downloads 폴더로 자동 저장된다. 원인은 `host_export_bridge.cpp`의 browser Blob download fallback이 Chrome profile의 download 설정을 따르기 때문이며, Phase 5 코드 변경으로 인한 회귀가 아니다.
- 2026-08-21 사용자 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 확인을 완료했다. 체크리스트와 smoke matrix 기준 특이사항 및 신규 이슈는 없다.
- Phase 3 참고사항인 `VTK-Workbench.js` preload warning과 Brillouin Zone Plot 반복 `[info]` 로그는 Phase 5에서 수정하지 않았다.

## 9. Phase 5 이후 전체 기능 수동 확인 체크리스트

상세 체크리스트 파일: `docs/refactoring/phase5/smoke_tests/manual_checklist_phase5.md`

| 항목 | 결과 | 비고 |
| --- | --- | --- |
| 8.1 공통 조건 | 수행 | web/vscode build, Docker HTTP smoke, VSIX package/install 완료 |
| 8.2 공통 UI 및 Viewer | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.3 File 메뉴 | 수행 | 계약 scan 및 실제 import/export UI 확인 완료, 특이사항 없음 |
| 8.4 Build 메뉴 | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.5 Edit 메뉴 | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.6 Measurement 메뉴 | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.7 Data 메뉴 | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.8 Utilities 메뉴 | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.9 Settings 메뉴 | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.10 Windows 메뉴와 Layout | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.11 VSCode Extension | 수행 | package/install, 문자열 확인, 실제 WebView 클릭 확인 완료 |
| 8.12 결과 기록 | 완료 | 자동/CLI 및 실제 UI 기준 신규 회귀 없음 |

## 10. Phase 6 진입 조건 확인

아래 항목은 Phase 6 시작 전 확인해야 한다.

1. Phase 5 before/after inventory가 작성되었다.
2. FileLoader의 직접 UI popup, browser dialog JavaScript, format detector, export formatter 책임이 분리되었다.
3. `main.cpp`, `bind_function.cpp`, `platform/vscode_webview_bridge.*`의 runtime wiring과 public API 이름은 변경되지 않았다.
4. web/vscode WASM build가 완료되었다.
5. Docker `/workbench` HTTP smoke가 완료되었다.
6. VSCode extension package/install이 완료되었다.
7. Phase 1 기준 실제 UI 수동 확인이 사용자 확인으로 완료되었고 결과 문서에 반영되었다.

## 11. 최종 판정

Phase 5는 코드, inventory, 정적 scan, web/vscode WASM build, Docker `/workbench` HTTP smoke, VSCode Extension package/install, 사용자 실제 browser/VS Code WebView UI 수동 확인 기준으로 완료되었다. 기존 실행 경로와 host/export/embind 계약은 보존되었고, About popup 정보는 Phase 5 completed를 포함한다. 기능 추가는 수행하지 않았으며 File 기능 책임 분리와 계약 보존 주석 보강만 적용했다.

자동/CLI/Docker/VSIX 검증 및 사용자 실제 UI 확인 기준 신규 회귀는 발견되지 않았다. web export 저장 위치 동작은 Chrome profile download 설정 차이이며, 리팩토링 이전 버전과 동일하게 확인되었다.
