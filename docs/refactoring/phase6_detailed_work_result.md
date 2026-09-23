# Phase 6 세부 작업 결과 평가서

작성일: 2026-08-21

## 1. 요약 평가

Phase 6의 핵심 목표인 Build/Edit 기능 책임 분리는 수행되었다. Phase 5 결과 평가서를 기준선으로 삼아 P6-0/P6-1 inventory를 먼저 작성했고, 기존 사용자 변경을 되돌리지 않는 원칙을 유지했다.

평가 결론은 "Phase 6 완료"이다. `BUILD_TARGET=web` 및 `BUILD_TARGET=vscode` WASM build, Docker `/workbench` HTTP 200 smoke, VSIX package 생성, VS Code extension 설치를 완료했고, 2026-08-24 사용자 실제 브라우저와 VS Code WebView UI 클릭 기반 전체 수동 확인도 완료되었다. 수동 확인 결과 특이사항 및 신규 이슈는 없다.

About Phase 정보는 `Phase 6`, `Build/Edit Feature Separation`, `completed`, `2026-08-21`로 갱신했다.

## 2. 주요 산출물 평가

| 구분 | 산출물 | 평가 |
| --- | --- | --- |
| Phase 6 문서 디렉터리 | `docs/refactoring/phase6/` | 완료 |
| Phase 6 README | `docs/refactoring/phase6/README.md` | 완료 |
| before inventory | `docs/refactoring/phase6/inventories/*_before_phase6.md` | 완료 |
| after inventory | `docs/refactoring/phase6/inventories/*_after_phase6.md` | 완료 |
| 정적 scan 로그 | `docs/refactoring/phase6/logs/*_scan_*_phase6.log` | 완료 |
| build 로그 | `build_web_phase6.log`, `build_vscode_phase6.log` | 완료 |
| Docker smoke 로그 | `docker_workbench_phase6.log` | 완료 |
| VSCode extension 로그 | `vscode_extension_package_phase6.log` | 완료 |
| About/export/embind 문자열 로그 | `about_strings_*_phase6.log`, `export_host_bridge_strings_phase6.log`, `embind_public_api_phase6.log` | 완료 |
| Build/Edit smoke matrix | `docs/refactoring/phase6/smoke_tests/build_edit_smoke_matrix_phase6.md` | 완료. 자동/CLI 및 실제 UI 클릭 확인 완료, 특이사항 없음 |
| 수동 확인 체크리스트 | `docs/refactoring/phase6/smoke_tests/manual_checklist_phase6.md` | 완료. 사용자 실제 UI 클릭 확인 완료, 특이사항 없음 |

## 3. 작업 항목별 평가

| 항목 | 내용 | 결과 |
| --- | --- | --- |
| P6-0 | 기준선 준비 및 보호 규칙 확인 | 완료 |
| P6-1 | Phase 6 시작 기준선 inventory 작성 | 완료 |
| P6-2 | Build/Edit action과 section domain type 설계 | 완료 |
| P6-3 | BuildActions와 EditActions facade 도입 | 완료 |
| P6-4 | Build/Edit legacy gateway 도입 | 완료 |
| P6-5 | App menu Build/Edit wiring 재연결 | 완료 |
| P6-6 | Build UI 파일을 `src/ui/build`로 이동 | 완료 |
| P6-7 | Edit UI 파일을 `src/ui/edit`로 이동 | 완료 |
| P6-8 | Build window renderer facade 분리 | 완료 |
| P6-9 | Edit window renderer facade 분리 | 완료 |
| P6-10 | Build service 경계 분리 | 완료. UI scale dependency는 잔여부로 기록 |
| P6-11 | Edit service 경계 분리 | 부분 완료. atom/cell apply는 service화, bond 세부 조작은 잔여부로 기록 |
| P6-12 | AtomsTemplate Build/Edit facade 축소와 전환기 잔여부 정리 | 완료. compatibility wrapper/friend는 기록 후 보존 |
| P6-13 | CMake source list 갱신 및 주석 점검 | 완료 |
| P6-14 | after inventory 및 정적 scan | 완료 |
| P6-15 | web build 및 Docker smoke | 완료 |
| P6-16 | vscode build 및 extension smoke | 완료 |
| P6-17 | Build/Edit smoke matrix와 전체 수동 확인 | 완료. 2026-08-24 사용자 실제 UI 클릭 확인 완료, 특이사항 없음 |
| P6-18 | Phase 6 결과 평가서 작성 | 완료 |

