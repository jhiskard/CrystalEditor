# CrystalViewer Phase 0~12 리팩터링 최종 평가서

작성일: 2026-09-21  
작성 범위: 1장~3장 우선 작성  
평가 대상: `src/` active source 기준 Phase 12 완료 상태

이 문서는 `src/` 위치의 CrystalViewer C++/WASM 소스코드를 대상으로, 기능 기반 구조 및 SOLID 통합 리팩터링이 Phase 12까지 진행된 결과를 평가한다. 본 문서의 1~3장은 먼저 최초 통합 계획의 기본 원칙 이행 여부와 최종 `src/` 구조 상태를 평가한다. Phase별 진행 과정과 상세 평가는 후속 장에서 이어서 작성한다.

## 1. 평가 개요

### 1.1 평가 목적

본 평가의 목적은 Phase 12까지 진행된 리팩터링 결과가 최초 통합 계획에서 의도한 구조적 목표를 실제 `src/` 코드에 반영했는지 판단하는 것이다. 특히 다음 질문에 답하는 것을 1차 목표로 삼는다.

- 기능별 디렉터리 구조와 UI/application/domain/infrastructure 경계가 실제 코드 배치에 반영되었는가.
- SOLID 원칙, 특히 SRP, ISP, DIP 관점에서 기존 root legacy source와 singleton/concrete 의존이 충분히 축소되었는가.
- `BUILD_TARGET=web`, `BUILD_TARGET=vscode`, embind API, File import/export, XSF integrate bridge 등 외부 Host 계약이 리팩터링 과정에서 보존되었는가.
- Phase 11 이후 남아 있던 목표 구조 밖 active source가 Phase 12에서 `No-Handoff` 원칙에 따라 닫혔는가.

이 장에서는 최종 판정을 서술하되, 세부 Phase별 공과는 후속 장에서 별도로 다룬다. 따라서 1~3장은 "최종 구조가 계획 원칙을 만족하는가"에 초점을 둔다.

### 1.2 평가 대상 범위

평가의 주 대상은 현재 작업공간의 `src/` active source다. 여기서 active source는 CMake source list와 실제 build/runtime 경로에 연결되는 C/C++ header/source 및 그에 직접 연결되는 기능 디렉터리를 의미한다.

포함 범위:

- `src/main.cpp`, `src/bind_function.cpp`
- `src/platform`, `src/ui`, `src/file`, `src/build`, `src/edit`, `src/measurement`, `src/data`, `src/utilities`, `src/settings`, `src/windows`, `src/viewer`, `src/mesh`, `src/atoms`, `src/common`, `src/config`, `src/enum`, `src/macro`
- Host 계약 확인에 필요한 범위의 `CMakeLists.txt`, `app/workbench/page.tsx`, `app/api/integrate-xsf/route.ts`
- Phase별 계획서, 결과서, inventory, scan/build/smoke 로그

제외 범위:

- `src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen` reference snapshot
- `dependencies`, `resources`, `examples`, `docs` 자체의 일반 문서/자원 파일
- Phase 12 결과서가 active source로 분류하지 않은 root 비 C/C++ 파일. 현재 `src/batchOnly.md`, `src/imgui.ini`가 남아 있으나, 본 1~3장 평가는 Phase 12의 "root active C/C++ source" 기준을 따른다. 다만 엄격한 source-tree 정돈 기준에서는 두 파일의 소유 위치를 별도로 확인할 여지가 있다.

### 1.3 기준 문서

본 평가는 다음 문서를 기준으로 한다.

| 구분 | 문서 |
| --- | --- |
| 최초 통합 계획 | `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md` |
| Phase 0~10 계획/결과 | `docs/refactoring/phaseN_detailed_work_plan.md`, `docs/refactoring/phaseN_detailed_work_result.md` |
| Phase 10-1 결과 | `docs/refactoring/phase10_1_detailed_work_plan.md`, `docs/refactoring/phase10_1_detailed_work_result.md` |
| Phase 11 재정의 계획 | `docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md` |
| Phase 11 결과 | `docs/refactoring/phase11_detailed_work_result.md` |
| Phase 12 No-Handoff 계획 | `docs/refactoring/phase12/phase12_no_handoff_final_structure_teardown_plan.md` |
| Phase 12 코드 수정 계획 | `docs/refactoring/phase12_code_modification_detailed_work_plan.md` |
| Phase 12 blocker 제거 계획 | `docs/refactoring/phase12/phase12_blocker_removal_code_modification_plan.md` |
| Phase 12 결과 | `docs/refactoring/phase12/results/phase12_code_modification_result.md` |
| Phase 12 최종 inventory | `docs/refactoring/phase12/inventories/final_source_tree_after_phase12.md`, `docs/refactoring/phase12/inventories/final_contract_scan_after_phase12.md` |

추가로, 필요 시 `docs/refactoring/transitional_residuals_tracking.md`, 중간 진행 보고서, 각 Phase별 `inventories`, `logs`, `smoke_tests` 산출물을 보조 근거로 삼는다.

### 1.4 평가 방법

평가는 세 층으로 수행한다.

첫째, 최초 통합 계획의 원칙과 완료 정의를 추출해 최종 상태와 대조한다. 기준 원칙은 기능 기반 구조, SOLID 적용, Build/Host 호환성, 코드 주석/이력, Phase 표시, Phase 평가문서 수동 검증 원칙이다.

둘째, Phase 11/12의 재정의된 최종 구조 기준과 실제 `src/` tree를 대조한다. Phase 12가 최종 구조 밖 active source를 모두 해체하는 필수 단계로 도입되었으므로, 본 평가에서는 Phase 12의 완료 기준을 최종 구조 판정의 직접 기준으로 사용한다.

셋째, Phase 12 결과서와 최종 scan 로그의 PASS 판정을 현재 작업공간에서 정적 재확인한다. 본 1~3장 작성 시점에 직접 확인한 항목은 다음과 같다.

