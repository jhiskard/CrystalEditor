# CrystalViewer 기능 기반 구조 및 SOLID 통합 리팩터링 작업계획서

작성일: 2026-08-03
문서 버전: Integrated Plan
통합 원본:

- `feature_based_solid_refactoring_plan.md` Version 1
- `feature_based_solid_refactoring_plan_v2.md` Version 2

## 1. 목적

`src` 아래의 C++ 코드 파일을 대상으로 ImGui UI 코드와 메뉴 기능 코드를 분리하고, 현재 메뉴 구조인 File, Edit, Build, Measurement, Data, Utilities, Settings, Windows에 맞춘 기능 기반 구조로 재배치한다.

동시에 리팩터링 이후에도 다음 외부 동작 계약을 보장한다.

- `BUILD_TARGET=web` 산출물이 현재 Next.js workbench에서 동일하게 동작한다.
- 외부 VSCode extension/WebView host가 현재처럼 WASM 모듈을 사용할 수 있다.
- `main.cpp`, `app.h/cpp`, `CMakeLists.txt`, `bind_function.cpp`, `file_loader.cpp`, `app/workbench/page.tsx`에 걸쳐 있는 Web/VSCode host 계약이 리팩터링 중 깨지지 않는다.

참조 문서:

- WikiDocs 6.2. 프로젝트 구조와 코드 조직화: https://wikidocs.net/275509
- WikiDocs 6.3. SOLID 원칙: https://wikidocs.net/347333

## 2. 기본 원칙

### 2.1 기능 기반 구조 원칙

기능 기반 구조는 관련 파일을 기능 단위로 모아 배치하는 방식이다. CrystalViewer에서는 사용자가 실제로 접근하는 상위 기능이 메뉴 구조에 이미 드러나 있으므로, 메뉴 항목을 기능 경계의 1차 기준으로 삼는다.

적용 규칙:

- ImGui 직접 호출은 `src/ui` 아래에 둔다.
- 메뉴 항목이 호출하는 기능 로직은 메뉴명과 같은 디렉터리에 둔다.
- 기능 모듈은 명확한 public API, command, service facade를 제공한다.
- 기능 모듈 간 직접 참조를 줄이고, 공통 타입과 작은 인터페이스는 shared 영역에 둔다.
- 구조 변경은 한 번에 전체 이동하지 않고, legacy adapter와 compatibility facade를 둔 상태에서 메뉴별로 진행한다.

### 2.2 SOLID 적용 원칙

- SRP: UI 렌더링, 사용자 명령 해석, 도메인 상태 변경, VTK actor 갱신, 파일 시스템 접근, host bridge를 각각 다른 변경 이유로 보고 분리한다.
- OCP: 파일 포맷, measurement mode, data visualization mode, window layout preset은 switch 확장보다 전략 또는 command 등록 방식으로 확장한다.
- LSP: 공통 인터페이스 구현체는 계약을 깨는 no-op 또는 예외를 남발하지 않는다. 필요한 동작만 가진 작은 인터페이스로 나눈다.
- ISP: `AtomsTemplate* parent`, `App::Instance()`, `VtkViewer::Instance()`처럼 너무 많은 권한을 주는 의존성을 `IProgressReporter`, `IRenderInvalidator`, `ISceneActorGateway`, `IWindowController`, `ISettingsStore` 등으로 나눈다.
- DIP: 메뉴 기능과 도메인 서비스는 ImGui, Emscripten, VTK 구체 구현에 직접 의존하지 않고, composition root 또는 infrastructure adapter에 의존한다.

### 2.3 Build/Host 호환성 원칙

- `BUILD_TARGET=web`의 기존 Next.js workbench 동작은 회귀시키지 않는다.
- `WB_VSCODE_EXTENSION` 분기는 UI 기능 분리 중 사라지지 않도록 platform/bootstrap/policy 계층에 명시적으로 보존한다.
- compile-time build profile과 runtime host capability를 구분한다.
- 외부 VSCode extension이 web 산출물을 embedding할 가능성을 고려해, export/import host bridge는 runtime capability 기반으로 유지한다.
- embind API 이름은 변경하지 않는다.

### 2.4 코드 주석 및 리팩터링 이력 표기 원칙

리팩터링 과정에서 신규 작성하거나 수정하는 C++ 코드 파일은 `docs/doxygen_comment_guide.md`를 따른다. 주석은 코드가 단순히 무엇을 하는지 반복하지 않고, 해당 계층의 책임, 외부 계약, 호출 전제, 변경 시 함께 확인할 경로를 설명해야 한다.

적용 규칙:

- 신규 header에는 `@file`, class/struct/enum, public API, 주요 상태 변수의 Doxygen 주석을 작성한다.
- 신규 cpp에는 `@file` 주석과 header에 드러나지 않는 구현 전용 helper 또는 조건부 compile block 설명만 작성한다.
- header에 이미 API 계약이 있으면 cpp 구현부에 같은 `@brief`, `@param`, `@return`을 반복하지 않는다.
- build target별 compile-time 분기에는 어떤 host 계약 때문에 분기하는지 설명한다.
- 리팩터링으로 기존 코드 파일을 수정할 경우, 수정 지점 근처에 이번 리팩터링에서 어떤 책임을 분리하거나 어떤 계약을 보존하기 위한 변경인지 짧게 남긴다.
- 단순한 동작 설명, 막연한 TODO, `@copydoc`만 있는 중복 주석은 추가하지 않는다.
- 이후 Phase별 세부계획서에는 "신규/수정 코드 주석 확인"을 작업 항목과 완료 기준에 포함한다.

### 2.5 리팩터링 Phase 표시 원칙

각 Phase 완료 후 Docker 기반 `/workbench` 테스트에서 현재 산출물이 어느 Phase까지 적용된 버전인지 즉시 확인할 수 있어야 한다. 별도의 metadata 파일은 두지 않고, ImGui의 `About Crystal Viewer` 표시 함수가 Phase 정보를 직접 소유한다.

적용 규칙:

- 현재 구현에서는 `App::renderAboutPopup()` 안에 Phase 표시 문자열을 직접 기록한다.
- 표시 항목은 현재 Phase, Phase 상태, `BUILD_TARGET`, Phase title, 계획서 버전, update date, summary를 기본으로 한다.
- 리팩터링 결과 `renderAboutPopup()`을 더 이상 사용하지 않으면, 동일한 역할을 하는 About dialog/panel renderer에서 같은 정보를 직접 표시한다.
- 각 Phase 완료 시 해당 About renderer의 Phase 정보 블록을 갱신한 뒤 `BUILD_TARGET=web` 빌드와 Docker `/workbench` 테스트를 수행한다.
- Docker 테스트 명령 `docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4` 실행 후 `http://localhost:3000/workbench`에서 About 창의 Phase 표시값이 문서와 일치하는지 확인한다.
- 이후 Phase별 세부계획서에는 "About Phase 정보 갱신"과 "About 창 Phase 표시 확인"을 작업 항목과 완료 기준에 포함한다.

### 2.6 Phase 평가문서 수동 검증 원칙

각 Phase 종료 후 작성하는 평가문서는 11.6절의 "전체 기능 수동 확인 체크리스트"를 공통 기준으로 사용한다. 11.6절은 Phase 1 결과 평가서 8.1~8.12에서 확정한 수동 테스트 항목을 원본 기준으로 삼는다. Phase별 변경 범위가 작더라도 전체 기능 체크리스트를 함께 포함하여, 리팩터링 과정에서 의도하지 않은 메뉴/host/UI 회귀가 누적되지 않도록 한다.

적용 규칙:

- 각 Phase 평가문서에는 Phase 1 결과 평가서의 `수동 확인 공통 조건`, `공통 UI 및 Viewer`, `File`, `Build`, `Edit`, `Measurement`, `Data`, `Utilities`, `Settings`, `Windows/Layout`, `VSCode Extension 수동 확인`, `수동 확인 결과 기록란` 항목 구성을 그대로 포함한다.
- 항목명과 순서는 Phase 1 결과 평가서의 수동 테스트 항목을 기준으로 하며, `About`의 Phase 번호와 `Build target`, 수행일, 수행자, 결과 기록만 해당 Phase 기준으로 갱신한다.
- Phase에서 직접 수정한 기능 영역은 필수 확인으로 표시하고, 직접 수정하지 않은 영역도 최소 smoke 항목으로 남긴다.
- 수동 확인을 수행하지 못한 항목은 삭제하지 않고 체크박스 미선택 상태와 결과 기록란의 `미수행`으로 기록한다.
- 평가문서에는 수행일, 수행자, web `/workbench` HTTP smoke, web `/workbench` 전체 기능 UI 확인, VSCode Extension package/install 확인, VSCode Extension 전체 기능 UI 확인, 제외 항목, 발견 이슈, Phase 회귀 판정 기록란을 둔다.
- 실패 항목은 다음 Phase 착수 전 해결 대상인지, 후속 Phase에서 처리할 known issue인지 구분한다.
- 이후 Phase별 세부계획서에는 "평가문서에 11.6절 전체 기능 수동 확인 체크리스트 반영"을 완료 기준에 포함한다.

## 3. 현재 구조 진단

### 3.1 주요 결합 지점

- `src/app.cpp`

  - DockSpace 구성, 메뉴 렌더링, window visibility flag, layout preset, focus request, progress popup, 설정 저장/복원이 한 파일에 집중되어 있다.
  - File, Edit, Build, Measurement, Data, Utilities, Settings, Windows 메뉴의 ImGui 코드와 기능 호출이 같은 함수에 섞여 있다.
  - `WB_VSCODE_EXTENSION`에 따라 기본 font size와 File import 메뉴 노출이 달라진다.
