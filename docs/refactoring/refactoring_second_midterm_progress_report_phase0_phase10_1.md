# CrystalViewer 기능 기반 SOLID 리팩터링 2차 중간보고서

작성일: 2026-08-31

검토 범위: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`, 1차 중간보고서 `docs/refactoring/refactoring_midterm_progress_report_phase0_phase4.md`, Phase 5~10/10-1 세부 작업계획서 및 결과서, 현재 작업트리의 `src/` 코드 구조.

검토 전제:

- Phase 11 관련 문서와 산출물은 저장소에 존재하지만, 사용자 판단에 따라 "복원되어 실제 진행되지 않은 상태"로 보아 이번 보고서의 유효 진행 근거에서 제외한다.
- 현재 코드의 About 정보는 `src/ui/dialogs/about_dialog.cpp` 기준 `Phase 10-1`, `Measurement Overlay Blocker Cleanup`, `completed`, `2026-08-27`로 남아 있다. 따라서 유효한 최신 진행 상태는 Phase 10-1 완료, Phase 11 진입 전으로 판정한다.
- 현재 워크트리에는 기존 수정으로 보이는 `src/utilities/application/brillouin_zone_controller.cpp` 변경이 있다. 이 변경은 본 보고서 작성 전부터 존재했으므로 Phase 11 공식 진행 완료 근거로 계산하지 않는다.

## 1. 종합 판정

최초 통합 계획 대비 현재까지의 유효 진행 상태는 "Phase 10-1 완료, Phase 11 미진행"이다. Phase 0~4에서는 build/host/embind/UI shell 기준선을 고정했고, Phase 5~9에서는 File, Build/Edit, Measurement, Data, Utilities 기능을 차례로 기능별 경계로 이동했다. Phase 10에서는 Viewer, Mesh, Common UI 정리를 대부분 수행했지만 measurement overlay 관련 blocker가 남았고, Phase 10-1에서 해당 blocker를 닫아 Phase 11 진입 가능한 상태까지 회복했다.

의존관계 방향성은 최초 계획의 큰 방향과 대체로 맞게 개선되었다. 메뉴와 주요 UI 진입점은 `FileActions`, `BuildActions`, `EditActions`, `MeasurementActions`, `DataActions`, `UtilitiesActions`, `ViewerActions` 같은 feature action/facade를 거치게 되었고, VTK actor 생성/overlay/session, host import/export bridge, Data renderer 같은 concrete 구현은 상당 부분 infrastructure 쪽으로 모였다.

다만 최종 SOLID/DIP 완료 상태로 보기는 어렵다. 현재 소스 기준으로도 일부 `application` 코드가 legacy singleton을 직접 호출하고, 일부 `ui` 코드가 feature `infrastructure`를 직접 include하며, `windows/application`과 기존 `atoms/domain` 일부는 ImGui/VTK concrete API에 직접 의존한다. 이는 Phase 11의 본래 목표인 Legacy facade 축소 및 경계 강제 작업이 아직 유효하게 수행되지 않았기 때문이다.

## 2. Phase별 진행 현황

| Phase | 계획상 목표 | 유효 진행 판정 | 의존관계 관점 평가 |
| --- | --- | --- | --- |
| Phase 0 | 기준선 확보, build/host/embind/UI smoke 문서화 | 완료 | `BuildProfile`, `HostCapabilities`, `MenuVisibilityPolicy` 도입으로 host/build 조건이 명시화됐다. |
| Phase 1 | Platform/Host adapter 선행 도입 | 완료 | VSCode resize bridge와 File host bridge가 platform/file infrastructure 쪽으로 이동했다. |
| Phase 2 | application/domain/infrastructure 골격 추가 | 완료 | 여러 feature에 port/interface와 legacy adapter 골격이 생겼지만 runtime wiring은 대부분 보존됐다. |
| Phase 3 | `main.cpp`, CMake export, embind public API 보호 | 완료 | public host/API 계약을 변경 금지 대상으로 고정했다. |
| Phase 4 | App UI shell, Windows, Settings 책임 분리 | 완료 | menu/dialog/dockspace/window/settings 책임 분리는 진행됐지만 `windows/application` ImGui 의존은 남았다. |
| Phase 5 | File 기능 분리 | 완료 | File menu는 `FileActions`를 거치지만, `file/application`의 `FileLoader::Instance()` 직접 호출은 잔여부로 남았다. |
| Phase 6 | Build/Edit 기능 분리 | 완료 | UI 파일은 `src/ui/build`, `src/ui/edit`로 이동했고 action/service/gateway가 도입됐다. 일부 UI가 legacy infrastructure gateway를 직접 include한다. |
| Phase 7 | Measurement 기능 분리 | 완료 | measurement domain/application 경계와 calculator/service가 생겼다. VTK actor lifecycle 잔여부는 Phase 10/10-1로 넘어갔다. |
| Phase 8 | Data 기능 분리 | 완료 | data domain/application/infrastructure가 형성되고 renderer가 Data 경계로 이동했다. UI state와 ModelTree/AtomsTemplate 연결은 일부 잔여로 남았다. |
| Phase 9 | Utilities 기능 분리 | 완료 | Utilities menu와 BZ service/controller 경계가 생겼다. 결과서 기준 실제 Browser/VSCode 클릭 검증은 당시 미수행으로 기록됐다. |
| Phase 10 | Viewer, Mesh, Common UI 정리 | 불완전 이력 | Toolbar/ViewerWindow/UI metrics/scene gateway/BZ session 등 다수 정리는 완료됐으나 `P7-MEAS-03`, `P7-MEAS-06` blocker와 검증 환경 문제가 남았다. |
| Phase 10-1 | Measurement overlay blocker cleanup | 완료 | measurement actor factory/session이 `measurement/infrastructure`로 이동했고, viewer overlay API가 generic scene layer로 일반화됐다. 자동/계약/수동 UI 검증 기준 completed. |
| Phase 11 | Legacy facade 축소 및 최종 정리 | 미진행 | 관련 문서는 존재하나 이번 보고서에서는 유효 진행으로 보지 않는다. 현재 상태의 핵심 잔여부가 Phase 11의 실제 착수 대상이다. |

## 3. 계획 대비 주요 성과

### 3.1 기능 기반 디렉터리 구조 정착

최초 계획의 목표 구조였던 기능별 `application`, `domain`, `infrastructure`, `ui` 분리가 실제 `src/`에 상당 부분 반영됐다.

- File: `src/file/domain`, `src/file/application`, `src/file/infrastructure`, `src/ui/file`
- Build/Edit: `src/build/*`, `src/edit/*`, `src/ui/build`, `src/ui/edit`
- Measurement: `src/measurement/domain`, `src/measurement/application`, `src/measurement/infrastructure`, `src/ui/measurement`
- Data: `src/data/domain`, `src/data/application`, `src/data/infrastructure`, `src/ui/data`
- Utilities: `src/utilities/domain`, `src/utilities/application`, `src/utilities/infrastructure`, `src/ui/utilities`
- Viewer/Mesh/Common UI: `src/viewer/*`, `src/mesh/application`, `src/mesh/infrastructure`, `src/ui/viewer`, `src/ui/common`

즉, 기존의 `App`, `FileLoader`, `AtomsTemplate`, `VtkViewer`, `Toolbar`, `ModelTree`, `ChargeDensityUI` 중심 구조에서 기능별 책임 위치를 예측할 수 있는 구조로 이동했다.

### 3.2 메뉴 진입점의 책임 축소

`src/ui/menu/main_menu_bar.*`는 File/Build/Edit/Measurement/Data/Utilities 기능의 concrete owner를 직접 include하지 않고 callback과 request DTO를 통해 기능 진입을 표현한다. 이는 최초 계획의 "UI는 사용자 입력을 Application use case 호출로 변환한다"는 방향과 잘 맞는다.

특히 Data/Utilities는 `DataMenuRequest`, `UtilitiesMenuRequest`를 통해 메뉴 label과 action routing을 분리했고, Measurement도 menu command와 domain mode mapping을 feature 경계로 옮겼다.

### 3.3 Concrete 구현의 infrastructure 이동

Phase 5 이후 가장 의미 있는 구조 개선은 concrete 구현이 infrastructure 또는 compatibility adapter 뒤로 이동한 점이다.

- Browser/VSCode file import/export bridge는 `src/file/infrastructure/host_import_bridge.*`, `host_export_bridge.*`로 모였다.
- Data renderer와 magnetization renderer는 `src/data/infrastructure`로 이동했다.
- Measurement overlay actor 생성과 lifecycle은 Phase 10-1에서 `src/measurement/infrastructure/vtk_measurement_actor_factory.*`, `vtk_measurement_overlay_session.*`로 이동했다.
- Viewer scene actor 추가/삭제/capture/render 요청은 `src/viewer/infrastructure` gateway를 통해 호출되는 방향으로 정리됐다.
- BZ actor lifecycle은 Phase 10에서 `VtkBrillouinZonePlotSession`으로 이동했다.

이 변화는 DIP 관점에서 `Application -> port/interface`, `Infrastructure -> concrete legacy/VTK/Emscripten` 방향을 만드는 데 기여했다.

### 3.4 보호 계약 유지

Phase 5~10-1 결과서 기준 다음 계약은 반복적으로 scan 및 build/smoke 대상으로 유지됐다.

- `main.cpp` bootstrap 순서
- web `createViewer(moduleConfig)` bootstrap
- vscode `callMain` runtime method와 `_onBrowserResize`
- embind public API 이름
- web/vscode File menu 표시/숨김
- progress popup, MemFS file 전달
- VSCode `exportFile` postMessage 우선 경로
- browser download fallback
- `/api/integrate-xsf`

리팩터링이 넓은 범위를 건드렸음에도 host/API 계약을 먼저 고정하고 기능별 이동을 진행한 점은 계획 대비 긍정적이다.

## 4. 의존관계 방향성 중점 검토

통합 계획서 6장의 목표 방향은 다음과 같다.

```text
Runtime: UI -> Application -> Domain -> Infrastructure adapter
Compile-time: UI -> Application, Application -> Domain, Infrastructure -> Application/Domain contract
```

현재 구현은 이 방향으로 많이 이동했지만, 아직 "완료"보다는 "전환기 후반"에 가깝다.

### 4.1 잘 구현된 방향

- `MainMenuBar`는 기능별 concrete singleton 대신 callback/action을 호출한다.
- Measurement, Data, Utilities, Viewer에는 순수 DTO/domain type이 다수 추가되어 UI/VTK 없이 표현 가능한 요청과 상태가 늘었다.
- Measurement actor 생성과 overlay lifecycle은 `AtomsTemplate`에서 빠져 `measurement/infrastructure` session/factory로 이동했다.
- Data renderer의 scene 등록/삭제는 Phase 10에서 viewer scene gateway 뒤로 이동한 것으로 결과서에 기록되어 있고, 현재 `src/data` 쪽 직접 `VtkViewer::Instance()` 호출은 주요 scan에서 발견되지 않았다.
- Host/Emscripten bridge의 핵심은 file infrastructure와 platform bridge 쪽으로 모였다.
- `Toolbar`의 camera/projection/reset/arrow-step 명령은 `ViewerActions`를 거치는 방향으로 정리됐다.

### 4.2 남아 있는 역방향 또는 과도한 의존

아래 항목은 현재 소스 스캔 기준으로 확인되는 대표 잔여부이다.

| 영역 | 현재 근거 | 평가 |
| --- | --- | --- |
| File application -> legacy singleton | `src/file/application/file_actions.cpp:15`, `:19`, `:23`, `:27`, `:31`, `:35-36` | `FileActions`가 `FileLoader::Instance()`를 직접 호출한다. App/Menu에서 직접 호출이 사라진 점은 개선이지만, 엄격한 Application 규칙에는 아직 맞지 않는다. |
| File application -> AtomsTemplate singleton | `src/file/application/structure_export_coordinator.cpp:37` | export snapshot을 application coordinator가 직접 legacy owner에서 가져온다. scene snapshot port/gateway로 더 내려야 한다. |
| Windows application -> ImGui | `src/windows/application/focus_service.cpp:10`, `:129`, `:150`; `src/windows/application/layout_preset_service.h:13`; `src/windows/application/layout_preset_service.cpp:8`, `:16-27`, `:104-174` | 1차 보고서에서 지적된 ImGui/DockBuilder 의존이 Phase 10-1 시점에도 남아 있다. Phase 11의 핵심 선행 정리 대상이다. |
| UI -> feature infrastructure 직접 include | `src/ui/build/bravais_lattice_ui.cpp:19`, `src/ui/build/periodic_table_ui.cpp:18`, `src/ui/edit/atom_editor_ui.cpp:20`, `src/ui/edit/cell_info_ui.cpp:16` | UI가 application facade만 의존한다는 원칙과 다르다. 기존 private helper 접근을 위해 남긴 전환기 연결로 보인다. |
| Viewer UI -> AtomsTemplate singleton | `src/ui/viewer/toolbar.cpp:144` | boundary atoms quick button이 아직 `AtomsTemplate::Instance()`를 직접 사용한다. Toolbar의 viewer command 전환은 부분 완료로 봐야 한다. |
| Atoms domain -> VTK/Viewer | `src/atoms/domain/atom_manager.h:21-26`, `src/atoms/domain/bond_manager.h:24-29`, `src/atoms/domain/cell_manager.h:18-19`, `src/atoms/domain/bond_manager.cpp:11`, `:74`, `:78` | 신규 feature domain에 비해 기존 atoms domain은 여전히 VTK/render side effect와 섞여 있다. 계획상 최종 Domain 규칙과는 거리가 있다. |
| App/FileLoader/AtomsTemplate/VtkViewer legacy facade | `src/app.cpp`, `src/file_loader.cpp`, `src/atoms/atoms_template.cpp`, `src/vtk_viewer.cpp` 전반의 `::Instance()` 호출 | composition root와 compatibility facade 역할이 남아 있다. Phase 11의 본래 목표가 이 축소 작업이다. |

### 4.3 현재 판정

의존관계 방향성은 "상위 진입점의 직접 결합은 크게 줄었으나, application/UI/domain 일부에 concrete legacy 접근이 남아 있음"으로 판정한다.

긍정적으로 보면, 기존에는 기능 메뉴와 UI가 `AtomsTemplate`, `FileLoader`, `VtkViewer`를 넓게 알고 있었지만 현재는 action/service/gateway 명칭이 생겨 기능별 경계가 보인다. 반대로 엄격하게 보면, 일부 action/facade가 아직 "진짜 application service"라기보다 legacy singleton을 감싸는 얇은 wrapper에 머물러 있다.

따라서 Phase 11 진입 전 상태로는 적절하지만, Phase 11 완료 상태로는 판정할 수 없다.

## 5. 검증 상태

문서 기준 검증 상태는 다음과 같다.

| 검증 항목 | 최신 유효 근거 | 판정 |
| --- | --- | --- |
| web WASM build | Phase 10-1 결과서 `web_build_phase10_1.log` | PASS |
| vscode WASM build | Phase 10-1 결과서 `vscode_build_phase10_1.log` | PASS |
| artifact contract scan | Phase 10-1 web/vscode artifact contract scan | PASS |
| Docker `/workbench` HTTP smoke | Phase 10-1 `docker_workbench_http_phase10_1.log` | PASS |
| VSCode extension package/install | Phase 10-1 package/install/list 로그 | PASS |
| Browser/VSCode WebView 수동 확인 | Phase 10-1 결과서, 2026-08-28 사용자 확인 | PASS |
| Phase 11 최종 smoke | Phase 11 제외 전제 | 미수행/미판정 |

이번 2차 중간보고서 작성 과정에서는 build나 runtime smoke를 새로 실행하지 않았다. 보고서 작성 직전의 현재 워크트리에 `src/utilities/application/brillouin_zone_controller.cpp` 기존 수정이 존재하므로, 최신 파일 상태 전체에 대한 신규 build PASS를 이 보고서에서 추가 주장하지 않는다.

## 6. Phase 11 착수 시 우선 정리 대상

Phase 11은 기존 문서 산출물을 이어받기보다, Phase 10-1 완료 상태와 현재 소스 스캔을 기준으로 다시 시작하는 것이 안전하다. 우선순위는 다음과 같다.

1. `windows/application`에서 ImGui/DockBuilder 적용부를 `ui/app_shell` 또는 dedicated adapter로 이동한다.
2. `file/application/file_actions.cpp`가 `FileLoader::Instance()`를 직접 호출하지 않도록 file application service/port를 실제 wiring한다.
3. `structure_export_coordinator.cpp`의 `AtomsTemplate::Instance()` 접근을 scene snapshot gateway 뒤로 이동한다.
4. `src/ui/build`, `src/ui/edit`의 legacy infrastructure gateway 직접 include를 application facade 또는 composition root 주입 구조로 바꾼다.
5. `src/ui/viewer/toolbar.cpp`의 boundary atoms quick action을 feature action/service로 이동한다.
6. 기존 `atoms/domain`의 VTK actor/transform/renderer side effect를 장기 잔여부로 분리한다. 한 번에 제거하기 어렵다면 "legacy atoms domain exception"으로 명시하고 새 domain 코드에는 같은 패턴을 금지한다.
7. `transitional_residuals_tracking.md`는 Phase 11 관련 갱신분을 현재 유효 상태와 분리하거나, Phase 10-1 기준 잔여부 목록으로 재작성한다.

## 7. 결론

현재까지의 리팩터링은 최초 계획 대비 상당히 진척됐다. Phase 5~9를 거치며 기능별 디렉터리와 action/service/gateway 구조가 자리 잡았고, Phase 10-1에서 Measurement overlay blocker까지 닫히면서 Phase 11에 들어갈 수 있는 상태가 마련됐다.

그러나 의존관계의 최종 방향성은 아직 완전히 구현되지 않았다. 특히 `application` 계층의 legacy singleton 호출, `windows/application`의 ImGui 의존, 일부 UI의 infrastructure 직접 include, 기존 `atoms/domain`의 VTK 결합은 계획서 6장의 엄격한 규칙과 충돌한다. 이 잔여부들은 Phase 11이 실제로 수행되어야 닫힐 수 있으며, 현재는 Phase 11 미진행 상태로 보는 것이 맞다.

따라서 2차 중간 판정은 다음과 같다.

- 유효 진행: Phase 0~10-1 완료
- 현재 단계: Phase 11 진입 전
- 구조 개선도: 기능별 분리와 concrete adapter 격리는 상당히 진전
- 최종 SOLID/DIP 달성도: 미완료
- 다음 핵심 과제: legacy facade 축소와 계층별 금지 의존 제거