## 4. 코드 변경 평가

수정 코드 파일:

- `CMakeLists.txt`
- `src/app.cpp`
- `src/app.h`
- `src/atoms/atoms_template.cpp`
- `src/atoms/atoms_template.h`
- `src/atoms/ui/atoms_template_main_window_ui.cpp`
- `src/atoms/ui/atoms_template_main_window_ui.h`
- `src/ui/dialogs/about_dialog.cpp`

이동된 UI 파일:

- `src/atoms/ui/periodic_table_ui.*` -> `src/ui/build/periodic_table_ui.*`
- `src/atoms/ui/bravais_lattice_ui.*` -> `src/ui/build/bravais_lattice_ui.*`
- `src/atoms/ui/atom_editor_ui.*` -> `src/ui/edit/atom_editor_ui.*`
- `src/atoms/ui/bond_ui.*` -> `src/ui/edit/bond_ui.*`
- `src/atoms/ui/cell_info_ui.*` -> `src/ui/edit/cell_info_ui.*`

추가 코드 파일:

- `src/build/domain/*`
- `src/build/application/*`
- `src/build/infrastructure/*`
- `src/edit/domain/*`
- `src/edit/application/*`
- `src/edit/infrastructure/*`
- `src/ui/build/build_windows.*`
- `src/ui/edit/edit_windows.*`

변경 요약:

- App의 Build/Edit menu callback이 `BuildActions`, `EditActions` facade를 통해 feature 경계를 호출하도록 변경했다.
- Build/Edit section request와 window render는 `BuildWindowController`, `EditWindowController`, legacy gateway를 통해 `AtomsTemplate` compatibility API에 위임한다.
- Periodic Table atom 생성과 Bravais lattice 적용은 `BuildService`와 `LegacyAtomsTemplateBuildGateway` 뒤로 이동했다.
- Created Atoms atom apply와 Cell apply는 `AtomEditService`, `CellEditService`, `LegacyAtomsTemplateEditGateway` 뒤로 이동했다.
- `AtomsTemplate`의 Build/Edit UI `unique_ptr` ownership을 제거하고 `ui/build`, `ui/edit` wrapper가 lazy static UI instance를 보유하도록 변경했다.
- `AtomsTemplate`의 legacy collapsed Build/Edit render path는 `BuildWindows`/`EditWindows` content renderer로 연결했다.
- About popup Phase 정보를 Phase 6 completed로 갱신했다.

전환기 잔여부 및 후속 Phase 제거 예정 항목:

라인번호는 2026-08-21 현재 작업 트리 기준이다.