- `src/main.cpp`

  - GLFW, ImGui, Emscripten runtime, App lifecycle bootstrap을 담당한다.
  - `WB_VSCODE_EXTENSION`일 때만 `_onBrowserResize` export와 `g_window` resize bridge를 포함한다.
  - 리팩터링 중 bootstrap 순서와 exported symbol 계약을 반드시 보존해야 한다.
- `src/file_loader.cpp`

  - 브라우저 파일 선택, WASM FS chunk write, import routing, background thread, parser apply callback, export, warning popup 렌더링이 한 클래스에 섞여 있다.
  - `download_text_file`은 runtime에서 `window.vscodeApi.postMessage`를 먼저 시도하고, 없으면 browser Blob download fallback을 사용한다.
  - `post_xsf_to_api`는 Next.js `/api/integrate-xsf` bridge와 parent/opener `postMessage` 계약에 연결된다.
- `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h`

  - atom/bond/cell 편집, builder, BZ plot, measurement, charge density bridge, renderer bridge, ModelTree 동기화, ImGui window wrapper가 한 facade에 많이 모여 있다.
  - 이미 `atoms/domain`, `atoms/infrastructure`, `atoms/ui`가 일부 분리되어 있으나, UI 폴더가 목표인 `src/ui`가 아니라 `src/atoms/ui` 아래에 있고 상위 facade의 책임이 크다.
- `src/vtk_viewer.cpp`, `src/vtk_viewer.h`

  - VTK 렌더링 엔진, ImGui viewer window, toolbar 호출, mouse input bridge, measurement picking이 섞여 있다.
- `src/model_tree.cpp`, `src/mesh_detail.cpp`, `src/mesh_group_detail.cpp`, `src/toolbar.cpp`

  - ImGui UI와 MeshManager/VtkViewer/AtomsTemplate 기능 호출이 직접 결합되어 있다.
- `src/font_manager.cpp`

  - font atlas 관리와 icon preview ImGui 대량 렌더링 코드가 함께 있다. icon preview는 개발용 UI로 분리한다.

### 3.2 빌드 구조 주의점

루트 `CMakeLists.txt`는 컨테이너 내부 경로인 `webassembly/src/...`를 기준으로 source file을 나열한다. `build-wasm-windows.bat`는 기본 `SRC_DIR=src`를 `/work/webassembly/src`로 마운트한다. 따라서 실제 파일 이동은 로컬 `src`에서 수행하되, CMake source list는 컨테이너 내부의 `webassembly/src/...` 경로 기준으로 함께 갱신해야 한다.

## 4. 빌드 타깃 및 Host 계약

### 4.1 현재 빌드 타깃 계약

| 항목                       | `BUILD_TARGET=web`                                      | `BUILD_TARGET=vscode`                                 |
| -------------------------- | --------------------------------------------------------- | ------------------------------------------------------- |
| 스크립트 설정              | `PTHREADS_OPT=ON`                                       | `PTHREADS_OPT=OFF`                                    |
| CMake 정의                 | `WB_USE_PTHREADS=1`, `WB_VSCODE_EXTENSION=0`          | `WB_USE_PTHREADS=0`, `WB_VSCODE_EXTENSION=1`        |
| Emscripten pthread         | `-sUSE_PTHREADS=1`, `-sSHARED_MEMORY=1`, `-pthread` | `-sUSE_PTHREADS=0`                                    |
| JS module 형태             | `-sMODULARIZE=1`, `-sEXPORT_NAME='createViewer'`      | non-modular,`callMain` runtime method                 |
| exported functions         | `_main`, `_malloc`, `_free`                         | `_main`, `_malloc`, `_free`, `_onBrowserResize` |
| exported runtime methods   | `FS`, `WORKERFS`                                      | `FS`, `WORKERFS`, `callMain`                      |
| 기본 font preset           | Large                                                     | Small                                                   |
| File > Open Structure File | 표시                                                      | 숨김                                                    |
| resize bridge              | Next.js host resize와 ImGui/Viewer frame 흐름에 의존      | JS host가`_onBrowserResize(w,h)` 호출 가능            |

### 4.2 Web/Next.js host 계약

`app/workbench/page.tsx`는 web build 산출물에 대해 다음 계약을 기대한다.

- `/wasm/VTK-Workbench.js`가 `createViewer(config)`를 전역으로 제공한다.
- `createViewer(config)`는 Promise로 module instance를 반환한다.
- module instance는 `FS`, `WORKERFS`, `_malloc`, `_free`, `HEAPU8`를 사용할 수 있어야 한다.
- host는 `window.VtkModule = module`로 저장한 뒤 `module.initIdbfs()`를 호출한다.
- 외부 page 또는 parent/opener는 `postMessage`로 XSF text, URL, ArrayBuffer payload를 전달할 수 있다.

### 4.3 VSCode/WebView host 계약

현재 VSCode/WebView build의 핵심 계약은 다음이다.

- `_onBrowserResize`가 export되어 host JS가 canvas 크기 변경을 C++/GLFW/ImGui에 전달할 수 있다.
- `main.cpp`의 `g_window`는 VSCode resize callback에서만 사용된다.
- 기본 font preset은 Small이다.
- File 메뉴의 `Open Structure File`은 숨긴다.
- 파일 선택과 전달은 extension host가 담당한다.
- export는 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 우선 사용한다.

### 4.4 외부 VSCode extension이 web 산출물을 embedding하는 경우

외부 extension이 `BUILD_TARGET=web` 산출물을 직접 WebView에 embedding하는 경우도 고려한다.

- web build는 계속 `createViewer(config)` bootstrap 방식을 유지한다.
- export는 compile-time `WB_VSCODE_EXTENSION`에 의존하지 않고 runtime의 `window.vscodeApi` 탐지로 동작해야 한다.
- import는 host가 MemFS에 파일을 쓰고 `handleStructureFile(fileName)` 또는 `loadArrayBuffer(fileName, true)`를 호출할 수 있어야 한다.
- resize는 `_onBrowserResize`가 없으므로 host가 canvas 크기를 먼저 맞추고, Viewer/ImGui frame이 기존 web 방식으로 따라가도록 유지한다.
- web build에서 `Open Structure File` 메뉴가 보이는 현재 동작은 유지한다. extension embedding에서 숨김이 필요하면 compile-time macro가 아니라 runtime host capability 기반 정책으로 별도 변경한다.

### 4.5 보존할 embind API

다음 embind 이름은 리팩터링 중 변경하지 않는다.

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

## 5. 목표 디렉터리 구조

```text
src/
  platform/
    build_profile.h
    host_capabilities.h
    emscripten_runtime.h/cpp
    vscode_webview_bridge.h/cpp
    browser_host_bridge.h/cpp

  ui/
    app_shell/
    menu/
    dialogs/
    windows/
    widgets/
    file/
    edit/
    build/
    measurement/
    data/
    utilities/
    settings/
    viewer/
    fonts/
    icons/

  file/
    application/
    domain/
    infrastructure/

  edit/
    application/
    domain/

  build/
    application/
    domain/

  measurement/
    application/
    domain/
    infrastructure/

  data/
    application/
    domain/
    infrastructure/

  utilities/
    application/
    brillouin_zone/

  settings/
    application/
    domain/
    infrastructure/

  windows/
    application/
    domain/

  viewer/
    application/
    infrastructure/

  mesh/
    application/
    domain/
    infrastructure/

  atoms/
    domain/
    infrastructure/

  common/
  config/
  enum/
  macro/
```

설계 의도:

- `src/ui`는 ImGui를 알고, 기능 command/service를 호출한다.
- `src/file`, `src/edit`, `src/build`, `src/measurement`, `src/data`, `src/utilities`, `src/settings`, `src/windows`는 메뉴에 대응되는 기능 모듈이다.
- `src/platform`은 compile-time build profile과 runtime host bridge를 담당한다.
- `src/viewer`, `src/mesh`, `src/atoms`는 여러 메뉴 기능이 공유하는 하위 도메인과 인프라 모듈이다.
- `src/common`, `src/config`, `src/enum`, `src/macro`는 기존 공통 영역으로 유지하되, enum은 가능한 한 각 기능 내부 enum으로 점진 이동한다.

## 6. 의존성 규칙

### 6.1 기본 계층 방향

기능 모듈 내부의 기본 의존성 방향은 다음과 같이 설명한다.

```text
UI > Application > Domain > Infrastructure
```

여기서 `>`는 왼쪽 계층이 오른쪽 계층의 공개 contract를 사용해 작업을 위임한다는 의미이다. 사용자의 입력은 UI에서 시작해 Application use case로 전달되고, Application은 Domain model/command/rule을 사용하며, 외부 시스템 접근이 필요한 경우 Infrastructure adapter를 통해 현재 코드베이스의 concrete 구현과 연결된다.

다만 SOLID의 DIP를 지키기 위해 `Domain > Infrastructure`는 domain 코드가 concrete infrastructure header를 직접 include한다는 뜻이 아니다. 정확한 규칙은 다음과 같다.

- Runtime 호출 흐름: `UI -> Application -> Domain -> Infrastructure adapter`
- Compile-time include 방향: `UI -> Application`, `Application -> Domain`, `Infrastructure -> Application/Domain contract`
- Domain은 순수 rule/model/command를 소유하고, concrete Infrastructure에는 직접 의존하지 않는다.
- Infrastructure는 Domain model과 Application interface를 구현하거나 소비하는 adapter이다.
- Composition root는 concrete infrastructure 객체를 만들고 Application에 주입할 수 있다.

각 계층의 의미와 역할:

| 계층           | 의미                                                     | 주요 역할                                                                                                                                                                                                                    | 이 프로젝트의 예                                                                                                                                                   |
| -------------- | -------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| UI             | 사용자가 보는 화면과 입력 이벤트를 다루는 표현 계층      | ImGui window, menu, panel, popup을 그리고 사용자 입력을 Application use case 호출로 변환한다. UI는 화면 상태와 표시 형식을 다루며 업무 규칙을 직접 처리하지 않는다.                                                          | `src/ui/menu/main_menu_bar.cpp`, `src/ui/edit/atom_editor_panel.cpp`, `src/ui/file/structure_import_dialogs.cpp`                                             |
| Application    | 사용자의 의도를 기능 단위 use case로 실행하는 조정 계층  | UI에서 받은 요청을 해석하고, Domain model/command를 만들거나 검증하며, 필요한 port/interface를 통해 Infrastructure 작업을 요청한다. 트랜잭션, 권한, 흐름 제어, focus/window action 같은 application-level policy를 담당한다. | `src/edit/application/edit_actions.cpp`, `src/file/application/structure_import_service.cpp`, `src/measurement/application/measurement_service.cpp`          |
| Domain         | 기능의 핵심 규칙과 순수 상태를 표현하는 업무 계층        | atom selection, bond edit command, cell vector edit, measurement 계산처럼 UI나 VTK 없이도 설명되는 규칙과 데이터를 소유한다. 외부 시스템, ImGui, Emscripten, singleton에 의존하지 않는다.                                    | `src/edit/domain/atom_selection.cpp`, `src/measurement/domain/measurement_calculator.cpp`, `src/data/domain/grid_display_settings.h`                         |
| Infrastructure | 외부 시스템과 기존 concrete 구현에 연결하는 adapter 계층 | VTK, Emscripten FS, browser/VSCode bridge, legacy singleton, parser, renderer 같은 구체 구현을 감싼다. Application이 정의한 interface를 구현하거나, Domain/Application model을 concrete API 호출로 변환한다.                 | `src/edit/infrastructure/atoms_template_edit_gateway.cpp`, `src/file/infrastructure/wasm_file_system.cpp`, `src/viewer/infrastructure/vtk_render_engine.cpp` |

계층별 책임 예시:

- UI는 `ImGui::MenuItem("Atoms")` 클릭을 감지하고 `EditActions::openSection(EditSection::Atoms)`만 호출한다.
- Application은 `openSection()` 요청을 받아 window 표시, focus 예약, editor section 요청을 조정한다.
- Domain은 atom/bond/cell 편집에 필요한 command, selection, validation rule을 표현한다.
- Infrastructure는 전환기 동안 `AtomsTemplate::Instance()`나 `VtkViewer::Instance()` 같은 기존 concrete 객체 호출을 대신 수행한다.

예시:

```text
src/ui/edit/atom_editor_panel.cpp
  -> src/edit/application/atom_edit_service.h
    -> src/edit/domain/atom_edit_model.h
    -> IAtomEditGateway interface
      <- src/edit/infrastructure/atoms_template_edit_gateway.cpp
```

이 예시에서 UI는 infrastructure를 알지 않고, Application은 `IAtomEditGateway` 같은 작은 contract만 알고, concrete legacy 호출은 Infrastructure에 갇힌다.

### 6.2 계층별 허용 의존성

#### UI

허용:

- `src/ui/*` -> `src/<feature>/application/*`
- `src/ui/*` -> `src/<feature>/domain/*` 중 UI 표시와 command 생성에 필요한 순수 DTO/model
- `src/ui/*` -> `src/windows/application/*`
- `src/ui/*` -> `src/settings/application/*`
- `src/ui/*` -> `src/platform/*` 중 build profile, menu visibility policy, host capability처럼 UI 정책 결정에 필요한 얇은 조회 API
- `src/ui/*` -> ImGui, icon/font UI helper

금지:

- `src/ui/*` -> `src/<feature>/infrastructure/*`
- `src/ui/*` -> legacy singleton concrete header 직접 참조
- `src/ui/*`에서 VTK actor, Emscripten FS, `EM_ASM`, `EM_JS` 직접 호출

#### Application

허용:

- `src/<feature>/application/*` -> 같은 feature의 `domain/*`
- `src/<feature>/application/*` -> application이 정의한 port/interface
- `src/<feature>/application/*` -> 공통 순수 타입, result, error, id type
- `src/<feature>/application/*` -> 다른 feature의 application facade는 필요한 경우에만 제한적으로 허용한다.

금지:

- `src/<feature>/application/*` -> ImGui
- `src/<feature>/application/*` -> concrete VTK/Emscripten/Browser/VSCode API
- `src/<feature>/application/*` -> `src/<feature>/infrastructure/*` concrete class 직접 include
- `src/<feature>/application/*` -> `App::Instance()`, `VtkViewer::Instance()`, `AtomsTemplate::Instance()` 직접 호출

#### Domain

허용:

- `src/<feature>/domain/*` -> 같은 feature domain 파일
- `src/<feature>/domain/*` -> `src/common/*`의 순수 유틸리티와 값 타입
- `src/<feature>/domain/*` -> 표준 라이브러리

금지:

- `src/<feature>/domain/*` -> `src/ui/*`
- `src/<feature>/domain/*` -> ImGui
- `src/<feature>/domain/*` -> `src/platform/*`
- `src/<feature>/domain/*` -> concrete Infrastructure
- `src/<feature>/domain/*` -> legacy singleton
- `src/<feature>/domain/*` -> VTK/Emscripten/browser API

#### Infrastructure

허용:

- `src/<feature>/infrastructure/*` -> 같은 feature의 `application` port/interface
- `src/<feature>/infrastructure/*` -> 같은 feature의 `domain` model
- `src/<feature>/infrastructure/*` -> concrete external API 또는 legacy 구현
- `src/<feature>/infrastructure/*` -> `src/platform/*`의 runtime bridge
- `src/viewer/infrastructure/*` -> VTK
- `src/file/infrastructure/*` -> Emscripten FS, browser file dialog, host export bridge

금지:

- Infrastructure가 UI widget을 직접 렌더링하는 것
- Infrastructure가 메뉴 표시 정책을 소유하는 것
- Infrastructure adapter가 불필요하게 여러 feature singleton을 동시에 직접 조작하는 것

### 6.3 특수 디렉터리와의 관계

#### `src/platform`

역할:

- compile-time build profile과 runtime host capability를 담당한다.
- `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION`, `EMSCRIPTEN_KEEPALIVE`, `EM_JS`, `EM_ASM`, browser/VSCode bridge는 이 계층 또는 feature infrastructure에 둔다.

허용 관계:

- `src/ui/*`는 menu visibility, host capability 표시, build profile 조회를 위해 `src/platform`의 얇은 read-only API를 사용할 수 있다.
- `src/<feature>/infrastructure/*`는 Emscripten/Browser/VSCode concrete bridge 사용을 위해 `src/platform`을 사용할 수 있다.
- composition root 또는 bootstrap은 `src/platform`을 사용해 concrete adapter를 구성할 수 있다.

금지 관계:

- `src/<feature>/domain/*`은 `src/platform`에 의존하지 않는다.
- `src/<feature>/application/*`은 가능한 한 `src/platform`에 직접 의존하지 않고, 필요한 정보는 policy/interface로 주입받는다.

#### `src/common`

역할:

- 계층과 feature를 넘나드는 순수 유틸리티와 값 타입을 둔다.
- 예: 문자열 처리, 수학 보조 함수, 공통 result/error type, id wrapper.

허용 관계:

- UI, Application, Domain, Infrastructure 모두 `src/common`의 순수 타입과 함수에 의존할 수 있다.

금지 관계:

- `src/common`은 UI, Application, Domain, Infrastructure, Platform의 concrete 코드에 의존하지 않는다.
- `src/common`에는 ImGui, VTK, Emscripten, browser API를 넣지 않는다.

#### `src/config`

역할:

- build/runtime 공통 설정, logging 설정, compile option 관련 상수를 둔다.

허용 관계:

- 모든 계층에서 필요한 최소 config header를 include할 수 있다.
- logging macro 또는 logging config처럼 전역성이 강한 코드는 기존 호환을 위해 허용한다.

주의:

- feature별 업무 규칙은 `src/config`가 아니라 해당 feature의 `domain` 또는 `application`으로 이동한다.
- host profile 정책은 `src/config`보다 `src/platform`에 둔다.

#### `src/enum`

역할:

- 현재는 여러 feature가 공유하는 enum을 보관한다.
- 리팩터링 후에는 가능한 한 enum을 owning feature의 `domain` 또는 `application`으로 이동한다.

허용 관계:

- 전환기에는 모든 계층에서 기존 `src/enum`을 include할 수 있다.

목표:

- UI 전용 enum은 `src/ui` 또는 관련 UI component로 이동한다.
- 업무/domain enum은 `src/<feature>/domain`으로 이동한다.
- application request enum은 `src/<feature>/application`으로 이동한다.
- viewer/rendering enum은 `src/viewer` 또는 `src/mesh`의 소유 계층으로 이동한다.

#### `src/macro`

역할:

- 기존 singleton, pointer helper 등 프로젝트 공통 macro를 둔다.

허용 관계:

- 전환기에는 기존 singleton 유지가 필요한 class에서 `src/macro` 사용을 허용한다.

목표:

- 새 feature/domain/application 코드에는 singleton macro 사용을 추가하지 않는다.
- 새 코드는 constructor injection 또는 composition root wiring을 우선한다.
- 기존 singleton macro 사용은 compatibility facade에 남기고 점진 축소한다.

### 6.4 요약 규칙

```text
허용되는 주 흐름:
src/ui
  -> src/<feature>/application
    -> src/<feature>/domain
      -> infrastructure port/interface
        <- src/<feature>/infrastructure concrete adapter

cross-cutting:
src/platform: UI policy, bootstrap, infrastructure host bridge에서 사용
src/common: 모든 계층이 사용할 수 있는 순수 공통 타입/함수
src/config: 최소 전역 설정과 logging 설정
src/enum: 전환기 공유 enum, 점진적으로 feature 소유로 이동
src/macro: legacy singleton 호환용, 새 코드 추가 지양
```