- root 활성 C/C++ source: `bind_function.cpp`, `main.cpp`만 존재.
- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui`: no match.
- application/domain 대상 `FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance` scan: no match.
- application/domain 대상 VTK/Emscripten scan: no match.
- application/domain 대상 ImGui/DockBuilder scan: no match.

web/vscode WASM build는 본 평가서 작성 중 새로 실행하지 않았다. 대신 Phase 12 P12-R의 `build_web_completed.log`, `build_vscode_completed.log`, artifact contract scan, 수동 smoke PASS 기록을 근거로 삼는다.

## 2. 최초 통합 계획의 기본 원칙 이행 평가

### 2.1 기능 기반 구조 원칙 이행 여부

판정: 충족.

최초 계획은 사용자가 접근하는 메뉴 항목을 기능 경계의 1차 기준으로 삼고, 관련 로직을 기능별 디렉터리에 모으는 것을 목표로 했다. 최종 `src/` 구조는 이 방향을 실질적으로 달성했다.

현재 active source는 다음 기능 경계로 배치되어 있다.

- File: `src/file/application`, `src/file/domain`, `src/file/infrastructure`, `src/ui/file`
- Build: `src/build/application`, `src/build/domain`, `src/ui/build`
- Edit: `src/edit/application`, `src/edit/domain`, `src/ui/edit`
- Measurement: `src/measurement/application`, `src/measurement/domain`, `src/measurement/infrastructure`, `src/ui/measurement`
- Data: `src/data/application`, `src/data/domain`, `src/data/infrastructure`, `src/ui/data`
- Utilities/BZ: `src/utilities/application`, `src/utilities/brillouin_zone`, `src/ui/utilities`
- Viewer/Mesh/Windows: `src/viewer/*`, `src/mesh/*`, `src/windows/*`, `src/ui/viewer`, `src/ui/windows`
- Atoms core: `src/atoms/domain`, `src/atoms/infrastructure`

특히 Phase 12 이전까지 남아 있던 `src/app.*`, `src/file_loader.*`, `src/vtk_viewer.*`, `src/model_tree.*`, `src/mesh*.*`, `src/font_manager.*`, `src/atoms/atoms_template.*`, `src/atoms/ui` 계열은 최종 target directory로 이동, 분해, 삭제되었다. Phase 12 최종 inventory는 root active C/C++ source가 `src/main.cpp`, `src/bind_function.cpp` 두 host-contract 예외로 제한되었음을 기록한다.

다만 기능 기반 구조가 "모든 허용 디렉터리가 물리적으로 존재해야 한다"는 의미는 아니다. 예를 들어 최초/Phase 12 목표 구조에는 `src/ui/settings`나 `src/settings/domain`, `src/settings/infrastructure` 같은 위치가 열려 있으나, 현재 active source가 없는 빈 디렉터리는 유지되지 않는다. 이는 구조 원칙 위반이 아니라 활성 책임이 없는 디렉터리를 만들지 않은 결과로 보는 것이 타당하다.

### 2.2 SOLID 적용 원칙 이행 여부

판정: 충족.

SRP 관점에서, 리팩터링 전 root legacy 파일이 보유하던 UI 렌더링, host bridge, parser routing, VTK actor/session, domain state mutation, window/layout orchestration 책임은 기능별 계층으로 분리되었다. 대표적으로 FileLoader root 책임은 `src/file/infrastructure/file_loader_runtime_adapter.*` 및 file application 경계로 이동했고, VtkViewer root 책임은 `src/viewer/infrastructure/vtk_viewer_runtime_adapter.*`와 viewer application/UI 경계로 이동했다. Charge Density/Data UI도 P12-P에서 application controller와 infrastructure implementation 뒤로 정리되었다.

OCP 관점에서는 메뉴별 action facade와 service/controller 경계가 도입되어 기능 호출 위치가 예측 가능해졌다. File import/export, Build/Edit, Measurement overlay, Data renderer, Utilities/BZ, Viewer/Toolbar 조작은 각 기능 application facade 또는 controller를 통해 연결된다. 이는 새 기능을 추가할 때 UI에서 concrete runtime을 직접 만지는 방식보다 확장 지점이 명확하다.

ISP와 DIP 관점에서 개선 폭이 가장 크다. 최초 계획은 `App::Instance()`, `FileLoader::Instance()`, `AtomsTemplate::Instance()`, `VtkViewer::Instance()`처럼 넓은 권한을 주는 singleton 직접 의존을 줄이는 것을 목표로 했다. Phase 12 최종 scan 및 본 평가 작성 중 재확인한 scan에서 application/domain 계층의 legacy singleton 직접 호출은 no match다. 또한 application/domain 계층의 VTK, Emscripten, ImGui/DockBuilder 직접 의존도 no match다.

LSP 관점은 별도 polymorphic hierarchy 전체를 상세 검증해야 하는 항목이므로, 1~3장에서는 "명시 위반 근거 없음"으로 제한해 평가한다. 다만 작은 interface/facade로 권한을 좁히고 infrastructure adapter 뒤에 concrete 구현을 둔 방향은 LSP 위반 가능성을 낮추는 쪽으로 작용한다.

최종적으로 SOLID 원칙은 "완전한 순수 Clean Architecture"가 아니라, 기존 WASM/VTK/ImGui 기반 application의 host 계약을 유지하면서 책임 경계를 강제하는 실용적 수준에서 충족되었다고 판단한다.

### 2.3 Build/Host 호환성 원칙 이행 여부

판정: 충족.

최초 계획은 `BUILD_TARGET=web`과 `BUILD_TARGET=vscode`의 차이를 보존하고, compile-time build profile과 runtime host capability를 구분하며, embind public API 이름을 변경하지 않는 것을 원칙으로 했다. Phase 12 최종 contract scan은 다음 항목을 PASS로 기록한다.

- web WASM build: PASS.
- vscode WASM build: PASS.
- web artifact: `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`, `Open Structure File` 확인.
- vscode artifact: `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8` 확인.
- import/export artifact: `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground`, `showProgressPopup`, `setProgressPopupText`, `exportFile`, `Blob` 확인.
- integrate bridge: `/api/integrate-xsf`, `postMessage`, `parent`, `opener` 확인.

Phase 12 결과서의 P12-R 수동 게이트도 web build의 `createViewer(config)`, `window.VtkModule`, Large font preset, `Open Structure File` 표시와 vscode build의 `callMain`, `_onBrowserResize`, Small font preset, `Open Structure File` 숨김을 확인했다. 따라서 구조 이동이 host bootstrap과 외부 JS/WebView 계약을 깨지 않았다고 평가한다.

### 2.4 코드 주석 및 리팩터링 이력 표기 원칙 이행 여부

판정: 대체로 충족. 단, 코드 주석 품질은 후속 상세 평가에서 표본 검토가 필요하다.

문서화와 이력 표기 측면은 강하게 충족되었다. 각 Phase는 계획서, 결과서, inventory, scan log, smoke matrix 또는 수동 게이트 기록을 남겼고, Phase 11/12에서는 작업 패키지별로 source 변경, CMake 변경, 계약 보존, 검증 로그, 수동 게이트, 계획 보정 판단을 기록했다. 특히 Phase 12 결과서는 P12-A부터 P12-R까지 각 패키지의 완료 조건과 잔여/해소 상태를 추적해, 리팩터링 이력 문서로 충분한 추적성을 제공한다.

다만 최초 계획의 코드 주석 원칙은 신규/수정 C++ 파일의 Doxygen 주석 품질까지 포함한다. 본 1~3장 작성 과정에서는 모든 신규/수정 C++ 파일의 `@file`, public API 주석, 조건부 compile block 설명을 전수 감사하지 않았다. 따라서 이 항목은 "문서 이력은 충족, 코드 주석 세부 품질은 후속 표본 감사 필요"로 판정한다.

### 2.5 리팩터링 Phase 표시 원칙 이행 여부

판정: 충족.

최초 계획은 Docker `/workbench` 또는 application UI에서 현재 산출물이 어느 Phase까지 반영되었는지 확인 가능해야 한다고 정했다. Phase 12 최종 contract scan은 About dialog가 수동 smoke 통과 후 `completed` 상태와 `Phase 12 completed` 진행 문자열을 표시한다고 기록한다. Phase 12 결과서도 P12-B에서 `in progress`로 갱신하고, P12-Q/P12-R을 거쳐 최종 completed 상태로 갱신한 과정을 기록한다.

따라서 Phase 표시 원칙은 최종 상태 기준으로 충족되었다. Phase별 중간 상태 표시도 결과서에 단계별 갱신 기록이 남아 있어 추적 가능하다.

### 2.6 Phase 평가문서 수동 검증 원칙 이행 여부

판정: 대체로 충족.

최초 계획은 각 Phase 평가문서가 전체 기능 수동 확인 체크리스트를 포함하고, 직접 수정한 기능뿐 아니라 전체 메뉴/host/UI 회귀를 점검하도록 요구했다. Phase 0~6 결과서는 비교적 일관된 "전체 기능 수동 확인 체크리스트" 구조를 유지한다. Phase 7 이후 결과서는 문서 형식이 더 간결해졌지만, 각 기능 smoke matrix, 계약 scan, web/vscode build, artifact scan, 수동 게이트를 통해 회귀 확인 흐름은 유지했다.

Phase 11과 Phase 12에서는 특히 다음 점이 긍정적이다.

- Phase 11 각 stage 후 web/vscode build와 host/artifact contract scan을 수행했다.
- 사용자 수동 검증에서 특이사항 없음이 단계별로 기록되었다.
- Phase 12 P12-R에서 자동 scan/build/artifact 계약 검증 후 수동 smoke를 수행했고, 특이사항 없음으로 completed 상태를 확정했다.

단, 최초 계획의 문구처럼 모든 Phase 결과서가 동일한 11.6절 체크리스트 항목명과 순서를 엄격히 반복했다고 보기는 어렵다. 따라서 문서 형식의 완전 일관성은 일부 약화되었지만, 실질 검증 체계는 유지되었다고 평가한다.

### 2.7 최초 완료 정의 대비 최종 판정

판정: 충족.

최초 계획의 완료 정의는 기능별 디렉터리와 `src/ui` 경계가 코드상 강제되고, 새 기능 추가 위치가 예측 가능하며, web/vscode Host 계약이 문서와 일치하는 상태를 목표로 했다. Phase 12 완료 상태는 이 기준을 충족한다.

근거는 다음과 같다.

- root active C/C++ source는 `main.cpp`, `bind_function.cpp` 두 host-contract 예외로 제한되었다.
- `src/atoms/atoms_template.*`, `src/atoms/ui`, `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure`, `src/utilities/domain`, `src/utilities/infrastructure`, `src/viewer/domain`, `src/ui/common`, `src/icon`, `src/atoms/application`은 최종 source tree에서 제거되었다.
- UI infrastructure residual scan은 no match다.
- application/domain singleton, VTK/Emscripten, ImGui scan은 no match다.
- web/vscode build 및 host/artifact contract scan은 Phase 12 최종 문서 기준 PASS다.
- `P12-BLOCKER-FINAL-BOUNDARY-001`은 자동 scan, build validation, 수동 smoke 기준 resolved로 닫혔다.

따라서 Phase 12 완료 기준에서는 최초 통합 계획의 구조적 목표가 완수되었다고 평가한다.

## 3. 최종 `src/` 구조 평가

### 3.1 목표 디렉터리 구조와 현재 구조 비교

Phase 11 재정의 계획과 Phase 12 No-Handoff 계획은 최종 active source 구조를 다음 축으로 정의했다.

- Host 예외: `src/main.cpp`, `src/bind_function.cpp`
- UI: `src/ui/app_shell`, `menu`, `dialogs`, `windows`, `widgets`, `file`, `build`, `edit`, `measurement`, `data`, `utilities`, `viewer`, `fonts`, `icons`
- 기능 계층: `file`, `build`, `edit`, `measurement`, `data`, `utilities`, `settings`, `windows`, `viewer`, `mesh`, `atoms`
- 공통/설정성 영역: `common`, `platform`, `config`, `enum`, `macro`

현재 작업공간의 `src/` directory 구조는 이 기준과 실질적으로 일치한다. 확인된 active directory는 다음과 같다.

```text
src/atoms/domain
src/atoms/infrastructure
src/build/application
src/build/domain
src/common
src/config
src/data/application
src/data/domain
src/data/infrastructure
src/edit/application
src/edit/domain
src/enum
src/file/application
src/file/domain
src/file/infrastructure
src/macro
src/measurement/application
src/measurement/domain
src/measurement/infrastructure
src/mesh/application
src/mesh/domain
src/mesh/infrastructure
src/platform
src/settings/application
src/ui/app_shell
src/ui/build
src/ui/data
src/ui/dialogs
src/ui/edit
src/ui/file
src/ui/fonts
src/ui/icons
src/ui/measurement
src/ui/menu
src/ui/utilities
src/ui/viewer
src/ui/widgets
src/ui/windows
src/utilities/application
src/utilities/brillouin_zone
src/viewer/application
src/viewer/infrastructure
src/windows/application
src/windows/domain
```

목표 구조에 있었으나 현재 존재하지 않는 일부 directory, 예컨대 `src/ui/settings`, `src/settings/domain`, `src/settings/infrastructure`는 active source가 없는 빈 디렉터리로 판단된다. 기능 책임이 없는 빈 디렉터리를 유지하지 않은 것은 C++ source 구조 평가상 결함으로 보지 않는다.

### 3.2 Root active source 잔여 평가

현재 `src` root의 활성 C/C++ 파일은 다음 두 개뿐이다.

```text
src/bind_function.cpp
src/main.cpp
```

이는 Phase 12의 host contract 예외 기준과 일치한다.

- `src/main.cpp`: Emscripten main loop, GLFW/ImGui/VTK bootstrap, VSCode resize bridge의 root host state를 소유한다.
- `src/bind_function.cpp`: embind public API 이름 등록 지점이다.

Phase 12 이전 root에 남아 있던 `app.*`, `file_loader.*`, `vtk_viewer.*`, `model_tree.*`, `mesh*.*`, `mesh_manager.*`, `font_manager.*`, `test_window.*`, `lcrs_tree.*`는 더 이상 root active source로 존재하지 않는다. 이는 "root legacy source를 기능별 target directory로 해체한다"는 최종 구조 목표를 충족한다.

관찰 사항으로, `src/batchOnly.md`, `src/imgui.ini`는 여전히 root에 존재한다. 두 파일은 Phase 12 최종 inventory의 "root active source" 기준에는 포함되지 않는다. 다만 향후 문서/런타임 산출물 정돈까지 평가 범위를 넓힌다면 별도 소유 위치를 정하는 것이 좋다.

### 3.3 기능별 계층 경계 평가

최종 구조의 핵심 성과는 UI, application/domain, infrastructure 경계가 scan으로 강제 가능한 수준까지 정리되었다는 점이다.

UI 경계:

- `src/ui` 아래에서 `infrastructure/legacy_` 또는 `/infrastructure/` 직접 include scan은 no match다.
- 이는 UI가 concrete infrastructure adapter를 직접 물고 들어가는 경로를 제거했다는 뜻이다.
- UI는 각 기능의 application facade, controller, DTO를 통해 동작을 요청하는 구조로 정리되었다.

Application/domain 경계:

- application/domain 대상 `FileLoader::Instance`, `AtomsTemplate::Instance`, `VtkViewer::Instance`, `App::Instance` scan은 no match다.
- application/domain 대상 VTK/Emscripten scan은 no match다.
- application/domain 대상 ImGui/DockBuilder scan은 no match다.

Infrastructure 경계:

- VTK, Emscripten, host bridge, legacy runtime adapter, concrete renderer/session 책임은 각 기능의 infrastructure 또는 host-facing root 예외 뒤로 이동했다.
- `FileLoader`, `VtkViewer` 같은 compatibility class name은 완전히 사라진 것이 아니라, public/host 계약 보존을 위해 target infrastructure runtime adapter 안에 제한적으로 남았다. 이는 Phase 12 계획에서 허용한 compatibility strategy에 부합한다.

따라서 최종 `src/`는 기능별 디렉터리와 계층 책임이 코드상 상당 부분 강제되는 상태다.

### 3.4 `main.cpp`, `bind_function.cpp` Host 계약 예외 평가

두 root 파일은 최종 구조의 예외이지만, 예외로 남은 이유가 명확하다.

`main.cpp`는 application bootstrap 파일이다. web/vscode build target split, Emscripten main loop, GLFW/ImGui/VTK bootstrap, VSCode resize bridge의 window state를 다룬다. 이를 무리하게 기능 디렉터리로 이동하면 host 초기화 순서와 export symbol 계약이 흔들릴 위험이 있다.

`bind_function.cpp`는 embind public API registration unit이다. Phase 12 P12-B에서 public embind name이 legacy class member function pointer에 직접 binding되지 않도록 file-local wrapper layer를 두었고, 최종적으로 public API 이름은 보존했다. 따라서 root에 남아 있지만 역할은 host-facing boundary로 축소되었다.

이 두 파일은 일반 legacy 잔여가 아니라 명시적 contract boundary로 평가한다.

### 3.5 CMake source list 및 include 경로 정리 상태 평가

Phase 12 최종 inventory는 CMake old root/non-target scan과 CMake source/header existence scan을 PASS로 기록한다. P12-R에서 `src/atoms/application` 잔류 header도 `src/common`으로 이동하고 CMake source list를 갱신했다.

최종 평가 기준에서 중요한 지점은 다음이다.

- CMake source list에 old root/non-target path가 남지 않는다.
- CMake에 등록된 source/header가 실제 `src` file에 대응한다.
- `src/atoms/ui`, `src/icon`, `src/ui/common`, `src/viewer/domain`, `src/utilities/domain`, `src/utilities/infrastructure`, `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure` 같은 제거 대상 경로가 재생성되지 않는다.

Phase 12 최종 문서는 위 항목을 모두 PASS로 기록한다. 현재 `src/` tree도 해당 제거 대상 경로를 포함하지 않는다.

### 3.6 Legacy facade, singleton, concrete dependency 잔여 평가

Phase 12 이전의 주요 구조 위험은 다음 세 가지였다.

- root legacy facade가 여전히 build/runtime에 연결되어 있었다.
- UI가 infrastructure concrete를 직접 include했다.
- application/domain이 singleton, VTK, Emscripten, ImGui에 직접 의존했다.

Phase 12 최종 상태에서는 이 위험이 구조적으로 해소되었다.

- `src/atoms/atoms_template.*`는 삭제되었다.
- `src/atoms/ui`는 삭제되었다.
- root legacy C/C++ source는 host 예외 두 파일 외 제거되었다.
- UI infrastructure residual scan은 no match다.
- application/domain singleton, VTK/Emscripten, ImGui scan은 no match다.

잔여 compatibility는 infrastructure/runtime adapter 내부로 제한된다. 이 잔여는 "기술 부채가 전혀 없다"는 의미는 아니지만, 목표 구조 밖에서 기능 계층을 침범하는 잔여는 아니다. 따라서 Phase 12의 blocker 기준에서는 closed로 평가한다.

### 3.7 3장 종합 판정

최종 `src/` 구조는 Phase 12의 최종 구조 기준을 충족한다.

가장 중요한 변화는 root legacy 파일의 축소가 아니라, 의존 방향을 scan으로 확인 가능한 상태까지 정리했다는 점이다. UI는 infrastructure concrete를 직접 include하지 않고, application/domain은 UI/VTK/Emscripten/legacy singleton 직접 의존을 갖지 않는다. Host 계약 예외는 `main.cpp`, `bind_function.cpp`로 한정되며, 두 파일의 예외 사유도 명확하다.

따라서 3장 기준 최종 판정은 다음과 같다.

| 평가 항목 | 판정 |
| --- | --- |
| 목표 directory 구조 정렬 | PASS |
| root active C/C++ source 제한 | PASS |
| 제거 대상 non-target path 정리 | PASS |
| UI -> infrastructure 직접 의존 제거 | PASS |
| application/domain -> singleton 직접 호출 제거 | PASS |
| application/domain -> VTK/Emscripten/ImGui 직접 의존 제거 | PASS |
| CMake source list/source existence 정리 | PASS |
| Host 계약 예외 관리 | PASS |

단기 후속 확인 항목은 root 비 C/C++ 파일 `batchOnly.md`, `imgui.ini`의 소유 위치 정리와 신규/수정 C++ 파일 주석 품질 표본 감사다. 이는 Phase 12 구조 완료 판정을 뒤집는 blocker는 아니지만, 최종 평가서 후반의 "성과와 한계" 장에서 다시 다루는 것이 적절하다.

## 4. 전체 리팩터링 진행 요약

### 4.1 Phase 0~3: 기준선, Host 계약, 아키텍처 골격, bootstrap 보호

Phase 0~3은 본격적인 기능 이동보다 "깨지면 안 되는 계약을 먼저 고정하는 단계"였다. 이 판단은 적절했다. CrystalViewer는 C++/WASM, Emscripten export, Next.js workbench, VSCode WebView extension, embind public API가 함께 얽혀 있으므로, 기능별 파일 이동보다 build/host 계약 inventory가 선행되어야 했다.

Phase 0에서는 현재 `src` 파일 목록, ImGui 사용 위치, singleton 직접 참조, Build/Host contract, embind API가 기준선으로 저장되었다. 동시에 `BuildProfile`, `HostCapabilities`, `MenuVisibilityPolicy` 같은 작은 helper가 도입되어 web/vscode 차이가 코드상 명명되기 시작했다. 이 단계는 구조 변경량은 작았지만 이후 Phase의 회귀 판정 기준을 만들었다는 점에서 중요하다.

Phase 1은 Platform/Host adapter를 선행 도입했다. VSCode resize bridge는 `src/platform/vscode_webview_bridge.*`로, export/import host bridge는 `src/file/infrastructure/*`로 이동했다. 이 단계에서 `main.cpp`, `FileLoader`, `App` 동작은 유지하면서 host-specific JavaScript/Emscripten 접근을 명시 adapter로 감쌌다.

Phase 2는 목표 디렉터리와 작은 application/domain interface를 추가했다. `IRenderInvalidator`, `IProgressReporter`, `IWindowController`, `ISettingsStore`, `ISceneActorGateway`, `IFileDialog`, `IStructureImportService`, `IStructureExportService` 등은 당장 runtime wiring을 완전히 대체하지는 않았지만, 이후 기능 분리의 방향을 만들었다.

Phase 3은 `main.cpp` bootstrap 보호와 Emscripten export 계약 고정 단계였다. 기능 이동을 하지 않고 `createViewer`, `callMain`, `_onBrowserResize`, embind public API 이름, CMake export option을 before/after inventory로 확인했다. 이 단계 덕분에 이후 Phase에서 source 이동과 CMake 수정이 많아져도 host bootstrap 회귀 여부를 계속 추적할 수 있었다.

종합하면 Phase 0~3은 기능 기반 리팩터링의 "안전장치" 역할을 수행했다. 구조 개선 자체는 제한적이었지만, Phase 4 이후 대규모 책임 이동이 가능하도록 기준선과 보호 계약을 충분히 마련했다.

### 4.2 Phase 4~6: App shell, File, Build/Edit 기능 분리

Phase 4~6은 사용자 메뉴 구조를 실제 source 구조로 옮기기 시작한 구간이다. App이 직접 렌더링하던 menu/dialog/dockspace/window state 책임을 먼저 분리한 뒤, File과 Build/Edit 기능을 feature action, service, UI 디렉터리로 나누었다.

Phase 4는 App UI shell, Windows, Settings 분리를 수행했다. `WindowState`, `FocusService`, `LayoutPresetService`, `WindowVisibilityStore`, `DefaultUiSettingsProvider`, `ui/dialogs`, `ui/app_shell`, `ui/menu`가 도입되었고, `App`은 직접 ImGui menu/dialog를 렌더링하는 위치에서 orchestration과 legacy facade에 가까운 위치로 축소되었다. web/vscode font preset, File import menu 표시/숨김, window visibility key 같은 host/UI 계약은 유지되었다.

Phase 5는 File 기능 분리 단계였다. `FileActions`, file domain request/type, `FileFormatRegistry`, `StructureImportCoordinator`, `StructureExportCoordinator`, formatter, `ui/file` popup renderer가 도입되었다. 이로써 App/Menu가 `FileLoader`를 직접 호출하는 구조는 줄었다. 다만 parser thread, transaction rollback, embind static API, scene apply callback은 `FileLoader`에 남아 전환기 잔여부로 기록되었다.

Phase 6은 Build/Edit 기능 분리 단계였다. 기존 `src/atoms/ui` 아래 Build/Edit UI 파일은 `src/ui/build`, `src/ui/edit`로 이동했고, `BuildActions`, `EditActions`, `BuildService`, `EditService`, window controller, legacy atoms gateway가 도입되었다. UI 진입점은 feature action을 거치도록 개선되었지만, atom/bond/cell mutation body와 renderer sync는 `AtomsTemplate` 및 legacy gateway에 상당 부분 남았다.

이 구간의 평가는 "기능별 구조를 실질적으로 세운 성공적인 중간 단계"다. 동시에 Phase 5/6 결과서가 명시하듯, 이 시점의 action/service는 완전한 application service라기보다 legacy owner를 안전하게 감싸는 facade 성격이 강했다. 이 잔여는 이후 Phase 11/12에서 닫아야 할 의존성 과제로 이어졌다.

### 4.3 Phase 7~10: Measurement, Data, Utilities, Viewer/Mesh/Common UI 정리

Phase 7~10은 기능 분리 범위가 VTK actor, viewer scene, renderer lifecycle, mesh/tree/window UI까지 확대된 구간이다. 이 구간부터 단순 파일 이동보다 "어느 계층이 actor/session/state owner인가"가 핵심 평가 기준이 되었다.

Phase 7은 Measurement 기능 분리를 수행했다. measurement mode/type, geometry DTO, calculator, `MeasurementService`, `MeasurementActions`, scene gateway, measurement UI가 도입되었다. App, Viewer, ModelTree가 Measurement 기능을 직접 다루던 경로는 feature action을 거치도록 전환되었다. 다만 measurement actor factory와 overlay lifecycle은 아직 `AtomsTemplate`/Viewer 쪽에 잔여로 남았고, P7-MEAS-03, P7-MEAS-06 같은 후속 제거 대상이 등록되었다.

Phase 8은 Data 기능 분리를 수행했다. charge density/grid/slice/volume/magnetization 관련 DTO와 service/controller가 `src/data`로 들어왔고, renderer는 `src/data/infrastructure`로 이동했다. `MainMenuBar`, Toolbar, ModelTree 진입점은 Data action/facade를 사용하도록 개선되었다. 반면 `ChargeDensityUI` state owner, Data renderer의 VTK scene registration, MeshDetail volume setting, ModelTree node rendering은 후속 Phase 잔여부로 남았다.

Phase 9는 Utilities/BZ 기능 분리 단계였다. Utilities menu request, `UtilitiesActions`, `BrillouinZoneService`, BZ controller/layer/UI가 `src/utilities`와 `src/ui/utilities`로 이동했다. BZ mode enter/exit와 Data/Measurement suppression 순서가 application service 경계로 들어온 점은 긍정적이다. 다만 실제 수동 UI 클릭 검증은 당시 세션에서 미수행으로 기록되었고, BZ controller/layer의 VTK/VtkViewer coupling은 Phase 10으로 넘어갔다.

Phase 10은 Viewer, Mesh, Common UI 정리를 대부분 수행했으나 historical 결과는 incomplete/blocked였다. Toolbar 이동, ViewerWindow 분리, viewer action/gateway, input dispatcher, UI metrics, Data renderer scene gateway, Mesh volume settings service, BZ actor session 등 많은 목표는 닫혔다. 그러나 Measurement actor factory와 Measurement 전용 viewer overlay public API가 남아 `P7-MEAS-03`, `P7-MEAS-06` blocker가 유지되었고, Docker daemon 문제로 build/runtime smoke도 막혔다.

따라서 Phase 7~10의 흐름은 "기능별 application 경계가 viewer/renderer lifecycle까지 확장되었지만, Measurement overlay coupling에서 한 번 멈춘 구간"으로 요약된다. 이 멈춤은 Phase 10-1에서 별도 blocker cleanup으로 해소되었다.

### 4.4 Phase 10-1: Measurement Overlay blocker 보완

Phase 10-1은 Phase 10의 부록이 아니라 Phase 11 진입 조건을 회복한 필수 보완 단계였다. Phase 10에서 남은 `P7-MEAS-03`, `P7-MEAS-06`을 닫는 데 집중했다.

`P7-MEAS-03`은 measurement VTK actor factory와 actor resource lifecycle을 `AtomsTemplate`에서 `src/measurement/infrastructure/vtk_measurement_actor_factory.*`, `vtk_measurement_overlay_session.*`로 이동함으로써 닫혔다. `AtomsTemplate`는 logical measurement state와 legacy wrapper를 유지하되, VTK resource lifecycle은 session에 위임하는 형태가 되었다.

`P7-MEAS-06`은 Measurement 전용 `VtkViewer` public overlay API를 generic `VtkSceneLayer` 기반 add/remove API로 일반화하면서 닫혔다. 이 변경은 Measurement만을 위한 viewer surface를 줄이고, viewer scene gateway를 feature-neutral layer로 정리했다는 점에서 구조적으로 중요하다.

Phase 10-1은 web/vscode WASM build, artifact/About scan, Docker `/workbench` HTTP smoke, VSCode extension package/install, 실제 Browser/VSCode WebView 수동 확인까지 PASS로 기록했다. 따라서 Phase 10의 historical blocker는 Phase 10-1 기준으로 실질 종료되었다고 평가한다.

### 4.5 Phase 11 재정의: 최종 구조 정렬 및 Legacy 해체

Phase 11은 기존 blocked 수행분을 그대로 승계하지 않고, Phase 10-1 완료 상태를 기준선으로 재정의했다. 이 결정은 적절했다. 이미 작성된 historical Phase 11 문서를 형식적으로 이어가기보다, 실제 source scan과 Phase 10-1 완료 상태를 기준으로 의존성 위반과 non-target path를 다시 분류했기 때문이다.

Phase 11은 세 단계로 수행되었다. 1단계 P11-0~P11-4는 기준선/보호 계약 고정, 의존성 방향 위반 직접 제거, 비활성 파일 삭제, 작은 active non-target path 이동, Utilities/BZ 경로 재배치를 완료했다. 이 단계에서 `src/ui/common`, `src/icon`, `src/viewer/domain`, `src/utilities/domain`, `src/utilities/infrastructure` 같은 non-target 경로가 정리되었다.

2단계 P11-5는 `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure` 해체를 수행했다. Build/Edit legacy adapter는 `src/atoms/infrastructure`로 이동했고, Build/Edit application은 concrete adapter를 직접 include하지 않도록 factory 경유로 정리되었다. Windows infrastructure의 미사용 legacy controller와 관련 abstraction도 제거되었다.

3단계 P11-6은 `src/atoms/atoms_template.*`와 `src/atoms/ui/charge_density_ui.*`를 즉시 무리하게 삭제하지 않고, facade 책임 분류와 저위험 분리를 수행했다. `ui_color_utils`를 `src/ui/widgets`로 옮기고, atoms facade 책임 matrix를 작성해 Phase 12 직접 해체 대상으로 분리했다.

Phase 11의 의의는 "남은 큰 legacy 파일을 무리하게 닫지 않고 Phase 12 No-Handoff 대상으로 재분류한 것"이다. Phase 11 자체는 completed였고, 남은 대형 root legacy file과 `src/atoms/ui/charge_density_ui.*`는 Phase 11 blocker가 아니라 Phase 12의 직접 목표로 명확히 넘어갔다.

### 4.6 Phase 12: No-Handoff 최종 구조 잔여부 해체 및 blocker 제거

Phase 12는 Phase 11 이후 선택적 정리가 아니라 최종 목표 디렉터리 구조 달성을 위한 필수 단계로 도입되었다. Phase 12 도입 판단 문서는 root active `.cpp/.h`, `src/atoms/ui`, CMake root/non-target references, legacy singleton scan, Emscripten/host 계약 분산 상태를 근거로 들었다.

P12-A~P12-L은 root legacy source와 non-target path를 차례로 해체했다. `src/app.*`는 `src/ui/app_shell/app_runtime.*`로, `src/file_loader.*`는 `src/file/infrastructure/file_loader_runtime_adapter.*`로, `src/vtk_viewer.*`는 `src/viewer/infrastructure/vtk_viewer_runtime_adapter.*`로 이동했다. Mesh/ModelTree/UI root, Font/Icon/UI helper, Atoms facade, Charge Density/Data UI, CMake/source list sweep까지 순차적으로 수행되었다.

P12-L에서 자동 build와 계약 scan은 대부분 PASS였지만 final source boundary가 FAIL로 남아 `P12-BLOCKER-FINAL-BOUNDARY-001`이 등록되었다. 중요한 점은 No-Handoff 원칙에 따라 이 blocker를 Phase 13으로 넘기지 않았다는 것이다. 별도 blocker 제거 계획이 작성되었고, P12-M~P12-R이 추가 실행되었다.

P12-M~P12-R은 mesh application boundary, ModelTree/Mesh UI boundary, Build/Edit/Toolbar atoms UI boundary, Charge Density/Data UI boundary, App shell composition boundary, 최종 blocker close를 차례로 수행했다. 최종 P12-R에서 root active source scan, final path existence scan, CMake source existence, UI infrastructure residual scan, application/domain singleton/VTK/Emscripten/ImGui scan, web/vscode build, artifact contract scan, 수동 smoke가 PASS로 기록되었다.

Phase 12의 최종 결과는 `completed`이며, `P12-BLOCKER-FINAL-BOUNDARY-001`은 resolved다. 이로써 Phase 0부터 이어진 기능 기반/SOLID 리팩터링은 구조 목표 기준으로 닫혔다.

### 4.7 전체 진행 흐름 평가

전체 흐름은 네 번의 전환점으로 요약된다.

| 구간 | 핵심 변화 | 평가 |
| --- | --- | --- |
| Phase 0~3 | 기준선과 Host 계약 고정 | 구조 이동 전 안전장치 확보에 성공 |
| Phase 4~9 | 메뉴 기능별 UI/action/service/gateway 분리 | 기능 기반 구조를 실제 source tree에 정착 |
| Phase 10~10-1 | Viewer/VTK/overlay coupling 정리 | 한 차례 blocker 발생 후 별도 cleanup으로 회복 |
| Phase 11~12 | legacy/root/non-target 해체 | 최종 directory 구조와 boundary scan 기준 완료 |

최종적으로 리팩터링은 최초 계획의 단계적 접근을 유지하면서도, 실제 진행 중 드러난 blocker를 별도 Phase 또는 추가 package로 흡수했다. 특히 Phase 11 재정의와 Phase 12 No-Handoff 방식은 문서상 완료와 실제 source 상태가 어긋나지 않도록 조정한 점에서 긍정적이다.

## 5. Phase별 상세 평가

### 5.1 Phase 0 평가: 기준선 확보 및 Build/Host 계약 고정

Phase 0은 완료로 평가한다.

주요 성과는 현재 구조를 inventory화하고, 리팩터링 전후 비교 기준을 만든 것이다. `src` 파일 목록, ImGui 사용 위치, singleton 직접 참조, Build/Host contract, embind API, smoke checklist가 저장되었다. 이 산출물은 이후 Phase에서 회귀 여부를 판단하는 기준선으로 반복 사용되었다.

코드 변경은 작았지만 의미가 있었다. `BuildProfile`, `HostCapabilities`, `MenuVisibilityPolicy`가 추가되면서 web/vscode 차이와 File menu 표시 조건이 명명된 helper로 표현되었다. About Phase 표시도 이 단계에서 도입되어 이후 Phase별 상태 확인의 기준이 되었다.

검증 측면에서는 web/vscode build, Docker `/workbench`, VSCode Extension 수동 smoke가 수행되었다. Phase 0은 구조 분리의 완성도가 아니라 "계약 고정"이 목표였으므로, 목표 대비 충분히 성공한 Phase로 평가한다.

한계는 본격적인 의존성 제거가 시작되기 전 단계였기 때문에 `App`, `FileLoader`, `AtomsTemplate`, `VtkViewer` 중심 구조와 singleton 직접 호출이 그대로 남았다는 점이다. 그러나 이는 Phase 0의 제외 범위로 타당하다.

### 5.2 Phase 1 평가: Platform/Host adapter 선행 도입

Phase 1은 완료로 평가한다.

VSCode/WebView resize callback이 `src/platform/vscode_webview_bridge.*`로 이동했고, File export/import host bridge가 `src/file/infrastructure`로 분리되었다. 이로써 host-specific Emscripten/JavaScript 접근이 root/bootstrap 및 FileLoader 내부에 흩어져 있던 상태에서 명시 adapter 경계로 이동하기 시작했다.

가장 중요한 성과는 public host 계약을 유지하면서 내부 구현 위치만 바꾼 점이다. `_onBrowserResize`, `createViewer`, `callMain`, `exportFile`, browser Blob fallback, `/api/integrate-xsf` 계약이 보존되었다. `bind_function.cpp`를 건드리지 않아 embind public API 이름도 유지되었다.

한계는 legacy singleton adapter의 실제 wiring 전환이 제한적이었다는 점이다. Phase 1은 "선행 adapter 도입" 단계였으므로 남은 singleton 직접 호출을 inventory에 남긴 것은 적절하다. 이후 Phase의 설계 입력으로 기능했다.

### 5.3 Phase 2 평가: 아키텍처 골격 추가

Phase 2는 완료로 평가한다.

목표 directory 골격과 작은 application/domain interface가 추가되었다. render invalidation, scene actor gateway, progress/window controller, settings store, file dialog/import/export service 같은 port는 이후 리팩터링에서 concrete owner를 감싸기 위한 기반이 되었다.

신규 application/domain header에서 concrete API를 include하지 않았고, 신규 singleton 직접 호출은 legacy adapter 내부로 제한되었다. 이는 "계층 경계가 어떤 모양이어야 하는가"를 source tree에 먼저 심은 점에서 긍정적이다.

한계는 runtime wiring 대부분이 여전히 기존 owner에 남아 있었다는 점이다. 그러나 Phase 2 목표는 구조 골격과 interface 도입이었지 기능 이동이 아니었으므로 완료 판정에 문제가 되지 않는다.

### 5.4 Phase 3 평가: `main.cpp` bootstrap 보호

Phase 3은 완료로 평가한다.

이 Phase는 구조 변화보다 보호 대상 확정에 집중했다. `main.cpp` 실행 순서, CMake export option, web `createViewer`, vscode `callMain`/`_onBrowserResize`, embind public API 이름이 before/after inventory로 비교되었다. 코드 변경도 About Phase 갱신과 계약 주석 보강으로 제한되었다.

평가상 가장 중요한 점은 이후 Phase에서 `main.cpp`를 무리하게 추출하지 않는 원칙을 강화했다는 것이다. 최종 Phase 12에서도 `main.cpp`는 host contract 예외로 남았고, 이 판단은 Phase 3의 보호 계약과 일관된다.

수동 확인 중 console warning과 BZ Plot 반복 info log가 기록되었지만 기능상 회귀는 아니며, Phase 3 결과서는 원인 분석과 후속 개선 방향을 문서화했다. 따라서 Phase 3은 안정적인 보호 Phase로 평가한다.

### 5.5 Phase 4 평가: App UI shell, Windows, Settings 분리

Phase 4는 완료로 평가한다.

`App`이 직접 보유하던 menu/dialog/dockspace/window state/layout/settings 책임이 `src/ui`, `src/windows`, `src/settings` 경계로 이동했다. `WindowState`, `FocusService`, `LayoutPresetService`, `WindowVisibilityStore`, `DefaultUiSettingsProvider`, `ui/dialogs`, `ui/app_shell`, `ui/menu`의 도입은 App을 거대한 UI owner에서 shell orchestration에 가까운 위치로 이동시키는 첫 실질적 단계였다.

보호 계약 측면에서도 web/vscode menu/font/resize, embind public API, window visibility key가 유지되었다. 실제 UI 클릭 기반 수동 확인도 완료되어 신규 회귀가 없다고 기록되었다.

한계는 `windows/application`에 ImGui/DockBuilder 적용 책임이 일부 남아 있었고, App runtime 자체도 여전히 root `src/app.*`에 존재했다는 점이다. 이 한계는 Phase 11/12에서 최종 해체 대상으로 다시 등장했다.

### 5.6 Phase 5 평가: File 기능 분리

Phase 5는 완료로 평가한다.

File 기능은 `file/domain`, `file/application`, `file/infrastructure`, `ui/file`로 나뉘기 시작했다. `FileActions`, `FileFormatRegistry`, import/export coordinator, formatter, import/export dialog renderer가 도입되었고, App/Menu가 `FileLoader`를 직접 알던 경로는 줄어들었다.

특히 browser/host dialog와 export/integrate bridge를 infrastructure 쪽으로 이동하고, File import/export smoke matrix를 작성한 점은 좋다. web/vscode build, Docker smoke, VSIX package/install, 실제 import/export UI 확인도 완료되었다.

한계는 명확했다. `file/application/file_actions.cpp`가 여전히 `FileLoader::Instance()`를 호출했고, parser thread, rollback transaction, apply callback, embind static wrapper가 `FileLoader`에 남았다. 그러나 결과서가 이를 전환기 잔여부로 상세히 기록했기 때문에 Phase 완료 판정과 최종 리팩터링 추적성 모두 타당하다.

### 5.7 Phase 6 평가: Build/Edit 기능 분리

Phase 6은 완료로 평가한다.

Build/Edit UI 파일이 `src/ui/build`, `src/ui/edit`로 이동했고, `BuildActions`, `EditActions`, feature domain/application, service, gateway, window controller가 도입되었다. `AtomsTemplate`가 직접 UI instance를 소유하던 구조가 줄고, App menu callback은 feature action을 통해 연결되었다.

Build/Edit smoke matrix와 전체 수동 확인에서 특이사항이 없었다. 기존 File/Host 계약도 보존되었다.

한계는 실제 atom/bond/cell mutation body와 renderer sync가 여전히 `AtomsTemplate` 및 legacy gateway에 남아 있었다는 점이다. 특히 bond UI와 bulk atom edit, selection/surrounding visual sync는 Phase 6에서 서비스화가 끝나지 않았다. 이 잔여는 최종 Phase 12의 atoms facade 해체로 이어졌다.

### 5.8 Phase 7 평가: Measurement 기능 분리

Phase 7은 완료로 평가한다.

Measurement domain/application/infrastructure/UI 경계가 도입되었고, App/Viewer/ModelTree 진입점은 `MeasurementActions`와 domain DTO를 통해 동작하도록 개선되었다. 계산 책임, mode/type, overlay UI, measurement service가 기능 경계로 이동한 점은 최초 계획의 SRP/DIP 방향과 잘 맞는다.

보호 계약과 build/smoke도 PASS로 기록되었고, 사용자 수동 테스트에서 특이사항 없음이 확인되었다.

한계는 measurement overlay의 VTK actor factory와 lifecycle이 여전히 legacy owner에 남았다는 점이다. Phase 7 결과서가 P7-MEAS-03, P7-MEAS-06을 Phase 10 제거 대상으로 등록한 것은 적절했다. 이 잔여는 Phase 10에서 blocker가 되었고, Phase 10-1에서 닫혔다.

### 5.9 Phase 8 평가: Data 기능 분리

Phase 8은 완료로 평가한다.

Data feature는 DTO, service, action, renderer, UI panel 경계가 크게 정리되었다. `DataActions`, charge density/slice/magnetization/volume 관련 service, Data gateway, Data infrastructure renderer, `ui/data` entry가 도입되었다. Data menu, Toolbar, ModelTree 진입점도 Data action/facade를 통해 연결되었다.

검증 측면에서 web/vscode build, Docker smoke, VSCode extension package/install, boundary scan, host/export 문자열 scan, 사용자 Data smoke 수동 확인이 PASS로 기록되었다.

한계는 `ChargeDensityUI`의 큰 state owner, renderer scene registration, MeshDetail volume setting, ModelTree Data node rendering이 남은 점이다. 이 잔여는 Phase 10과 Phase 12에서 점진적으로 닫혔다. Phase 8은 Data 기능 분리의 중간 완료 단계로 적절하게 평가된다.

### 5.10 Phase 9 평가: Utilities 기능 분리

Phase 9는 자동/계약 검증 기준 완료, 수동 UI 확인은 당시 미수행으로 평가한다.

Utilities/BZ 기능은 `utilities/application`, `utilities/brillouin_zone`, `utilities/infrastructure`, `ui/utilities` 경계로 이동했다. `UtilitiesActions`, `BrillouinZoneService`, BZ controller/layer/UI, Utilities menu request가 도입되어 App/Menu/UI가 legacy `AtomsTemplate` concrete API를 직접 알 필요가 줄었다.

web/vscode build, Docker `/workbench`, VSCode extension package/install, artifact contract scan, About 문자열 scan은 PASS였다. 그러나 결과서에 명시되어 있듯 Browser/VSCode WebView 실제 클릭 기반 수동 확인은 해당 세션에서 수행하지 못했고 checklist에 `미수행`으로 남았다.

구조 측면의 한계는 BZ controller/layer와 VTKRenderer/Viewer coupling이 남은 것이다. 이 잔여는 Phase 10에서 대부분 닫혔고, suppression state owner는 Phase 11/12 legacy facade 축소 대상으로 이어졌다.

### 5.11 Phase 10 평가: Viewer, Mesh, 공통 UI 정리

Phase 10은 historical 기준 incomplete/blocked로 평가한다.

성과는 상당했다. Toolbar가 `src/ui/viewer`로 이동했고, viewer action/gateway, input dispatcher, ViewerWindow, UI metrics, Data renderer scene gateway, Mesh volume setting service, BZ actor session 등이 도입되었다. P6/P7/P8/P9에서 넘어온 많은 잔여부가 Closed로 정리되었다.

그러나 Phase 10 자체는 완료로 볼 수 없다. `P7-MEAS-03`과 `P7-MEAS-06`이 blocker로 남았고, Docker daemon 부재로 web/vscode build, Docker `/workbench`, VSCode package/install, runtime smoke가 완료되지 못했다. 결과서도 명시적으로 incomplete/blocked로 판정한다.

다만 이 평가는 최종 리팩터링 실패를 뜻하지 않는다. Phase 10 결과서는 blocker를 정확히 식별했고, Phase 10-1이 이를 닫았다. 따라서 Phase 10은 "대부분의 Viewer/Mesh/Common UI 정리를 수행했지만 Measurement overlay coupling 때문에 별도 cleanup이 필요했던 Phase"로 평가한다.

### 5.12 Phase 10-1 평가: Measurement Overlay blocker cleanup

Phase 10-1은 완료로 평가한다.

Phase 10 blocker였던 `P7-MEAS-03`, `P7-MEAS-06`이 모두 닫혔다. Measurement VTK actor factory와 actor resource lifecycle은 measurement infrastructure factory/session으로 이동했고, Measurement 전용 `VtkViewer` overlay API는 generic `VtkSceneLayer` 기반 API로 일반화되었다.

검증도 충분했다. web/vscode WASM build, artifact/About scan, Docker `/workbench` HTTP smoke, VSCode extension package/install, Browser/VSCode WebView 실제 클릭 수동 확인이 PASS로 기록되었다. 결과서 기준 Phase 10-1 직접 종료 목표 blocker는 없다.

이 Phase는 Phase 11 재정의의 실질 기준선으로 적절하다. Phase 10의 incomplete 상태를 보완하고, legacy facade 축소 단계로 진입할 수 있게 만들었다.

### 5.13 Phase 11 평가: 재정의된 최종 구조 정렬 및 Legacy 해체

Phase 11은 완료로 평가한다.

중요한 점은 Phase 11이 기존 blocked historical 수행분을 그대로 이어받지 않고, Phase 10-1 완료 상태를 기준선으로 재정의했다는 것이다. 이로써 과거 blocker와 현재 source 상태가 뒤섞이는 위험을 줄였다.

P11-0~P11-4에서는 dependency 방향 위반 제거, 비활성 파일 삭제, 작은 active non-target path 이동, Utilities/BZ 경로 재배치가 수행되었다. `src/ui/common`, `src/icon`, `src/viewer/domain`, `src/utilities/domain`, `src/utilities/infrastructure` 등이 정리되었다.

P11-5에서는 Build/Edit/Windows infrastructure 해체가 수행되었다. Build/Edit legacy adapter가 `src/atoms/infrastructure`로 이동하고, Build/Edit application은 factory를 통해 gateway를 받도록 정리되었다. Windows infrastructure의 미사용 legacy controller도 삭제되었다.

P11-6에서는 `AtomsTemplate`과 `src/atoms/ui/charge_density_ui.*`를 무리하게 삭제하지 않고 책임 matrix를 작성했다. 이 판단은 보수적이지만 옳았다. 대형 legacy facade를 한 번에 제거하기보다 Phase 12 No-Handoff 직접 목표로 분리한 덕분에 이후 해체 작업이 추적 가능해졌다.

검증 측면에서 P11-4, P11-5, P11-6 각 완료 지점의 web/vscode build와 host/artifact contract scan이 PASS였다. 사용자 수동 검증 특이사항 없음도 기록되었다. 따라서 Phase 11은 최종 구조 정렬의 중간 완료 단계로 충분히 성공했다.

### 5.14 Phase 12 평가: No-Handoff 최종 잔여부 해체

Phase 12는 P12-M~P12-R까지 포함한 전체 기준에서는 completed로 평가한다. 다만 P12-A~P12-L 본체만 놓고 보면 P12-L에서 final boundary blocker가 확인되었으므로, 완료 판정은 blocker 제거 패키지까지 포함해 내려야 한다.

P12-A~P12-L은 root legacy source와 목표 구조 밖 active path를 제거하는 데 집중했다. `src/app.*`, `src/file_loader.*`, `src/vtk_viewer.*`, mesh/model tree/font/test root files, `src/atoms/atoms_template.*`, `src/atoms/ui/charge_density_ui.*`, `src/atoms/ui`가 순차적으로 이동, 분해, 삭제되었다. CMake source list도 old root/non-target path를 제거하도록 갱신되었다.

이 과정에서 Host 계약 보호가 지속적으로 확인되었다. `main.cpp`와 `bind_function.cpp`는 host contract 예외로 유지되었고, embind public API 이름, web/vscode bootstrap, File import/export, `/api/integrate-xsf`, About Phase 정보가 반복 scan 대상이 되었다.

P12-L에서 root active source, path existence, CMake/source existence, build, artifact contract는 상당 부분 PASS였지만 final source boundary가 FAIL이었다. 이 시점에서 Phase 12를 완료로 판정하지 않고 blocker로 멈춘 것은 적절하다. 최종 목표가 단순 build 성공이 아니라 boundary closure였기 때문이다.

따라서 Phase 12 본체 평가는 "구조 해체 대부분을 완료했으나 P12-L에서 final boundary blocker를 발견한 뒤, No-Handoff 원칙에 따라 추가 blocker removal package를 요구한 Phase"로 정리한다. 최종 완료 판정은 P12-M~P12-R까지 포함해 내려야 한다.

### 5.15 Phase 12 blocker 제거 평가: P12-M~P12-R boundary closure

P12-M~P12-R은 완료로 평가한다.

P12-L에서 확인된 `P12-BLOCKER-FINAL-BOUNDARY-001`의 핵심은 UI가 infrastructure concrete를 직접 include하고, application/domain 일부가 VTK/Emscripten/singleton boundary를 완전히 닫지 못한 점이었다. P12-M~P12-R은 이 blocker를 Phase 13으로 넘기지 않고 Phase 12 안에서 제거했다.

P12-M은 mesh application boundary를 닫아 `mesh/application`의 VTK include와 `VtkViewer::Instance()` 의존을 제거했다. P12-N은 ModelTree/Mesh UI boundary를 닫았고, P12-O는 Build/Edit/Toolbar UI의 atoms infrastructure 직접 의존을 application facade 뒤로 이동했다. P12-P는 Charge Density/Data UI boundary를 controller/facade로 정리했고, P12-Q는 App shell composition boundary에서 atoms/mesh infrastructure 직접 접근을 제거했다.

P12-R은 최종 blocker close 검증이었다. 이 단계에서 `src/atoms/application` 잔류 header를 `src/common`으로 이동하고, About dialog를 최종 completed 상태로 갱신했다. 최종 scan 결과는 다음과 같다.

| 검증 항목 | 결과 |
| --- | --- |
| root active source scan | PASS. `src/main.cpp`, `src/bind_function.cpp`만 남음 |
| final path existence scan | PASS. `src/atoms/application`, `src/atoms/ui`, old root/non-target path 없음 |
| CMake source list/source existence | PASS |
| UI infrastructure residual scan | PASS, no match |
| application/domain singleton scan | PASS, no match |
| application/domain VTK/Emscripten scan | PASS, no match |
| application/domain ImGui scan | PASS, no match |
| web WASM build | PASS |
| vscode WASM build | PASS |
| artifact contract scan | PASS |
| 수동 smoke | PASS, 특이사항 없음 |

이 결과에 따라 `P12-BLOCKER-FINAL-BOUNDARY-001`은 resolved로 닫혔고, Phase 12는 completed 상태가 되었다. P12-M~P12-R은 최초 계획의 최종 완료 정의, 특히 "메뉴 기능별 디렉터리와 `src/ui` 경계가 코드상 강제된다"는 조건을 실제 scan 가능한 상태로 만든 결정적 단계로 평가한다.

### 5.16 5장 종합 판정

Phase별 상세 평가를 종합하면, 리팩터링은 계획대로 직선적으로만 진행된 것은 아니다. Phase 5/6/7/8/9는 기능별 facade와 service를 도입했지만 legacy owner를 상당 부분 보존했고, Phase 10은 blocker로 한 차례 멈췄으며, Phase 12도 P12-L에서 final boundary blocker를 만났다.

그러나 중요한 것은 각 blocker가 문서화되고 같은 리팩터링 흐름 안에서 해소되었다는 점이다. Phase 10 blocker는 Phase 10-1에서 닫혔고, Phase 11은 기준선을 재정의했으며, Phase 12 blocker는 P12-M~P12-R에서 No-Handoff 원칙에 따라 닫혔다.

최종 판정은 다음과 같다.

| 구간 | 판정 | 비고 |
| --- | --- | --- |
| Phase 0~9 | 완료 | 일부 전환기 잔여부는 후속 Phase로 명시 추적 |
| Phase 10 | historical incomplete/blocked | Phase 10-1에서 blocker closure 완료 |
| Phase 10-1 | 완료 | Phase 11 진입 기준선 회복 |
| Phase 11 | 완료 | 최종 구조 정렬, Phase 12 직접 목표 분리 |
| Phase 12 P12-A~P12-L | blocker 발견 | build/contract 대부분 PASS, final boundary FAIL |
| Phase 12 P12-M~P12-R | 완료 | blocker resolved, Phase 12 completed |

따라서 Phase별 진행 과정 전체는 "중간 blocker가 있었으나 문서화와 추가 패키지를 통해 최종 완료 상태에 도달한 리팩터링"으로 평가한다.

## 6. 계약 보존 평가

### 6.1 Web build 계약 보존 평가

판정: PASS.

최초 계획에서 web build의 핵심 계약은 `BUILD_TARGET=web`, pthread/shared-memory 기반 modular output, `createViewer(config)`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`, browser host shell과의 import/export 연동이었다. Phase 12 최종 contract scan은 web WASM build가 PASS이고, web artifact에서 다음 marker를 확인했다고 기록한다.

| 계약 항목 | 최종 판정 |
| --- | --- |
| `createViewer` | PASS |
| `FS`, `WORKERFS` | PASS |
| `_malloc`, `_free`, `HEAPU8` | PASS |
| `initIdbfs` | PASS |
| `Open Structure File` 표시 | PASS |
| About dialog `completed`, `Phase 12 completed` | source owner PASS |
| `DefaultFontSizePresetValue` | source owner PASS |

이 계약은 Phase 0부터 반복적으로 보호되었고, Phase 12 P12-R에서도 `build_web_completed.log`, `artifact_contract_web_scan_completed.log`, `host_contract_source_scan_completed.log`로 재확인되었다. 특히 `app/workbench/page.tsx`가 initialized module을 `window.VtkModule`에 노출하는 host 계약 지점을 유지하도록 P12-R에서 주석과 source owner가 정리된 점은 긍정적이다.

따라서 web build 계약은 리팩터링 전후 동일한 외부 bootstrap 표면을 유지한 것으로 평가한다.

### 6.2 VSCode/WebView build 계약 보존 평가

판정: PASS.

VSCode/WebView build의 핵심 계약은 `BUILD_TARGET=vscode`, non-modular output, `callMain`, `_onBrowserResize`, `g_window`, `FS`, `WORKERFS`, Small font preset, browser import menu 숨김이다. Phase 12 최종 contract scan은 vscode WASM build가 PASS이고, vscode artifact에서 다음 marker를 확인했다고 기록한다.

| 계약 항목 | 최종 판정 |
| --- | --- |
| `callMain` | PASS |
| `_onBrowserResize` | PASS |
| `FS`, `WORKERFS` | PASS |
| `_malloc`, `_free`, `HEAPU8` | PASS |
| About dialog `completed`, `Phase 12 completed` | source owner PASS |
| `ShouldShowBrowserStructureImport` | source owner PASS |
| `DefaultFontSizePresetValue` | source owner PASS |

P12-R에서는 `src/platform/vscode_webview_bridge.cpp`의 VSCode resize window marker를 host 계약 문서의 이름과 맞게 `g_window`로 정리했다. 이는 계약을 바꾼 것이 아니라 문서와 source marker를 일치시킨 변경이다.

수동 smoke에서도 vscode build에서 `callMain`, `_onBrowserResize`, Small font preset, `Open Structure File` 숨김이 유지된 것으로 기록되었다. 따라서 VSCode/WebView 계약은 최종 상태에서 보존되었다.

### 6.3 embind public API 보존 평가

판정: PASS.

최초 통합 계획은 embind API 이름을 변경하지 않는 것을 명시했다. Phase 12 계획도 다음 public API를 보존 계약으로 고정했다.

- `initIdbfs`
- `saveImGuiIniFile`
- `loadImGuiIniFile`
- `loadArrayBuffer`
- `loadChgcarFile`
- `handleXSFGridFile`
- `handleStructureFile`
- `writeChunk`
- `closeFile`
- `processFileInBackground`
- `showProgressPopup`
- `setProgressPopupText`

Phase 12 P12-B에서 `src/bind_function.cpp`는 public embind name을 legacy class method pointer에 직접 binding하지 않고 file-local `host_api` wrapper를 경유하도록 변경되었다. 이는 외부 API 이름을 보존하면서 내부 legacy class 결합을 낮춘 좋은 조치다.

P12-R의 import/export artifact scan은 `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground`, `showProgressPopup`, `setProgressPopupText`를 PASS로 확인했다. 따라서 embind public surface는 리팩터링 과정에서 보존되었다고 평가한다.

### 6.4 File import/export bridge 보존 평가

판정: PASS.

File import/export는 CrystalViewer의 가장 민감한 host 계약 중 하나다. web browser, VSCode WebView, MemFS/WORKERFS, chunk upload, background parse/apply, progress popup, export download path가 함께 얽혀 있기 때문이다.

보존된 import 계약:

- Browser/MemFS direct import
- chunk upload: `writeChunk`, `closeFile`, `processFileInBackground`
- `handleStructureFile(fileName)`
- `loadArrayBuffer(fileName, true)`
- progress popup 표시/문구 갱신 순서
- XSF, XSF Grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF routing

보존된 export 계약:

- VSCode `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })` 우선
- browser `Blob` fallback
- 기존 exportFile marker 유지

Phase 12 결과서의 P12-R 수동 게이트는 Browser/MemFS direct import와 chunk import가 모두 동작하고, export가 VSCode `exportFile` message 또는 browser `Blob` fallback으로 동작한다고 기록한다. artifact scan도 import/export marker를 PASS로 확인했다.

따라서 File import/export bridge는 내부 owner가 `FileLoader` root에서 `file/infrastructure` runtime adapter와 application/controller 경계로 이동했음에도 외부 계약을 유지했다.

### 6.5 XSF integrate bridge 및 host messaging 계약 평가

판정: PASS.

XSF integrate bridge는 `/api/integrate-xsf`, `postMessage`, `parent`, `opener` 계약을 포함한다. Phase 12 최종 contract scan은 다음을 기록한다.

| 계약 항목 | 최종 판정 |
| --- | --- |
| `/api/integrate-xsf` | PASS |
| `postMessage` | PASS |
| `parent` | PASS |
| `opener` | source owner PASS |

여기서 `opener`는 WebAssembly artifact 자체가 아니라 Next.js host shell source owner인 `app/workbench/page.tsx`, `app/api/integrate-xsf/route.ts`에서 확인되는 계약이다. P12-L 중간 검증에서는 artifact scan만 보면 `opener`가 FAIL처럼 보일 수 있었지만, P12-R 최종 contract scan에서는 source owner 기준으로 PASS 처리했다. 이 구분은 적절하다. artifact에 존재해야 하는 marker와 host shell source에 존재해야 하는 marker를 같은 기준으로 평가하면 false positive가 생기기 때문이다.

따라서 XSF integrate bridge와 parent/opener messaging 계약은 보존되었다고 평가한다.

### 6.6 About dialog Phase/status 표시 계약 평가

판정: PASS.

최초 계획은 각 Phase 완료 후 산출물이 어느 Phase까지 적용되었는지 UI에서 확인할 수 있어야 한다고 정했다. 최종 상태에서는 About dialog가 수동 smoke 통과 후 `completed` 상태와 `Phase 12 completed` 진행 문자열을 표시한다.

Phase 12 흐름에서 About dialog는 다음처럼 상태를 거쳤다.

- P12-B: Phase 12 실행 시작 상태, `in progress`
- P12-L: 자동 검증 blocked 상태
- P12-Q: `Completed through P12-Q`, 다음 단계 `P12-R final blocker close validation`
- P12-R: 수동 smoke 통과 후 `completed`, `Phase 12 completed`

최종 scan은 `about_dialog_status_scan_completed.log`로 재검증되었다. 따라서 Phase 표시 계약은 충족된다.

### 6.7 Reference snapshot 보존 평가

판정: PASS.

Phase 11/12 계획은 다음 reference snapshot을 수정/삭제하지 않는 보존 예외로 명시했다.

- `src_260617_0.0.3`
- `src_260706_0.0.4`
- `src_260803_0.0.4_doxygen`

Phase 11 결과서와 Phase 12 결과서는 해당 snapshot을 삭제하거나 이동하지 않았다고 기록한다. 최종 구조 평가는 active `src/`를 대상으로 했고, reference snapshot은 active source cleanup 대상에서 제외되었다. 이는 기존 버전 비교와 회귀 원인 분석에 필요한 보존 조치로 타당하다.

### 6.8 계약 보존 종합 판정

최종 계약 보존 평가는 PASS다.

| 계약 범주 | 판정 | 근거 |
| --- | --- | --- |
| web build/bootstrap | PASS | `build_web_completed.log`, web artifact scan |
| vscode build/bootstrap | PASS | `build_vscode_completed.log`, vscode artifact scan |
| embind public API | PASS | `bind_function.cpp` wrapper, import/export artifact scan |
| File import/export | PASS | source/artifact scan, P12-R 수동 smoke |
| XSF integrate/host messaging | PASS | source owner 및 artifact scan |
| About Phase/status | PASS | `about_dialog_status_scan_completed.log` |
| reference snapshot 보존 | PASS | Phase 11/12 결과서 |

계약 보존 측면에서 가장 긍정적인 부분은 구조 변경이 많았음에도 external surface를 먼저 고정하고 반복 검증했다는 점이다. 내부 class/file 위치는 크게 바뀌었지만, host가 보는 `createViewer`, `callMain`, `_onBrowserResize`, embind import/export API, File export/import bridge, `/api/integrate-xsf` 계약은 유지되었다.

## 7. 검증 결과 종합

### 7.1 정적 scan 결과 요약

최종 정적 scan은 PASS로 평가한다.

Phase 12 P12-R 기준 주요 scan 결과는 다음과 같다.

| 검증 | 결과 | 로그 |
| --- | --- | --- |
| root active source scan | PASS | `root_active_source_scan.log` |
| final path existence scan | PASS | `final_path_existence_scan.log`, `atoms_application_path_scan.log` |
| old root/non-target CMake scan | PASS | `cmake_old_root_non_target_scan.log` |
| CMake source list scan | PASS | `cmake_source_list_scan.log` |
| CMake source existence scan | PASS | `cmake_source_existence.log` |
| UI infrastructure residual scan | PASS, no match | `ui_infrastructure_residual_scan.log` |
| application/domain singleton scan | PASS, no match | `application_domain_singleton_scan.log` |
| application/domain VTK/Emscripten scan | PASS, no match | `application_domain_vtk_emscripten_scan.log` |
| application/domain ImGui scan | PASS, no match | `application_domain_imgui_scan.log` |
| `git diff --check` | PASS, CRLF warning only | `git_diff_check_completed.log` |

정적 scan의 핵심 의미는 단순히 파일이 이동되었다는 것이 아니다. UI가 infrastructure concrete를 직접 include하지 않고, application/domain이 legacy singleton, VTK, Emscripten, ImGui를 직접 보지 않는 상태가 scan으로 확인되었다는 점이다. 이는 최초 계획의 계층 경계 목표가 최종 source tree에 반영되었음을 보여준다.

### 7.2 web WASM build 결과 요약

최종 web WASM build는 PASS로 평가한다.

Phase 12 최종 contract scan은 다음 로그를 근거로 web build PASS를 기록한다.

- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/build_web.log`
- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/build_web_completed.log`
- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/build_artifacts.log`
- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/build_artifacts_completed.log`

web artifact scan은 `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`, `Open Structure File`을 PASS로 확인했다. 이는 web workbench bootstrap과 browser import 표시 계약이 유지되었음을 의미한다.

본 평가서 6~7장 작성 중에는 web build를 새로 실행하지 않았다. 최종 평가는 Phase 12 P12-R 완료 로그와 최종 contract inventory를 근거로 한다.

### 7.3 vscode WASM build 결과 요약

최종 vscode WASM build는 PASS로 평가한다.

Phase 12 최종 contract scan은 다음 로그를 근거로 vscode build PASS를 기록한다.

- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/build_vscode.log`
- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/build_vscode_completed.log`
- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/build_artifacts.log`
- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/build_artifacts_completed.log`

vscode artifact scan은 `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`를 PASS로 확인했다. 이는 VSCode/WebView host bootstrap 계약이 유지되었음을 의미한다.

수동 smoke에서도 vscode build에서 `callMain`, `_onBrowserResize`, Small font preset, `Open Structure File` 숨김이 유지된 것으로 기록되었다.

### 7.4 Docker `/workbench` smoke 결과 요약

최종 Phase 12 P12-R 로그에는 별도의 Docker `/workbench` HTTP smoke 로그가 포함되어 있지 않다. 따라서 "Phase 12 최종 P12-R에서 Docker HTTP smoke를 별도 수행했다"고 평가하지 않는다.

다만 누적 리팩터링 과정에서 Docker `/workbench` smoke는 여러 Phase에서 반복 수행되었다. 특히 Phase 10-1 결과서는 Docker image build와 `/workbench` HTTP smoke를 PASS로 기록한다.

| 시점 | 결과 | 근거 |
| --- | --- | --- |
| Phase 0~9 | 각 Phase별 Docker `/workbench` HTTP smoke 반복 수행 | Phase별 결과서 |
| Phase 10 | Docker daemon 문제로 blocked | Phase 10 결과서 |
| Phase 10-1 | Docker image build PASS, `/workbench` HTTP smoke PASS | `docker_workbench_phase10_1.log`, `docker_workbench_http_phase10_1.log` |
| Phase 12 P12-R | 별도 Docker HTTP smoke 로그 없음 | 대신 Browser/VSCode WebView 수동 smoke PASS |

평가상 이 항목은 "누적 검증 기준 PASS, 최종 P12-R 별도 Docker HTTP smoke는 미기록"으로 정리한다. 최종 runtime 확인은 P12-R의 실제 Browser/VSCode WebView 수동 smoke가 담당했다.

### 7.5 VSCode extension package/install smoke 결과 요약

최종 Phase 12 P12-R 로그에는 별도의 VSIX package/install 로그가 포함되어 있지 않다. 따라서 "Phase 12 최종 P12-R에서 VSCode extension package/install을 별도 재수행했다"고 평가하지 않는다.

다만 Phase 0~10-1 구간에서 VSCode extension media copy, VSIX package, install/list 확인은 반복 수행되었다. Phase 10-1 결과서는 다음을 PASS로 기록한다.

- VSCode extension media copy: PASS
- VSIX package: PASS, `crystal-viewer-0.0.4.vsix` 생성
- VSCode extension install: PASS, `kisti-edison.crystal-viewer@0.0.4` 확인
- Browser/VSCode WebView UI 클릭 수동 확인: PASS, 특이사항 없음

Phase 12 최종 P12-R에서는 vscode WASM build와 VSCode WebView 수동 smoke가 PASS로 기록되었다. 따라서 최종 VSCode extension 관련 평가는 "extension packaging/install은 Phase 10-1까지 반복 검증되었고, Phase 12 최종 상태에서는 vscode build와 WebView 수동 smoke로 runtime 계약을 확인했다"로 정리한다.

### 7.6 Artifact contract scan 결과 요약

최종 artifact contract scan은 PASS로 평가한다.

Phase 12 최종 scan 범주는 다음 네 가지다.

| Artifact/source scan | 결과 | 로그 |
| --- | --- | --- |
| web artifact contract | PASS | `artifact_contract_web_scan_completed.log` |
| vscode artifact contract | PASS | `artifact_contract_vscode_scan_completed.log` |
| import/export artifact contract | PASS | `artifact_contract_import_export_scan_completed.log` |
| integrate bridge contract | PASS | `artifact_contract_integrate_scan_completed.log` |

web artifact에서는 `createViewer`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`, `initIdbfs`가 확인되었다. vscode artifact에서는 `callMain`, `_onBrowserResize`, `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`가 확인되었다. import/export artifact에서는 `handleStructureFile`, `loadArrayBuffer`, `writeChunk`, `closeFile`, `processFileInBackground`, `showProgressPopup`, `setProgressPopupText`, `exportFile`, `Blob`이 확인되었다. integrate bridge는 `/api/integrate-xsf`, `postMessage`, `parent`, `opener`를 source owner 또는 artifact 기준으로 확인했다.

### 7.7 전체 기능 수동 확인 체크리스트 반영 상태

수동 검증은 Phase별로 형식이 조금씩 달랐지만, 최종적으로 주요 기능 회귀 확인은 수행되었다고 평가한다.

Phase 0~6은 최초 계획의 11.6 기준 전체 기능 수동 확인 체크리스트를 비교적 상세히 반복했다. Phase 7~10-1은 기능별 smoke matrix와 Phase 1 baseline checklist를 병행했다. Phase 9에서는 당시 실제 Browser/VSCode WebView 클릭 기반 확인이 미수행으로 남았지만, 이후 Phase 10-1과 Phase 12 최종 수동 smoke에서 주요 기능 경로가 다시 확인되었다.

Phase 12 P12-R 수동 smoke 확인 항목은 다음과 같다.

- About dialog 상태 표시
- web build의 `createViewer(config)`, `window.VtkModule`, `initIdbfs`, Large font preset, `Open Structure File` 표시
- vscode build의 `callMain`, `_onBrowserResize`, Small font preset, `Open Structure File` 숨김
- Browser/MemFS direct import
- chunk import
- XSF, XSF Grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF import routing
- VSCode `exportFile` 또는 browser `Blob` fallback export
- Build/Edit/Data/Viewer/Measurement/BZ/ModelTree/Mesh/Created Atoms 주요 조작

수동 smoke 수행 결과는 특이사항 없음으로 기록되었다. 따라서 최종 수동 검증은 PASS로 평가한다.

### 7.8 검증 공백 및 유의사항

검증 결과는 전반적으로 충분하지만, 다음 공백은 명확히 구분해야 한다.

- 본 평가서 6~7장 작성 중 신규 build/test는 실행하지 않았다.
- Phase 12 P12-R 최종 로그에는 Docker `/workbench` HTTP smoke와 VSIX package/install 별도 로그가 없다.
- Phase 9 당시 실제 Browser/VSCode WebView 클릭 수동 확인은 미수행으로 기록되어 있다.
- `git diff --check`는 PASS지만 Windows LF-to-CRLF normalization warning이 반복 보고되었다.
- `src/batchOnly.md`, `src/imgui.ini` 같은 root 비 C/C++ 파일은 Phase 12 active source scan 범위 밖이다.

이 공백은 최종 구조 완료 판정을 뒤집는 blocker는 아니다. 다만 릴리스 전 품질 게이트로는 Docker `/workbench` HTTP smoke와 VSIX package/install을 최종 Phase 12 산출물 기준으로 한 번 더 수행하면 검증 폐쇄성이 더 좋아진다.

### 7.9 7장 종합 판정

최종 검증 결과는 PASS로 평가한다.

| 검증 범주 | 판정 | 비고 |
| --- | --- | --- |
| 정적 source boundary scan | PASS | P12-R 기준 no match |
| CMake source list/source existence | PASS | old root/non-target ref 없음 |
| web WASM build | PASS | P12-R completed log 기준 |
| vscode WASM build | PASS | P12-R completed log 기준 |
| artifact contract scan | PASS | web/vscode/import-export/integrate 모두 확인 |
| Docker `/workbench` HTTP smoke | 누적 PASS, 최종 P12-R 별도 로그 없음 | Phase 10-1 PASS, P12-R은 manual smoke로 보완 |
| VSCode extension package/install | 누적 PASS, 최종 P12-R 별도 로그 없음 | Phase 10-1 PASS, P12-R은 vscode build/WebView smoke |
| 수동 smoke | PASS | P12-R 특이사항 없음 |

결론적으로, Phase 12 최종 상태는 구조 scan, build, artifact contract, manual smoke 기준으로 completed 판정에 충분하다. 다만 최종 배포 직전 검증 절차로 Docker `/workbench` HTTP smoke와 VSIX package/install을 Phase 12 최종 산출물 기준으로 재수행하는 것은 권고할 만하다.

## 8. 성과와 한계

### 8.1 주요 구조 개선 성과

가장 큰 성과는 `src/`의 구조가 기능 기반으로 재배치되었고, 그 구조가 단순한 폴더 생성에 머물지 않고 scan 가능한 의존성 규칙으로 정리되었다는 점이다. 리팩터링 전 구조는 `App`, `FileLoader`, `AtomsTemplate`, `VtkViewer`, `ModelTree`, `MeshManager` 같은 대형 owner가 UI, domain state, renderer side effect, host bridge를 동시에 담당하는 형태였다. Phase 12 완료 상태에서는 root active C/C++ source가 `main.cpp`, `bind_function.cpp` 두 host 계약 예외로 제한되고, 대부분의 책임이 기능별 target directory 아래로 이동했다.

대표적인 구조 성과는 다음과 같다.

- UI 렌더링 책임은 `src/ui/*` 아래로 집중되었다.
- File, Build, Edit, Measurement, Data, Utilities, Viewer, Mesh, Atoms core가 기능별 directory를 갖게 되었다.
- application/domain 계층에서 legacy singleton, VTK, Emscripten, ImGui 직접 의존이 제거되었다.
- UI에서 `*/infrastructure/*` 직접 include가 제거되었다.
- CMake source list가 old root/non-target path를 더 이상 참조하지 않는다.
- `src/atoms/atoms_template.*`와 `src/atoms/ui`가 최종 active source에서 제거되었다.

이는 최초 계획의 "메뉴 기능별 디렉터리와 `src/ui` 경계가 코드상 강제된다"는 완료 정의에 직접 대응한다.

### 8.2 결합도 감소 및 책임 분리 성과

결합도 감소는 단계적으로 이루어졌다. 초반 Phase에서는 host bridge와 bootstrap 계약을 감싸고, 중반 Phase에서는 기능별 action/service/gateway를 만들었으며, 후반 Phase에서는 root legacy facade와 UI/application/domain boundary 위반을 제거했다.

주요 책임 분리 성과는 다음과 같다.

| 영역 | 리팩터링 전 문제 | Phase 12 완료 후 상태 |
| --- | --- | --- |
| App shell | App이 menu, dialog, layout, window state, feature wiring을 광범위하게 소유 | `ui/app_shell`, `ui/menu`, `ui/dialogs`, `windows/application`, `settings/application` 경계로 분리 |
| File | `FileLoader`가 host bridge, parser routing, popup, import/export, transaction을 복합 소유 | file application/infrastructure/UI로 분산, root `file_loader.*` 제거 |
| Build/Edit | Build/Edit UI와 atom/cell/bond mutation이 `AtomsTemplate` 중심으로 결합 | `build`, `edit`, `ui/build`, `ui/edit`, atoms infrastructure gateway로 분리 |
| Measurement | measurement state, actor, overlay, viewer input이 legacy owner와 섞임 | measurement domain/application/infrastructure/UI 경계 형성 |
| Data | ChargeDensity UI/state/renderer/mesh interaction이 큰 UI owner에 집중 | data domain/application/infrastructure 및 `ui/data` controller 경계 형성 |
| Utilities/BZ | BZ mode, special point, viewer actor, suppression state가 여러 owner에 분산 | utilities application/BZ 경계와 UI utilities로 재분류 |
| Viewer/Mesh | VTK scene, viewer UI, mesh tree/detail, actor lifecycle이 root 파일에 집중 | viewer/mesh application/infrastructure 및 `ui/viewer`, `ui/windows`로 이동 |
| Atoms facade | `AtomsTemplate`가 build/edit/measurement/data/utilities/window wrapper까지 소유 | facade 제거, atoms domain/infrastructure와 common action으로 재배치 |

이 변화는 유지보수자가 새 기능의 위치를 예측하기 쉽게 만든다. 예를 들어 새 Data visualization 기능은 `data/domain`, `data/application`, `data/infrastructure`, `ui/data` 중 어디에 들어가야 하는지 판단할 수 있고, UI가 renderer concrete를 직접 include하면 최종 scan에서 걸리는 구조가 되었다.

### 8.3 유지보수성 및 확장성 개선 평가

유지보수성은 크게 개선되었다고 평가한다. 이전 구조에서는 기능 수정이 root legacy owner를 건드리는 경우가 많아 build/host 계약 회귀 위험이 컸다. 현재는 다음과 같은 장점이 있다.

- 기능 진입점이 action/controller/service 형태로 명명되어 있다.
- UI와 concrete renderer/host bridge 사이에 application facade가 존재한다.
- host-facing 예외가 `main.cpp`, `bind_function.cpp`로 명확히 제한되어 있다.
- CMake source list와 directory 구조가 목표 구조를 따르므로 파일 소유권이 명확하다.
- boundary scan으로 금지 의존을 반복 검증할 수 있다.

확장성도 개선되었다. 파일 포맷, measurement mode, data visualization, BZ/Utilities, viewer action 같은 기능은 기존보다 작은 단위의 DTO, service, gateway를 통해 확장할 수 있다. 물론 모든 영역이 완전한 plugin/registry 구조로 바뀐 것은 아니지만, 기존 대형 singleton 중심 구조보다 확장 비용과 회귀 위험이 낮아진 것은 분명하다.

### 8.4 검증 체계의 성과

검증 체계 역시 성과가 크다. 각 Phase는 inventory, scan log, build log, smoke checklist 또는 결과서를 남겼다. 특히 Phase 12는 패키지별로 다음 흐름을 반복했다.

```text
읽기 -> 수정 -> CMake 갱신 -> scan -> build 가능 시 build -> 결과서 갱신 -> 계획 보정 판단
```

이 방식은 P12-L에서 final boundary blocker를 발견했을 때 효과를 발휘했다. build/artifact가 PASS였음에도 final source boundary가 FAIL이라는 사실을 놓치지 않았고, `P12-BLOCKER-FINAL-BOUNDARY-001`로 기록한 뒤 P12-M~P12-R에서 닫았다. 즉, 검증 기준이 "빌드 성공"에만 머무르지 않고 "구조 목표 충족"까지 확장되어 있었다.

또한 Host 계약은 source scan과 artifact scan을 병행했다. `opener`처럼 artifact가 아니라 Next.js host shell source owner가 소유해야 하는 marker를 구분한 점도 검증 품질을 높인다.

### 8.5 남은 구조적 위험 또는 관찰 사항

최종 구조 완료 판정을 뒤집는 blocker는 없지만, 몇 가지 관찰 사항은 남는다.

첫째, compatibility runtime adapter 내부에는 여전히 legacy class name과 기존 동작 보존을 위한 연결부가 있다. 예를 들어 `FileLoader`, `VtkViewer` 같은 이름은 root에서 사라졌지만, host/API 호환성을 위해 infrastructure runtime adapter 안에 제한적으로 유지된다. 이는 목표 구조 위반은 아니지만, 장기적으로 더 명확한 host API owner 이름으로 바꾸고 싶다면 별도 API migration 계획이 필요하다.

둘째, root의 비 C/C++ 파일인 `src/batchOnly.md`, `src/imgui.ini`는 Phase 12 active source scan 범위 밖이다. 코드 구조 blocker는 아니지만, source tree 정돈 관점에서는 소유 위치를 명확히 하는 것이 좋다. `imgui.ini`가 runtime seed/config인지, 개발 중 산출물인지 구분해야 한다.

셋째, 코드 주석 품질은 문서 이력에 비해 별도 표본 감사가 필요하다. Phase 결과서들은 신규/수정 코드 주석을 점검했다고 기록하지만, 본 평가서는 모든 신규 C++ header/cpp의 Doxygen 품질을 전수 검토하지 않았다.

넷째, 최종 Phase 12 P12-R 로그에는 Docker `/workbench` HTTP smoke와 VSIX package/install 별도 재수행 로그가 없다. P12-R의 web/vscode build와 수동 smoke는 PASS지만, 배포 직전 검증 폐쇄성을 높이려면 최종 산출물 기준 Docker/VSIX 검증을 한 번 더 수행하는 것이 좋다.

### 8.6 문서화의 장단점

문서화는 매우 풍부하다. Phase별 계획서, 결과서, inventory, logs, smoke_tests가 남아 있어 변경 이유와 검증 근거를 추적하기 좋다. 특히 Phase 11 재정의와 Phase 12 No-Handoff 문서는 "막연한 다음 Phase 인계"를 줄이고 실제 source 상태를 기준으로 완료/잔여를 판정했다는 점에서 좋다.

다만 문서량이 많고 형식이 Phase마다 조금씩 달라졌다는 단점도 있다. Phase 0~6은 전체 기능 수동 확인 체크리스트 형식이 비교적 일관적이었지만, Phase 7 이후는 간결한 결과서와 기능별 smoke matrix 중심으로 변했다. 실질 검증은 유지되었지만, 후속 감사자가 빠르게 비교하기에는 요약 index가 더 있으면 좋다.

### 8.7 후속 권고 사항

후속 권고 사항은 다음과 같다.

1. Phase 12 최종 산출물 기준 Docker `/workbench` HTTP smoke를 재수행한다.
2. Phase 12 최종 산출물 기준 VSIX package/install/list 확인을 재수행한다.
3. `src/batchOnly.md`, `src/imgui.ini`의 소유 위치를 정한다.
4. 신규/수정 C++ header/cpp의 Doxygen 주석 품질을 표본 감사한다.
5. compatibility runtime adapter 내부의 legacy class name을 장기적으로 public host API owner와 내부 runtime owner로 분리할 수 있는지 검토한다.
6. Phase별 검증 로그를 한눈에 보는 final verification index를 별도 문서로 만들면 후속 유지보수에 유리하다.

이 권고는 Phase 12 완료 판정을 막는 필수 선행 조건이 아니라, 최종 품질과 운영 안정성을 높이기 위한 후속 개선 항목이다.

## 9. 최종 판정

### 9.1 최초 계획 대비 완수 여부

최초 통합 계획 대비 리팩터링은 완수된 것으로 판정한다.

최초 계획의 핵심 목표는 기능 기반 구조와 SOLID 원칙을 적용하면서, web/vscode host 계약과 embind public API를 보존하고, Phase별 검증을 통해 회귀를 관리하는 것이었다. Phase 12 완료 상태는 다음 조건을 만족한다.

- 기능별 directory 구조가 `src/` active source에 반영되었다.
- root active C/C++ source는 host 계약 예외인 `main.cpp`, `bind_function.cpp`로 제한되었다.
- `src/atoms/atoms_template.*`, `src/atoms/ui`, old root/non-target path가 제거되었다.
- UI가 infrastructure concrete를 직접 include하지 않는다.
- application/domain이 legacy singleton, VTK, Emscripten, ImGui를 직접 의존하지 않는다.
- web/vscode build, artifact contract, import/export, integrate bridge, About Phase 표시가 보존되었다.
- 최종 수동 smoke에서 특이사항 없음이 확인되었다.

따라서 최초 계획의 구조적 완료 정의는 충족되었다.

### 9.2 Phase 12 기준 완료 여부

Phase 12 기준 완료 여부는 PASS다.

Phase 12 P12-L에서는 final boundary blocker가 발견되었지만, No-Handoff 원칙에 따라 P12-M~P12-R에서 blocker를 닫았다. 최종 inventory는 `P12-BLOCKER-FINAL-BOUNDARY-001`을 automated scans, build validation, manual smoke 기준 resolved로 판정한다.

Phase 12 최종 완료 조건별 판정은 다음과 같다.

| 완료 조건 | 최종 판정 |
| --- | --- |
| root active `.cpp/.h`는 `main.cpp`, `bind_function.cpp`만 남음 | PASS |
| `src/atoms/atoms_template.*` 제거 | PASS |
| `src/atoms/ui` 제거 | PASS |
| P11/P12 non-target directory 재생성 없음 | PASS |
| CMake source list에 old root/non-target path 없음 | PASS |
| UI infrastructure direct include 없음 | PASS |
| application/domain의 ImGui/VTK/Emscripten/singleton 직접 의존 없음 | PASS |
| web/vscode build target 차이와 host bridge 계약 유지 | PASS |
| File import/export, integrate, 주요 기능 수동 smoke | PASS |

따라서 Phase 12는 completed로 판정한다.

### 9.3 Phase 13 비도입 및 No-Handoff 원칙 충족 여부

Phase 13 비도입 및 No-Handoff 원칙은 충족되었다.

Phase 12 계획은 남은 Phase 13 후보를 Phase 12 작업 ID와 완료 기준에 흡수하고, 잔여 active source를 `이동 완료`, `삭제 완료`, `Host 계약 예외` 중 하나로 닫는 것을 목표로 했다. 실제 진행 중 P12-L에서 blocker가 발생했지만, 이를 다른 Phase로 넘기지 않고 P12-M~P12-R로 해소했다.

최종 상태에서 Phase 13으로 넘겨야 할 코드/소스 경계 blocker는 없다. 후속 권고 사항은 품질 보강과 검증 폐쇄성 개선에 가깝고, Phase 13 구조 해체 작업으로 분류할 성격은 아니다.

### 9.4 최종 종합 평가 등급

최종 종합 평가는 다음과 같이 부여한다.

| 항목 | 평가 |
| --- | --- |
| 구조 목표 달성 | 우수 |
| Host/API 계약 보존 | 우수 |
| 검증 추적성 | 우수 |
| Phase별 문서 일관성 | 양호 |
| 코드 주석 품질 확정성 | 보통, 표본 감사 필요 |
| 최종 배포 검증 폐쇄성 | 양호, Docker/VSIX 최종 재검증 권고 |

종합 등급: 완료, PASS.

평가 문장으로 정리하면 다음과 같다.

> CrystalViewer의 Phase 0~12 기능 기반/SOLID 리팩터링은 중간 blocker와 계획 재정의를 거쳤지만, 최종적으로 `src/` active source의 기능별 구조, 계층 경계, Host 계약 보존, build/artifact/manual smoke 기준을 충족했다. Phase 12 completed 판정은 타당하며, 추가 Phase로 넘겨야 할 구조 blocker는 없다.

### 9.5 최종 권고

최종 권고는 완료 판정 이후의 품질 보강 항목이다.

- 최종 산출물 기준 Docker `/workbench` HTTP smoke를 재수행한다.
- 최종 산출물 기준 VSIX package/install/list 확인을 재수행한다.
- `src/batchOnly.md`, `src/imgui.ini`의 소유 위치를 정리한다.
- Doxygen 주석 품질을 표본 감사한다.
- final verification index를 작성해 Phase별 로그 접근성을 개선한다.

위 항목들은 리팩터링 완료를 막는 blocker가 아니다. 운영 전 마지막 확인과 유지보수 편의성 향상을 위한 권고 사항으로 둔다.

## 10. 부록: 근거 문서 및 로그 목록

### 10.1 기준 문서 목록

| 구분 | 문서 |
| --- | --- |
| 최초 통합 계획 | `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md` |
| Phase 0 계획/결과 | `docs/refactoring/phase0_detailed_work_plan.md`, `docs/refactoring/phase0_detailed_work_result.md` |
| Phase 1 계획/결과 | `docs/refactoring/phase1_detailed_work_plan.md`, `docs/refactoring/phase1_detailed_work_result.md` |
| Phase 2 계획/결과 | `docs/refactoring/phase2_detailed_work_plan.md`, `docs/refactoring/phase2_detailed_work_result.md` |
| Phase 3 계획/결과 | `docs/refactoring/phase3_detailed_work_plan.md`, `docs/refactoring/phase3_detailed_work_result.md` |
| Phase 4 계획/결과 | `docs/refactoring/phase4_detailed_work_plan.md`, `docs/refactoring/phase4_detailed_work_result.md` |
| Phase 5 계획/결과 | `docs/refactoring/phase5_detailed_work_plan.md`, `docs/refactoring/phase5_detailed_work_result.md` |
| Phase 6 계획/결과 | `docs/refactoring/phase6_detailed_work_plan.md`, `docs/refactoring/phase6_detailed_work_result.md` |
| Phase 7 계획/결과 | `docs/refactoring/phase7_detailed_work_plan.md`, `docs/refactoring/phase7_detailed_work_result.md` |
| Phase 8 계획/결과 | `docs/refactoring/phase8_detailed_work_plan.md`, `docs/refactoring/phase8_detailed_work_result.md` |
| Phase 9 계획/결과 | `docs/refactoring/phase9_detailed_work_plan.md`, `docs/refactoring/phase9_detailed_work_result.md` |
| Phase 10 계획/결과 | `docs/refactoring/phase10_detailed_work_plan.md`, `docs/refactoring/phase10_detailed_work_result.md` |
| Phase 10-1 계획/결과 | `docs/refactoring/phase10_1_detailed_work_plan.md`, `docs/refactoring/phase10_1_detailed_work_result.md` |
| Phase 11 재정의 계획 | `docs/refactoring/phase11_redefined_final_structure_cleanup_plan.md` |
| Phase 11 결과 | `docs/refactoring/phase11_detailed_work_result.md` |
| Phase 12 No-Handoff 계획 | `docs/refactoring/phase12/phase12_no_handoff_final_structure_teardown_plan.md` |
| Phase 12 코드 수정 계획 | `docs/refactoring/phase12_code_modification_detailed_work_plan.md` |
| Phase 12 blocker 제거 계획 | `docs/refactoring/phase12/phase12_blocker_removal_code_modification_plan.md` |
| Phase 12 결과 | `docs/refactoring/phase12/results/phase12_code_modification_result.md` |

### 10.2 Phase 12 최종 inventory

| 문서 | 용도 |
| --- | --- |
| `docs/refactoring/phase12/inventories/final_source_tree_after_phase12.md` | 최종 source tree, root active source, 제거 대상 path, boundary blocker resolved 근거 |
| `docs/refactoring/phase12/inventories/final_contract_scan_after_phase12.md` | 최종 build/artifact/source/manual gate 계약 scan 요약 |
| `docs/refactoring/phase12/inventories/phase12_residual_baseline.md` | Phase 12 착수 기준 잔여부 baseline |

### 10.3 Phase 12 P12-R 핵심 로그

로그 디렉터리:

- `docs/refactoring/phase12/logs/after_p12_r_final_blocker_close/`

핵심 로그:

| 로그 | 용도 |
| --- | --- |
| `root_active_source_scan.log` | root active C/C++ source가 `main.cpp`, `bind_function.cpp`로 제한됨 확인 |
| `final_path_existence_scan.log` | old root/non-target path 제거 확인 |
| `atoms_application_path_scan.log` | `src/atoms/application` 제거 확인 |
| `cmake_old_root_non_target_scan.log` | CMake old root/non-target 참조 없음 확인 |
| `cmake_source_list_scan.log` | CMake source list 확인 |
| `cmake_source_existence.log` | CMake source/header existence 확인 |
| `ui_infrastructure_residual_scan.log` | UI infrastructure direct include 잔여 없음 확인 |
| `application_domain_singleton_scan.log` | application/domain legacy singleton 직접 호출 없음 확인 |
| `application_domain_vtk_emscripten_scan.log` | application/domain VTK/Emscripten 직접 의존 없음 확인 |
| `application_domain_imgui_scan.log` | application/domain ImGui/DockBuilder 직접 의존 없음 확인 |
| `build_web_completed.log` | 최종 web WASM build PASS 근거 |
| `build_vscode_completed.log` | 최종 vscode WASM build PASS 근거 |
| `artifact_contract_web_scan_completed.log` | web artifact contract scan |
| `artifact_contract_vscode_scan_completed.log` | vscode artifact contract scan |
| `artifact_contract_import_export_scan_completed.log` | import/export artifact contract scan |
| `artifact_contract_integrate_scan_completed.log` | integrate bridge contract scan |
| `host_contract_source_scan_completed.log` | source-level host contract scan |
| `about_dialog_status_scan_completed.log` | About dialog completed 상태 확인 |
| `git_diff_check_completed.log` | whitespace/diff check |

### 10.4 주요 용어

| 용어 | 의미 |
| --- | --- |
| active source | 현재 build/runtime 경로에 연결되는 `src/` source/header 및 기능 디렉터리 |
| host contract | web workbench, VSCode WebView, embind, File import/export, integrate bridge가 외부에서 기대하는 API/문자열/동작 계약 |
| compatibility facade | 기존 public API와 호출 의미를 보존하기 위해 남긴 얇은 호환 계층 |
| runtime adapter | legacy 또는 concrete runtime 구현을 target infrastructure 경계 안에 제한하는 adapter |
| No-Handoff | 남은 구조 blocker를 다음 Phase로 넘기지 않고 해당 Phase 안에서 완료하거나 blocker로 명시해 닫는 원칙 |
| boundary scan | UI/application/domain/infrastructure 의존 방향이 목표 규칙을 어기지 않는지 `rg` 등으로 확인하는 정적 scan |

### 10.5 본 평가서 작성 중 직접 재확인한 항목

본 평가서 작성 중 직접 재확인한 항목은 다음이다.

- 현재 `src` root 활성 C/C++ 파일은 `bind_function.cpp`, `main.cpp`뿐이다.
- `rg -n "infrastructure/legacy_|/infrastructure/" src/ui`: no match.
- application/domain 대상 `FileLoader::Instance|AtomsTemplate::Instance|VtkViewer::Instance|App::Instance` scan: no match.
- application/domain 대상 VTK/Emscripten scan: no match.
- application/domain 대상 ImGui/DockBuilder scan: no match.

본 평가서 작성 중 신규 web/vscode build, Docker smoke, VSIX package/install은 실행하지 않았다. 해당 검증은 Phase 12 P12-R 완료 로그와 최종 inventory를 근거로 평가했다.

### 10.6 최종 결론 문장

CrystalViewer Phase 0~12 리팩터링은 최초 통합 계획의 기능 기반 구조와 SOLID 방향을 최종 `src/` active source에 반영했고, Host/API 계약을 보존한 상태로 Phase 12 completed에 도달했다. 최종 구조 blocker는 남아 있지 않으며, 후속 작업은 구조 완료가 아니라 품질 보강과 배포 전 재검증 성격이다.