| 위치 | 현재 남은 이유 | 후속 Phase 정리 방향 |
| --- | --- | --- |
| `src/atoms/atoms_template.h:591-635`, `src/atoms/atoms_template.cpp:1769-1794`, `:2114-2219`의 Build/Edit section/render compatibility wrapper | App 직접 호출은 제거했지만 legacy gateway와 기존 collapsed `Render(bool*, bool*)` 경로가 이 wrapper를 target으로 사용한다. | scene/window state gateway가 완성되면 `AtomsTemplate` public Build/Edit wrapper를 package-private adapter 또는 feature-owned renderer로 축소한다. |
| `src/atoms/atoms_template.h:1678-1684`의 Build/Edit gateway/UI friend | legacy apply/render helper와 private scene state 접근을 유지해야 web/vscode 동작을 바꾸지 않고 UI 파일을 이동할 수 있다. | Build/Edit domain gateway가 private helper를 대체하면 friend 범위를 제거한다. |
| `src/atoms/atoms_template.cpp:3009`, `:3437`, `:3588`, `:3609`의 Bravais/atom/atom apply/cell apply 실제 구현 | Phase 6는 호출 책임 분리가 목표이며 renderer/domain state mutation body는 legacy owner에 남겼다. | Build/Edit scene gateway와 atom/cell command handler로 실제 mutation body를 이동한다. |
| `src/ui/edit/bond_ui.cpp:54-233`의 direct `m_parent->` bond/batch API 호출 | bond 생성/삭제/style/tolerance 조작은 서로 연결된 batch/renderer side effect가 많아 Phase 6에서는 UI 이동과 marker service만 적용했다. | `BondEditService`에 command를 추가하고 `EditAtomsGateway`에 bond manipulation port를 확장한다. |
| `src/ui/edit/atom_editor_ui.cpp:585-660`의 bulk delete/duplicate direct parent 호출과 `createAtomSphere()` 호출 | 선택 상태, surrounding atoms, bond rebuild, renderer sync를 한 번에 다루는 bulk action이라 Phase 6에서는 apply path만 먼저 service화했다. | bulk atom edit command와 scene transaction gateway로 이동한다. |
| `src/ui/edit/atom_editor_ui.cpp:63-72`, `:217`, `:747-787`의 selection/surrounding visual sync direct parent 호출 | UI table selection과 legacy renderer visual state가 아직 한 객체에 묶여 있다. | selection state와 renderer sync port를 `edit/application`으로 분리한다. |
| `src/ui/build/bravais_lattice_ui.cpp:37-38`, `:257`의 `App::UiScale()`/`TextBaseWidth()` dependency | 기존 UI sizing 의미를 바꾸지 않기 위해 표시 helper dependency를 유지했다. | UI scale provider 또는 common UI metrics helper로 이동한다. |
| Phase 5 File 전환기 잔여부 | Phase 6에서는 `src/file_loader.*`, `src/file/application/*`, `src/file/infrastructure/*`, `src/ui/file/*` 코드를 직접 수정하지 않았다. | Phase 5 결과서의 File 잔여부 목록을 유지한다. Phase 6에서 악화된 항목은 없다. |

위 항목은 Phase 6 완료 판정을 막는 결함이 아니라, 계약 보존을 위해 남긴 전환기 연결부이다.

## 5. 보호 계약 평가

| 계약 | 결과 | 근거 |
| --- | --- | --- |
| `main.cpp` bootstrap 순서 | 보존 | `src/main.cpp` 미수정 |
| web `createViewer(moduleConfig)` bootstrap | 보존 | `CMakeLists.txt:328-338`, generated JS string 확인 |
| vscode `callMain` runtime method | 보존 | `CMakeLists.txt:341-346`, generated JS string 확인 |
| vscode `_onBrowserResize` export | 보존 | `CMakeLists.txt:345`, generated JS string 확인 |
| embind public API 이름 | 보존 | `src/bind_function.cpp:9-26`, `embind_public_api_phase6.log` |
| web/vscode File menu 표시/숨김 | 보존 | File/menu code 미수정, contract scan 확인 |
| progress popup | 보존 | `App::ShowProgressPopup`, `setProgressPopupText` embind 이름 유지 |
| MemFS file 전달 | 보존 | `file_contract_regression_scan_after_phase6.log` 확인 |
| VSCode export 우선 경로 | 보존 | `host_export_bridge.cpp:81-87`의 `window.vscodeApi.postMessage({ type: 'exportFile' })` 유지 |
| browser download fallback | 보존 | `host_export_bridge.cpp:19`, `:200`의 `download_text_file()` 유지 |
| `/api/integrate-xsf` | 보존 | `host_export_bridge.cpp:123`, `:175-176`, `:213` 유지 |

## 6. 검증 결과

`BUILD_TARGET=web` 최종 확인:

- 로그: `docs/refactoring/phase6/logs/build_web_phase6.log`
- `WASM build completed`
- 산출물: `build-wasm-output\web\VTK-Workbench.js`, `.wasm`, `.data`
- web WASM About 문자열 확인: `Phase 6`, `completed`, `Build/Edit Feature Separation`, `Build target`

Docker `/workbench` 최종 확인:

- 로그: `docs/refactoring/phase6/logs/docker_workbench_phase6.log`
- image: `crystalviewer-nextjs:0.0.4`
- 확인 URL: `http://localhost:3006/workbench`
- 결과: HTTP 200, response length 5787
- container는 확인 후 중지했다.

`BUILD_TARGET=vscode` 최종 확인:

- 로그: `docs/refactoring/phase6/logs/build_vscode_phase6.log`
- `WASM build completed`
- 산출물: `build-wasm-output\vscode\VTK-Workbench.js`, `.wasm`, `.data`
- vscode WASM About 문자열 확인: `Phase 6`, `completed`, `Build/Edit Feature Separation`, `Build target`

VSCode Extension 최종 확인:

- 로그: `docs/refactoring/phase6/logs/vscode_extension_package_phase6.log`
- extension root: `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main`
- vscode build 산출물을 extension `media/`에 복사 완료
- `vsce.cmd package` 성공
- VSIX: `crystal-viewer-0.0.4.vsix`, 123.68 MB
- `code.cmd --install-extension crystal-viewer-0.0.4.vsix --force` 성공
- 설치 확인: `kisti-edison.crystal-viewer@0.0.4`
- 참고: 설치 목록에 기존 `undefined_publisher.crystal-viewer@0.0.1`도 함께 표시되었다. Phase 6 작업에서는 제거하지 않았다.
- VS Code CLI 실행 중 Node `DEP0169 url.parse()` deprecation warning이 출력되었으나 install command exit code는 0이었다.

정적 검증:

- `git diff --check`: exit code 0. Windows line ending 변환 경고만 출력되었다.
- `build_edit_boundary_scan_after_phase6.log`: `src/build`, `src/edit`, `src/ui/build`, `src/ui/edit` 경계와 CMake source list 반영 확인.
- `dependency_boundary_scan_after_phase6.log`: build/edit application/domain에 browser/VSCode export 계약 문자열이 유입되지 않았음을 확인.
- `file_contract_regression_scan_after_phase6.log`: File/progress/MemFS/export 계약 문자열 유지 확인.
- `export_host_bridge_strings_phase6.log`: `createViewer`, `callMain`, `_onBrowserResize`, `exportFile`, `window.vscodeApi`, `/api/integrate-xsf` 확인.

## 7. Build/Edit smoke matrix 결과

상세 matrix 파일: `docs/refactoring/phase6/smoke_tests/build_edit_smoke_matrix_phase6.md`

| 항목 | 결과 | 비고 |
| --- | --- | --- |
| Build menu action wiring | 완료 | `BuildActions` facade로 재연결, build 통과 |
| Build window render | 완료 | `BuildWindowController`와 legacy gateway 경로 compile 확인 |
| Periodic Table atom 생성 path | 완료 | `BuildService::CreateAtom()` compile path 확인 및 사용자 실제 UI 확인 완료, 특이사항 없음 |
| Bravais lattice 적용 path | 완료 | `BuildService::ApplyBravaisLattice()` compile path 확인 및 사용자 실제 UI 확인 완료, 특이사항 없음 |
| Edit menu action wiring | 완료 | `EditActions` facade로 재연결, build 통과 |
| Edit window render | 완료 | `EditWindowController`와 legacy gateway 경로 compile 확인 |
| Atom edit apply path | 완료 | `AtomEditService::Apply()` compile path 확인 및 사용자 실제 UI 확인 완료, 특이사항 없음 |
| Bond edit path | 완료 | 사용자 실제 UI 확인 완료, 특이사항 없음. 상세 service 분리는 전환기 잔여부 |
| Cell edit apply path | 완료 | `CellEditService::Apply()` compile path 확인 및 사용자 실제 UI 확인 완료, 특이사항 없음 |
| host/export/File regression smoke | 완료 | contract scan과 generated artifact 문자열 확인 |