### 6.5 전환기 예외

- 기존 singleton은 한 번에 제거하지 않는다.
- 초기에는 `LegacyAtomsTemplateAdapter`, `LegacyFileLoaderAdapter`, `LegacyVtkViewerAdapter`처럼 기존 singleton 호출을 감싸는 adapter를 둔다.
- 새 UI는 adapter의 작은 인터페이스만 의존하고, adapter 내부에서만 기존 singleton을 호출한다.
- `WB_VSCODE_EXTENSION`은 전환기 동안 기존 위치에 남길 수 있으나, 이동 시 platform/bootstrap/policy 계층으로만 옮긴다.

## 7. 기능별 목표 설계

### 7.1 Platform/Host 계층

목표:

- compile-time build profile과 runtime host capability를 분리한다.
- `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION`, `EMSCRIPTEN_KEEPALIVE`, `EM_JS`, `EM_ASM` 사용 위치를 platform/infrastructure 계층으로 모은다.
- web build와 vscode build의 bootstrap/export 계약을 명확히 보존한다.

주요 산출물:

- `src/platform/build_profile.h`
- `src/platform/host_capabilities.h`
- `src/platform/emscripten_runtime.h/cpp`
- `src/platform/vscode_webview_bridge.h/cpp`
- `src/platform/browser_host_bridge.h/cpp`
- `src/file/infrastructure/host_export_bridge.h/cpp`
- `src/file/infrastructure/host_import_bridge.h/cpp`

### 7.2 UI 계층

대상:

- `src/app.cpp`의 `renderDockSpaceAndMenu()`, `renderImGuiWindows()`
- `src/atoms/ui/*`
- `src/model_tree.cpp`
- `src/mesh_detail.cpp`
- `src/mesh_group_detail.cpp`
- `src/toolbar.cpp`
- `src/test_window.cpp`
- `src/custom_ui.*`
- `src/vtk_viewer.cpp`의 ImGui window wrapper와 popup 코드
- `src/file_loader.cpp`의 modal popup 코드
- `src/font_manager.cpp`의 icon preview 코드

목표:

- ImGui 호출을 `src/ui` 아래로 모은다.
- 각 UI component는 상태를 직접 소유하기보다 view model 또는 feature service를 통해 읽고 쓴다.
- 메뉴 렌더링은 `src/ui/menu`에 두고, 메뉴 항목은 command 객체나 action facade만 호출한다.
- build profile에 따른 메뉴 노출 정책은 `MenuVisibilityPolicy`로 이동한다.

주요 산출물:

- `src/ui/app_shell/app_shell.h/cpp`
- `src/ui/app_shell/dockspace_host.h/cpp`
- `src/ui/menu/main_menu_bar.h/cpp`
- `src/ui/menu/menu_visibility_policy.h/cpp`
- `src/ui/dialogs/about_dialog.h/cpp`
- `src/ui/dialogs/progress_dialog.h/cpp`
- `src/ui/windows/window_renderer.h/cpp`
- `src/ui/viewer/viewer_window.h/cpp`
- `src/ui/viewer/background_color_dialog.h/cpp`
- `src/ui/file/structure_import_dialogs.h/cpp`
- `src/ui/file/export_warning_dialog.h/cpp`

### 7.3 File 기능

현재 메뉴 항목:

- Open Structure File
- Export Structure: XSF, CIF, MOL
- Integrate XSF는 주석 처리되어 있으나 향후 File 기능으로 유지

목표:

- browser file dialog, WASM FS, parser routing, import transaction, export를 분리한다.
- format별 parser와 exporter를 registry 방식으로 관리해 포맷 추가 시 기존 switch 변경을 최소화한다.
- UI popup은 `src/ui/file`, 파일 기능은 `src/file`에 둔다.
- export/import host bridge는 runtime capability 기반으로 유지한다.

주요 산출물:

- `src/file/application/file_actions.h/cpp`
- `src/file/application/structure_import_service.h/cpp`
- `src/file/application/structure_export_service.h/cpp`
- `src/file/application/import_transaction.h/cpp`
- `src/file/application/file_format_registry.h/cpp`
- `src/file/infrastructure/emscripten_file_dialog.h/cpp`
- `src/file/infrastructure/wasm_file_system.h/cpp`
- `src/file/infrastructure/mesh_file_loader.h/cpp`
- `src/file/infrastructure/host_export_bridge.h/cpp`
- `src/file/infrastructure/host_import_bridge.h/cpp`
- `src/file/infrastructure/structure_parsers/*`
- `src/file/domain/structure_file_format.h`
- `src/file/domain/export_format.h`

보존 조건:

- `download_text_file`의 VSCode postMessage 우선, browser download fallback 순서를 유지한다.
- `post_xsf_to_api`의 `/api/integrate-xsf` POST와 parent/opener postMessage 계약을 유지한다.
- embind 함수 이름을 변경하지 않는다.

### 7.4 Edit 기능

현재 메뉴 항목:

- Atoms
- Bonds
- Cell

목표:

- atom/bond/cell 편집 command를 `src/edit`에 둔다.
- edit UI는 `src/ui/edit`에 두고, domain mutation은 `EditService`를 통해 수행한다.
- `AtomsTemplate::RequestEditorSection()`은 전환기 wrapper로 유지하고, 최종적으로 `EditActions`가 section focus와 edit service를 분리한다.

주요 산출물:

- `src/edit/application/edit_actions.h/cpp`
- `src/edit/application/atom_edit_service.h/cpp`
- `src/edit/application/bond_edit_service.h/cpp`
- `src/edit/application/cell_edit_service.h/cpp`
- `src/edit/domain/atom_selection.h`
- `src/edit/domain/edit_result.h`
- `src/ui/edit/atom_editor_panel.h/cpp`
- `src/ui/edit/bond_editor_panel.h/cpp`
- `src/ui/edit/cell_info_panel.h/cpp`

### 7.5 Build 기능

현재 메뉴 항목:

- Add atoms
- Bravais Lattice Templates

목표:

- 원자 추가와 Bravais lattice template 생성을 `src/build`에 둔다.
- Periodic Table과 Bravais Lattice ImGui panel은 `src/ui/build`로 이동한다.
- element database, crystal system, crystal structure 같은 공통 atomistic domain은 `src/atoms/domain`에 유지하거나 `src/build/domain`으로 이동할지 파일별로 판단한다.

주요 산출물:

- `src/build/application/build_actions.h/cpp`
- `src/build/application/atom_creation_service.h/cpp`
- `src/build/application/bravais_lattice_service.h/cpp`
- `src/build/domain/bravais_lattice_template.h`
- `src/ui/build/periodic_table_panel.h/cpp`
- `src/ui/build/bravais_lattice_panel.h/cpp`

### 7.6 Measurement 기능

현재 메뉴 항목:

- Distance
- Angle
- Dihedral
- Geometric Center
- Center of Mass

목표:

- measurement mode 상태, atom picking workflow, 계산 로직, overlay actor spec을 `src/measurement`로 이동한다.
- ImGui overlay는 `src/ui/measurement`에 둔다.
- VTK actor 생성과 표시 갱신은 `IMeasurementOverlayRenderer` 같은 작은 인터페이스 뒤로 숨긴다.

주요 산출물:

- `src/measurement/domain/measurement_mode.h`
- `src/measurement/domain/measurement_item.h`
- `src/measurement/domain/measurement_calculator.h/cpp`
- `src/measurement/application/measurement_service.h/cpp`
- `src/measurement/application/measurement_actions.h/cpp`
- `src/measurement/infrastructure/vtk_measurement_overlay_renderer.h/cpp`
- `src/ui/measurement/measurement_menu_state.h`
- `src/ui/measurement/measurement_overlay_panel.h/cpp`

### 7.7 Data 기능

현재 메뉴 항목:

- Isosurface
- Surface
- Volumetric
- Plane
- Magnetization Arrow

목표:

- charge density, grid data, isosurface/surface/volume/slice/magnetization arrow 기능을 `src/data`로 모은다.
- `ChargeDensityUI`의 ImGui panel은 `src/ui/data`로 이동한다.
- renderer는 `data/infrastructure`에 두고, UI는 renderer 구현을 직접 알지 않게 한다.

주요 산출물:

- `src/data/application/data_actions.h/cpp`
- `src/data/application/charge_density_service.h/cpp`
- `src/data/application/slice_view_service.h/cpp`
- `src/data/application/magnetization_arrow_service.h/cpp`
- `src/data/domain/charge_density_grid.h`
- `src/data/domain/grid_display_settings.h`
- `src/data/infrastructure/charge_density_renderer.h/cpp`
- `src/data/infrastructure/magnetization_arrow_renderer.h/cpp`
- `src/ui/data/charge_density_panel.h/cpp`
- `src/ui/data/slice_viewer_panel.h/cpp`
- `src/ui/data/magnetization_arrow_panel.h/cpp`

### 7.8 Utilities 기능

현재 메뉴 항목:

- Brillouin Zone

목표:

- BZ plot 관련 action과 controller를 `src/utilities/brillouin_zone`에 둔다.
- UI panel은 `src/ui/utilities`로 이동한다.
- `special_points`, `BZPlotController`, `BZPlotLayer`는 Build와 분리해 Utilities 기능으로 소유권을 명확히 한다.

주요 산출물:

- `src/utilities/application/utilities_actions.h/cpp`
- `src/utilities/brillouin_zone/bz_plot_service.h/cpp`
- `src/utilities/brillouin_zone/special_points.h`
- `src/utilities/brillouin_zone/bz_plot_layer.h/cpp`
- `src/ui/utilities/brillouin_zone_panel.h/cpp`

### 7.9 Settings 기능

현재 메뉴 항목:

- Node Tooltip
- Viewer FPS Overlay
- Style: Dark, Light, Classic
- Background Color
- Font Size: small, medium, large
- Full Screen

목표:

- UI style, font size, node tooltip, FPS overlay, background color, full screen command를 `src/settings`에 둔다.
- ImGui style 적용 코드와 browser localStorage/IDBFS 접근을 분리한다.
- `WB_VSCODE_EXTENSION`에 따른 default font preset은 `DefaultUiSettingsProvider` 또는 `BuildProfile` 기반 policy로 옮긴다.

주요 산출물:

- `src/settings/application/settings_actions.h/cpp`
- `src/settings/application/ui_style_service.h/cpp`
- `src/settings/application/viewer_settings_service.h/cpp`
- `src/settings/application/default_ui_settings_provider.h/cpp`
- `src/settings/domain/color_style.h`
- `src/settings/domain/font_size_preset.h`
- `src/settings/infrastructure/browser_settings_store.h/cpp`
- `src/settings/infrastructure/idbfs_imgui_settings_store.h/cpp`
- `src/ui/settings/settings_menu.h/cpp`
- `src/ui/settings/background_color_dialog.h/cpp`

### 7.10 Windows 기능

현재 메뉴 항목:

- Viewer
- Model Tree
- Created Atoms
- Bonds Management
- Cell Information
- Periodic Table
- Crystal Templates
- Brillouin Zone Plot
- Charge Density Viewer
- 2D Slice Viewer
- Magnetization Arrow Viewer
- Full Dockspace
- Layout 1, Layout 2, Layout 3, Reset

목표:

- window visibility, focus request, layout preset, persisted window state를 `src/windows`에 둔다.
- `App`의 `m_bShow...` flag를 `WindowState` 또는 `WindowRegistry`로 이동한다.
- `src/ui/windows/window_menu.h/cpp`는 registry를 읽어 checkbox와 layout button만 그린다.

주요 산출물:

- `src/windows/domain/window_id.h`
- `src/windows/domain/window_state.h/cpp`
- `src/windows/application/window_registry.h/cpp`
- `src/windows/application/window_actions.h/cpp`
- `src/windows/application/layout_preset_service.h/cpp`
- `src/windows/application/focus_service.h/cpp`
- `src/ui/windows/window_menu.h/cpp`
- `src/ui/windows/window_host.h/cpp`

### 7.11 Viewer, Mesh, 공통 UI

목표:

- `VtkViewer::Render()`의 ImGui window code를 `ViewerWindow`로 이동하고, VTK render engine은 `src/viewer/infrastructure`에 둔다.
- `Toolbar`를 `src/ui/viewer`로 이동하고 command 호출을 service로 바꾼다.
- `ModelTree`, `MeshDetail`, `MeshGroupDetail`의 ImGui code를 `src/ui/windows` 또는 `src/ui/data`로 이동한다.
- `FontManager`에서 icon preview window를 `src/ui/icons`로 분리한다.
- `src/icon`은 `src/ui/icons`로 이동한다.

## 8. 파일 이동 및 분리 후보

| 현재 파일                                                   | 목표 위치                                                                                               | 작업 방식                                                                            |
| ----------------------------------------------------------- | ------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------ |
| `src/main.cpp`                                            | `src/platform`, 얇은 bootstrap 유지                                                                   | 초기화 순서와`_onBrowserResize` export 계약을 보존하며 platform helper로 분리한다. |
| `src/app.h/cpp`                                           | `src/ui/app_shell`, `src/windows`, `src/settings`, 얇은 `src/app.*`                             | App은 composition root와 lifecycle만 남긴다.                                         |
| `src/bind_function.cpp`                                   | 유지 또는`src/platform/wasm_bindings.cpp`                                                             | embind 함수 이름은 유지하고 구현체만 새 service로 위임한다.                          |
| `src/file_loader.h/cpp`                                   | `src/file/application`, `src/file/infrastructure`, `src/ui/file`                                  | popup, dialog, import/export service, WASM FS adapter, host bridge를 분리한다.       |
| `src/atoms/ui/periodic_table_ui.*`                        | `src/ui/build/periodic_table_panel.*`                                                                 | ImGui code만 이동하고 service 호출로 변경한다.                                       |
| `src/atoms/ui/bravais_lattice_ui.*`                       | `src/ui/build/bravais_lattice_panel.*`                                                                | Bravais domain/service와 UI를 분리한다.                                              |
| `src/atoms/ui/atom_editor_ui.*`                           | `src/ui/edit/atom_editor_panel.*`                                                                     | atom edit command 호출 방식으로 변경한다.                                            |
| `src/atoms/ui/bond_ui.*`                                  | `src/ui/edit/bond_editor_panel.*`                                                                     | bond edit service와 연결한다.                                                        |
| `src/atoms/ui/cell_info_ui.*`                             | `src/ui/edit/cell_info_panel.*`                                                                       | cell edit service와 연결한다.                                                        |
| `src/atoms/ui/charge_density_ui.*`                        | `src/ui/data/*`, `src/data/application/*`                                                           | UI state와 data service를 분리한다.                                                  |
| `src/atoms/ui/bz_plot_ui.*`                               | `src/ui/utilities/brillouin_zone_panel.*`                                                             | BZ service를`src/utilities`로 분리한다.                                            |
| `src/atoms/atoms_template.h/cpp`                          | `src/atoms/domain`, `src/build`, `src/edit`, `src/measurement`, `src/data`, `src/utilities` | 전환기 facade를 유지하며 기능별로 책임을 추출한다.                                   |
| `src/vtk_viewer.h/cpp`                                    | `src/viewer/infrastructure`, `src/ui/viewer`                                                        | VTK engine과 ImGui viewer window를 분리한다.                                         |
| `src/toolbar.h/cpp`                                       | `src/ui/viewer/toolbar.*`, 관련 command는 `src/viewer/application`                                  | toolbar는 UI, 실제 명령은 service로 이동한다.                                        |
| `src/model_tree.h/cpp`                                    | `src/ui/windows/model_tree_window.*`, domain은 `src/mesh` 또는 `src/windows`                      | tree UI와 model mutation을 분리한다.                                                 |
| `src/mesh_detail.h/cpp`                                   | `src/ui/data/mesh_detail_panel.*`, `src/mesh/application`                                           | mesh property edit service로 변경한다.                                               |
| `src/mesh_group_detail.h/cpp`                             | `src/ui/data/mesh_group_detail_panel.*`                                                               | MeshGroup 조회/수정 service를 도입한다.                                              |
| `src/font_manager.h/cpp`                                  | `src/ui/fonts`, `src/ui/icons`, `src/settings/application`                                        | font loading과 icon preview window를 분리한다.                                       |
| `src/icon/*`                                              | `src/ui/icons/*`                                                                                      | include 경로를 일괄 갱신한다.                                                        |
| `src/atoms/infrastructure/file_io_manager.*`, parser류    | `src/file/infrastructure/structure_parsers` 또는 `src/atoms/infrastructure` 유지                    | parser가 atom domain에 강하게 묶인 부분을 확인한 뒤 이동한다.                        |
| `src/atoms/infrastructure/charge_density_renderer.*`      | `src/data/infrastructure`                                                                             | Data 기능 renderer로 소유권을 이동한다.                                              |
| `src/atoms/infrastructure/magnetization_arrow_renderer.*` | `src/data/infrastructure`                                                                             | Magnetization Arrow 기능으로 이동한다.                                               |
| `src/atoms/domain/bz_plot.*`, `special_points.h`        | `src/utilities/brillouin_zone`                                                                        | Utilities 기능으로 이동한다.                                                         |

## 9. 단계별 실행 계획

### Phase 0. 기준선 확보

작업:

- `src`의 현재 파일 목록, ImGui 사용 위치, singleton 직접 참조 위치를 inventory로 저장한다.
- `main.cpp`, `app.cpp`, `CMakeLists.txt`, `bind_function.cpp`, `file_loader.cpp`, `app/workbench/page.tsx`의 host 관련 계약을 inventory로 남긴다.
- `BUILD_TARGET=web` 빌드 로그를 기준선으로 저장한다.
- 가능하면 `BUILD_TARGET=vscode`도 빌드해 `_onBrowserResize` export와 `callMain` runtime method 계약을 확인한다.
- 주요 수동 smoke test 시나리오를 정리한다.

검증:

- web build에서 `createViewer`가 존재한다.
- web build module에서 embind 함수 목록이 기존과 동일하다.
- web build에서 `Open Structure File` 메뉴가 표시된다.
- web build에서 기본 font preset이 Large이다.
- VSCode build에서 `_onBrowserResize`가 export된다.
- VSCode build에서 `Open Structure File` 메뉴가 숨겨진다.

완료 기준:

- 기준선 빌드 로그와 smoke test 결과가 문서화되어 있다.
- 이후 phase에서 비교할 수 있는 변경 전 동작 목록이 있다.

### Phase 1. Platform/Host adapter 선행 도입

작업:

- `src/platform/build_profile.h` 추가
  - `IsVscodeExtensionBuild()`
  - `IsPthreadsBuild()`
  - `BuildProfileName()`
- `src/platform/host_capabilities.h` 추가
  - `canOpenBrowserFileDialog`
  - `canUseVscodePostMessage`
  - `canUseBrowserDownload`
  - `canUseParentPostMessage`
  - `canUseResizeCallback`
- `file/infrastructure/host_export_bridge.h/cpp` 추가
- `file/infrastructure/host_import_bridge.h/cpp` 추가
- 기존 singleton 호출을 감싸는 legacy adapter를 만든다.
- CMake source list를 새 파일 추가만 반영한다.