## 8. 수동 확인 완료 및 참고 사항

- Docker image `crystalviewer-nextjs:0.0.4`를 빌드하고 `/workbench` HTTP 200 응답을 확인했다.
- VSCode extension `media/`에 vscode WASM 산출물을 복사하고 VSIX package를 생성한 뒤 VS Code에 설치했다.
- 2026-08-24 사용자 실제 브라우저와 VS Code WebView UI 클릭 기반 Phase 1 기준 전체 수동 확인을 완료했다.
- 수동 확인 결과 특이사항 및 신규 회귀는 없다.
- Phase 3 참고사항인 `VTK-Workbench.js` preload warning과 Brillouin Zone Plot 반복 `[info]` 로그는 Phase 6에서 수정하지 않았다.

## 9. Phase 6 이후 전체 기능 수동 확인 체크리스트

상세 체크리스트 파일: `docs/refactoring/phase6/smoke_tests/manual_checklist_phase6.md`

| 항목 | 결과 | 비고 |
| --- | --- | --- |
| 8.1 공통 조건 | 수행 | web/vscode build, Docker HTTP smoke, VSIX package/install 및 사용자 실제 UI 확인 완료 |
| 8.2 공통 UI 및 Viewer | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.3 File 메뉴 | 수행 | 계약 scan 및 사용자 실제 import/export UI 확인 완료, 특이사항 없음 |
| 8.4 Build 메뉴 | 수행 | 사용자 실제 Add atoms/Bravais UI 확인 완료, 특이사항 없음 |
| 8.5 Edit 메뉴 | 수행 | 사용자 실제 Atoms/Bonds/Cell UI 확인 완료, 특이사항 없음 |
| 8.6 Measurement 메뉴 | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.7 Data 메뉴 | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.8 Utilities 메뉴 | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.9 Settings 메뉴 | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.10 Windows 메뉴와 Layout | 수행 | 사용자 실제 UI 확인 완료, 특이사항 없음 |
| 8.11 VSCode Extension | 수행 | package/install, 문자열 확인, 실제 WebView 클릭 확인 완료 |
| 8.12 결과 기록 | 완료 | 자동/CLI 및 실제 UI 기준 신규 회귀 없음 |

## 10. Phase 7 진입 조건 확인

1. Phase 6 before/after inventory가 작성되었다.
2. Build/Edit menu callback과 window render path가 feature action/controller/gateway로 분리되었다.
3. Build/Edit UI 파일이 `src/ui/build`, `src/ui/edit`로 이동했다.
4. `AtomsTemplate`의 Build/Edit UI direct ownership이 제거되었다.
5. `main.cpp`, `bind_function.cpp`, CMake web/vscode export option, File host/export 계약은 변경되지 않았다.
6. web/vscode WASM build가 완료되었다.
7. Docker `/workbench` HTTP smoke가 완료되었다.
8. VSCode extension package/install이 완료되었다.
9. Build/Edit smoke matrix와 Phase 1 기준 체크리스트가 작성되었다.
10. 2026-08-24 실제 브라우저와 VS Code WebView 클릭 기반 확인이 완료되었고 특이사항은 없다.

## 11. 최종 판정

Phase 6는 코드, inventory, 정적 scan, web/vscode WASM build, Docker `/workbench` HTTP smoke, VSCode Extension package/install, 사용자 실제 browser/VS Code WebView UI 수동 확인 기준으로 완료되었다. 기존 bootstrap/export/embind/File 계약은 보존되었고, About popup 정보는 Phase 6 completed를 포함한다. 기능 추가는 수행하지 않았으며 Build/Edit 책임 분리와 계약 보존 주석 보강만 적용했다.

자동/CLI/Docker/VSIX 검증 및 사용자 실제 UI 확인 기준 신규 회귀는 발견되지 않았다. Phase 6 수동테스트 결과 특이사항은 없다.