검증:

- adapter를 추가했지만 기존 `FileLoader`, `App`, `main.cpp` 동작은 바뀌지 않는다.
- `WB_VSCODE_EXTENSION` 직접 사용 위치가 inventory에 등록된다.

완료 기준:

- build/host 계약을 표현하는 API가 생겼고 기존 동작은 그대로 유지된다.

### Phase 2. 아키텍처 골격 추가

작업:

- 목표 디렉터리를 생성한다.
- 기능별 `application`, `domain`, `infrastructure` 하위 폴더를 준비한다.
- 작은 인터페이스를 먼저 추가한다.
  - `IRenderInvalidator`
  - `IProgressReporter`
  - `IWindowController`
  - `ISettingsStore`
  - `ISceneActorGateway`
  - `IFileDialog`
  - `IStructureImportService`
  - `IStructureExportService`
- 기존 singleton 호출을 감싸는 legacy adapter를 만든다.
- CMake source list를 새 파일 추가만 반영한다.

검증:

- 새 interface와 adapter 추가 후 기존 동작 변경 없이 빌드된다.
- 기존 public embind 함수 이름이 유지된다.

완료 기준:

- 새 구조를 사용해도 기존 `App`, `FileLoader`, `AtomsTemplate`, `VtkViewer`는 그대로 동작한다.

### Phase 3. `main.cpp` bootstrap 보호

작업:

- `main.cpp`의 실행 순서를 리팩터링 전후 동일하게 문서화한다.
- VSCode 전용 `onBrowserResize`는 bootstrap/platform 파일로 이동하더라도 C linkage, `EMSCRIPTEN_KEEPALIVE`, export 이름 `_onBrowserResize`를 보존한다.
- `g_window` 접근은 VSCode build에서만 컴파일되도록 유지한다.
- `createViewer` web bootstrap 방식은 변경하지 않는다.

금지:

- web build에 `callMain` 기반 초기화를 섞지 않는다.
- vscode build에서 `createViewer` 전제를 강제하지 않는다.
- `_onBrowserResize` 이름을 바꾸지 않는다.

완료 기준:

- `BUILD_TARGET=web`과 `BUILD_TARGET=vscode`의 Emscripten export 계약이 CMake 기준선과 같다.

### Phase 4. App UI shell, Windows, Settings 분리

작업:

- `App::renderDockSpaceAndMenu()`에서 메뉴 렌더링을 `src/ui/menu/main_menu_bar`로 추출한다.
- About dialog와 progress popup을 `src/ui/dialogs`로 이동한다.
- DockSpace와 layout button UI를 `src/ui/app_shell`로 분리한다.
- `m_bShow...` window flag를 `WindowState`로 이동한다.
- layout preset, focus request, reset window geometry를 `LayoutPresetService`와 `FocusService`로 이동한다.
- `SaveImGuiIniFile()`와 `LoadImGuiIniFile()`의 window visibility 저장/복원을 `windows`와 `settings` 책임으로 나눈다.
- `App::SetInitFontSize()`의 `WB_VSCODE_EXTENSION` 분기를 `BuildProfile` 또는 `DefaultUiSettingsProvider`로 이동한다.
- File 메뉴의 `Open Structure File` 노출 조건을 `MenuVisibilityPolicy`로 이동한다.

보존 조건:

- web build: import menu 표시, default Large
- vscode build: import menu 숨김, default Small
- 저장된 window visibility key와 legacy group key 호환성 유지
- progress popup 표시 중 Viewer render pause 동작 유지

완료 기준:

- `src/app.cpp`에서 직접 `ImGui::BeginMenu`, `ImGui::MenuItem` 호출이 제거되거나 최소화되어 있다.
- `app.cpp`에 직접 preprocessor 분기가 줄어들어도 결과 UI는 동일하다.

### Phase 5. File 기능 분리

작업:

- `FileLoader`의 UI popup 렌더링을 `src/ui/file`로 이동한다.
- `RequestOpenStructureImport`, `OpenStructureFileBrowser`, `HandleStructureFile` 계열을 `StructureImportService`와 `EmscriptenFileDialog`로 분리한다.
- `ExportStructure`, `IntegrateXSF`를 `StructureExportService`로 이동한다.
- format별 parser routing을 `FileFormatRegistry`로 분리한다.
- embind entry는 기존 이름을 유지하고 새 service로 위임한다.
- `download_text_file`과 `post_xsf_to_api`는 host bridge adapter로 감싸되 동작 순서를 보존한다.

검증:

- `.xsf`, `.cif`, `.mol`, `.chgcar`, `POSCAR`, `CONTCAR`, `.fdf` import smoke test
- XSF grid import confirm popup 동작
- import 실패 popup과 replace scene rollback 동작
- XSF/CIF/MOL export download 동작
- `window.vscodeApi` mock 주입 시 exportFile postMessage 우선 동작
- Next.js workbench import path가 기존과 동일

완료 기준:

- `FileLoader`는 legacy facade 또는 embind bridge 수준으로 축소되어 있다.
- File menu UI가 `FileActions`를 통해서만 기능을 호출한다.
- 외부 host가 MemFS에 파일을 넣고 `handleStructureFile(fileName)`을 호출하는 path가 유지된다.

### Phase 6. Build와 Edit 기능 분리

작업:

- `PeriodicTableUI`, `BravaisLatticeUI`를 `src/ui/build`로 이동한다.
- `AtomEditorUI`, `BondUI`, `CellInfoUI`를 `src/ui/edit`로 이동한다.
- `AtomsTemplate::RequestBuilderSection()`과 `RequestEditorSection()`을 `BuildActions`, `EditActions`로 감싼다.
- atom 생성, bond 생성/갱신, cell 편집 로직을 service로 이동한다.
- UI panel은 service의 view model을 받고 command를 호출하도록 변경한다.

검증:

- Add atoms panel에서 원자 추가/선택/삭제
- Bravais lattice template 생성
- Atom/Bond/Cell 편집 변경 사항 적용
- ModelTree와 VTK actor visibility 동기화

완료 기준:

- `src/atoms/ui` 디렉터리의 Build/Edit UI 파일이 `src/ui`로 이동되어 있다.
- Build/Edit menu UI가 `AtomsTemplate` 직접 호출 대신 feature actions를 호출한다.

### Phase 7. Measurement 기능 분리

작업:

- `MeasurementMode`, `MeasurementType`, measurement item, picked atom state를 `src/measurement/domain`으로 이동한다.
- 거리/각도/이면각/geometric center/center of mass 계산을 `MeasurementCalculator`로 분리한다.
- picking workflow를 `MeasurementService`로 이동한다.
- overlay actor 생성은 `VTKMeasurementOverlayRenderer` adapter로 분리한다.
- measurement overlay ImGui 코드는 `src/ui/measurement`로 이동한다.

검증:

- 각 measurement mode 진입/해제
- atom picking 및 빈 공간 클릭 처리
- overlay label 표시/삭제/visibility toggle
- drag selection mode 동작

완료 기준:

- measurement domain/application 코드가 ImGui를 include하지 않는다.
- measurement service가 `VtkViewer::Instance()`를 직접 호출하지 않는다.

### Phase 8. Data 기능 분리

작업:

- `ChargeDensityUI`를 UI panel과 data service로 분리한다.
- `ChargeDensityRenderer`, `MagnetizationArrowRenderer`, grid display state를 `src/data`로 이동한다.
- Data menu request를 `DataActions`로 대체한다.
- MeshDetail의 volume/surface/plane 관련 UI와 MeshManager shared setting 접근을 service로 분리한다.

검증:

- Isosurface, Surface, Volumetric, Plane panel focus/open
- CHGCAR grid load 후 charge density viewer 표시
- 2D Slice Viewer 표시
- Magnetization Arrow Viewer 표시
- volume window/level sync

완료 기준:

- Data menu UI가 `DataActions`만 호출한다.
- data domain/application 코드가 ImGui를 include하지 않는다.

### Phase 9. Utilities 기능 분리

작업:

- BZ plot UI를 `src/ui/utilities`로 이동한다.
- `BZPlotController`, `special_points`, `BZPlotLayer`의 소유 위치를 `src/utilities/brillouin_zone`으로 이동한다.
- Utilities menu request를 `UtilitiesActions`로 대체한다.

검증:

- Brillouin Zone menu open/focus
- path parser와 special point 선택
- BZ actor 생성/삭제

완료 기준:

- Utilities menu UI가 `UtilitiesActions`만 호출한다.
- BZ plot 기능이 Build/Edit/AtomsTemplate에 불필요하게 묶여 있지 않다.

### Phase 10. Viewer, Mesh, 공통 UI 정리

작업:

- `VtkViewer::Render()`의 ImGui window code를 `ViewerWindow`로 이동하고, VTK render engine은 `src/viewer/infrastructure`에 둔다.
- `Toolbar`를 `src/ui/viewer`로 이동하고 command 호출을 service로 바꾼다.
- `ModelTree`, `MeshDetail`, `MeshGroupDetail`의 ImGui code를 `src/ui/windows` 또는 `src/ui/data`로 이동한다.
- `FontManager`에서 icon preview window를 `src/ui/icons`로 분리한다.
- `src/icon`은 `src/ui/icons`로 이동한다.

검증:

- Viewer render texture 표시
- mouse/keyboard interaction
- toolbar display/projection mode
- ModelTree selection/delete/visibility
- MeshDetail property edit
- font loading 및 icon preview debug build

완료 기준:

- Viewer engine과 ImGui viewer window가 분리되어 있다.
- UI 계층 외 파일의 `#include <imgui.h>`가 합리적인 예외만 남는다.

### Phase 11. Legacy facade 축소 및 정리

작업:

- `AtomsTemplate`, `FileLoader`, `App`, `VtkViewer`에 남은 legacy wrapper를 제거하거나 compatibility facade로 명확히 이름 붙인다.
- public API와 embind API를 문서화한다.
- include path, namespace, CMake source list를 정리한다.
- 불필요한 friend 선언과 broad parent pointer를 제거한다.

검증:

- 전체 WASM build
- smoke test 전체 재실행
- `rg "#include <imgui.h>" src`로 UI boundary 확인
- `rg "::Instance\\(\\)" src`로 singleton 의존 감소 확인

완료 기준:

- 메뉴 기능별 디렉터리와 `src/ui` 경계가 코드상 강제된다.
- 새 기능 추가 시 메뉴 action, feature service, UI panel 위치가 예측 가능하다.
- `BUILD_TARGET=web`과 `BUILD_TARGET=vscode`의 host 계약이 문서와 일치한다.

## 10. 리스크와 대응

| 리스크                                                     | 영향                               | 대응                                                                                      |
| ---------------------------------------------------------- | ---------------------------------- | ----------------------------------------------------------------------------------------- |
| 대량 파일 이동으로 include path와 CMake list 누락          | 빌드 실패                          | phase별로 이동 파일 수를 제한하고 각 phase마다 빌드한다.                                  |
| singleton 직접 호출 제거 중 초기화 순서 변경               | 런타임 오류                        | composition root를 먼저 만들고 legacy adapter로 초기화 순서를 보존한다.                   |
| `main.cpp` bootstrap 순서 변경                           | web/vscode host 초기화 실패        | Phase 3에서 bootstrap 계약을 고정하고 export symbol을 검증한다.                           |
| `WB_VSCODE_EXTENSION` 분기 삭제 또는 의미 변경           | File menu, font, resize 회귀       | BuildProfile/Policy로 이동하되 결과 동작을 phase gate에서 확인한다.                       |
| web build의`createViewer` 계약 변경                      | Next.js workbench 실행 실패        | CMake option과 generated JS bootstrap 방식을 보존한다.                                    |
| embind 함수명 변경                                         | 외부 host import/export 실패       | legacy facade에서 기존 embind 이름을 유지한다.                                            |
| File import background thread와 main runtime callback 변경 | import 실패 또는 race              | Phase 5에서 thread/apply callback 경로를 가장 작게 쪼개고 format별 smoke test를 수행한다. |
| AtomsTemplate 분리 중 renderer/domain 동기화 누락          | actor visibility, selection 불일치 | `IRenderInvalidator`, `ISceneActorGateway`, batch update adapter를 먼저 도입한다.     |
| Measurement picking과 Viewer input 경계 변경               | picking regression                 | Measurement phase 전후에 클릭/drag/manual pick smoke test를 고정한다.                     |
| Data feature와 MeshManager shared volume setting 결합      | volume UI sync regression          | Mesh display setting service를 먼저 도입하고 UI cache와 shared state sync 테스트를 둔다.  |
| ImGui window title 변경                                    | 저장된 docking layout 깨짐         | window title string은 별도`WindowId`/title registry로 관리하고 기존 title을 유지한다.   |

## 11. 검증 체크리스트

### 11.1 정적 확인

```powershell
rg -n "WB_VSCODE_EXTENSION|WB_USE_PTHREADS" src CMakeLists.txt
rg -n "EMSCRIPTEN_KEEPALIVE|onBrowserResize|_onBrowserResize" src CMakeLists.txt
rg -n "createViewer|callMain|EXPORTED_RUNTIME_METHODS|EXPORTED_FUNCTIONS" CMakeLists.txt app types
rg -n "initIdbfs|handleStructureFile|writeChunk|showProgressPopup|setProgressPopupText" src app types
rg "#include <imgui.h>|#include \"imgui" src
rg "ImGui::" src
rg "::Instance\\(\\)" src
rg "webassembly/src" CMakeLists.txt
```

### 11.2 web build smoke test

명령:

```PowerShell
$env:SRC_DIR = "src"
$env:BUILD_TARGET = "web"
build-wasm-windows.bat
docker build --network host -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

확인:

- `build-wasm-output\web\VTK-Workbench.js`
- `build-wasm-output\web\VTK-Workbench.wasm`
- `build-wasm-output\web\VTK-Workbench.data`
- Next.js workbench에서 `createViewer(moduleConfig)` 성공
- `window.VtkModule`에 embind 함수 존재
- parent/opener `postMessage` import 동작
- File 메뉴 import 표시
- Export Structure browser download 동작
- `window.vscodeApi` mock 주입 시 exportFile postMessage 우선 동작
- 기본 font preset Large

### 11.3 vscode build smoke test

명령:

```powershell
# 1. CrystalViewer WASM을 VSCode/WebView profile로 빌드한다.
Set-Location C:\Users\user\Downloads\CrystalViewer-master
$env:BUILD_TARGET = "vscode"
.\build-wasm-windows.bat

# 2. VSCode extension 프로젝트의 media 디렉터리에 WASM 산출물을 반영한다.
$extensionRoot = "C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.js   "$extensionRoot\media\VTK-Workbench.js"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.wasm "$extensionRoot\media\VTK-Workbench.wasm"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.data "$extensionRoot\media\VTK-Workbench.data"

# 3. VSIX package를 생성한다.
Set-Location $extensionRoot
vsce.cmd package

# vsce가 전역 설치되어 있지 않으면 다음 명령을 사용한다.
# npx @vscode/vsce package

# 4. 생성된 VSIX를 VS Code에 설치한다.
$vsix = Get-ChildItem -Filter "crystal-viewer-*.vsix" |
  Sort-Object LastWriteTime -Descending |
  Select-Object -First 1
code --install-extension $vsix.FullName --force

# code-server 환경에서는 다음 명령으로 설치한다.
# code-server --install-extension $vsix.FullName
```

확인:

- VSIX package가 생성된다. 예: `crystal-viewer-0.0.4.vsix`
- VS Code의 Extensions 목록에 `Crystal Viewer`가 설치되어 있다.
- 지원 구조 파일을 VS Code에서 열거나 context menu의 `Open in Crystal Viewer`로 열 수 있다.
- `_onBrowserResize` export 유지
- host에서 resize 호출 시 canvas, ImGui display size, viewport 갱신
- File 메뉴 import 숨김
- 기본 font preset Small
- VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드되는지 확인
- VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성되는지 확인

참고:

- VSCode extension 절차는 `C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main\README2.md`를 기준으로 한다.
- 개발 중 빠른 확인은 extension 프로젝트를 VS Code에서 열고 `F5`를 눌러 Extension Development Host에서 수행할 수 있다.

### 11.4 기능 smoke test

- 앱 기동 후 Viewer 표시
- File: structure import, grid import, export warning, export download
- Edit: Atoms/Bonds/Cell window open, edit apply
- Build: Add atoms, Bravais template
- Measurement: Distance, Angle, Dihedral, Geometric Center, Center of Mass
- Data: Isosurface, Surface, Volumetric, Plane, Magnetization Arrow
- Utilities: Brillouin Zone
- Settings: style, font size, node tooltip, FPS overlay, background color, full screen
- Windows: visibility toggle, layout presets, reset docking, focus

각 Phase 평가문서에는 11.6절의 "전체 기능 수동 확인 체크리스트"를 포함한다. 실제 수동 검증을 수행하지 못한 항목도 남겨 두고 `미수행`으로 평가하여, 다음 Phase 진입 전 잔여 확인 항목이 보이도록 한다.

### 11.5 phase별 필수 gate

각 phase 완료 전 다음을 확인한다.

- `BUILD_TARGET=web` 빌드 성공
- web workbench import/export smoke test 성공
- embind 함수 이름 변경 없음
- CMake source list 누락 없음
- `WB_VSCODE_EXTENSION` 분기 의미 변경 없음
- 신규/수정 C++ 코드 파일이 `docs/doxygen_comment_guide.md`에 맞게 문서화되어 있음
- 수정된 기존 코드 파일의 변경 지점에 리팩터링으로 인한 책임 분리 또는 계약 보존 의도가 명시되어 있음
- About renderer의 Phase 표시 정보가 현재 Phase 상태와 일치함
- Docker `/workbench` 테스트에서 `About Crystal Viewer` 창의 Phase 표시값이 현재 Phase와 일치함
- Phase 평가문서에 11.6절 전체 기능 수동 확인 체크리스트가 포함되어 있고, 각 항목의 체크박스와 결과 기록란이 Phase 1 결과 평가서 방식에 맞게 갱신되어 있음

VSCode build는 매 phase마다 수행하기 어렵다면 최소한 다음 시점에는 수행한다.

- Platform/Host adapter 도입 직후
- App menu/settings 분리 직후
- File 기능 분리 직후
- `main.cpp` 또는 CMake export option 변경 직후
- 전체 완료 직전

### 11.6 전체 기능 수동 확인 체크리스트

이 절은 이후 Phase 평가문서에서 공통 기준으로 재사용하는 원본 체크리스트이다. 항목 구성은 `docs/refactoring/phase1_detailed_work_result.md`의 8.1~8.12 수동 테스트 항목을 기준으로 한다. 각 Phase 평가문서에는 아래 체크리스트를 포함하고, `About`의 Phase 번호와 `Build target`, 수행 결과 기록만 해당 Phase 기준으로 갱신한다.

제외 기준: `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 리팩터링 이전 `0.0.4` 기준본에서도 재현된 기존 오동작이므로, 향후 Phase 체크리스트의 회귀 확인 항목에서 제외한다.

추가 제외 기준: `window visibility 저장/복원 key가 기존 설정과 호환된다` 항목은 `/settings/window_visibility.ini`에 직접 접근하거나 legacy key를 주입해 확인해야 하는데, 현재 수동 검증 환경에서는 해당 파일에 접근할 방법이 없으므로 향후 Phase 체크리스트의 회귀 확인 항목에서 제외한다.

#### 11.6.1 수동 확인 공통 조건

- [ ] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다.
- [ ] Docker 테스트 서버를 실행하고 `/workbench` HTTP 200을 확인한다.

```powershell
docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

- [ ] 브라우저에서 `http://localhost:3000/workbench`에 접속해 실제 UI를 연다.
- [ ] 테스트에 사용할 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF.
- [ ] 브라우저 개발자 도구 Console에 치명적인 JavaScript error가 없는지 확인한다.

#### 11.6.2 공통 UI 및 Viewer

- [ ] 앱이 기동되고 Viewer canvas가 표시된다.
- [ ] `About Crystal Viewer` 창이 열리고 현재 Phase, `completed`, `Build target: web`이 표시된다.
- [ ] Viewer가 빈 scene 상태에서도 렌더링 오류 없이 유지된다.
- [ ] 구조 파일 로드 후 pan, rotate, zoom이 동작한다.
- [ ] Viewer resize 후 canvas, ImGui layout, viewport가 깨지지 않는다.
- [ ] toolbar의 display mode, projection mode, orientation 관련 조작이 기존처럼 동작한다.

#### 11.6.3 File 메뉴

- [ ] web build에서 File 메뉴의 `Open Structure File` 항목이 표시된다.
- [ ] XSF structure import가 성공하고 Model Tree와 Viewer가 갱신된다.
- [ ] CIF import가 성공하고 atom/cell 정보가 표시된다.
- [ ] MOL import가 성공한다.
- [ ] POSCAR 또는 CONTCAR import가 성공한다.
- [ ] FDF import가 성공한다.
- [ ] CHGCAR 또는 grid 포함 파일 import 시 관련 confirm/popup 흐름이 기존처럼 동작한다.
- [ ] import 실패 파일을 열었을 때 warning 또는 failure popup이 표시되고 앱이 계속 동작한다.
- [ ] Export Structure의 XSF export가 동작한다.
- [ ] Export Structure의 CIF export가 동작한다.
- [ ] Export Structure의 MOL export가 동작한다.
- [ ] browser download fallback으로 파일이 저장된다.

#### 11.6.4 Build 메뉴

- [ ] Periodic Table 또는 Add atoms 관련 창이 열린다.
- [ ] 원자 추가, 선택, 삭제가 동작한다.
- [ ] Crystal Templates 창이 열린다.
- [ ] Bravais lattice template 생성이 동작한다.

#### 11.6.5 Edit 메뉴

- [ ] Created Atoms 창이 열린다.
- [ ] Atom 편집 값 변경이 Viewer와 Model Tree에 반영된다.
- [ ] Bonds Management 창이 열린다.
- [ ] bond 생성, 갱신, 삭제 또는 visibility 조작이 동작한다.
- [ ] Cell Information 창이 열린다.
- [ ] cell parameter 변경 또는 표시값 갱신이 기존처럼 동작한다.

#### 11.6.6 Measurement 메뉴

- [ ] Distance mode 진입과 측정 결과 표시가 동작한다.
- [ ] Angle mode 진입과 측정 결과 표시가 동작한다.
- [ ] Dihedral mode 진입과 측정 결과 표시가 동작한다.
- [ ] Geometric Center 측정이 동작한다.
- [ ] Center of Mass 측정이 동작한다.
- [ ] 측정 label, overlay actor, visibility toggle, clear 동작이 유지된다.
- [ ] 측정 mode 해제 후 Viewer 일반 interaction이 정상으로 돌아온다.

#### 11.6.7 Data 메뉴

- [ ] Charge Density Viewer가 열린다.
- [ ] CHGCAR grid load 후 Isosurface 표시가 동작한다.
- [ ] Surface, Volumetric, Plane 표시 mode가 동작한다.
- [ ] 2D Slice Viewer가 열린다.
- [ ] Magnetization Arrow Viewer가 열린다.
- [ ] volume window/level 또는 iso value 조작이 Viewer에 반영된다.

#### 11.6.8 Utilities 메뉴

- [ ] Brillouin Zone Plot 창이 열린다.
- [ ] special point 선택 또는 path 입력 UI가 동작한다.
- [ ] BZ actor 생성, 갱신, 삭제가 Viewer에 반영된다.

#### 11.6.9 Settings 메뉴

- [ ] Color style 변경이 즉시 적용된다.
- [ ] Font Size 변경이 적용되고 localStorage 저장/복원 흐름이 유지된다.
- [ ] web build의 초기 font preset이 Large인지 확인한다.
- [ ] node tooltip, FPS overlay, background color, full screen 관련 설정이 기존처럼 동작한다.

#### 11.6.10 Windows 메뉴와 Layout

- [ ] Viewer, Model Tree, Mesh Detail, Mesh Group, Build/Edit/Data 계열 window visibility toggle이 동작한다.
- [ ] layout preset 적용 후 주요 창 위치가 깨지지 않는다.
- [ ] reset docking 또는 reset window geometry가 동작한다.
- [ ] menu에서 창을 다시 열 때 focus 이동이 동작한다.

#### 11.6.11 VSCode Extension 수동 확인

- [ ] `BUILD_TARGET=vscode` 산출물을 extension `media/`에 복사한다.
- [ ] VSIX package를 생성하고 VS Code에 설치한다.
- [ ] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 연다.
- [ ] `About Crystal Viewer` 창에 현재 Phase, `completed`, `Build target: vscode`가 표시된다.
- [ ] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다.
- [ ] 기본 font preset이 Small인지 확인한다.
- [ ] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다.
- [ ] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드된다.
- [ ] VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

#### 11.6.12 수동 확인 결과 기록란

| 항목                                  | 결과               | 비고                                                                                                                                                 |
| ------------------------------------- | ------------------ | ---------------------------------------------------------------------------------------------------------------------------------------------------- |
| 수행일                                | 미수행             |                                                                                                                                                      |
| 수행자                                | 미기록             |                                                                                                                                                      |
| web`/workbench` HTTP smoke          | 미수행             |                                                                                                                                                      |
| web`/workbench` 전체 기능 UI 확인   | 미수행             |                                                                                                                                                      |
| VSCode Extension package/install 확인 | 미수행             |                                                                                                                                                      |
| VSCode Extension 전체 기능 UI 확인    | 미수행             |                                                                                                                                                      |
| 제외 항목                             | 제외               | `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 기존 오동작. `window_visibility.ini` key 호환성은 접근 경로가 없어 제외 |
| 발견 이슈                             | 없음으로 판정 불가 | 수동 확인 후 갱신                                                                                                                                    |
| Phase 회귀 판정                       | 없음으로 판정 불가 | 수동 확인 후 갱신                                                                                                                                    |

## 12. 완료 정의

리팩터링 완료 조건:

- ImGui 직접 호출이 `src/ui` 아래 또는 명시된 transitional adapter에만 남아 있다.
- File, Edit, Build, Measurement, Data, Utilities, Settings, Windows 기능 호출 진입점이 각각 `src/<menu>/application/*Actions` 또는 동등한 facade로 정리되어 있다.
- 각 기능 모듈의 domain/application 코드는 ImGui를 include하지 않는다.
- VTK/Emscripten/Browser/VSCode 구체 구현은 infrastructure 또는 platform adapter에 갇혀 있다.
- 기존 embind API와 주요 메뉴 동작이 유지된다.
- `BUILD_TARGET=web` 산출물이 기존 Next.js workbench에서 동일하게 동작한다.
- web build의 `createViewer` bootstrap과 embind API가 유지된다.
- VSCode build의 `_onBrowserResize`, `callMain`, File menu 숨김, 기본 Small font 동작이 유지된다.
- 외부 VSCode extension이 web build 산출물을 embedding해도 export/import host bridge를 사용할 수 있다.
- compile-time build profile과 runtime host capability가 코드상 구분된다.
- `WB_VSCODE_EXTENSION` 직접 분기는 platform/bootstrap 또는 policy 계층으로 모여 있다.
- 새 파일 추가 위치와 의존성 규칙이 문서화되어 있다.
- 신규/수정 C++ 코드 파일의 Doxygen 주석과 리팩터링 변경 의도 주석이 `docs/doxygen_comment_guide.md`와 일치한다.
- About dialog 또는 동일 역할의 UI에서 현재 리팩터링 Phase, 상태, build target이 확인된다.

## 13. 첫 번째 실제 작업 제안

첫 작업은 기능 이동보다 build/host 계약 고정부터 시작한다.

1. `src/platform/build_profile.h` 추가
2. `src/platform/host_capabilities.h` 추가
3. `App::SetInitFontSize()`의 기본값 결정을 `BuildProfile` 기반 helper로 감싸되 동작은 유지
4. File menu import 표시 조건을 `MenuVisibilityPolicy` 또는 작은 helper로 감싸되 동작은 유지
5. `bind_function.cpp` embind 함수 목록과 `CMakeLists.txt` export option을 smoke checklist로 문서화
6. 신규 helper 파일에는 Doxygen `@file`, API 계약, host/build 계약 주석을 작성하고, `app.cpp` 수정 지점에는 Phase 0 리팩터링 의도를 명시
7. `App::renderAboutPopup()`에 Phase 0 완료 정보와 build target 표시를 직접 추가
8. `BUILD_TARGET=web` 빌드로 회귀 여부 확인

이 첫 작업은 기능 이동 없이 build/host 계약을 먼저 고정하므로, 이후 대규모 파일 이동 중 web 산출물과 VSCode/WebView 호환성을 잃지 않게 해준다.
