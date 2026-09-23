# CrystalViewer Project Code Guide - Refactored

이 문서는 Phase 12까지 완료된 리팩터링 이후의 CrystalViewer `src/` 구조를 기준으로 작성한다. 목적은 다른 개발자가 현재 C++/WASM 코드의 기능별 구조, 계층 경계, 실행 흐름, Host 연동 계약을 빠르게 파악하고 안전하게 변경할 수 있도록 돕는 것이다.

기존 `docs/project_code_guide.md`가 리팩터링 착수 전 코드 구조를 실행 흐름 중심으로 설명했다면, 이 문서는 리팩터링 완료 후의 feature-based 구조를 기준으로 `domain`, `application`, `infrastructure`, `ui` 경계를 함께 설명한다.

분석 기준은 현재 `src/`이며, root active C++ source는 `src/main.cpp`, `src/bind_function.cpp`이다. 빌드 스크립트는 `SRC_DIR=src`를 컨테이너 내부 `webassembly/src`로 mount한 뒤 `CMakeLists.txt`의 `webassembly/src/...` 경로를 해석한다.

## 목차

1. [빌드 기준 확인](#1-빌드-기준-확인)
   - 코드파일: `CMakeLists.txt`, `Dependency.cmake`, `build-wasm-windows.bat`, `build-wasm-linux.sh`
   - 기준 소스: `src/`
   - 빌드 타깃: `web`, `vscode`
   - 수동 테스트: Docker `/workbench`, VSCode Extension media 복사, VSIX package/install
2. [리팩터링 후 전체 구조 개요](#2-리팩터링-후-전체-구조-개요)
   - 대상 구조: `src/{feature}/{domain,application,infrastructure}`, `src/ui/*`
   - 핵심 원칙: feature-based 구조, 계층 의존 방향, Host/API 계약 보존
   - 주요 root 파일: `src/main.cpp`, `src/bind_function.cpp`
3. [진입점과 Host 바인딩 분석](#3-진입점과-host-바인딩-분석)
   - 코드파일: `src/main.cpp`, `src/bind_function.cpp`
   - 연결 파일: `src/ui/app_shell/app_runtime.*`, `src/platform/*`
   - 주요 관점: WASM 진입점, main loop, embind/export API
4. [Platform 및 Host 계약 계층 분석](#4-platform-및-host-계약-계층-분석)
   - 코드파일: `src/platform/build_profile.h`, `src/platform/host_capabilities.h`, `src/platform/vscode_webview_bridge.*`
   - 연결 파일: `src/file/infrastructure/host_import_bridge.*`, `src/file/infrastructure/host_export_bridge.*`
   - 주요 관점: Web/VSCode 분기, Host 기능 감지, 외부 API 계약
5. [UI App Shell 분석](#5-ui-app-shell-분석)
   - 코드파일: `src/ui/app_shell/app_runtime.*`, `dockspace_shell.*`, `focus_shell.*`, `layout_preset_shell.*`, `layout_bar.*`
   - 연결 파일: `src/windows/application/*`, `src/settings/application/*`
   - 주요 관점: 앱 프레임, DockSpace, layout preset, focus/window 상태
6. [Window 상태와 Settings 계층 분석](#6-window-상태와-settings-계층-분석)
   - 코드파일: `src/windows/domain/*`, `src/windows/application/*`
   - 코드파일: `src/settings/application/settings_store.h`, `default_ui_settings_provider.*`
   - 주요 관점: window id, visibility, focus, layout preset, 기본 UI 설정
7. [Main Menu와 UI 라우팅 분석](#7-main-menu와-ui-라우팅-분석)
   - 코드파일: `src/ui/menu/main_menu_bar.*`, `menu_visibility_policy.*`
   - 연결 파일: `src/ui/*/*_menu_mapper.*`, 각 feature `*_actions.*`
   - 주요 관점: 메뉴 이벤트가 application action으로 전달되는 흐름
8. [Viewer 기능 모듈 분석](#8-viewer-기능-모듈-분석)
   - Application: `src/viewer/application/*`
   - Infrastructure: `src/viewer/infrastructure/*`
   - UI: `src/ui/viewer/viewer_window.*`, `toolbar.*`
   - 주요 관점: camera service, input dispatcher, VTK adapter, scene gateway
9. [Mesh 기능 모듈 분석](#9-mesh-기능-모듈-분석)
   - Domain: `src/mesh/domain/*`
   - Application: `src/mesh/application/*`
   - Infrastructure: `src/mesh/infrastructure/*`
   - UI: `src/ui/windows/model_tree_window.*`, `mesh_detail_window.*`, `mesh_group_detail_window.*`
   - 주요 관점: mesh manager, volume setting, UNV reader, model tree 표시
10. [Atoms Scene Runtime과 Domain 분석](#10-atoms-scene-runtime과-domain-분석)
    - Domain: `src/atoms/domain/*`
    - Infrastructure runtime: `src/atoms/infrastructure/atoms_scene_runtime.*`
    - Infrastructure managers: `atom_manager.*`, `bond_manager.*`, `cell_manager.*`
    - 주요 관점: 원자 구조 상태, runtime port, scene actions, structure registry
11. [Build 기능 모듈 분석](#11-build-기능-모듈-분석)
    - Domain: `src/build/domain/*`
    - Application: `src/build/application/*`
    - Infrastructure bridge: `src/atoms/infrastructure/*build*`
    - UI: `src/ui/build/*`
    - 주요 관점: bravais lattice, periodic table, build service, view model
12. [Edit 기능 모듈 분석](#12-edit-기능-모듈-분석)
    - Domain: `src/edit/domain/*`
    - Application: `src/edit/application/*`
    - Infrastructure bridge: `src/atoms/infrastructure/*edit*`
    - UI: `src/ui/edit/*`
    - 주요 관점: atom/bond/cell edit command, edit service, edit window controller
13. [File Import/Export 기능 모듈 분석](#13-file-importexport-기능-모듈-분석)
    - Domain: `src/file/domain/*`
    - Application: `src/file/application/*`
    - Infrastructure: `src/file/infrastructure/*`
    - UI: `src/ui/file/*`
    - 주요 관점: import/export request, format registry, host bridge, legacy loader adapter
14. [Data 및 Charge Density 기능 모듈 분석](#14-data-및-charge-density-기능-모듈-분석)
    - Domain: `src/data/domain/*`
    - Application: `src/data/application/*`
    - Infrastructure: `src/data/infrastructure/*`
    - UI: `src/ui/data/*`
    - 주요 관점: charge density, slice view, magnetization arrow, PNG export bridge
15. [Measurement 기능 모듈 분석](#15-measurement-기능-모듈-분석)
    - Domain: `src/measurement/domain/*`
    - Application: `src/measurement/application/*`
    - Infrastructure: `src/measurement/infrastructure/*`
    - UI: `src/ui/measurement/*`
    - 주요 관점: measurement mode/type/item, calculator, overlay renderer
16. [Utilities 및 Brillouin Zone 기능 모듈 분석](#16-utilities-및-brillouin-zone-기능-모듈-분석)
    - Application: `src/utilities/application/*`
    - Brillouin zone: `src/utilities/brillouin_zone/*`
    - UI: `src/ui/utilities/*`
    - 주요 관점: BZ calculator, visibility gateway, VTK plot session
17. [공통 기반 코드 분석](#17-공통-기반-코드-분석)
    - Common: `src/common/*`
    - Config: `src/config/log_config.h`
    - Enum: `src/enum/*`
    - Macro: `src/macro/*`
    - 주요 관점: 공통 타입, action payload, enum 계약, 남은 macro 사용 범위
18. [공통 UI 자원과 위젯 분석](#18-공통-ui-자원과-위젯-분석)
    - Fonts: `src/ui/fonts/*`
    - Icons: `src/ui/icons/*`
    - Widgets: `src/ui/widgets/*`
    - Dialogs: `src/ui/dialogs/*`
    - 주요 관점: ImGui 공통 위젯, texture/image, font loading, About/Progress dialog
19. [Parser와 파일 형식 처리 분석](#19-parser와-파일-형식-처리-분석)
    - Atoms parser: `src/atoms/infrastructure/*parser*`, `file_io_manager.*`
    - Mesh parser: `src/mesh/infrastructure/unv_reader.*`
    - Grid/coordinate: `grid_coordinate_convention.h`
    - 주요 관점: POSCAR/CHGCAR/FDF/UNV 처리, 구조 데이터 변환 경계
20. [Legacy Adapter와 Compatibility Facade 분석](#20-legacy-adapter와-compatibility-facade-분석)
    - Viewer: `legacy_vtk_viewer_adapter.*`
    - File: `legacy_file_loader_adapter.*`, `legacy_file_action_handlers.*`
    - Mesh/Data/File gateway: `legacy_*_gateway.*`
    - 주요 관점: 남아 있는 legacy 연결부의 책임 제한, 제거 가능성, 계약 보존 이유
21. [Web/Next.js 및 배포 통합 계층 분석](#21-webnextjs-및-배포-통합-계층-분석)
    - App Router: `app/*`
    - API Routes: `app/api/*`
    - WASM artifact: `build-wasm-output/*`, Docker 내부 또는 로컬 dev의 `public/wasm/*`
    - 설정/배포: `package.json`, `next.config.ts`, `server.js`, `Dockerfile.deploy`
    - 주요 관점: workbench 로딩, fetch/import/export API, 배포 시 확인 경로
22. [변경 시 전체 체크리스트](#22-변경-시-전체-체크리스트)
    - 빌드 확인: `web`, `vscode`
    - Host/API 계약 확인
    - 계층 경계 scan
    - UI smoke 확인
    - import/export 확인

## 코드파일 설명 공통 양식

각 Chapter에서 개별 코드파일이나 기능 묶음을 설명할 때는 아래 양식을 기본으로 사용한다. 파일 성격에 따라 일부 항목은 간략화할 수 있지만, `분석 주안점`, `직접 의존성`, `책임 범위`, `실행 흐름`, `변경 시 체크리스트`, `요약`은 가능한 한 유지한다.

리팩터링 완료 후의 코드 가이드는 단순 파일 설명보다 계층 경계와 feature 간 호출 방향을 더 중요하게 본다. 따라서 기존 양식에 `계층 경계`와 `계약 보존` 관점을 포함한다.

**파일명:** `src/path/to/file.cpp`

**소속 feature:** `viewer`, `mesh`, `atoms`, `build`, `edit`, `file`, `data`, `measurement`, `utilities`, `ui`, `platform` 등

**계층:** `domain`, `application`, `infrastructure`, `ui`, `root entry`, `host bridge`, `common`

### N.1 분석 주안점

- 이 파일이 프로젝트 전체 흐름에서 어떤 위치에 있는지 설명한다.
- 이 파일이 어느 feature와 계층에 속하는지 먼저 밝힌다.
- 이 파일을 읽기 전에 알아야 할 선행 파일이나 서비스, gateway, adapter를 적는다.
- 반드시 추적해야 하는 핵심 class, struct, enum, function, 상태 변수를 정리한다.
- 세부 구현보다 먼저 파악해야 할 호출 방향과 책임 경계를 적는다.
- Host/API 계약과 관련된 파일이면 외부에서 기대하는 함수명, symbol, 문자열, artifact 경로를 함께 확인한다.

### N.2 직접 의존성

`#include` 구문과 forward declaration, CMake 포함 여부를 기준으로 직접 연결된 모듈을 설명한다.

| include 또는 연결 대상 | 구분 | 역할 | 이 파일에서 필요한 이유 |
| --- | --- | --- | --- |
| `viewer/application/viewer_actions.h` | 내부 application | viewer 동작 요청 | UI 또는 adapter가 viewer action을 전달하기 위해 사용 |
| `viewer/infrastructure/vtk_scene_gateway.h` | 내부 infrastructure | VTK scene 연결 | application이 concrete renderer 대신 gateway 계약으로 접근하기 위해 사용 |
| `<emscripten/bind.h>` | 외부/Host | JS-WASM binding | Host에서 호출할 C++ API를 export하기 위해 사용 |

의존성 설명 시 다음을 구분한다.

- 단순 타입 참조인지, 런타임 객체 생성이나 상태 변경을 유발하는지
- `domain -> application -> infrastructure/ui` 방향 위반이 있는지
- `application`이 concrete UI, VTK, Emscripten, ImGui에 직접 의존하는지
- `ui`가 legacy runtime에 직접 붙지 않고 action/controller/gateway를 통해 접근하는지
- CMake source list에 포함되어 실제 build 대상인지

### N.3 책임 범위

이 파일이 담당하는 역할과 담당하지 않는 역할을 함께 적는다.

| 구분 | 내용 |
| --- | --- |
| 담당하는 것 | 이 파일이 직접 수행하는 계산, 상태 변경, 조율, 렌더링 요청, UI 처리, Host bridge 처리를 적는다. |
| 담당하지 않는 것 | 다른 계층이나 feature에 위임하는 기능을 적는다. |
| 계층 경계 | 이 파일이 접근해도 되는 계층과 접근하면 안 되는 계층을 적는다. |
| 분리/개선 후보 | 책임이 과도하게 섞인 부분, adapter에 남은 legacy 연결, 향후 제거 가능한 compatibility facade를 적는다. |

리팩터링 이후의 책임 설명은 "무엇을 한다"만이 아니라 "무엇을 직접 하지 않도록 분리되었는가"까지 포함한다.

### N.4 코드 구조

파일 내부를 구조 단위로 나누어 설명한다.

| 단위 | 종류 | 역할 |
| --- | --- | --- |
| `ViewerCameraService` | class | camera command를 해석하고 viewer gateway에 위임 |
| `CameraCommand` | struct/enum | camera 동작 요청을 표현하는 domain/application 데이터 |
| `CreateViewerGateway()` | factory function | application 계약을 concrete VTK adapter에 연결 |

구조 단위는 class, struct, enum, namespace-local helper, static function, public/private method, factory function, free function, adapter method 등으로 나눈다.

### N.5 실행 흐름

초기화 흐름, 프레임 단위 호출, 사용자 상호작용, Host 호출, feature 간 상호작용을 구분해서 설명한다.

```text
초기화 흐름
-> root entry 또는 app shell 생성
-> application service/controller 준비
-> infrastructure gateway/adapter 연결
-> UI shell 또는 Host binding에 등록

실행 흐름
-> UI/Host/menu event 발생
-> action 또는 request 생성
-> application service/controller 호출
-> domain 상태 계산 또는 검증
-> infrastructure gateway/adapter를 통해 concrete runtime 반영
```

필요하면 호출 방향을 표로 정리한다.

| 상호작용 대상 | 방향 | 설명 |
| --- | --- | --- |
| `MainMenuBar -> FileActions` | UI에서 application으로 호출 | 메뉴 선택을 파일 import/export action으로 변환 |
| `ViewerCameraService -> ViewerCameraGateway` | application에서 gateway로 호출 | concrete VTK viewer를 직접 모르게 하기 위한 경계 |
| `HostImportBridge -> StructureImportCoordinator` | infrastructure에서 application으로 호출 | Host에서 전달된 파일 입력을 import use case로 연결 |

### N.6 데이터 구조와 상태

전역 변수, static 변수, 멤버 변수, 주요 지역 변수, container 타입, request/command/result 타입을 설명한다.

| 이름 | 타입 | 역할 | 수명/소유권 |
| --- | --- | --- | --- |
| `WindowVisibilityStore` | service/store | window 표시 상태 저장 | app runtime 생명주기 동안 유지 |
| `ImportRequest` | value object | import 대상 파일과 형식 요청 표현 | import 호출 단위로 생성 |
| `ChargeDensityGrid` | domain data | charge density grid 값 보관 | data feature가 소유하고 renderer에 전달 |

다음 상태는 특히 주의해서 기록한다.

- VTK actor, volume, renderer, camera, interactor 상태
- ImGui context, font, texture, image resource
- WASM memory와 JS bridge로 넘어가는 문자열, buffer, callback
- feature별 service/controller가 보관하는 UI 표시 상태
- domain value와 infrastructure runtime object 사이의 변환 결과

### N.7 오류 처리와 주의점

- 실패 시 return 경로를 정리한다.
- `assert`, null pointer check, optional/result type, error enum 사용 여부를 적는다.
- 초기화 순서에 민감한 부분을 기록한다.
- Emscripten, ImGui, VTK, thread, 파일 I/O와 관련된 주의점을 적는다.
- 분석 대상 파일이 실제 빌드 기준(`CMakeLists.txt`, build script, 조건부 compile definition)에 포함되는지 확인한다.
- Host/API 계약 파일은 JS/Next.js/VSCode WebView 쪽 호출명과 artifact 경로를 함께 확인한다.
- header에 선언만 있고 구현이 없는 함수, `.cpp`는 있지만 빌드 목록에서 빠진 파일, include는 되지만 실제 객체 사용이 없는 skeleton/legacy 파일을 기록한다.
- 호출 흔적이 없는 public/private 함수는 `src/` 내부뿐 아니라 프로젝트 root 전체에서 참조를 확인하고, 제거 후보인지 향후 API 후보인지 구분한다.

예시:

```text
`bind_function.cpp`의 embind 함수명은 Web/VSCode Host에서 직접 호출할 수 있으므로,
C++ 함수명을 정리하더라도 export name과 JS 호출 계약은 별도로 보존해야 한다.

`application` 계층의 service가 VTK type을 직접 include하기 시작하면,
viewer/data/measurement의 gateway 경계가 약해질 수 있으므로 include 방향을 다시 확인한다.
```

### N.8 변경 시 체크리스트

이 파일이나 기능 묶음을 수정할 때 함께 확인해야 하는 파일과 실행 경로를 적는다.

- 함께 수정해야 할 가능성이 높은 feature/application/UI 파일
- 변경 후 확인할 빌드 타깃: `web`, `vscode`
- Host/API export name, JS 호출명, artifact file name 영향
- UI menu, window visibility, layout preset, focus 상태 영향
- VTK scene, camera, actor, volume, measurement overlay side effect
- file import/export, parser, structure 변환 영향
- Web/WASM 환경에서만 발생할 수 있는 차이
- 계층 경계 scan이 필요한 include 또는 호출 변경

### N.9 요약

마지막에는 5~7줄 정도로 이 파일 또는 기능 묶음의 핵심만 정리한다.

```text
- 이 파일의 프로젝트 내 위치와 소속 feature
- 가장 중요한 public 진입점
- 직접 관리하는 상태
- 다른 계층으로 위임하는 기능
- Host/API 계약 또는 UI 계약 여부
- 수정 시 가장 조심해야 할 점
```

## 1. 빌드 기준 확인

코드 분석을 시작하기 전에 가장 먼저 확인해야 할 것은 "현재 어떤 소스 폴더가 실제 빌드 기준인가"이다. 리팩터링 완료 후의 분석 기준은 `src/`이며, build script는 이 폴더를 Docker container 안의 `/work/webassembly/src`로 mount한다. 따라서 CMake 파일 안에서는 `webassembly/src/...` 경로가 보이지만, host 작업 공간에서 실제로 수정해야 하는 파일은 `src/...` 아래의 파일이다.

이 장에서는 `src/`를 기준으로 WASM build가 어떻게 연결되는지, `web`과 `vscode` target이 어떤 차이를 갖는지, CMake source list와 현재 active source를 확인할 때 무엇을 기준으로 삼아야 하는지 정리한다.

### 1.1 분석 주안점

빌드 기준 확인에서 가장 중요한 지점은 다음이다.

- 현재 가이드의 분석 대상은 `src/`이다.
- `build-wasm-windows.bat`는 기본 `SRC_DIR=src`를 사용한다.
- `build-wasm-linux.sh`는 현재 파일 기준 기본 `SRC_DIR=src_260706_0.0.4`를 사용하므로, 리팩터링 완료 코드 기준으로 빌드하려면 `SRC_DIR=src`를 명시해야 한다.
- build script는 `src/`를 container 내부 `/work/webassembly/src`로 read-only mount한다.
- `CMakeLists.txt`의 source list는 `webassembly/src/...` 경로로 작성되어 있지만, 실제 host source는 `src/...`이다.
- `BUILD_TARGET=web`은 pthreads enabled build이고, `BUILD_TARGET=vscode`는 pthreads disabled build이다.
- root active C++ source는 `src/main.cpp`, `src/bind_function.cpp` 두 파일이다.

리팩터링 완료 후에는 파일 이름이 예전과 같지 않다. 예를 들어 기존 guide에서 보던 `src/app.*`, `src/vtk_viewer.*`, `src/file_loader.*`, `src/atoms/atoms_template.*` 같은 root 또는 legacy 중심 파일은 현재 active source 기준이 아니다. 기능은 `viewer`, `file`, `atoms`, `ui` 등 feature directory로 분해되어 있다.

### 1.2 빌드 기준 파일

WASM build를 이해할 때 먼저 확인할 파일은 다음이다.

| 파일 | 역할 | 확인할 내용 |
| --- | --- | --- |
| `build-wasm-windows.bat` | Windows host에서 Docker build 실행 | 기본 `SRC_DIR=src`, 기본 `BUILD_TARGET=web`, Docker mount, output path |
| `build-wasm-linux.sh` | Linux/macOS 계열 shell에서 Docker build 실행 | 기본값 주의, `SRC_DIR=src` 명시 필요, Docker mount, output path |
| `CMakeLists.txt` | Emscripten/VTK/WASM target 정의 | `add_executable`, compile/link option, pthreads 분기, install rule |
| `Dependency.cmake` | third-party dependency 설정 | ImGui, GLFW, spdlog, stb 등 dependency include/lib 연결 |

현재 build script는 Docker image `crystalviewer-wasm-builder:emsdk-4.0.3`를 사용한다. Host에 직접 Emscripten, VTK, dependency를 설치해서 빌드하는 방식이 아니라, 프로젝트 root와 dependency/resource/source를 container에 mount한 뒤 container 내부에서 `emcmake cmake`와 `cmake --build`를 실행한다.

### 1.3 Windows 환경에서 빌드 커맨드 입력 순서

Windows에서는 `build-wasm-windows.bat`의 기본값이 현재 리팩터링 완료 source 기준과 맞다.

PowerShell 기준 `web` target build:

```powershell
cd C:\Users\user\Downloads\CrystalViewer-master
$env:SRC_DIR = "src"
$env:BUILD_TARGET = "web"
.\build-wasm-windows.bat
```

PowerShell 기준 `vscode` target build:

```powershell
cd C:\Users\user\Downloads\CrystalViewer-master
$env:SRC_DIR = "src"
$env:BUILD_TARGET = "vscode"
.\build-wasm-windows.bat
```

`cmd.exe` 기준으로는 다음처럼 실행한다.

```bat
cd C:\Users\user\Downloads\CrystalViewer-master
set SRC_DIR=src
set BUILD_TARGET=web
build-wasm-windows.bat
```

또는 VSCode target:

```bat
cd C:\Users\user\Downloads\CrystalViewer-master
set SRC_DIR=src
set BUILD_TARGET=vscode
build-wasm-windows.bat
```

`build-wasm-windows.bat`는 `SRC_DIR`과 `BUILD_TARGET`이 비어 있으면 다음 기본값을 사용한다.

| 변수 | 기본값 | 의미 |
| --- | --- | --- |
| `SRC_DIR` | `src` | host에서 container로 mount할 source directory |
| `BUILD_TARGET` | `web` | pthreads enabled web workbench build |
| `OUTPUT_DIR` | `build-wasm-output\<BUILD_TARGET>` | build artifact 복사 위치 |

따라서 Windows에서는 단순히 `.\build-wasm-windows.bat`만 실행해도 현재 `src/` 기준 `web` build가 수행된다. 다만 가이드나 검증 로그를 남길 때는 분석 기준을 명확히 하기 위해 `SRC_DIR=src`와 `BUILD_TARGET=...`을 명시하는 편이 안전하다.

### 1.4 Linux 환경에서 빌드 커맨드 입력 순서

Linux shell script는 현재 파일 기준 기본값이 리팩터링 완료 source가 아니다.

```bash
SRC_DIR="${SRC_DIR:-src_260706_0.0.4}"
BUILD_TARGET="${BUILD_TARGET:-vscode}"
```

따라서 리팩터링 완료된 현재 `src/`를 기준으로 빌드하려면 반드시 `SRC_DIR=src`를 명시한다.

`web` target build:

```bash
cd /path/to/CrystalViewer-master
SRC_DIR=src BUILD_TARGET=web ./build-wasm-linux.sh
```

`vscode` target build:

```bash
cd /path/to/CrystalViewer-master
SRC_DIR=src BUILD_TARGET=vscode ./build-wasm-linux.sh
```

이 차이는 중요하다. Linux script를 기본값 그대로 실행하면 `src_260706_0.0.4`를 mount하므로, 리팩터링 완료 후의 `src/` 구조를 검증한 것이 아니다. 문서, 테스트 로그, 빌드 로그를 해석할 때 `SRC_DIR` 값이 무엇이었는지 먼저 확인해야 한다.

### 1.5 Docker mount와 CMake 경로 해석

build script는 host의 project directory를 통째로 container에 복사하지 않는다. 필요한 파일과 디렉터리만 `/work` 아래로 mount한다.

| Host 경로 | Container 경로 | 성격 |
| --- | --- | --- |
| `CMakeLists.txt` | `/work/CMakeLists.txt` | CMake project file |
| `Dependency.cmake` | `/work/Dependency.cmake` | dependency 설정 |
| `%SRC_DIR%` 또는 `${SRC_DIR}` | `/work/webassembly/src` | 현재 source tree |
| `dependencies` | `/work/webassembly/dependencies` | VTK 및 third-party dependency |
| `resources` | `/work/webassembly/resources` | WASM preload resource |
| `build-wasm-output/<target>` | `/out` | artifact output |

이 mount 구조 때문에 `CMakeLists.txt`의 source list는 다음처럼 작성되어 있다.

```cmake
add_executable(${PROJECT_NAME}
  webassembly/src/main.cpp
  webassembly/src/platform/build_profile.h
  webassembly/src/platform/host_capabilities.h
  ...
)
```

Host에서 보면 이 파일들은 다음과 같이 대응된다.

| CMake 경로 | Host 작업 경로 |
| --- | --- |
| `webassembly/src/main.cpp` | `src/main.cpp` |
| `webassembly/src/platform/build_profile.h` | `src/platform/build_profile.h` |
| `webassembly/src/ui/app_shell/app_runtime.cpp` | `src/ui/app_shell/app_runtime.cpp` |
| `webassembly/src/file/application/file_actions.cpp` | `src/file/application/file_actions.cpp` |

따라서 CMake source list를 읽을 때 `webassembly/src`를 별도 source directory로 오해하면 안 된다. 이 프로젝트의 WASM build에서는 container 내부 경로가 `webassembly/src`일 뿐, 실제 분석 기준 source는 host의 `src/`이다.

### 1.6 `web`과 `vscode` build target 차이

`BUILD_TARGET`은 script 내부에서 `WB_USE_PTHREADS` 값으로 변환된다.

| `BUILD_TARGET` | `WB_USE_PTHREADS` | 주요 성격 |
| --- | --- | --- |
| `web` | `ON` | pthreads enabled, Next.js workbench에서 `createViewer` bootstrap 사용 |
| `vscode` | `OFF` | pthreads disabled, VSCode WebView host에서 `callMain` 및 `_onBrowserResize` 계약 사용 |

`CMakeLists.txt`는 `WB_USE_PTHREADS` 값에 따라 compile/link option과 compile definition을 나눈다.

`web` target의 핵심 link 계약:

```text
-sUSE_PTHREADS=1
-sPTHREAD_POOL_SIZE=5
-sSHARED_MEMORY=1
-sEXPORTED_FUNCTIONS=['_main','_malloc','_free']
-sEXPORTED_RUNTIME_METHODS=['FS','WORKERFS']
-sMODULARIZE=1
-sEXPORT_NAME='createViewer'
```

`vscode` target의 핵심 link 계약:

```text
-sUSE_PTHREADS=0
-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize
-sEXPORTED_RUNTIME_METHODS=FS,WORKERFS,callMain
```

compile definition도 함께 나뉜다.

| 조건 | compile definition |
| --- | --- |
| `WB_USE_PTHREADS=ON` | `WB_USE_PTHREADS=1`, `WB_VSCODE_EXTENSION=0` |
| `WB_USE_PTHREADS=OFF` | `WB_USE_PTHREADS=0`, `WB_VSCODE_EXTENSION=1` |

이 값들은 단순 optimization option이 아니다. Host가 WASM module을 어떻게 bootstrap하고 어떤 exported symbol을 호출할지에 영향을 준다. 따라서 `CMakeLists.txt`, `platform`, `bind_function.cpp`, Next.js workbench, VSCode WebView 쪽을 수정할 때는 `web`과 `vscode` target을 분리해서 생각해야 한다.

### 1.7 CMake source list와 active source 확인

현재 `src/` root에 있는 파일은 다음이다.

| 파일 | 성격 | active C++ source 여부 |
| --- | --- | --- |
| `src/main.cpp` | WASM/C++ 진입점 | 예 |
| `src/bind_function.cpp` | embind/API export | 예 |
| `src/batchOnly.md` | 문서성 파일 | 아니오 |
| `src/imgui.ini` | ImGui 설정성 파일 | 아니오 |

Phase 12 최종 inventory 기준으로 root active C/C++ source는 `src/main.cpp`, `src/bind_function.cpp` 두 파일뿐이다. 이 두 파일은 Host contract 예외로 root에 남아 있다. 나머지 기능 구현은 feature directory 아래로 이동했다.

리팩터링 완료 후 제거된 것으로 확인된 주요 legacy/root 경로는 다음이다.

| 제거된 경로 | 의미 |
| --- | --- |
| `src/atoms/atoms_template.cpp`, `src/atoms/atoms_template.h` | 기존 Atoms 총괄 객체 제거 |
| `src/atoms/ui` | Atoms 전용 UI folder를 `src/ui/*` 구조로 재배치 |
| `src/atoms/application` | 계획 외 application facade 잔여 제거 |
| `src/build/infrastructure`, `src/edit/infrastructure`, `src/windows/infrastructure` | 필요 없는 infrastructure layer 제거 |
| `src/utilities/domain`, `src/utilities/infrastructure`, `src/viewer/domain` | 불필요 계층 제거 |
| `src/ui/common`, `src/ui/mesh`, `src/icon` | UI 공통/mesh/icon 구조 재배치 |

CMake source list를 수정할 때는 다음 원칙을 지킨다.

- 새 `.cpp`가 실제 build에 필요하면 `CMakeLists.txt`의 `add_executable` source list에 추가한다.
- header-only 파일은 build에는 직접 필요 없을 수 있지만, 현재 CMake는 많은 header도 source list에 포함해 추적성을 유지한다.
- `webassembly/src/...`로 경로를 쓰되 실제 파일은 `src/...` 아래에 있어야 한다.
- 삭제한 파일 경로가 CMake에 남으면 container build에서 source existence error 또는 compile error가 난다.
- root active source를 늘리는 변경은 구조 정책 위반일 수 있으므로, 특별한 Host/API 진입점이 아니라면 feature directory 아래에 배치한다.

### 1.8 빌드 산출물과 배포 위치

build script는 build가 성공하면 container 내부 build 결과를 `/out`으로 복사한다. Host에서는 다음 위치에 산출물이 생긴다.

```text
build-wasm-output/<BUILD_TARGET>/VTK-Workbench.js
build-wasm-output/<BUILD_TARGET>/VTK-Workbench.wasm
build-wasm-output/<BUILD_TARGET>/VTK-Workbench.data
```

예를 들어 Windows `web` target build 결과는 다음 위치다.

```text
build-wasm-output/web/VTK-Workbench.js
build-wasm-output/web/VTK-Workbench.wasm
build-wasm-output/web/VTK-Workbench.data
```

VSCode target은 다음 위치다.

```text
build-wasm-output/vscode/VTK-Workbench.js
build-wasm-output/vscode/VTK-Workbench.wasm
build-wasm-output/vscode/VTK-Workbench.data
```

`CMakeLists.txt`에는 `install()` 호출 시 `${CMAKE_SOURCE_DIR}/public/wasm`으로 `.js`, `.wasm`, `.data`를 복사하는 rule도 있다. 다만 현재 build script의 기본 artifact 확인 위치는 `build-wasm-output/<target>`이다. Web/Next.js runtime에서 실제로 어떤 artifact를 읽는지는 21장에서 별도로 확인한다.

### 1.9 `web` 산출물 수동 테스트 단계

`BUILD_TARGET=web`으로 `build-wasm-windows.bat` 또는 `build-wasm-linux.sh` 실행이 끝나면 다음 세 파일이 있어야 한다.

```text
build-wasm-output/web/VTK-Workbench.js
build-wasm-output/web/VTK-Workbench.wasm
build-wasm-output/web/VTK-Workbench.data
```

이 시점부터 Web/Next.js 수동 테스트는 Docker 배포 이미지 build와 container 실행으로 진행한다. `Dockerfile.deploy`는 `build-wasm-output/web/`의 세 파일을 image 내부 `public/wasm/`으로 복사하므로, Docker 수동 테스트에서는 별도로 `public/wasm`에 복사하지 않아도 된다.

PowerShell 또는 CMD에서 실행하는 기본 순서는 다음과 같다.

```powershell
cd C:\Users\user\Downloads\CrystalViewer-master
docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

container가 실행되면 browser에서 다음 URL을 연다.

```text
http://localhost:3000/workbench
```

`3000` port가 이미 사용 중이면 host port만 바꿔 실행한다.

```powershell
docker run --rm -p 3001:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

이 경우 확인 URL은 다음과 같다.

```text
http://localhost:3001/workbench
```

HTTP smoke만 빠르게 확인하려면 detached 실행 후 `curl.exe`로 확인하고 container를 중지한다.

```powershell
docker run --rm -d -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
curl.exe -I http://localhost:3000/workbench
curl.exe -I http://localhost:3000/wasm/VTK-Workbench.js
curl.exe -I http://localhost:3000/wasm/VTK-Workbench.wasm
curl.exe http://localhost:3000/api/health
docker stop crystalviewer-test
```

수동 UI 확인에서는 다음을 최소 기준으로 본다.

- `/workbench`가 열리고 canvas가 viewport를 채우는가.
- browser console에 `VtkModule runtime initialized.`와 `VtkModule instance initialized.`가 출력되는가.
- About dialog의 build target/phase 정보가 기대값과 맞는가.
- File import, export fallback, progress popup, main menu/window 동작이 기본 smoke를 통과하는가.
- `build-wasm-output/web` 산출물을 사용했는지, `vscode` 산출물을 섞지 않았는가.

### 1.10 `vscode` 산출물 수동 테스트 단계

`BUILD_TARGET=vscode`로 build script 실행이 끝나면 다음 세 파일이 있어야 한다.

```text
build-wasm-output/vscode/VTK-Workbench.js
build-wasm-output/vscode/VTK-Workbench.wasm
build-wasm-output/vscode/VTK-Workbench.data
```

VSCode Extension 수동 테스트는 이 세 파일을 Extension project의 `media/`로 복사한 뒤 VSIX package를 만들고 VS Code에 설치하는 순서로 진행한다. 기존 리팩터링 검증에서는 extension root로 다음 경로를 사용했다.

```text
C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main
```

환경이 다르면 `$extensionRoot`만 실제 extension project 경로로 바꾼다.

PowerShell 기준 복사 단계:

```powershell
cd C:\Users\user\Downloads\CrystalViewer-master
$extensionRoot = "C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main"

Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.js "$extensionRoot\media\VTK-Workbench.js"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.wasm "$extensionRoot\media\VTK-Workbench.wasm"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.data "$extensionRoot\media\VTK-Workbench.data"
```

VSIX package 생성:

```powershell
Push-Location $extensionRoot
vsce.cmd package
```

`vsce.cmd`가 전역 설치되어 있지 않으면 다음 명령을 사용한다.

```powershell
npx @vscode/vsce package
```

생성된 VSIX를 VS Code에 설치한다.

```powershell
$vsix = Get-ChildItem -Filter "crystal-viewer-*.vsix" |
  Sort-Object LastWriteTime -Descending |
  Select-Object -First 1

code.cmd --install-extension $vsix.FullName --force
Pop-Location
```

설치 확인은 다음처럼 수행할 수 있다.

```powershell
code.cmd --list-extensions --show-versions | Select-String "crystal"
```

VSCode Extension 수동 UI 확인에서는 다음을 최소 기준으로 본다.

- Extension package/install이 성공하고 VS Code Extensions 목록에 Crystal Viewer가 보이는가.
- Extension 명령으로 WebView를 열었을 때 `vscode` 산출물의 `callMain` bootstrap이 정상 동작하는가.
- WebView resize 시 `_onBrowserResize` 계약이 깨지지 않는가.
- VSCode profile의 File menu 표시/숨김 정책과 기본 font preset이 기대값과 맞는가.
- export가 `window.vscodeApi.postMessage({ type: "exportFile", fileName, content })` 우선 경로를 사용하는가.
- `build-wasm-output/vscode` 산출물을 사용했는지, `web` 산출물을 `media/`에 섞지 않았는가.

`web`과 `vscode` 산출물은 bootstrap 방식과 pthread 설정이 다르다. 따라서 Docker `/workbench` 테스트에는 `web` 산출물을, VSCode Extension 테스트에는 `vscode` 산출물을 사용해야 한다.

### 1.11 변경 시 체크리스트

빌드 기준 파일이나 source list를 수정할 때는 다음을 확인한다.

- `SRC_DIR=src`로 빌드했는가.
- `BUILD_TARGET=web`과 `BUILD_TARGET=vscode` 중 어떤 계약을 검증했는가.
- Linux script를 사용했다면 기본값 대신 `SRC_DIR=src`를 명시했는가.
- `web` build 이후 Docker image build와 `/workbench` 수동 테스트를 수행했는가.
- `vscode` build 이후 extension `media/` 복사, `vsce.cmd package`, `code.cmd --install-extension ... --force` 단계를 수행했는가.
- 새 source/header가 `src/` 아래 실제 위치와 CMake `webassembly/src/...` 경로에 모두 맞는가.
- 새 root-level `.cpp` 또는 `.h`를 추가하지 않았는가. 추가했다면 Host/API 진입점이어야 하는 이유가 있는가.
- `web` target의 `createViewer` bootstrap과 `vscode` target의 `callMain`, `_onBrowserResize` 계약이 깨지지 않았는가.
- Emscripten link option의 exported function/runtime method 변경이 JS/VSCode host 호출부와 맞는가.
- artifact 위치가 `build-wasm-output/<target>`인지, `public/wasm`인지 혼동하지 않았는가.

### 1.12 요약

현재 코드 가이드의 빌드 기준은 `SRC_DIR=src`이다. Windows build script는 이 기준을 기본값으로 사용하지만, Linux build script는 현재 기본값이 이전 snapshot이므로 `SRC_DIR=src`를 명시해야 한다.

`CMakeLists.txt`의 `webassembly/src/...` 경로는 Docker container 내부 mount 경로이며, host에서 실제 수정할 파일은 `src/...`이다. `web` target은 pthreads enabled modular `createViewer` 계약을 사용하고, `vscode` target은 pthreads disabled non-modular `callMain`/`_onBrowserResize` 계약을 사용한다.

빌드 산출물 생성 이후에는 target별 수동 테스트 경로가 다르다. `web` 산출물은 Docker 배포 image를 만들어 `/workbench`에서 확인하고, `vscode` 산출물은 VSCode Extension project의 `media/`로 복사한 뒤 `vsce.cmd package`와 `code.cmd --install-extension ... --force` 단계로 확인한다.

root active C++ source는 `src/main.cpp`, `src/bind_function.cpp` 두 파일뿐이다. 나머지 기능 구현은 feature directory 아래에 있어야 하며, source list 변경 시 이 구조 기준을 유지해야 한다.

## 2. 리팩터링 후 전체 구조 개요

Phase 12 완료 후 `src/`는 기존 root 중심 구조에서 feature-based 구조로 바뀌었다. 예전에는 `App`, `VtkViewer`, `FileLoader`, `AtomsTemplate` 같은 큰 객체를 따라 읽는 방식이 자연스러웠지만, 현재는 feature별 `domain`, `application`, `infrastructure`, `ui` 경계를 먼저 이해한 뒤 각 use case를 따라 읽는 방식이 더 안전하다.

이 장은 이후 3장부터 20장까지의 세부 분석을 읽기 위한 지도 역할을 한다.

### 2.1 분석 주안점

리팩터링 후 전체 구조를 볼 때는 다음을 먼저 확인한다.

- root에는 Host/API 진입점만 남아 있는가.
- 기능별 directory가 명확한가.
- `domain`, `application`, `infrastructure`, `ui`가 책임을 나누고 있는가.
- `application`과 `domain`이 ImGui, VTK, Emscripten 같은 concrete runtime에 직접 묶이지 않는가.
- UI가 infrastructure concrete를 직접 include하지 않고 action, controller, mapper, gateway를 통해 연결되는가.
- legacy adapter와 compatibility facade가 기능 경계 안에 제한되어 있는가.
- build source list가 실제 source tree와 일치하는가.

현재 구조의 핵심은 "파일을 종류별로 모은 구조"가 아니라 "기능을 중심으로 나눈 뒤, 기능 내부에서 책임 계층을 분리한 구조"이다.

### 2.2 현재 `src/` top-level 구조

현재 `src/`의 top-level directory는 다음과 같다.

```text
src/
├─ atoms/
├─ build/
├─ common/
├─ config/
├─ data/
├─ edit/
├─ enum/
├─ file/
├─ macro/
├─ measurement/
├─ mesh/
├─ platform/
├─ settings/
├─ ui/
├─ utilities/
├─ viewer/
├─ windows/
├─ main.cpp
└─ bind_function.cpp
```

기능 모듈별 계층 구조는 다음처럼 나뉜다.

```text
src/atoms/
├─ domain/
└─ infrastructure/

src/build/
├─ domain/
└─ application/

src/data/
├─ domain/
├─ application/
└─ infrastructure/

src/edit/
├─ domain/
└─ application/

src/file/
├─ domain/
├─ application/
└─ infrastructure/

src/measurement/
├─ domain/
├─ application/
└─ infrastructure/

src/mesh/
├─ domain/
├─ application/
└─ infrastructure/

src/viewer/
├─ application/
└─ infrastructure/

src/windows/
├─ domain/
└─ application/
```

UI는 feature 내부가 아니라 `src/ui/*` 아래에 모여 있다.

```text
src/ui/
├─ app_shell/
├─ build/
├─ data/
├─ dialogs/
├─ edit/
├─ file/
├─ fonts/
├─ icons/
├─ measurement/
├─ menu/
├─ utilities/
├─ viewer/
├─ widgets/
└─ windows/
```

`utilities`는 조금 특수하다. `src/utilities/application`은 application layer를 담당하고, `src/utilities/brillouin_zone`은 Brillouin zone 계산, 상태, VTK plot session, scene gateway를 함께 포함하는 feature submodule이다. 이 구조는 16장에서 별도로 설명한다.

### 2.3 feature별 역할 요약

각 top-level feature의 역할은 다음과 같이 볼 수 있다.

| Feature | 주요 역할 | 세부 장 |
| --- | --- | --- |
| `platform` | build profile, host capability, VSCode WebView bridge | 4장 |
| `ui/app_shell` | app runtime, dockspace, focus, layout shell | 5장 |
| `windows`, `settings` | window id/state, visibility, focus, 기본 UI 설정 | 6장 |
| `ui/menu` | main menu, visibility policy, feature action routing | 7장 |
| `viewer` | camera/input/action, VTK scene gateway, viewer adapter | 8장 |
| `mesh` | mesh data/runtime, mesh manager, UNV reader, volume setting | 9장 |
| `atoms` | atom/bond/cell runtime, crystal structure, element database | 10장 |
| `build` | structure 생성 use case, bravais lattice, periodic table 연결 | 11장 |
| `edit` | atom/bond/cell 편집 use case | 12장 |
| `file` | import/export request, coordinator, format registry, host bridge | 13장 |
| `data` | charge density, slice view, magnetization arrow | 14장 |
| `measurement` | measurement 계산, action, VTK overlay | 15장 |
| `utilities` | Brillouin zone 계산/표시, utilities window | 16장 |
| `common`, `config`, `enum`, `macro` | 공통 value/action/helper/enum/config | 17장 |
| `ui/fonts`, `ui/icons`, `ui/widgets`, `ui/dialogs` | 공통 UI resource와 widget | 18장 |

이 표는 코드를 처음 읽을 때의 index로 사용하면 된다. 예를 들어 camera 동작을 바꾸고 싶다면 `viewer/application`과 `viewer/infrastructure`, 그리고 `ui/viewer`를 함께 읽는다. 파일 import 동작을 바꾸고 싶다면 `file/domain`, `file/application`, `file/infrastructure`, `ui/file`, 그리고 필요 시 parser를 함께 읽는다.

### 2.4 계층별 책임

리팩터링 이후의 기본 계층은 다음과 같다.

| 계층 | 위치 | 책임 |
| --- | --- | --- |
| `domain` | `src/<feature>/domain` | 순수 상태, value object, command/result, 계산 규칙, enum성 모델 |
| `application` | `src/<feature>/application` | use case 조율, service/controller/action, gateway interface 사용 |
| `infrastructure` | `src/<feature>/infrastructure` | VTK, parser, Host bridge, legacy adapter, concrete runtime 연결 |
| `ui` | `src/ui/<feature or area>` | ImGui window/panel/dialog/menu, 사용자 interaction 수집 |
| `platform` | `src/platform` | build target, host capability, VSCode/WebView bridge |
| `common` | `src/common` | feature 간 공유되는 작은 value/action/helper |

일반적인 의존 방향은 다음이다.

```text
UI
-> application action/controller/service
-> domain value/rule
-> application gateway interface
-> infrastructure adapter/concrete runtime
```

이 흐름을 단순화하면 다음과 같다.

```text
사용자 입력 또는 Host 호출
-> UI/menu/dialog 또는 bind_function/platform bridge
-> feature application action/coordinator/service
-> domain command/request/result
-> infrastructure gateway/adapter
-> VTK/ImGui/Emscripten/파일 I/O/runtime object
```

주의할 점은 `infrastructure`가 항상 마지막에만 호출된다는 뜻은 아니라는 것이다. Host bridge처럼 `infrastructure`가 외부 입력을 받는 경우도 있다. 다만 그 경우에도 feature 내부의 use case는 application service/coordinator로 위임하고, domain 규칙은 domain type으로 표현하는 것이 기준이다.

### 2.5 root active source의 의미

현재 `src` root에 남아 있는 active C++ source는 두 파일이다.

| 파일 | 역할 | root에 남아 있는 이유 |
| --- | --- | --- |
| `src/main.cpp` | WASM app 초기화와 main loop 진입점 | Emscripten/CMake executable entry |
| `src/bind_function.cpp` | embind 기반 Host API export | JS/Host가 호출하는 외부 API 계약 |

두 파일은 feature 내부의 일반 구현 파일이 아니라 Host/runtime 계약과 직접 닿는 root entry이다. 따라서 root에 남아 있는 것은 구조 위반이 아니라 예외로 취급한다.

반대로 새 기능 구현을 root에 추가하는 것은 피해야 한다. 예를 들어 viewer camera 기능을 추가한다면 `src/viewer/application` 또는 `src/viewer/infrastructure`에 배치하고, UI가 필요하면 `src/ui/viewer`에 둔다. 파일 import 기능이면 `src/file/*` 아래에 배치한다.

root에 함께 존재하는 `src/batchOnly.md`, `src/imgui.ini`는 active C++ source가 아니다. `batchOnly.md`는 문서성 파일이고, `imgui.ini`는 설정성 파일이다. 분석과 build source 기준에서는 `main.cpp`, `bind_function.cpp`와 구분해서 다룬다.

### 2.6 리팩터링 전 guide와 달라진 읽기 순서

리팩터링 전 guide는 다음 축을 중심으로 읽었다.

```text
main.cpp
-> App
-> VtkViewer / FileLoader / MeshManager / AtomsTemplate
-> UI / rendering / file loading 세부 구현
```

리팩터링 후에는 다음 순서가 더 적절하다.

```text
main.cpp, bind_function.cpp
-> platform/host contract
-> ui/app_shell
-> menu/action routing
-> feature application service/controller
-> feature domain type
-> feature infrastructure gateway/adapter
-> feature UI window/panel
```

즉, 이제는 "큰 객체 하나가 무엇을 다 들고 있는가"보다 "사용자 요청 하나가 어느 feature의 application service로 들어가고, 어떤 gateway를 통해 runtime으로 반영되는가"를 따라가야 한다.

예를 들어 파일 import 흐름은 다음처럼 읽는다.

```text
Host 또는 UI import 요청
-> file application action/coordinator
-> file domain import request/error/kind
-> file infrastructure host/import adapter 또는 legacy loader adapter
-> atoms/mesh/data runtime 반영
-> UI update
```

Viewer camera 흐름은 다음처럼 읽는다.

```text
toolbar/menu/input event
-> viewer application action/input dispatcher
-> camera command/state
-> viewer camera gateway
-> VTK viewer runtime adapter
-> render invalidation
```

Measurement 흐름은 다음처럼 읽는다.

```text
measurement UI/menu event
-> measurement action/service
-> measurement mode/type/item/geometry
-> atoms scene measurement gateway
-> VTK measurement overlay renderer/session
```

### 2.7 현재 구조의 계층 분포

현재 `src/`의 C++ source/header는 대략 다음과 같은 분포를 가진다.

| 구분 | 파일 수 |
| --- | ---: |
| root active C++ source | 2 |
| `domain` 계층 | 48 |
| `application` 계층 | 93 |
| `infrastructure` 계층 | 88 |
| `ui/*` | 84 |
| 기타 common/config/enum/macro/platform/settings/utilities submodule | 나머지 |

feature별로 보면 `ui`, `atoms`, `file`, `data`, `utilities`, `measurement`, `viewer`, `mesh`, `edit`, `build`가 주요 변경 지점이다. 이 숫자는 문서 작성 시점의 구조를 빠르게 이해하기 위한 기준이며, 파일 수 자체가 품질 지표는 아니다. 중요한 것은 각 파일이 자신의 feature와 계층 책임에 맞는 위치에 있는지다.

### 2.8 경계 보존 규칙

Phase 12 완료 기준으로 다음 경계는 특히 중요하다.

- UI는 infrastructure concrete를 직접 include하지 않는다.
- application/domain은 legacy singleton을 직접 호출하지 않는다.
- application/domain은 VTK, Emscripten, ImGui, DockBuilder에 직접 의존하지 않는다.
- `src/atoms/application` 같은 계획 외 facade 경로는 남기지 않는다.
- root active source는 `main.cpp`, `bind_function.cpp`로 제한한다.
- Host/API contract는 refactoring 중에도 export name, artifact, bootstrap 방식이 유지되어야 한다.

새 코드를 추가할 때는 먼저 "어느 feature의 어느 계층인가"를 결정해야 한다. 그 결정 없이 편의상 include가 가능한 곳에 파일을 추가하면 리팩터링으로 확보한 경계가 다시 흐려진다.

대표적인 배치 기준은 다음이다.

| 만들려는 코드 | 배치 위치 |
| --- | --- |
| 순수 계산, request/result, command, enum성 상태 | `src/<feature>/domain` |
| use case 조율, service, controller, action | `src/<feature>/application` |
| VTK, parser, Host bridge, legacy runtime adapter | `src/<feature>/infrastructure` |
| ImGui window, panel, dialog, menu mapper | `src/ui/<feature or area>` |
| feature 간 공유되는 작은 action/value type | `src/common` |
| build target 또는 host capability 분기 | `src/platform` |

### 2.9 변경 시 체크리스트

새 파일을 추가하거나 기존 파일을 옮길 때는 다음을 확인한다.

- feature가 명확한가.
- domain/application/infrastructure/ui 중 어느 계층인지 설명할 수 있는가.
- CMake source list에 필요한 `.cpp`가 추가되었는가.
- header-only 파일도 추적성을 위해 CMake에 넣을지 판단했는가.
- root source에 새 구현을 추가하지 않았는가.
- UI가 application action/controller/service를 우회해서 infrastructure concrete를 직접 호출하지 않는가.
- application/domain이 VTK, Emscripten, ImGui를 include하지 않는가.
- Host/API export name이나 JS 호출 계약이 바뀌지 않았는가.
- `web`과 `vscode` target 모두에서 영향이 없는지 판단했는가.

### 2.10 요약

리팩터링 완료 후 CrystalViewer의 `src/`는 root 중심 구조가 아니라 feature-based 구조이다. root active source는 `main.cpp`, `bind_function.cpp` 두 파일로 제한되고, 기능 구현은 `viewer`, `mesh`, `atoms`, `build`, `edit`, `file`, `data`, `measurement`, `utilities` 등 feature directory 아래로 분리되어 있다.

코드를 읽을 때는 먼저 feature를 찾고, 그 안에서 `domain`, `application`, `infrastructure`, `ui` 책임을 나누어 보면 된다. Host와 runtime에 직접 닿는 코드는 `platform`, `bind_function.cpp`, 각 feature의 `infrastructure` adapter에 제한되어야 한다.

이 문서의 이후 장들은 이 기준에 따라 진입점, Host 계약, UI shell, 각 feature module, common resource, parser, legacy adapter, Web/Next.js 통합을 순서대로 분석한다.

## 3. 진입점과 Host 바인딩 분석

이 장은 `src/` root에 남아 있는 두 active C++ source를 분석한다. `src/main.cpp`는 WASM application runtime의 실행 진입점이고, `src/bind_function.cpp`는 JavaScript/Host가 호출하는 embind API export 지점이다.

리팩터링 완료 후 root에 기능 구현이 많이 남아 있지 않은 것은 의도된 결과다. root source는 Host/runtime 계약과 직접 맞닿는 entry만 소유하고, 실제 기능은 `ui/app_shell`, `viewer`, `mesh`, `file`, `atoms`, `data` 등 feature module로 위임한다.

### 3.1 분석 주안점

3장에서 확인해야 할 핵심은 다음이다.

- `main.cpp`는 GLFW, ImGui, Emscripten main loop를 초기화하고 매 프레임 `App::Render()`에 위임한다.
- `bind_function.cpp`는 JS/Host에서 호출하는 public WASM API 이름을 고정한다.
- 두 파일은 root active source 예외이며, 일반 기능 구현을 추가하는 장소가 아니다.
- `main.cpp`는 concrete runtime인 GLFW, ImGui, Emscripten을 직접 include해도 되는 bootstrap layer이다.
- `bind_function.cpp`는 Host-facing wrapper만 두고 실제 처리는 `App`, `FileLoader`, `MeshManager` facade로 위임한다.
- Host/API 이름은 C++ 내부 함수명과 별개로 외부 계약이므로, 리팩터링 시 변경에 특히 주의한다.

### 3.2 직접 의존성

`src/main.cpp`의 주요 직접 의존성은 다음이다.

| include | 구분 | 역할 | 이 파일에서 필요한 이유 |
| --- | --- | --- | --- |
| `ui/app_shell/app_runtime.h` | 내부 UI app shell | `App` singleton | 전체 UI frame rendering과 layout/menu/window orchestration 위임 |
| `ui/fonts/font_manager.h` | 내부 UI resource | font manager singleton | ImGui context 생성 이후 font resource 초기화 |
| `mesh/application/mesh_manager.h` | 내부 application | mesh manager singleton | 기존 runtime 초기화 순서 보존 |
| `platform/vscode_webview_bridge.h` | 내부 platform | VSCode resize bridge | GLFW window pointer를 VSCode resize callback adapter에 등록 |
| `<GLFW/glfw3.h>` | 외부 runtime | window/context/input | WebGL/OpenGL context 생성과 event polling |
| `<imgui_impl_glfw.h>` | 외부 UI backend | ImGui GLFW backend | GLFW 입력과 ImGui platform backend 연결 |
| `<imgui_impl_opengl3.h>` | 외부 UI backend | ImGui OpenGL backend | ImGui draw data를 WebGL/OpenGL로 렌더링 |
| `<emscripten/emscripten.h>` | 외부 WASM runtime | main loop, JS bridge | browser event loop와 C++ frame callback 연결 |
| `<emscripten/html5.h>` | 외부 WASM runtime | canvas/device API | canvas 크기 조회 |

`src/bind_function.cpp`의 주요 직접 의존성은 다음이다.

| include | 구분 | 역할 | 이 파일에서 필요한 이유 |
| --- | --- | --- | --- |
| `ui/app_shell/app_runtime.h` | 내부 UI app shell | App static host API | IDBFS, ImGui ini, progress popup API 위임 |
| `file/infrastructure/file_loader_runtime_adapter.h` | 내부 infrastructure/compat facade | FileLoader host API | 파일 import/export 관련 기존 embind API 이름 유지 |
| `mesh/application/mesh_manager.h` | 내부 application | debug mesh tree | `DEBUG_BUILD`에서 mesh tree 출력 API 제공 |
| `<emscripten/bind.h>` | 외부 WASM binding | embind | JS에서 호출할 C++ function binding |

`bind_function.cpp`는 `namespace host_api` 안에 얇은 wrapper를 두고, `EMSCRIPTEN_BINDINGS(Constant)`에서 외부 이름을 등록한다. 이 파일에서 parsing, rendering, scene mutation 같은 실제 작업을 직접 구현하지 않는 것이 현재 구조의 핵심이다.

### 3.3 책임 범위

두 root 파일의 책임은 명확히 제한되어 있다.

| 파일 | 담당하는 것 | 담당하지 않는 것 |
| --- | --- | --- |
| `src/main.cpp` | WASM process 진입, GLFW window/context 생성, ImGui context/backend 초기화, Emscripten main loop 등록, 매 프레임 `App::Render()` 호출 | feature별 UI rendering 세부, 파일 parsing, VTK actor 생성, domain 계산, Host import/export 세부 |
| `src/bind_function.cpp` | JS/Host가 호출할 embind export name 등록, Host-facing wrapper 제공 | file parsing 구현, dialog rendering, scene mutation 구현, export text 생성, bridge JS 세부 |

`main.cpp`는 concrete dependency를 직접 가진다. 이는 계층 위반이 아니라 bootstrap layer의 책임이다. 반대로 `domain`이나 `application` 계층 파일이 `main.cpp`처럼 ImGui/GLFW/Emscripten을 직접 include하면 구조 경계가 약해진다.

`bind_function.cpp`는 Host API boundary이다. 이 파일에서 이름이 바뀌면 JS/Next.js/VSCode WebView 쪽 호출이 깨질 수 있다. 내부 구현을 옮기더라도 embind export name은 별도 migration 없이 변경하지 않는 것이 원칙이다.

### 3.4 `main.cpp` 코드 구조

`main.cpp`는 다음 구조로 읽으면 된다.

| 단위 | 종류 | 역할 |
| --- | --- | --- |
| `MainLoopForEmscriptenP` | file-static `std::function<void()>` | Emscripten C callback에서 실행할 C++ frame lambda 보관 |
| `MainLoopForEmscripten()` | file-static function | `emscripten_set_main_loop()`에 넘기는 C callback adapter |
| `EMSCRIPTEN_MAINLOOP_BEGIN/END` | macro | 일반 loop처럼 보이는 frame body를 Emscripten main loop callback으로 변환 |
| `OnGlfwError()` | free function | GLFW error code를 spdlog message로 변환 |
| `main()` | process entry | runtime 초기화, window/context/backend 준비, frame loop 등록 |

초기화 순서는 다음과 같다.

```text
main()
-> App::Instance()
-> MeshManager::Instance()
-> glfwInit()
-> canvas size 조회
-> glfwCreateWindow()
-> platform::RegisterVscodeResizeWindow(window)
-> glfwMakeContextCurrent(window)
-> ImGui::CreateContext()
-> FontManager::Instance()
-> App style/font 초기화
-> ImGui GLFW/OpenGL backend 초기화
-> App::InitImGuiWindows()
-> emscripten_set_main_loop()
```

`platform::RegisterVscodeResizeWindow(window)` 호출은 `glfwCreateWindow()` 직후, `glfwMakeContextCurrent()` 이전에 유지되어 있다. VSCode/WebView target에서 `_onBrowserResize` callback이 같은 `GLFWwindow*`를 갱신해야 하므로, 이 등록 순서는 Host 계약과 연결된다.

### 3.5 `main.cpp` 실행 흐름

초기화 이후 매 프레임 흐름은 다음이다.

```text
Emscripten browser event loop
-> MainLoopForEmscripten()
-> glfwPollEvents()
-> iconified 상태면 sleep 후 skip
-> ImGui_ImplOpenGL3_NewFrame()
-> ImGui_ImplGlfw_NewFrame()
-> ImGui::NewFrame()
-> App::Render()
-> ImGui::Render()
-> ImGui_ImplOpenGL3_RenderDrawData()
-> multi-viewport platform window update
-> glfwSwapBuffers()
```

`main.cpp`가 실제 feature window를 직접 그리지 않는 점이 중요하다. 모든 창 표시, DockSpace, menu, progress popup, viewer window, file dialog rendering은 `App::Render()` 이후 app shell과 feature action으로 들어간다.

주요 위임 관계는 다음이다.

| 호출 | 방향 | 설명 |
| --- | --- | --- |
| `main -> App::Instance()` | root entry에서 app shell | UI orchestration singleton 준비 |
| `main -> MeshManager::Instance()` | root entry에서 mesh application | 기존 mesh runtime 초기화 순서 보존 |
| `main -> platform::RegisterVscodeResizeWindow()` | root entry에서 platform adapter | VSCode resize callback이 갱신할 GLFW window 등록 |
| `main -> FontManager::Instance()` | root entry에서 UI font resource | ImGui context 이후 font manager 준비 |
| `main -> app.InitImGuiWindows()` | root entry에서 app shell | 주요 window singleton/runtime facade 초기화 |
| `main loop -> app.Render()` | frame callback에서 app shell | 매 프레임 실제 UI/render orchestration 위임 |

### 3.6 `bind_function.cpp` 코드 구조와 export 목록

`bind_function.cpp`는 `namespace host_api` 안에 static wrapper를 만들고, embind export name을 등록한다. 현재 등록된 API는 다음이다.

| JS export name | C++ wrapper | 실제 위임 대상 | 역할 |
| --- | --- | --- | --- |
| `initIdbfs` | `host_api::InitIdbfs()` | `App::InitIdbfs()` | `/settings` IDBFS mount |
| `saveImGuiIniFile` | `host_api::SaveImGuiIniFile()` | `App::SaveImGuiIniFile()` | ImGui/window visibility 설정 저장 |
| `loadImGuiIniFile` | `host_api::LoadImGuiIniFile()` | `App::LoadImGuiIniFile()` | ImGui/window visibility 설정 복원 |
| `loadArrayBuffer` | `host_api::LoadArrayBuffer()` | `FileLoader::LoadArrayBuffer()` | MemFS에 올라온 mesh/XSF 파일 loading |
| `loadChgcarFile` | `host_api::LoadChgcarFile()` | `FileLoader::LoadChgcarFile()` | CHGCAR parser entry |
| `handleXSFGridFile` | `host_api::HandleXSFGridFile()` | `FileLoader::HandleXSFGridFile()` | XSF DATAGRID_3D import entry |
| `handleStructureFile` | `host_api::HandleStructureFile()` | `FileLoader::HandleStructureFile()` | 구조 파일 자동 판별 import entry |
| `writeChunk` | `host_api::WriteChunk()` | `FileLoader::WriteChunk()` | JS chunk를 WASM/MemFS file handle에 기록 |
| `closeFile` | `host_api::CloseFile()` | `FileLoader::CloseFile()` | streaming file handle 종료 |
| `processFileInBackground` | `host_api::ProcessFileInBackground()` | `FileLoader::ProcessFileInBackground()` | 일반 mesh background loading entry |
| `showProgressPopup` | `host_api::ShowProgressPopup()` | `App::ShowProgressPopup()` | loading progress popup 표시/숨김 |
| `setProgressPopupText` | `host_api::SetProgressPopupText()` | `App::SetProgressPopupText()` | loading progress popup 문구 설정 |
| `printMeshTree` | `host_api::PrintMeshTree()` | `MeshManager::PrintMeshTree()` | `DEBUG_BUILD`에서만 mesh tree debug 출력 |

이 목록이 JS/TypeScript 쪽 `VtkModule` 계약의 C++ 원천이다. 새 API를 Host에 노출하려면 적어도 다음을 함께 맞춰야 한다.

- `src/bind_function.cpp` embind export
- `app/workbench/page.tsx`의 local `VtkWasmModule` type
- `types/vtk.d.ts`의 global module type
- 실제 Host 호출부 또는 component
- 필요하면 VSCode WebView script type/호출부

현재 `app/workbench/page.tsx`와 `components/LiferayIntegrateButton.tsx`에는 `exportXSF`, `integrateXSF` optional type/use가 보이지만, 이 문서 작성 시점의 `bind_function.cpp` export 목록에는 두 이름이 등록되어 있지 않다. File menu의 integrate/export는 `file::application::FileActions`와 `FileLoader` compatibility facade 경로로 동작한다. React/Host에서 직접 `VtkModule.integrateXSF()`를 호출하려면 21장에서 TypeScript/embind 계약을 다시 맞춰야 한다.

### 3.7 데이터 구조와 상태

3장에서 중요한 상태는 다음이다.

| 이름 | 위치 | 타입 | 역할 | 수명/소유권 |
| --- | --- | --- | --- | --- |
| `MainLoopForEmscriptenP` | `main.cpp` | `std::function<void()>` | Emscripten main loop가 실행할 frame lambda | process lifetime |
| `window` | `main()` | `GLFWwindow*` | WebGL/OpenGL context와 input event 대상 | GLFW가 소유, `main()` 종료 시 destroy |
| `App::Instance()` | app shell | singleton | UI orchestration, DockSpace, menu, windows, settings | process lifetime |
| `MeshManager::Instance()` | mesh application | singleton | mesh tree/state | process lifetime |
| `FontManager::Instance()` | UI font | singleton | ImGui font/icon resource | ImGui context 이후 |
| `ImGuiIO& io` | ImGui context | reference | config flag, display state, font scale | ImGui context lifetime |
| `/settings` IDBFS | App static API | Emscripten FS mount | ImGui/window visibility persistence | Host module lifetime |
| MemFS root files | FileLoader API | Emscripten FS files | Host에서 전달한 file bytes | import/load 흐름별 생성/삭제 |

`main.cpp`는 ImGui ini 자동 저장을 끄기 위해 `io.IniFilename = nullptr`을 설정한다. 설정 저장/복원은 `App::SaveImGuiIniFile()`과 `App::LoadImGuiIniFile()`의 명시적 Host API 경로를 사용한다.

파일 import 관련 data flow는 다음처럼 root binding을 지나 feature 쪽으로 들어간다.

```text
Host JS
-> VtkModule.writeChunk()/closeFile()/handleStructureFile()
-> bind_function.cpp host_api wrapper
-> FileLoader compatibility facade
-> file application coordinator/registry
-> parser/runtime adapter
-> atoms/mesh/data/viewer state 반영
```

### 3.8 오류 처리와 주의점

`main.cpp`의 실패 경로는 비교적 단순하다.

- `glfwInit()` 실패 시 error callback을 등록하고 `-1`을 반환한다.
- `glfwCreateWindow()` 실패 시 error log를 남기고 `glfwTerminate()` 후 `-1`을 반환한다.
- Emscripten main loop 등록 이후에는 browser event loop가 frame callback을 계속 호출한다.
- iconified 상태에서는 `ImGui_ImplGlfw_Sleep(10)` 후 해당 frame을 건너뛴다.

초기화 순서에서 특히 중요한 지점은 다음이다.

- `ImGui::CreateContext()` 이전에 FontManager나 ImGui style 접근을 호출하지 않는다.
- `glfwCreateWindow()` 직후 `platform::RegisterVscodeResizeWindow(window)` 호출 위치를 보존한다.
- `io.IniFilename = nullptr` 설정은 App의 명시적 settings 저장/복원 경로와 연결된다.
- `App::InitImGuiWindows()`는 ImGui context와 backend 초기화 이후 호출한다.
- `App::Render()`는 `ImGui::NewFrame()` 이후, `ImGui::Render()` 이전에 호출한다.

`bind_function.cpp`에서 주의할 점은 이름 계약이다.

- embind export name은 Host에서 직접 호출하는 public API다.
- wrapper 내부 C++ 함수명은 바꿀 수 있어도 export string은 별도 migration 없이 바꾸면 안 된다.
- JS에서 넘기는 file name은 대부분 MemFS root 기준 이름이다.
- `writeChunk`는 JS heap pointer와 length를 받으므로 `_malloc`, `HEAPU8`, `_free` 호출 순서가 Host 쪽에서 맞아야 한다.
- `showProgressPopup`과 `setProgressPopupText`는 Host import flow의 UX 상태와 연결된다.

### 3.9 변경 시 체크리스트

`main.cpp`를 수정할 때는 다음을 확인한다.

- `web` target에서 `createViewer` bootstrap이 유지되는가.
- `vscode` target에서 `_onBrowserResize` callback과 canvas resize 흐름이 유지되는가.
- GLFW window 생성, resize window 등록, context current 설정 순서가 깨지지 않았는가.
- ImGui context, FontManager, style, backend 초기화 순서가 깨지지 않았는가.
- `App::Render()` frame 위치가 바뀌어 DockSpace/menu/window rendering에 영향이 없는가.
- multi-viewport context backup/restore가 유지되는가.

`bind_function.cpp`를 수정할 때는 다음을 확인한다.

- export name을 변경했는가. 변경했다면 JS/TypeScript/VSCode host도 함께 수정했는가.
- 새 export가 실제로 `EMSCRIPTEN_BINDINGS`에 등록되었는가.
- `app/workbench/page.tsx`, `types/vtk.d.ts`, 관련 component의 `VtkModule` type과 일치하는가.
- Host import/export flow에서 progress popup을 켜고 끄는 경로가 유지되는가.
- 큰 파일 streaming에서 `writeChunk -> closeFile -> handle/load` 순서가 깨지지 않았는가.
- pthread build와 non-pthread build 모두에서 main runtime thread로 돌아오는 경로가 안전한가.

### 3.10 요약

`src/main.cpp`와 `src/bind_function.cpp`는 리팩터링 후에도 root에 남아 있는 의도된 예외 파일이다. `main.cpp`는 WASM runtime bootstrap과 frame loop 등록을 담당하고, 실제 UI와 feature rendering은 `App::Render()`로 위임한다.

`bind_function.cpp`는 Host-facing embind API 이름을 소유한다. 실제 file loading, progress popup, settings 저장/복원, debug 출력은 App/FileLoader/MeshManager 쪽으로 넘긴다.

새 기능을 추가할 때 root 파일에 구현을 넣는 대신 feature module에 구현하고, root에는 필요한 entry wiring만 최소로 남기는 것이 현재 구조의 기준이다.

## 4. Platform 및 Host 계약 계층 분석

Platform 및 Host 계약 계층은 build target 차이와 외부 Host 연동을 코드 안에서 한곳에 모으기 위한 경계다. 이 장에서는 `src/platform/*`, `src/file/infrastructure/host_import_bridge.*`, `src/file/infrastructure/host_export_bridge.*`를 중심으로 Web/VSCode target과 JavaScript bridge 계약을 정리한다.

`platform`은 build profile과 Host capability 판단을 맡고, `file/infrastructure`의 host bridge는 browser file picker, MemFS 전달, VSCode postMessage, browser download, Next.js integrate API 호출을 맡는다.

### 4.1 분석 주안점

이 장의 핵심 질문은 다음이다.

- 현재 build가 `web`인지 `vscode`인지 어디서 판단하는가.
- build profile 차이가 UI/menu/settings/default behavior에 어떻게 반영되는가.
- VSCode WebView resize callback의 C symbol 계약은 어디서 소유하는가.
- browser file input과 MemFS 전달 계약은 어디서 소유하는가.
- export/download/integrate 요청이 VSCode host, browser fallback, Next.js route 중 어디로 전달되는가.
- Host API 이름, postMessage payload, HTTP header, artifact bootstrap 이름을 변경할 때 어떤 파일을 함께 봐야 하는가.

### 4.2 직접 의존성

Platform/Host 계약 파일의 역할은 다음이다.

| 파일 | 계층 | 역할 |
| --- | --- | --- |
| `src/platform/build_profile.h` | platform | compile-time build profile helper |
| `src/platform/host_capabilities.h` | platform | host별 가능 기능을 표현하는 value object |
| `src/platform/vscode_webview_bridge.h` | platform | VSCode resize window 등록 API 선언 |
| `src/platform/vscode_webview_bridge.cpp` | platform/infrastructure adapter | `_onBrowserResize` export 구현과 GLFW/ImGui/OpenGL resize 반영 |
| `src/file/infrastructure/host_import_bridge.h` | file infrastructure | browser file dialog/import bridge API 선언 |
| `src/file/infrastructure/host_import_bridge.cpp` | file infrastructure | `EM_ASM` 기반 file input, MemFS write, embind loader 호출 |
| `src/file/infrastructure/host_export_bridge.h` | file infrastructure | export/download/integrate bridge API 선언 |
| `src/file/infrastructure/host_export_bridge.cpp` | file infrastructure | `EM_JS` 기반 VSCode postMessage, Blob download, integrate API POST |

관련 소비자는 다음이다.

| 소비자 | 사용하는 계약 |
| --- | --- |
| `main.cpp` | `RegisterVscodeResizeWindow(window)` |
| `ui/menu/menu_visibility_policy.cpp` | `platform::IsVscodeExtensionBuild()` |
| `settings/application/default_ui_settings_provider.cpp` | `platform::DefaultFontSizePresetValue()` |
| `ui/dialogs/about_dialog.cpp` | `platform::BuildProfileName()` |
| `file/infrastructure/file_loader_runtime_adapter.cpp` | host import bridge, export bridge로 위임 |
| `app/workbench/page.tsx` | `createViewer`, `window.VtkModule`, embind file/progress API |
| `app/api/integrate-xsf/route.ts` | integrate XSF POST 수신 후 parent/opener postMessage |

### 4.3 `build_profile.h`

`build_profile.h`는 CMake compile definition을 C++ 코드에서 읽기 쉬운 helper로 바꾼다.

| 함수 | 반환 | 의미 |
| --- | --- | --- |
| `platform::IsVscodeExtensionBuild()` | `bool` | `WB_VSCODE_EXTENSION`이 true인 VSCode/WebView build인지 |
| `platform::IsPthreadsBuild()` | `bool` | `WB_USE_PTHREADS`가 true인 pthread build인지 |
| `platform::BuildProfileName()` | `const char*` | `"vscode"` 또는 `"web"` |
| `platform::DefaultFontSizePresetValue()` | `int` | VSCode는 Small `0`, web은 Large `2` |

이 helper는 preprocessor 분기를 UI와 application 코드 곳곳에 흩뿌리지 않기 위한 얇은 platform layer다. 예를 들어 menu visibility는 직접 `#if WB_VSCODE_EXTENSION`을 보지 않고 `platform::IsVscodeExtensionBuild()`를 호출한다. About dialog도 build target 표시 문자열을 `BuildProfileName()`으로 받는다.

`DefaultFontSizePresetValue()`는 UI scale 동작 보존 계약과 연결된다. VSCode/WebView는 상대적으로 좁은 canvas에서 시작할 수 있으므로 Small preset을 기본값으로 사용하고, 일반 web build는 기존 workbench 가독성을 위해 Large preset을 기본값으로 유지한다.

### 4.4 `host_capabilities.h`

`host_capabilities.h`는 build profile과 runtime Host 기능을 분리하기 위한 value object를 둔다.

```cpp
struct HostCapabilities {
    bool canOpenBrowserFileDialog = true;
    bool canUseVscodePostMessage = false;
    bool canUseBrowserDownload = true;
    bool canUseParentPostMessage = true;
    bool canUseResizeCallback = false;
};
```

현재 `DefaultHostCapabilities()`는 compile-time build profile에서 기본 capability를 추론한다.

| Capability | web 기본값 | vscode 기본값 | 의미 |
| --- | ---: | ---: | --- |
| `canOpenBrowserFileDialog` | true | false | browser file dialog를 C++/Emscripten 경로에서 열 수 있는지 |
| `canUseVscodePostMessage` | false | false | VSCode postMessage bridge 사용 가능 여부 |
| `canUseBrowserDownload` | true | true | browser Blob download fallback 사용 가능 여부 |
| `canUseParentPostMessage` | true | true | parent/opener postMessage 사용 가능 여부 |
| `canUseResizeCallback` | false | true | `_onBrowserResize(w,h)` callback 사용 여부 |

현재 코드에서 `HostCapabilities`는 향후 runtime host detection 확장 지점에 가깝다. 실제 menu visibility나 default font 값은 아직 `build_profile.h` helper를 직접 사용하는 곳이 있다. 새 Host를 추가할 때는 build profile helper와 runtime capability object 중 어느 쪽이 올바른 경계인지 먼저 결정해야 한다.

### 4.5 VSCode WebView resize bridge

VSCode/WebView target에서 canvas 크기가 바뀌면 Host script가 exported C symbol `_onBrowserResize`를 호출해야 한다. C++ 구현은 `src/platform/vscode_webview_bridge.cpp`가 소유한다.

구조는 다음이다.

```text
main.cpp
-> glfwCreateWindow()
-> platform::RegisterVscodeResizeWindow(window)
-> VSCode host script
-> _onBrowserResize(w, h)
-> onBrowserResize(int w, int h)
-> glfwSetWindowSize()
-> ImGuiIO DisplaySize/FramebufferScale 갱신
-> glViewport()
```

핵심 계약은 다음이다.

| 항목 | 계약 |
| --- | --- |
| exported C symbol | `_onBrowserResize` |
| C++ function name | `onBrowserResize` |
| export 조건 | `WB_VSCODE_EXTENSION` build에서 `EMSCRIPTEN_KEEPALIVE` |
| CMake export | `-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_onBrowserResize` |
| window pointer 등록 | `platform::RegisterVscodeResizeWindow(GLFWwindow*)` |

일반 web build에서는 `RegisterVscodeResizeWindow()`가 no-op이다. VSCode build에서만 file-static `g_window`에 GLFW window pointer를 보관하고, `onBrowserResize` 호출 시 render surface state를 갱신한다.

이 파일을 수정할 때는 C linkage, `EMSCRIPTEN_KEEPALIVE`, CMake export name, Host script 호출 이름을 함께 확인해야 한다. C++ 함수명은 `onBrowserResize`이지만 Emscripten exported function 이름은 `_onBrowserResize`가 된다.

### 4.6 Host import bridge

`host_import_bridge.*`는 browser file input과 MemFS 전달을 소유한다. File menu나 Host import 요청이 직접 `EM_ASM`을 작성하지 않고 이 adapter로 들어오도록 분리되어 있다.

제공 API는 다음이다.

| 함수 | Host 동작 | C++/embind 전달 |
| --- | --- | --- |
| `OpenBrowserStructureFileDialog()` | 구조 파일 input 열기, accept 비움 | `VtkModule.handleStructureFile(file.name)` |
| `OpenBrowserMeshFileDialog(useMainThread)` | `.vtk/.vtu/.unv` file input 열기 | `loadArrayBuffer` 또는 `processFileInBackground` |
| `OpenBrowserMeshStreamingFileDialog(useMainThread)` | File System Access API로 chunk streaming | `writeChunk`, `closeFile`, 이후 load/process |
| `OpenBrowserXsfFileDialog()` | `.xsf` file input 열기 | `VtkModule.loadArrayBuffer(file.name, true)` |
| `OpenBrowserXsfGridFileDialog()` | `.xsf` grid file input 열기 | `VtkModule.handleXSFGridFile(file.name)` |
| `OpenBrowserChgcarFileDialog()` | CHGCAR 관련 file input 열기 | `VtkModule.loadChgcarFile(file.name)` |

기본 흐름은 다음이다.

```text
browser file input
-> FileReader 또는 stream reader
-> Uint8Array 생성
-> VtkModule.FS.createDataFile('/', file.name, data, ...)
-> VtkModule.<embind loader>(file.name)
```

Streaming path는 다음이다.

```text
File System Access API
-> file.stream().getReader()
-> chunk별 _malloc()
-> HEAPU8.set()
-> writeChunk(file.name, offset, ptr, length)
-> _free(ptr)
-> closeFile(file.name)
-> loadArrayBuffer/processFileInBackground
```

구조 파일 import에서 accept filter를 비워 둔 이유는 CHGCAR, POSCAR, CONTCAR처럼 확장자가 없거나 파일명 관례로 구분되는 파일을 선택 가능하게 하기 위해서다.

### 4.7 Host export와 integrate bridge

`host_export_bridge.*`는 C++에서 생성한 text payload를 Host로 보내는 adapter다. 두 API를 제공한다.

| 함수 | 역할 |
| --- | --- |
| `DownloadTextFileToHost(fileName, content)` | XSF/CIF/MOL text를 VSCode host 또는 browser download로 전달 |
| `PostXsfToIntegrateApi(fileName, content)` | XSF text를 Next.js `/api/integrate-xsf` route로 POST |

export/download 흐름은 다음이다.

```text
FileLoader::ExportStructure()
-> StructureExportCoordinator::ExportStructure()
-> file/infrastructure host export adapter
-> download_text_file EM_JS
-> window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })
   또는
-> browser Blob download fallback
```

VSCode host가 있을 때 기대하는 payload는 다음이다.

```text
{
  type: 'exportFile',
  fileName: name,
  content: text
}
```

일반 browser에서는 `Blob`과 hidden anchor를 만들어 `download`를 trigger한다. 이때 파일명과 content는 WASM heap pointer와 length에서 `TextDecoder`로 복원한다.

Integrate 흐름은 다음이다.

```text
FileLoader::IntegrateXSF()
-> StructureExportCoordinator::IntegrateXsf()
-> PostXsfToIntegrateApi(fileName, content)
-> fetch('/api/integrate-xsf', { method: 'POST', body: text })
-> Next.js route
-> parent/opener postMessage({ type: 'integrate_xsf_text', fileName, extension: 'xsf', text })
```

확인해야 할 세부 계약은 다음이다.

| 항목 | 현재 코드 기준 |
| --- | --- |
| integrate route | `/api/integrate-xsf` |
| request body | `text/plain; charset=utf-8` XSF text |
| C++/JS bridge header | `X-File-Name` |
| Next.js route filename 조회 | `X-Filename` 또는 fallback |
| parent/opener payload type | `integrate_xsf_text` |

현재 `host_export_bridge.cpp`는 `X-File-Name` header를 보내고, `app/api/integrate-xsf/route.ts`는 `X-Filename`을 조회한다. HTTP header name은 case-insensitive이지만 hyphen 위치가 다르면 다른 이름이다. 따라서 filename propagation이 중요한 변경을 할 때는 이 두 이름을 맞추는지 확인해야 한다. 본문 text 전달 자체는 body를 통해 이루어진다.

### 4.8 Web/VSCode target별 계약 matrix

Platform/Host 계약을 target별로 보면 다음과 같다.

| 항목 | `web` target | `vscode` target |
| --- | --- | --- |
| pthreads | enabled | disabled |
| bootstrap | modular `createViewer(config)` | non-modular `callMain` 중심 |
| exported C functions | `_main`, `_malloc`, `_free` | `_main`, `_malloc`, `_free`, `_onBrowserResize` |
| exported runtime methods | `FS`, `WORKERFS` | `FS`, `WORKERFS`, `callMain` |
| default font preset | Large | Small |
| browser structure import menu | 표시 | 숨김 |
| resize handling | browser/canvas resize 중심 | Host가 `_onBrowserResize` 호출 |
| file export | browser Blob fallback 또는 parent integration | VSCode `window.vscodeApi.postMessage` 우선 |

이 matrix 때문에 "web에서 동작한다"와 "vscode에서 동작한다"는 같은 의미가 아니다. 특히 bootstrap, resize, exported symbol, font/default UI, file dialog visibility는 target별로 다르게 검증해야 한다.

### 4.9 오류 처리와 주의점

Host bridge는 대부분 JS 경계에 있으므로 오류 처리가 C++ exception보다는 console log, popup state, fallback 중심이다.

Import bridge에서 주의할 점:

- file input 취소 시 아무 것도 하지 않고 반환한다.
- MemFS에 같은 이름의 파일이 있으면 structure import path에서는 unlink 후 새 data를 올린다.
- FileReader error나 JS exception이 나면 console error를 남기고 progress popup을 닫아야 한다.
- streaming path에서는 `_malloc` 후 반드시 `_free`해야 한다.
- `writeChunk` 호출 후 `closeFile`이 누락되면 `FileLoader::s_FileMap` file handle이 남을 수 있다.

Export bridge에서 주의할 점:

- WASM heap pointer가 BigInt로 들어올 수 있어 `Number()` 변환을 수행한다.
- filename pointer가 없거나 decoding에 실패하면 fallback filename을 사용한다.
- VSCode postMessage가 가능하면 browser download보다 우선한다.
- VSCode postMessage 실패 시 browser Blob download fallback을 시도한다.
- integrate API 실패는 console error로 남는다.
- request header 이름과 Next.js route의 조회 이름이 맞는지 확인해야 한다.

Platform helper에서 주의할 점:

- `BuildProfileName()`은 compile definition 기준이다. runtime host detection 결과가 아니다.
- `DefaultHostCapabilities()`는 현재 기본값 제공 성격이며, 모든 Host 동작이 이 객체를 통해 흐르는 것은 아니다.
- build profile helper의 반환값을 바꾸면 menu visibility, default font size, About dialog, resize bridge, build smoke를 함께 확인해야 한다.

### 4.10 변경 시 체크리스트

Platform/Host 계약을 수정할 때는 다음을 확인한다.

- `CMakeLists.txt`의 `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION`, exported function/runtime method와 맞는가.
- `web` target의 `createViewer` bootstrap이 유지되는가.
- `vscode` target의 `_onBrowserResize` export와 Host script 호출명이 유지되는가.
- `RegisterVscodeResizeWindow()` 호출 위치가 `main.cpp`에서 유지되는가.
- browser file dialog accept filter를 바꿀 때 CHGCAR/POSCAR/CONTCAR 같은 확장자 없는 파일이 막히지 않는가.
- MemFS 경로는 root file name 기준인지, slash 포함 path인지 일관적인가.
- `writeChunk`/`closeFile` streaming 계약이 `app/workbench/page.tsx`와 맞는가.
- `window.vscodeApi.postMessage` payload type과 VSCode host receiver가 맞는가.
- browser download fallback이 유지되는가.
- `/api/integrate-xsf` request body, header, response/postMessage payload가 맞는가.
- `types/vtk.d.ts`와 page-local `VtkWasmModule` type이 실제 embind export와 맞는가.

### 4.11 요약

`platform` 계층은 build target 차이를 작은 helper로 모아 UI/application 코드가 preprocessor 분기를 직접 반복하지 않도록 한다. `build_profile.h`는 `web`/`vscode`, pthread 여부, 기본 font preset을 제공하고, `host_capabilities.h`는 runtime capability 확장을 위한 value object를 제공한다.

`vscode_webview_bridge.*`는 VSCode/WebView resize callback `_onBrowserResize` 계약을 소유한다. `host_import_bridge.*`는 browser file input과 MemFS 전달을, `host_export_bridge.*`는 VSCode postMessage, browser download, Next.js integrate API 호출을 담당한다.

이 영역을 수정할 때는 C++만 보지 말고 `CMakeLists.txt`, `app/workbench/page.tsx`, `types/vtk.d.ts`, `app/api/integrate-xsf/route.ts`, VSCode/WebView host 호출부까지 함께 확인해야 한다.

## 5. UI App Shell 분석

UI App Shell은 CrystalViewer의 매 프레임 UI 골격을 만든다. `main.cpp`가 GLFW/ImGui/Emscripten runtime을 초기화하면, 이후 실제 DockSpace, menu, layout preset, focus, window rendering orchestration은 `App`과 `src/ui/app_shell/*`가 담당한다.

리팩터링 전에는 `App` 안에 DockSpace 구성, menu rendering, layout preset, focus 처리, window visibility 상태가 한데 모여 있었다. 리팩터링 후에는 `App`이 여전히 UI composition root 역할을 하지만, DockSpace와 focus/layout 적용은 별도 shell helper와 window application service로 분리되었다.

### 5.1 분석 주안점

이 장에서 확인할 핵심은 다음이다.

- `App`은 WASM frame loop에서 호출되는 UI orchestration singleton이다.
- `App::Render()`는 `renderDockSpaceAndMenu()`와 `renderImGuiWindows()`로 나뉜다.
- DockSpace parent window 생성은 `DockspaceShell`이 담당한다.
- layout preset 적용은 `LayoutPresetShell`이 ImGui DockBuilder API를 사용해 수행한다.
- focus 적용은 `FocusShell`이 application focus state를 ImGui focus call로 변환한다.
- layout button UI는 `LayoutBar`가 담당한다.
- 각 feature window rendering은 `App`에서 feature action facade 또는 compatibility facade로 위임한다.

`App`은 아직 프로젝트 전체 UI 흐름의 중심이다. 다만 세부 기능을 직접 계산하거나 parser/renderer 내부 구현을 소유하는 것이 아니라, frame 흐름과 window 표시 조건을 조합한다.

### 5.2 직접 의존성

UI App Shell 관련 파일은 다음이다.

| 파일 | 역할 |
| --- | --- |
| `src/ui/app_shell/app_runtime.h` | `App` singleton public API와 UI 상태 선언 |
| `src/ui/app_shell/app_runtime.cpp` | App orchestration, settings 저장/복원, menu/window rendering wiring |
| `src/ui/app_shell/dockspace_shell.h/.cpp` | 최상위 DockSpace parent window begin/submit/end |
| `src/ui/app_shell/focus_shell.h/.cpp` | focus request state를 ImGui focus call로 적용 |
| `src/ui/app_shell/layout_preset_shell.h/.cpp` | pending layout preset을 ImGui DockBuilder layout으로 적용 |
| `src/ui/app_shell/layout_bar.h/.cpp` | menu bar 우측 Layout 1/2/3/Reset button renderer |

`app_runtime.cpp`는 여러 feature action facade를 직접 연결한다.

| 의존 대상 | 용도 |
| --- | --- |
| `file/application/file_actions.h` | File menu와 file dialog rendering 위임 |
| `build/application/build_actions.h` | Periodic Table, Crystal Templates open/render 위임 |
| `edit/application/edit_actions.h` | Created Atoms, Bonds, Cell window open/render 위임 |
| `data/application/data_actions.h` | Charge Density, Slice, Magnetization Arrow window open/render 위임 |
| `measurement/application/measurement_actions.h` | Measurement menu mode 조회/진입 위임 |
| `utilities/application/utilities_actions.h` | Brillouin Zone window open/render 위임 |
| `common/atom_scene_actions.h` | atoms scene runtime 초기화와 node tooltip 설정 |
| `windows/application/*` | focus, layout preset, window visibility 저장/복원 |
| `settings/application/default_ui_settings_provider.h` | build profile별 default UI 설정 조회 |

`App`은 composition boundary이므로 많은 모듈을 안다. 반대로 feature 내부 domain/application/service는 `App`을 알지 않는 방향이 바람직하다.

### 5.3 책임 범위

| 구분 | 내용 |
| --- | --- |
| 담당하는 것 | UI frame orchestration, DockSpace/menu/window rendering 순서, progress popup state, layout/focus request 조율, settings save/load entry |
| 담당하지 않는 것 | 파일 parsing, structure import/export formatting, VTK actor 세부 생성, measurement 계산, charge density rendering 알고리즘 |
| 계층 경계 | UI shell은 ImGui concrete API를 사용할 수 있다. feature use case는 action facade로 위임한다. |
| 분리/개선 후보 | `App`에 남아 있는 compatibility facade 호출과 singleton wiring은 새 feature 추가 시 더 작은 controller/action으로 밀어낼 수 있다. |

`App`의 가장 중요한 역할은 "모든 기능을 직접 수행하는 것"이 아니라 "프레임 안에서 어떤 순서로 UI와 feature facade를 호출할지 정하는 것"이다.

### 5.4 코드 구조

UI App Shell의 주요 구조 단위는 다음이다.

| 단위 | 종류 | 역할 |
| --- | --- | --- |
| `App` | singleton class | 전체 UI frame, settings, DockSpace/menu/window orchestration |
| `App::Render()` | member function | 매 프레임 UI rendering entry |
| `App::renderDockSpaceAndMenu()` | private member | DockSpace shell 시작, layout 적용, menu action wiring |
| `App::renderImGuiWindows()` | public/member | `WindowState`에 따라 각 feature window render 호출 |
| `DockspaceShell` | UI shell helper | DockSpace parent window begin/submit/end |
| `DockspaceFrame` | DTO | DockSpace id, flags, docking enabled 상태 전달 |
| `LayoutPresetShell` | UI shell helper | pending layout preset을 DockBuilder 명령으로 반영 |
| `FocusShell` | UI shell helper | focus request state를 `ImGui::SetWindowFocus()`로 반영 |
| `LayoutBar` | UI renderer | Layout 1/2/3/Reset button과 tooltip 렌더링 |

`App` 내부 상태는 크게 다음 묶음으로 나뉜다.

| 상태 묶음 | 대표 변수 | 의미 |
| --- | --- | --- |
| persistent settings path/key | `IDBFS_MOUNT_PATH`, `IMGUI_SETTING_FILE_PATH`, `WINDOW_SETTING_FILE_PATH` | settings 저장 위치 |
| style state | `m_ColorStyle`, `m_FontSizePreset`, `m_kUiScale` | UI color/font preset |
| window visibility | `m_WindowState` | 주요 feature window 표시 상태 |
| popup/debug state | `m_bShowAboutPopup`, `m_bShowBgColorPopup`, `m_ProgressPopupState` | modal/popup/debug 표시 |
| layout/focus state | `m_PendingLayoutPreset`, `m_FocusRequestState`, `m_RequestModelTreeFocus` | layout/focus 요청 |

### 5.5 실행 흐름

`main.cpp`에서 `App::Render()`가 호출된 뒤 흐름은 다음과 같다.

```text
App::Render()
-> renderDockSpaceAndMenu()
   -> DockspaceShell::Begin()
   -> LayoutPresetShell::ApplyPendingLayout()
   -> DockspaceShell::SubmitDockspace()
   -> MainMenuBar::Render()
   -> DockspaceShell::End()
-> renderImGuiWindows()
   -> 각 window visibility flag 확인
   -> feature action facade 또는 compatibility facade로 window rendering 위임
   -> file dialog popup rendering
   -> FocusShell로 focus 요청 적용
```

`renderDockSpaceAndMenu()`는 `MainMenuBarActions`를 즉석에서 구성한다. 예를 들어 File menu의 `Open Structure File`은 `file::application::FileActions::OpenStructureFile()`로 연결되고, Measurement menu의 Distance 항목은 `measurement::application::MeasurementActions::EnterMode()`로 연결된다.

`renderImGuiWindows()`는 `WindowState` flag를 기준으로 실제 window를 렌더링한다.

| WindowState flag | 렌더링 호출 |
| --- | --- |
| `viewer` | `VtkViewer::Instance().Render()` |
| `modelTree` | `ModelTree::Instance().Render()` |
| `periodicTable` | `BuildActions::RenderPeriodicTableWindow()` |
| `crystalTemplates` | `BuildActions::RenderCrystalTemplatesWindow()` |
| `brillouinZonePlot` | `UtilitiesActions::RenderBrillouinZonePlotWindow()` |
| `createdAtoms` | `EditActions::RenderCreatedAtomsWindow()` |
| `bondsManagement` | `EditActions::RenderBondsManagementWindow()` |
| `cellInformation` | `EditActions::RenderCellInformationWindow()` |
| `chargeDensityViewer` | `DataActions::RenderChargeDensityViewerWindow()` |
| `sliceViewer` | `DataActions::RenderSliceViewerWindow()` |
| `magnetizationArrowViewer` | `DataActions::RenderMagnetizationArrowViewerWindow()` |

이 표에서 볼 수 있듯이 App은 feature window를 직접 그리는 대신 action facade나 compatibility facade로 위임한다.

### 5.6 DockSpace와 layout preset 흐름

DockSpace 처리는 세 부분으로 나뉜다.

```text
DockspaceShell::Begin()
-> DockspaceFrame 생성
-> LayoutPresetShell::ApplyPendingLayout(frame, ...)
-> DockspaceShell::SubmitDockspace(frame)
-> MainMenuBar::Render(...)
-> DockspaceShell::End()
```

`DockspaceShell::Begin()`은 최상위 `"DockSpace"` parent window를 열고, docking 사용 여부와 DockSpace id를 `DockspaceFrame`으로 반환한다. `LayoutPresetShell`은 이 frame을 받아 `ImGui::DockBuilder*` API를 호출한다.

지원되는 layout preset은 다음이다.

| Preset | 의미 |
| --- | --- |
| `DefaultFloating` | Viewer 중심의 기본 layout. 좌측 panel에는 Model Tree와 도구 window를 dock |
| `DockRight` | 좌측 도구, 중앙 Viewer, 우측 Charge Density/Slice panel |
| `DockBottom` | 상단 Viewer, 하단 도구 panel |
| `ResetDocking` | docking node와 window geometry reset |

`ResetDocking`은 단순히 DockBuilder만 재구성하지 않는다. `App::renderImGuiWindows()`에서 몇 frame 동안 주요 window의 위치/크기를 강제로 지정해 geometry도 안정화한다.

### 5.7 focus 적용 흐름

Focus 처리도 application state와 concrete UI call이 분리되어 있다.

```text
feature action 또는 menu
-> App::requestFocus(target)
-> FocusService::Request(state, target)
-> renderImGuiWindows() 끝부분
-> FocusShell::ApplyPendingFocus()
-> FocusService::ConsumePendingFocusTarget()
-> ImGui::SetWindowFocus(title)
```

`FocusService`는 어떤 target을 몇 frame 동안 재시도할지 결정하고, `FocusShell`은 그 결과를 실제 ImGui 호출로 바꾼다. 이 덕분에 focus retry 규칙과 ImGui concrete API가 한 함수에 섞이지 않는다.

Model Tree focus는 layout preset에서 별도 flag인 `m_RequestModelTreeFocus`로 예약된다. `FocusShell::ApplyModelTreeFocusRequest()`는 Model Tree window가 표시 중일 때만 focus title을 소비한다.

### 5.8 오류 처리와 주의점

UI App Shell은 많은 feature를 호출하므로 변경 시 side effect가 넓다. 특히 다음을 주의한다.

- `ImGui::CreateContext()` 이전에 `App::SetInitColorStyle()`, `SetInitFontSize()`, `SetDetailedStyle()`을 호출하지 않는다.
- `App::InitImGuiWindows()`는 ImGui backend 초기화 이후 호출한다.
- 새 window를 추가하면 `WindowState`, `MainMenuBar`, `renderImGuiWindows()`, `WindowVisibilityStore`, `FocusService`, layout preset을 함께 확인한다.
- window title string은 DockBuilder, focus, ImGui ini 저장 key와 연결되므로 함부로 바꾸지 않는다.
- `LayoutPresetShell`은 `imgui_internal.h`와 DockBuilder API를 사용하므로 ImGui version 변경 시 회귀 가능성이 있다.
- progress popup 표시 시 `VtkViewer::Instance().SetRenderPaused(show)`도 함께 바뀐다.
- `App::SaveImGuiIniFile()`과 `LoadImGuiIniFile()`은 Host embind API에서도 호출되므로 이름/경로 변경은 JS 쪽과 함께 확인한다.

### 5.9 변경 시 체크리스트

- 새 window flag가 필요한가. 필요하다면 `WindowState`에 추가했는가.
- 새 window title을 `FocusService::WindowTitle()`에 추가했는가.
- Windows menu에 표시할지 결정했는가.
- save/load key를 `WindowVisibilityStore`에 추가했는가.
- layout preset에서 해당 window를 dock해야 하는가.
- menu에서 열리는 window라면 feature action facade를 통하도록 했는가.
- focus 이동이 필요하면 `FocusTarget`과 `FocusService` mapping을 추가했는가.
- `renderImGuiWindows()` 호출 순서가 popup, focus, DockSpace와 충돌하지 않는가.

### 5.10 요약

UI App Shell은 CrystalViewer의 frame 단위 UI composition root이다. `main.cpp`가 runtime을 준비하면 `App::Render()`가 DockSpace, menu, feature window, popup, focus를 한 frame 안에서 조율한다.

리팩터링 후 DockSpace, layout preset, focus 적용은 `src/ui/app_shell/*`와 `src/windows/application/*`로 분리되었다. 새 UI 기능을 추가할 때는 `App`에 직접 구현을 늘리기보다 feature action facade, window state, shell helper를 통해 연결하는 것이 기준이다.

## 6. Window 상태와 Settings 계층 분석

Window 상태와 Settings 계층은 사용자가 켜고 끄는 주요 창, layout preset, focus request, UI 기본값, window visibility persistence를 다룬다. 이 계층은 UI toolkit에 직접 묶이지 않는 상태와 규칙을 `windows/domain`, `windows/application`, `settings/application`으로 이동시킨 결과다.

이 장은 5장의 App Shell이 참조하는 상태 객체와 service를 설명한다.

### 6.1 분석 주안점

이 장에서 확인할 핵심은 다음이다.

- `WindowId`는 주요 window를 안정적인 identifier로 표현한다.
- `WindowState`는 사용자-visible 주요 window의 표시 여부를 모은 aggregate다.
- `FocusService`는 focus target, retry pass, window title mapping을 소유한다.
- `LayoutPresetService`는 pending layout 요청과 reset geometry DTO를 계산한다.
- `WindowVisibilityStore`는 `/settings/window_visibility.ini` 저장/복원 key 계약을 보존한다.
- `DefaultUiSettingsProvider`는 build profile별 default font preset을 제공한다.
- `settings_store.h`는 문자열 기반 settings store port이지만, 현재 localStorage/IDBFS 구체 구현 대부분은 아직 `App` 쪽에 남아 있다.

### 6.2 직접 의존성

Window/Settings 관련 파일은 다음이다.

| 파일 | 계층 | 역할 |
| --- | --- | --- |
| `src/windows/domain/window_id.h` | domain | 주요 window identifier enum |
| `src/windows/domain/window_state.h` | domain | window visibility aggregate |
| `src/windows/application/focus_service.h/.cpp` | application | focus target, title mapping, retry 소비 규칙 |
| `src/windows/application/layout_preset_service.h/.cpp` | application | layout preset request와 reset geometry 계산 |
| `src/windows/application/window_visibility_store.h/.cpp` | application | visibility ini 저장/복원 |
| `src/settings/application/settings_store.h` | application port | 문자열 settings store interface |
| `src/settings/application/default_ui_settings_provider.h/.cpp` | application | build profile별 default UI setting provider |

이 계층은 ImGui concrete call을 직접 수행하지 않는 방향으로 구성되어 있다. 실제 `ImGui::SetWindowFocus()`, `ImGui::DockBuilder*`, `ImGui::SetNextWindowPos()` 같은 호출은 `ui/app_shell` 또는 `App`이 수행한다.

### 6.3 `WindowId`와 `WindowState`

`WindowId`는 주요 window를 enum으로 표현한다.

| WindowId | 대응 window |
| --- | --- |
| `Viewer` | Viewer |
| `ModelTree` | Model Tree |
| `PeriodicTable` | Periodic Table |
| `CrystalTemplates` | Crystal Templates |
| `BrillouinZonePlot` | Brillouin Zone Plot |
| `CreatedAtoms` | Created Atoms |
| `BondsManagement` | Bonds Management |
| `CellInformation` | Cell Information |
| `ChargeDensityViewer` | Charge Density Viewer |
| `SliceViewer` | 2D Slice Viewer |
| `MagnetizationArrowViewer` | Magnetization Arrow Viewer |

`WindowState`는 이 window들의 표시 여부를 bool field로 보관한다. 기본값은 `viewer = true`이고 나머지 주요 보조 window는 false다.

`WindowState`가 제공하는 helper는 다음이다.

| 함수 | 역할 |
| --- | --- |
| `ResetToDefaultVisibility()` | Viewer만 표시하고 저장 대상 보조 window를 숨김 |
| `IsVisible(WindowId)` | 지정 window의 표시 여부 조회 |
| `SetVisible(WindowId, bool)` | 지정 window의 표시 여부 변경 |
| `AnyBuilderWindowVisible()` | Periodic Table, Crystal Templates, Brillouin Zone Plot 중 하나라도 표시되는지 |
| `AnyEditorWindowVisible()` | Created Atoms, Bonds, Cell 중 하나라도 표시되는지 |
| `AnyDataWindowVisible()` | Charge Density Viewer, Slice Viewer 중 하나라도 표시되는지 |

legacy group helper는 저장 호환성을 위해 중요하다. `crystal_builder`, `crystal_editor`, `advanced_view` 같은 기존 group key를 보존하면서 split window key를 함께 저장/복원하기 때문이다.

### 6.4 `FocusService`

`FocusService`는 focus 이동 요청을 state로 표현하고, 실제 ImGui window title을 안정적으로 제공한다.

핵심 타입은 다음이다.

| 타입 | 역할 |
| --- | --- |
| `FocusTarget` | focus를 이동할 window 대상 |
| `FocusRequestState` | target과 남은 retry pass |
| `FocusService` | request/clear/title/visibility/consume 함수 제공 |

Focus request는 즉시 한 번만 적용하지 않고 2 frame 동안 재시도한다.

```text
FocusService::Request(state, target)
-> state.target = target
-> state.passesRemaining = 2
```

소비 흐름은 다음이다.

```text
FocusShell::ApplyPendingFocus()
-> FocusService::ConsumePendingFocusTarget()
-> target window가 visible이면 title 반환
-> ImGui::SetWindowFocus(title)
-> passesRemaining 감소
-> 0이 되면 target 초기화
```

`WindowTitle()` 반환 문자열은 중요하다. 이 문자열은 ImGui window title, DockBuilder docking target, focus target과 연결된다. 아이콘 prefix가 포함된 Viewer/Model Tree title도 기존 UI 계약이다.

### 6.5 `LayoutPresetService`

`LayoutPresetService`는 layout preset request와 reset geometry 계산을 담당한다. 실제 DockBuilder API는 사용하지 않는다.

| 타입/함수 | 역할 |
| --- | --- |
| `LayoutPreset` | `None`, `DefaultFloating`, `DockRight`, `DockBottom`, `ResetDocking` |
| `WindowGeometry` | x/y/width/height DTO |
| `ResetWindowLayout` | reset 시 적용할 주요 window geometry 묶음 |
| `Request()` | pending preset을 설정 |
| `BuildResetWindowLayout()` | viewport 작업 영역 기준 geometry 계산 |

`BuildResetWindowLayout()`은 work area를 기준으로 Viewer를 중앙 50% 크기로 놓고, 보조 panel은 30% 폭과 50% 높이로 계산한다. 이 값은 concrete ImGui call이 아니라 data DTO로 반환되며, `App::renderImGuiWindows()`에서 `ImGui::SetNextWindowPos/Size()`로 사용된다.

### 6.6 `WindowVisibilityStore`

`WindowVisibilityStore`는 `/settings/window_visibility.ini`의 key format을 보존한다. 저장 시 legacy group key와 split-window key를 모두 쓴다.

저장되는 주요 key는 다음이다.

| Key | 의미 |
| --- | --- |
| `viewer` | Viewer 표시 여부 |
| `model_tree` | Model Tree 표시 여부 |
| `crystal_builder` | builder group legacy key |
| `crystal_editor` | editor group legacy key |
| `advanced_view` | advanced/data group legacy key |
| `periodic_table_window` | Periodic Table 표시 여부 |
| `crystal_templates_window` | Crystal Templates 표시 여부 |
| `brillouin_zone_plot_window` | Brillouin Zone Plot 표시 여부 |
| `created_atoms_window` | Created Atoms 표시 여부 |
| `bonds_management_window` | Bonds Management 표시 여부 |
| `cell_information_window` | Cell Information 표시 여부 |
| `charge_density_viewer_window` | Charge Density Viewer 표시 여부 |
| `slice_viewer_window` | 2D Slice Viewer 표시 여부 |
| `magnetization_arrow_viewer_window` | Magnetization Arrow Viewer 표시 여부 |

Load 시에는 `1/0`, `true/false`, `TRUE/FALSE`를 지원한다. legacy group key를 읽으면 관련 split window들을 함께 켠다. 이후 split-window key가 있으면 개별 값으로 다시 덮어쓸 수 있다.

이 방식은 이전 설정 파일과 새 split-window 구조를 동시에 지원하기 위한 호환 경로다.

### 6.7 Settings provider와 settings store port

`settings/application/default_ui_settings_provider.*`는 build profile별 기본 font preset을 제공한다.

| Build profile | 기본 font preset |
| --- | --- |
| `web` | Large, 값 `2` |
| `vscode` | Small, 값 `0` |

실제 값은 `platform::DefaultFontSizePresetValue()`를 통해 얻는다. `App::SetInitFontSize()`는 localStorage에 사용자가 저장한 값이 없을 때만 이 기본값을 사용한다.

`settings_store.h`의 `ISettingsStore`는 문자열 기반 settings store port다.

```cpp
class ISettingsStore {
public:
    virtual std::optional<std::string> GetString(const std::string& key) = 0;
    virtual void SetString(const std::string& key, const std::string& value) = 0;
    virtual void Remove(const std::string& key) = 0;
};
```

현재 localStorage, IDBFS, window visibility migration의 구체 구현은 아직 `App` 및 `WindowVisibilityStore` 경로에 있다. `ISettingsStore`는 향후 settings infrastructure 분리를 위한 port로 보면 된다.

### 6.8 실행 흐름

설정 저장 흐름:

```text
Host JS 또는 app event
-> App::SaveImGuiIniFile()
-> ImGui::SaveIniSettingsToMemory()
-> /settings/imgui.ini write
-> WindowVisibilityStore::Save()
-> /settings/window_visibility.ini write
```

설정 복원 흐름:

```text
Host JS 또는 app init
-> App::LoadImGuiIniFile()
-> /settings/imgui.ini read
-> ImGui::LoadIniSettingsFromMemory()
-> WindowVisibilityStore::Load()
-> WindowState 복원
-> 파일이 없으면 ApplyDefaultVisibility()
```

layout request 흐름:

```text
LayoutBar button
-> MainMenuBarActions::requestLayout
-> LayoutPresetService::Request()
-> App::m_PendingLayoutPreset 갱신
-> 다음 renderDockSpaceAndMenu()
-> LayoutPresetShell::ApplyPendingLayout()
```

focus request 흐름:

```text
feature action
-> App::requestFocus(target)
-> FocusService::Request()
-> renderImGuiWindows() 끝
-> FocusShell::ApplyPendingFocus()
```

### 6.9 오류 처리와 주의점

- `WindowVisibilityStore::Save()`는 파일을 열 수 없으면 false를 반환한다. `App::SaveImGuiIniFile()`은 이 경우 error log를 남긴다.
- 설정 파일이 없으면 `Load()`는 false를 반환하고, App은 default visibility를 적용한다.
- 알 수 없는 key나 parse할 수 없는 value는 무시된다.
- window title을 바꾸면 focus와 DockBuilder docking target이 깨질 수 있다.
- `WindowState` field를 추가하면 저장/복원 key, menu toggle, rendering branch, focus/layout mapping을 함께 추가해야 한다.
- legacy group key를 제거하면 이전 사용자 설정 파일 migration이 깨질 수 있다.
- `DefaultFontSizePresetValue()` 변경은 web/vscode smoke에서 UI scale을 확인해야 한다.

### 6.10 변경 시 체크리스트

- 새 window를 추가했으면 `WindowId`를 추가했는가.
- `WindowState` field와 default visibility를 정했는가.
- `FocusTarget`과 `WindowTitle()` mapping을 추가했는가.
- `WindowVisibilityStore::Save/Load()` key를 추가했는가.
- Windows menu와 `renderImGuiWindows()` branch를 추가했는가.
- layout preset에 새 window docking이 필요한가.
- legacy group key와 split-window key 사이의 호환성을 유지했는가.
- web/vscode default UI 설정 차이에 영향이 있는가.

### 6.11 요약

Window/Settings 계층은 App에서 직접 들고 있던 주요 window 상태와 설정 규칙을 domain/application 성격의 작은 객체로 분리한 결과다. `WindowState`는 표시 여부, `FocusService`는 focus target과 title mapping, `LayoutPresetService`는 layout request와 geometry DTO, `WindowVisibilityStore`는 persistence key 계약을 담당한다.

새 window나 layout 동작을 추가할 때는 UI 렌더링만 수정하지 말고 이 상태/service/persistence 계층을 함께 갱신해야 한다.

## 7. Main Menu와 UI 라우팅 분석

Main Menu는 사용자의 클릭을 feature application action으로 변환하는 UI routing layer다. `src/ui/menu/main_menu_bar.*`는 ImGui menu를 그리지만, 실제 기능 실행은 `MainMenuBarActions` callback으로 주입받는다. 이 구조 덕분에 menu renderer가 legacy singleton이나 concrete runtime을 직접 알지 않아도 된다.

이 장은 `MainMenuBar`, `MenuVisibilityPolicy`, feature별 menu mapper, 그리고 `App::renderDockSpaceAndMenu()`에서 구성하는 action wiring을 설명한다.

### 7.1 분석 주안점

Main Menu 분석의 핵심은 다음이다.

- `MainMenuBar`는 ImGui menu renderer다.
- `MainMenuBarState`는 menu가 직접 toggle할 UI state reference를 담는다.
- `MainMenuBarActions`는 menu item이 호출할 feature action callback을 담는다.
- `MenuVisibilityPolicy`는 Host/build profile별 menu 표시 조건을 분리한다.
- Measurement/Data/Utilities menu item은 mapper를 통해 domain request/mode로 변환된다.
- `App::renderDockSpaceAndMenu()`가 실제 callback을 feature facade에 연결한다.

### 7.2 직접 의존성

Main Menu 관련 파일은 다음이다.

| 파일 | 역할 |
| --- | --- |
| `src/ui/menu/main_menu_bar.h/.cpp` | menu state/action struct와 ImGui menu rendering |
| `src/ui/menu/menu_visibility_policy.h/.cpp` | build profile별 menu item 표시 정책 |
| `src/ui/measurement/measurement_menu_mapper.h/.cpp` | menu command를 measurement domain mode로 변환 |
| `src/ui/data/data_menu_mapper.h/.cpp` | data domain request를 menu label로 변환 |
| `src/ui/utilities/utilities_menu_mapper.h/.cpp` | utilities request를 menu label로 변환 |
| `src/ui/app_shell/layout_bar.h/.cpp` | menu bar 안의 layout preset button 렌더링 |

`MainMenuBar`가 직접 include하는 feature domain/request는 menu label과 callback type을 정하기 위한 작은 값들이다. 실제 기능 실행은 callback으로 들어온 `MainMenuBarActions`를 통해 이뤄진다.

### 7.3 `MainMenuBarState`

`MainMenuBarState`는 menu가 직접 바꿀 수 있는 UI state reference를 담는다.

| Field | 의미 |
| --- | --- |
| `showAboutPopup` | About popup 표시 |
| `showBackgroundColorPopup` | viewer background color popup 표시 |
| `fullDockSpace` | debug/full dockspace flag |
| `windows` | 주요 feature window visibility aggregate |
| `showFontIcons` | `SHOW_FONT_ICONS` build에서 icon debug window 표시 |

Windows menu는 `state.windows`의 bool field를 직접 toggle한다. 이 field들은 이후 `App::renderImGuiWindows()`에서 실제 window render 여부로 사용된다.

### 7.4 `MainMenuBarActions`

`MainMenuBarActions`는 menu item이 호출할 callback 묶음이다.

| Action | 연결되는 feature |
| --- | --- |
| `openStructureFile` | File import |
| `exportXsf`, `exportCif`, `exportMol` | File export |
| `openEditAtoms`, `openEditBonds`, `openEditCell` | Edit |
| `openBuildAddAtoms`, `openBuildBravais` | Build |
| `isMeasurementModeActive`, `enterMeasurementMode` | Measurement |
| `openDataMenu` | Data |
| `openUtilitiesMenu` | Utilities |
| `getNodeTooltipEnabled`, `setNodeTooltipEnabled` | Atoms scene UI setting |
| `getViewerFpsOverlayEnabled`, `setViewerFpsOverlayEnabled` | Viewer overlay setting |
| `getColorStyle`, `setColorStyle` | App style |
| `isFontSizeActive`, `setFontSize` | App font preset |
| `requestFullscreen` | browser fullscreen |
| `requestLayout` | layout preset |

`MainMenuBar` 자체는 이 callback이 구체적으로 어떤 singleton이나 service를 부르는지 모른다. 이 연결은 `App::renderDockSpaceAndMenu()`에서 이루어진다.

### 7.5 menu 구성

현재 menu bar는 다음 menu를 렌더링한다.

| Menu | 주요 항목 |
| --- | --- |
| `Crystal Viewer` | About |
| `File` | Open Structure File, Export Structure |
| `Edit` | Atoms, Bonds, Cell |
| `Build` | Add atoms, Bravais Lattice Templates |
| `Measurement` | Distance, Angle, Dihedral, Geometric Center, Center of Mass |
| `Data` | Isosurface, Surface, Volumetric, Plane, Magnetization Arrow |
| `Utilities` | Brillouin Zone |
| `Settings` | Node Tooltip, Viewer FPS Overlay, Style, Background Color, Font Size, Full Screen |
| `Windows` | Viewer, Model Tree, feature windows |
| layout buttons | Layout 1, Layout 2, Layout 3, Reset |

File menu의 browser structure import 항목은 `MenuVisibilityPolicy::ShouldShowBrowserStructureImport()` 결과에 따라 표시된다. 일반 web build에서는 표시되고, VSCode/WebView build에서는 숨겨진다.

### 7.6 feature별 routing 흐름

`App::renderDockSpaceAndMenu()`에서 구성되는 routing은 다음과 같다.

| Menu event | App wiring | Feature facade |
| --- | --- | --- |
| File > Open Structure File | `actions.openStructureFile` | `FileActions::OpenStructureFile()` |
| File > Export XSF | `actions.exportXsf` | `FileActions::ExportXsf()` |
| File > Export CIF | `actions.exportCif` | `FileActions::ExportCif()` |
| File > Export MOL | `actions.exportMol` | `FileActions::ExportMol()` |
| Edit > Atoms | `actions.openEditAtoms` | `EditActions::OpenAtoms()` |
| Edit > Bonds | `actions.openEditBonds` | `EditActions::OpenBonds()` |
| Edit > Cell | `actions.openEditCell` | `EditActions::OpenCell()` |
| Build > Add atoms | `actions.openBuildAddAtoms` | `BuildActions::OpenAddAtoms()` |
| Build > Bravais Lattice Templates | `actions.openBuildBravais` | `BuildActions::OpenBravaisLatticeTemplates()` |
| Measurement item | `actions.enterMeasurementMode` | `MeasurementActions::EnterMode()` |
| Data item | `actions.openDataMenu` | `DataActions::OpenDataMenu()` |
| Utilities > Brillouin Zone | `actions.openUtilitiesMenu` | `UtilitiesActions::OpenUtilitiesMenu()` |
| Layout button | `actions.requestLayout` | `LayoutPresetService::Request()` |

Focus가 필요한 action은 `WindowState`와 focus requester lambda를 함께 받는다.

```text
Menu click
-> Build/Edit/Data/Utilities action
-> WindowState flag 변경
-> App::requestFocus(target)
-> FocusService::Request()
-> FocusShell에서 다음 frame focus 적용
```

### 7.7 mapper 역할

Menu renderer는 표시 label과 domain request 변환을 작은 mapper로 분리한다.

| Mapper | 역할 |
| --- | --- |
| `ui::measurement::ToMeasurementMode()` | `MeasurementCommand`를 `measurement::domain::MeasurementMode`로 변환 |
| `ui::data::DataMenuLabel()` | `data::domain::DataMenuRequest`를 menu label로 변환 |
| `ui::utilities::UtilitiesMenuLabel()` | `utilities::domain::UtilitiesMenuRequest`를 menu label로 변환 |

Measurement는 menu command가 먼저 있고, mapper가 domain mode로 바꾼다. Data/Utilities는 domain request enum을 기준으로 menu label을 얻는다. 두 방식 모두 menu text와 domain request를 한곳에 묶어 유지보수성을 높인다.

### 7.8 Settings menu routing

Settings menu는 feature setting과 App setting을 섞어 다룬다.

| Settings item | 조회/변경 대상 |
| --- | --- |
| Node Tooltip | `AtomSceneActions::IsNodeInfoEnabled()`, `SetNodeInfoEnabled()` |
| Viewer FPS Overlay | `VtkViewer::Instance().IsPerformanceOverlayEnabled()`, `SetPerformanceOverlayEnabled()` |
| Style | `App::GetColorStyle()`, `App::SetColorStyle()` |
| Background Color | `state.showBackgroundColorPopup` |
| Font Size | `App::GetFontSizePreset()`, `App::SetFontSizePreset()` |
| Full Screen | `EM_ASM`으로 canvas fullscreen 요청 |

이 영역은 UI 설정과 feature 설정이 만나는 곳이다. 새 setting을 추가할 때는 저장 위치가 localStorage인지, App state인지, feature runtime state인지 먼저 결정해야 한다.

### 7.9 오류 처리와 주의점

- `MainMenuBarActions` callback은 비어 있을 수 있으므로 renderer는 호출 전 존재 여부를 확인한다.
- Menu label 문자열은 사용자-visible 계약이다. 특히 Data/Utilities label은 mapper에 고정되어 있다.
- VSCode/WebView build에서는 browser import menu를 숨기는 정책을 유지해야 한다.
- File menu에 integrate 항목을 되살릴 경우 web/vscode host 차이를 `MenuVisibilityPolicy` 같은 host-aware helper로 처리해야 한다.
- Windows menu에서 toggled된 flag는 persistence 대상이므로 `WindowVisibilityStore`와 함께 확인해야 한다.
- Measurement checked state는 `MeasurementActions::IsModeActive()` 결과에 의존한다.
- Settings menu에서 direct singleton call이 보이는 항목은 compatibility/setting 성격이므로 새 기능 추가 시 application action facade를 우선 고려한다.

### 7.10 변경 시 체크리스트

- 새 menu item은 어떤 feature action facade로 연결되는가.
- `MainMenuBarActions`에 callback을 추가했는가.
- `App::renderDockSpaceAndMenu()`에서 callback을 실제 feature로 wiring했는가.
- 새 domain request enum이 필요하면 mapper와 label을 추가했는가.
- menu item 표시 조건이 web/vscode target에 따라 달라지는가.
- window를 여는 menu라면 `WindowState`, `FocusTarget`, `renderImGuiWindows()`, persistence key를 함께 수정했는가.
- Settings 항목이면 저장 위치와 default 값, Host/build profile 차이를 확인했는가.
- TypeScript/Host에서 직접 호출해야 하는 항목이면 embind export 여부도 확인했는가.

### 7.11 요약

Main Menu는 ImGui menu renderer이면서 feature use case로 들어가는 routing layer다. 리팩터링 후 menu renderer는 concrete 기능 구현을 직접 호출하지 않고 `MainMenuBarActions` callback을 통해 File, Build, Edit, Measurement, Data, Utilities action facade에 연결된다.

새 메뉴를 추가할 때는 UI label만 추가하지 말고 action callback, App wiring, feature facade, window/focus/persistence 상태까지 함께 확인해야 한다.

## 8. Viewer 기능 모듈 분석

### 8.1 장의 목적

Viewer 기능 모듈은 화면에 3D scene을 보여 주는 렌더링 runtime, camera 조작, viewer window layout, viewer 입력 dispatch를 담당한다. 리팩터링 후 Viewer의 핵심 변화는 UI나 application service가 VTK concrete type을 직접 다루지 않고, camera/gateway/action facade를 통해 runtime에 접근하도록 경계를 세운 점이다.

이 장에서는 다음 관점으로 Viewer 코드를 읽는다.

- camera command가 UI에서 VTK runtime까지 전달되는 흐름
- VTK scene actor/volume을 추가, 제거, 갱신하는 gateway 구조
- viewer input이 measurement 같은 feature action으로 분기되는 구조
- `VtkViewer` singleton이 소유하는 WebGL/VTK resource의 책임 범위
- `Toolbar`, `ViewerWindow`가 application action facade와 만나는 지점

### 8.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Application facade | `src/viewer/application/viewer_actions.h`, `viewer_actions.cpp` | Viewer UI에서 호출하는 공개 action 묶음 |
| Camera service | `src/viewer/application/viewer_camera_service.h`, `viewer_camera_service.cpp` | projection, reset, cell axis align, arrow rotation step 처리 |
| Camera gateway | `src/viewer/application/viewer_camera_gateway.h`, `viewer_gateway_factory.h` | application layer가 runtime 구현에 접근하는 port |
| Camera DTO | `src/viewer/application/camera_command.h`, `camera_state.h` | camera axis command와 camera state snapshot |
| Input dispatch | `src/viewer/application/viewer_input_dispatcher.h`, `viewer_input_dispatcher.cpp` | viewer pick/drag 입력을 feature action으로 분배 |
| Render invalidation | `src/viewer/application/render_invalidator.h` | rendering 요청을 추상화하는 작은 port |
| VTK runtime | `src/viewer/infrastructure/vtk_viewer_runtime_adapter.h`, `vtk_viewer_runtime_adapter.cpp` | `VtkViewer` singleton, renderer/window/interactor/WebGL resource 소유 |
| Legacy adapter | `src/viewer/infrastructure/legacy_vtk_viewer_adapter.h`, `legacy_vtk_viewer_adapter.cpp` | application gateway와 기존 `VtkViewer`를 연결 |
| Scene gateway | `src/viewer/infrastructure/vtk_scene_gateway.h`, `vtk_scene_gateway_factory.h`, `vtk_scene_gateway_factory.cpp` | actor/volume lifecycle을 feature 모듈에 제공 |
| Interaction style | `src/viewer/infrastructure/mouse_interactor_style.h`, `mouse_interactor_style.cpp` | VTK interactor event 처리 |
| Viewer UI | `src/ui/viewer/viewer_window.h`, `viewer_window.cpp`, `toolbar.h`, `toolbar.cpp` | ImGui viewer window와 viewer toolbar rendering |

`camera_command.h`, `camera_state.h`는 물리적으로 `viewer/application` 아래에 있지만 DTO 성격의 값 객체다. 반대로 `vtk_viewer_runtime_adapter.*`는 viewer의 infrastructure 구현이며, VTK type과 WebGL resource를 실제로 소유한다.

### 8.3 ViewerActions의 위치

`ViewerActions`는 viewer 기능의 application-facing facade다. UI는 대체로 이 facade를 호출하고, facade 내부에서 camera service, atom scene action, mesh UI action으로 분기한다.

| 메서드 계열 | 내부 연결 | 의미 |
| --- | --- | --- |
| `SetProjectionMode()` | `ViewerCameraService` | perspective/orthographic projection 변경 |
| `ResetView()` | `ViewerCameraService` | 현재 scene에 맞는 camera reset |
| `AlignCameraToCellAxis()` | `ViewerCameraService` | unit cell 축 기준 camera 정렬 |
| `AlignCameraToIcellAxis()` | `ViewerCameraService` | reciprocal cell 축 기준 camera 정렬 |
| `GetArrowRotateStepDeg()`, `SetArrowRotateStepDeg()` | `ViewerCameraService` | toolbar arrow 회전 step 조회/변경 |
| `IsBoundaryAtomsEnabled()`, `SetBoundaryAtomsEnabled()` | `AtomSceneActions` | boundary atom 표시 상태 제어 |
| `HasUnitCell()` | `AtomSceneActions` | 현재 unit cell 존재 여부 확인 |
| `SetAllMeshDisplayMode()` | `MeshUiActions` | mesh 전체 표시 mode 변경 |

즉, `ViewerActions`는 Viewer만의 기능을 실행하는 facade이면서, viewer toolbar에서 필요한 atoms/mesh 명령을 묶어 주는 얇은 orchestration layer다. 새 toolbar 동작을 추가할 때는 먼저 Viewer 자체 기능인지, atoms/mesh/data 기능인지 구분해야 한다.

### 8.4 Camera 서비스와 Gateway

Camera 조작의 기본 흐름은 다음과 같다.

```text
Toolbar 또는 menu
  -> viewer::application::ViewerActions
  -> viewer::application::ViewerCameraService
  -> viewer::application::IViewerCameraGateway
  -> viewer::infrastructure::LegacyVtkViewerAdapter
  -> VtkViewer singleton
```

`ViewerCameraService`는 단순 전달만 하지 않는다. 다음과 같은 작은 application 규칙을 가진다.

- cell/reciprocal cell axis index는 `0..2` 범위로 보정한다.
- arrow rotation step은 `1.0..180.0` 범위로 제한한다.
- concrete VTK camera type은 public application header에 노출하지 않는다.
- 실제 정렬, projection 변경, render 요청은 gateway 구현에 위임한다.

`IViewerCameraGateway`는 application layer에서 기대하는 viewer runtime 기능을 선언한다. 이 interface를 통해 Viewer application code는 `VtkViewer`의 singleton 구현과 직접 결합하지 않는다.

### 8.5 VTK Viewer Runtime

`VtkViewer`는 리팩터링 후에도 viewer rendering의 중심 runtime이다. 위치는 `src/viewer/infrastructure/vtk_viewer_runtime_adapter.*`이며, 다음 resource와 상태를 소유한다.

| 소유 대상 | 설명 |
| --- | --- |
| VTK renderer | main renderer, overlay renderer |
| Render window | offscreen WebGL render window |
| Interactor | mouse/keyboard event를 VTK interaction으로 연결 |
| Interactor style | viewer pick, drag, camera interaction 처리 |
| Framebuffer/texture | ImGui viewer window에 표시할 WebGL texture |
| Picker | scene picking과 measurement/selection 입력에 사용 |
| Camera orientation widget | viewer 방향 안내 UI |
| Render state | render pause, dirty flag, forced layout, performance overlay |

중요한 점은 `VtkViewer`가 UI component가 아니라 infrastructure runtime이라는 점이다. ImGui window는 texture와 layout을 다루고, VTK rendering resource는 `VtkViewer`가 관리한다.

렌더링 요청은 대체로 다음 식으로 전달된다.

```text
feature state 변경
  -> scene gateway 또는 runtime adapter
  -> VtkViewer::RequestRender()
  -> dirty flag 설정
  -> App render loop에서 실제 Render()
```

이 구조에서는 상태를 바꾼 뒤 즉시 heavy render를 강제하기보다 render dirty flag를 통해 다음 render cycle에서 반영하는 흐름을 유지하는 것이 중요하다.

### 8.6 Scene Gateway와 Layer

`IVtkSceneGateway`는 feature module이 VTK scene에 actor 또는 volume을 넣고 뺄 때 사용하는 infrastructure-facing port다.

`VtkSceneLayer`는 다음 layer를 정의한다.

| Layer | 용도 |
| --- | --- |
| `Main3D` | 일반 3D actor/volume |
| `Overlay3D` | 3D overlay 성격의 prop |
| `Main2D` | 2D 표시 요소 |
| `Overlay2D` | 2D overlay |

Mesh, atoms, measurement, charge density 같은 feature는 VTK renderer concrete object에 직접 접근하기보다 scene gateway 또는 각 feature renderer를 통해 prop lifecycle을 관리해야 한다. 특히 prop을 추가한 곳과 제거하는 곳이 분리되면 actor leak, duplicate actor, stale pointer 문제가 생기기 쉽다.

### 8.7 Viewer Input Dispatcher

`ViewerInputDispatcher`는 viewer에서 발생한 pick, empty click, drag selection, overlay rendering event를 feature action으로 넘기는 dispatch layer다. 현재 주요 연결 대상은 measurement feature다.

대표 흐름은 다음과 같다.

```text
VtkViewer / MouseInteractorStyle
  -> viewer::application::ViewerInputDispatcher
  -> measurement::application::MeasurementActions
  -> measurement service / overlay scene
```

이 구조의 장점은 viewer infrastructure가 measurement service의 내부 구현을 알지 않아도 된다는 점이다. 다만 viewer 입력을 새 기능으로 확장할 때는 dispatcher가 feature 간 우선순위와 mode 충돌을 판단하는 지점이 될 수 있다.

변경 시 확인할 항목은 다음과 같다.

- 특정 feature mode가 active일 때 camera interaction과 충돌하지 않는가.
- pick coordinate의 screen 좌표와 VTK 좌표 변환 방향이 맞는가.
- drag selection rectangle이 overlay rendering과 같은 좌표계를 쓰는가.
- empty click이 selection clear, measurement cancel, tooltip hide 중 무엇을 의미하는가.

### 8.8 Viewer Window와 Toolbar

`ui/viewer/viewer_window.*`는 ImGui window 안에 viewer texture를 배치하고, hover/focus/layout 상태를 관리한다. `VtkViewer`가 rendering resource를 소유한다면, `ViewerWindow`는 그 결과물을 application shell 안에 배치하는 UI wrapper다.

`Toolbar`는 viewer 위에 얹히는 조작 UI이며 다음 기능을 호출한다.

| Toolbar 항목 | 연결 |
| --- | --- |
| mesh display mode | `ViewerActions::SetAllMeshDisplayMode()` |
| projection mode | `ViewerActions::SetProjectionMode()` |
| reset view | `ViewerActions::ResetView()` |
| cell axis align | `ViewerActions::AlignCameraToCellAxis()` |
| reciprocal axis align | `ViewerActions::AlignCameraToIcellAxis()` |
| boundary atoms toggle | `ViewerActions::SetBoundaryAtomsEnabled()` |
| charge density controls | Data/charge density action 계열 |
| arrow rotation step | `ViewerActions::Get/SetArrowRotateStepDeg()` |

Toolbar는 기능별 control이 섞이는 지점이므로, 새 control을 넣을 때 concrete singleton을 바로 호출하지 말고 가능한 application action facade를 먼저 만든다.

### 8.9 오류 처리와 주의점

- `VtkViewer`는 singleton runtime이므로 초기화 순서와 resource 해제 순서를 함께 확인해야 한다.
- WebGL framebuffer/texture 크기는 viewer window layout과 맞아야 한다.
- render pause 상태에서는 `RequestRender()`가 즉시 화면 갱신으로 이어지지 않을 수 있다.
- camera axis alignment는 unit cell 또는 reciprocal cell이 없을 때의 동작을 확인해야 한다.
- `ViewerCameraService`의 axis index 보정과 arrow step clamp를 우회하지 않는다.
- pick 좌표는 Y축 방향 차이로 오류가 나기 쉬우므로 mouse event 처리부와 picker 입력을 같이 확인한다.
- actor/volume 추가 후 제거 경로가 없는 코드는 장시간 사용 시 scene에 stale prop을 남길 수 있다.
- application/public header에 VTK concrete type을 추가하면 viewer 경계가 다시 무너진다.

### 8.10 변경 시 체크리스트

- Viewer UI 변경이면 `ViewerActions` 또는 해당 feature action facade를 통해 연결했는가.
- camera 관련 변경이면 `ViewerCameraService`의 validation 규칙을 유지했는가.
- VTK prop lifecycle 변경이면 add/remove 양쪽을 확인했는가.
- render 요청이 필요한 상태 변경 뒤 `RequestRender()`가 호출되는가.
- viewer input mode를 추가했다면 measurement, selection, camera interaction과 충돌하지 않는가.
- framebuffer/texture resize가 viewer window layout 변경과 동기화되는가.
- public application header에 VTK include가 새로 생기지 않았는가.
- toolbar control이 atoms/mesh/data 기능을 직접 구현하지 않고 해당 facade로 위임하는가.

### 8.11 요약

Viewer 모듈은 리팩터링 후 camera/application facade, input dispatcher, VTK scene gateway, runtime adapter로 책임이 나뉘었다. `VtkViewer`는 여전히 rendering resource를 소유하는 중심 singleton이지만, UI와 다른 feature는 되도록 `ViewerActions`, `IViewerCameraGateway`, `IVtkSceneGateway` 같은 경계를 통해 접근한다.

새 viewer 기능을 추가할 때는 “UI control 추가”보다 “runtime 상태 변경 경로와 render invalidation 경로를 어떻게 안전하게 연결할 것인가”를 먼저 확인해야 한다.

## 9. Mesh 기능 모듈 분석

### 9.1 장의 목적

Mesh 기능 모듈은 mesh dataset의 소유권, model tree node, VTK actor/volume pipeline, mesh detail UI snapshot을 관리한다. 리팩터링 후 Mesh는 feature module로 독립되었고, UI는 `Mesh` object를 직접 붙잡기보다 `MeshUiActions`가 제공하는 snapshot과 command를 통해 상태를 읽고 변경한다.

이 장에서는 다음 흐름을 기준으로 Mesh 코드를 설명한다.

- mesh import 또는 생성 결과가 scene에 삽입되는 과정
- `MeshManager`가 mesh object와 LCRS tree를 함께 관리하는 방식
- `MeshUiActions`가 UI용 snapshot을 만드는 방식
- volume rendering 설정이 shared/single mesh에 적용되는 방식
- Model Tree, Mesh Detail window가 application facade와 연결되는 방식

### 9.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Domain tree | `src/mesh/domain/lcrs_tree.h`, `lcrs_tree.cpp` | Model tree 표현을 위한 left-child/right-sibling tree |
| Domain settings | `src/mesh/domain/volume_render_settings.h` | volume render mode, color preset, quality enum |
| Manager | `src/mesh/application/mesh_manager.h`, `mesh_manager.cpp` | mesh object ownership, id map, tree, shared settings 관리 |
| UI actions | `src/mesh/application/mesh_ui_actions.h`, `mesh_ui_actions.cpp` | UI snapshot과 command facade |
| Volume service | `src/mesh/application/volume_display_settings_service.h`, `volume_display_settings_service.cpp` | volume display control rendering/visibility 적용 |
| Volume gateway | `src/mesh/application/mesh_volume_settings_gateway.h` | volume UI 구현으로 들어가는 port |
| Legacy gateway | `src/mesh/infrastructure/legacy_mesh_volume_settings_gateway.h`, `.cpp` | 기존 Mesh Detail volume control 구현과 연결 |
| Mesh runtime object | `src/mesh/infrastructure/mesh.h`, `mesh.cpp` | edge/face/volume VTK prop과 mesh dataset 관리 |
| Mesh group | `src/mesh/infrastructure/mesh_group.h`, `mesh_group.cpp` | grouped mesh 표현 |
| Scene insert | `src/mesh/infrastructure/mesh_scene_runtime.h`, `mesh_scene_runtime.cpp` | mesh dataset을 scene에 삽입하는 entry point |
| UNV reader | `src/mesh/infrastructure/unv_reader.h`, `unv_reader.cpp` | UNV mesh file parsing |
| UI windows | `src/ui/windows/model_tree_window.h`, `.cpp`, `mesh_detail_window.h`, `.cpp` | mesh tree와 mesh property UI |

### 9.3 MeshManager의 책임

`MeshManager`는 Mesh feature의 central application manager다. 실제 `Mesh` 객체의 소유권과 tree node 구조를 함께 관리한다.

주요 상태는 다음과 같다.

| 상태 | 의미 |
| --- | --- |
| `m_IdToMeshMap` | mesh id에서 `Mesh` instance를 찾는 map |
| `m_MeshTree` | Model Tree에 표시되는 LCRS tree |
| `m_XsfStructureIds` | XSF 구조와 mesh placeholder 연결 정보 |
| shared volume settings | volume rendering UI에서 공유 적용할 설정 |

주요 책임은 다음과 같다.

- mesh 등록: `RegisterMesh()`
- mesh 조회: `GetMeshById()`, tree 조회
- 표시 상태 변경: `ShowMesh()`, `HideMesh()`
- 삭제: `DeleteMesh()`
- display mode 변경: `SetDisplayMode()`, `SetAllDisplayMode()`
- shared volume display settings 저장과 적용
- XSF structure placeholder 등록/삭제

`MeshManager`는 mesh object와 tree node를 함께 수정하므로, id map만 바꾸거나 tree만 바꾸는 식의 부분 변경은 피해야 한다.

### 9.4 LCRS Tree와 Model Tree

`LcrsTree`는 left-child/right-sibling 방식으로 tree를 표현한다. 각 `TreeNode`는 id, label, parent/child/sibling link, icon state를 가진다.

이 구조는 ImGui tree rendering에 적합하지만 pointer/link 관계가 있으므로 삭제 처리에서 주의가 필요하다.

| 항목 | 주의점 |
| --- | --- |
| node id | `MeshManager`의 mesh id와 UI selection이 같은 기준을 사용해야 함 |
| parent/child/sibling | node 삭제 시 link 재연결 확인 필요 |
| root node | 일반 mesh처럼 삭제하면 안 됨 |
| icon state | visibility, mesh type, group state와 UI 표시가 어긋나지 않아야 함 |

`ModelTree` window는 이 tree snapshot을 받아 Crystal Structure tree와 Mesh tree를 함께 표시한다. 현재 선택된 mesh id는 Mesh Detail window가 property panel을 구성하는 기준이 된다.

### 9.5 Mesh와 MeshGroup

`Mesh`는 하나의 mesh/grid dataset과 그에 대응하는 VTK prop pipeline을 관리한다. edge actor, face actor, volume rendering prop, scalar range, color/opacity/display mode가 이 객체와 연결된다.

`Mesh`의 중요한 성격은 다음과 같다.

- `Mesh::New()` 생성 흐름을 사용한다.
- 소유권은 `MeshManager`가 관리한다.
- edge/face/volume actor와 volume pipeline을 가진다.
- destructor에서 viewer scene에 등록된 prop 제거를 수행한다.
- display mode와 visibility가 VTK prop 상태와 연결된다.

`MeshGroup`은 grouped data 표현을 위한 infrastructure 객체다. group id/name/type/actor/visibility/point size/color 같은 상태를 가진다. UI는 group object를 직접 수정하기보다 `MeshUiActions`가 제공하는 group snapshot과 command를 통해 접근해야 한다.

### 9.6 MeshUiActions와 Snapshot 흐름

`MeshUiActions`는 Mesh UI가 호출하는 application facade다. UI는 `MeshManager`나 `Mesh` 내부 object를 직접 순회하지 않고 snapshot DTO를 받아 rendering한다.

대표 snapshot은 다음과 같다.

| Snapshot | 용도 |
| --- | --- |
| `MeshUiSnapshot` | 선택 mesh의 기본 표시 상태와 property |
| `MeshVolumeDisplaySettingsSnapshot` | volume rendering 설정 표시 |
| `MeshTreeGridNode` | tree/grid UI용 node 정보 |
| `MeshTreeVisibilityState` | tree visibility 상태 |
| `MeshTreeNodeSnapshot` | model tree node snapshot |
| `MeshGroupSnapshot` | group detail UI용 정보 |

대표 command는 다음과 같다.

- mesh show/hide/delete
- child node grid 조회
- all display mode 변경
- edge/face/volume property 변경
- shared volume settings 조회/수정
- mesh group show/hide/property 변경

이 방식은 UI가 mesh object lifetime에 직접 묶이지 않도록 만든다. Model Tree에서 삭제된 mesh를 Mesh Detail이 여전히 참조하는 오류를 줄이려면 snapshot 기반 접근을 유지해야 한다.

### 9.7 Volume Display 설정

Volume rendering 설정은 `VolumeRenderMode`, `VolumeColorPreset`, `VolumeQuality` 같은 domain enum과 `MeshManager`의 shared volume settings, `VolumeDisplaySettingsService`를 통해 관리된다.

| 항목 | 설명 |
| --- | --- |
| `VolumeRenderMode::Surface` | 등가면 또는 surface 중심 표시 |
| `VolumeRenderMode::Volume` | volume rendering 표시 |
| `VolumeColorPreset` | 공통 colormap preset 재사용 |
| `VolumeQuality` | low/medium/high rendering 품질 |
| shared settings | 여러 volume mesh에 같은 UI 설정을 적용할 때 사용 |
| single mesh settings | 선택한 mesh에만 적용 |

`VolumeDisplaySettingsService`는 Mesh Detail window 안에서 volume control을 rendering하고 UI visibility를 적용하는 service다. 실제 legacy UI 구현은 `MeshVolumeSettingsGateway` 구현을 통해 연결된다.

shared target을 사용하는 경우 같은 setting 변경이 여러 volume mesh에 적용될 수 있다. 따라서 UI에서 “선택 mesh만 바뀐다”고 가정하면 안 된다.

### 9.8 Mesh 생성 및 변경 흐름

Mesh import 또는 생성 후 scene에 들어가는 기본 흐름은 다음과 같다.

```text
parser 또는 feature 생성 결과
  -> mesh::infrastructure::InsertMesh()
  -> Mesh::New()
  -> MeshManager::RegisterMesh()
  -> LCRS tree node 생성
  -> VtkViewer scene에 actor/volume 등록
  -> RequestRender()
```

mesh 표시 mode 변경 흐름은 다음과 같다.

```text
Toolbar
  -> ViewerActions::SetAllMeshDisplayMode()
  -> MeshUiActions::SetAllDisplayMode()
  -> MeshManager::SetAllDisplayMode()
  -> Mesh별 actor/volume property 갱신
```

Model Tree에서 visibility나 delete를 실행할 때도 핵심은 `MeshUiActions -> MeshManager -> Mesh/runtime prop` 흐름을 유지하는 것이다.

### 9.9 UI Window와의 연결

`ModelTree` window는 Mesh tree와 Crystal Structure tree를 함께 표시한다. Mesh 쪽에서는 `MeshUiActions` snapshot을 사용하고, 선택된 mesh id를 Mesh Detail window가 참조한다.

`MeshDetail` window는 선택 mesh의 edge, face, volume property를 편집한다. 특히 volume control은 shared volume target 여부에 따라 적용 범위가 달라진다.

UI 변경 시 자주 확인해야 하는 지점은 다음과 같다.

- Model Tree selection id가 삭제된 mesh id를 가리키지 않는가.
- Mesh Detail이 snapshot 부재 상태를 정상 처리하는가.
- shared volume mode에서 단일 mesh UI처럼 보이지 않는가.
- delete popup 또는 measurement clear popup이 mesh 삭제 흐름과 충돌하지 않는가.

### 9.10 오류 처리와 주의점

- `MeshManager`의 id map과 LCRS tree는 항상 함께 갱신되어야 한다.
- `Mesh` destructor의 VTK prop 제거 경로를 우회하면 scene에 stale actor가 남을 수 있다.
- root node나 XSF structure placeholder를 일반 mesh와 같은 방식으로 삭제하면 안 된다.
- shared volume settings 변경은 여러 mesh에 영향을 줄 수 있다.
- Tree node pointer를 장기 보관하지 말고 필요한 정보는 snapshot으로 가져온다.
- `ModelTree::GetSelectedMeshId()` 결과는 삭제 직후 invalid할 수 있다.
- UI에서 volume property를 바꾼 뒤 render request가 누락되면 화면 반영이 지연된다.
- UNV parser 변경은 mesh insert 흐름과 scalar/volume dataset 유무를 함께 확인해야 한다.

### 9.11 변경 시 체크리스트

- 새 mesh type을 추가하면 `Mesh`, `MeshManager`, `MeshUiActions` snapshot에 모두 반영했는가.
- Model Tree에 표시될 label, icon state, parent node가 정의되어 있는가.
- 삭제 시 id map, tree node, VTK prop, selection state가 모두 정리되는가.
- mesh display mode 변경이 edge/face/volume actor 상태를 일관되게 바꾸는가.
- shared volume setting과 per-mesh setting의 적용 범위를 구분했는가.
- UI window가 `Mesh` pointer를 직접 들고 있지 않은가.
- parser 또는 importer 변경 시 `InsertMesh()` entry point와 연결되는가.
- render invalidation이 누락되지 않았는가.

### 9.12 요약

Mesh 모듈은 `MeshManager`가 object ownership과 tree 구조를 관리하고, `MeshUiActions`가 UI snapshot과 command를 제공하는 구조로 정리되었다. `Mesh`와 VTK prop은 infrastructure 구현이며, UI는 snapshot과 action facade를 통해 접근해야 한다.

Mesh 변경에서 가장 중요한 것은 id map, LCRS tree, VTK prop, UI selection을 동시에 일관되게 유지하는 것이다.

## 10. Atoms Scene Runtime과 Domain 분석

### 10.1 장의 목적

Atoms 기능 모듈은 원자 구조, 결합, unit cell, 주변 원자, crystal structure, element database, atom/bond/cell rendering을 다룬다. 리팩터링 후에도 `AtomsSceneRuntime`은 큰 facade/runtime으로 남아 있으며, domain 객체와 renderer/infrastructure manager 사이를 조정한다.

이 장에서는 `AtomsSceneRuntime`을 순수 domain 객체로 보지 않고, domain 상태와 VTK rendering을 연결하는 runtime facade로 읽는다. 순수 domain 규칙은 `atoms/domain` 아래에 있고, renderer와 manager 구현은 `atoms/infrastructure` 아래에 있다.

### 10.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Runtime facade | `src/atoms/infrastructure/atoms_scene_runtime.h`, `.cpp` | atoms scene 전체 조정, `AtomDomainRuntimePort` 구현 |
| Domain runtime port | `src/atoms/domain/atom_domain_runtime_port.h` | domain manager가 runtime/renderer에 접근하는 추상 port |
| Structure registry | `src/atoms/domain/structure_registry.h`, `.cpp` | structure id, loaded file name, visibility, unit cell registry |
| Crystal structure | `src/atoms/domain/crystal_structure.h`, `.cpp`, `crystal_system.h`, `.cpp` | Bravais lattice, lattice vector, crystal system 규칙 |
| Element database | `src/atoms/domain/element_database.h`, `.cpp` | 원소 metadata, 기본 radius/color/mass/classification |
| Surrounding atoms | `src/atoms/domain/surrounding_atom_manager.h`, `.cpp` | 주변 원자 생성/숨김 domain service |
| Charge density domain | `src/atoms/domain/charge_density.h`, `.cpp` | charge density grid와 관련 값 객체 |
| Color domain | `src/atoms/domain/color.h` | 원자/feature 색상 값 |
| Atom manager | `src/atoms/infrastructure/atom_manager.h`, `.cpp` | symbol별 atom group data와 renderer 입력 배열 관리 |
| Bond manager | `src/atoms/infrastructure/bond_manager.h`, `.cpp` | bond group data, bond 생성 규칙, renderer 입력 배열 관리 |
| Cell manager | `src/atoms/infrastructure/cell_manager.h`, `.cpp` | unit cell matrix, inverse matrix, coordinate 변환 |
| Renderer | `src/atoms/infrastructure/vtk_renderer.h`, `.cpp`, `bond_renderer.h`, `.cpp` | atom/bond/cell VTK actor pipeline 관리 |
| File/Parser | `src/atoms/infrastructure/file_io_manager.*`, parser 계열 | 구조 파일 parsing과 runtime 반영 |
| Common action facade | `src/common/atom_scene_actions.h`, `.cpp` | UI/common layer에서 atoms scene command 호출 |

`common/atom_scene_actions.h`는 경로상 common 아래에 있지만 namespace와 책임은 `atoms::application::AtomSceneActions`에 가깝다. UI나 viewer toolbar가 atoms scene 상태를 직접 만지지 않도록 해 주는 compatibility/action facade다.

### 10.3 Domain 계층의 책임

Atoms domain 계층은 VTK actor를 직접 소유하지 않는 규칙과 값 객체를 담는다.

| Domain 구성요소 | 책임 |
| --- | --- |
| `ElementDatabase` | 원소 번호, symbol, 이름, classification, 기본 radius/color 등 조회 |
| `CrystalStructureGenerator` | Bravais lattice type별 lattice vector와 기본 원자 배치 생성 |
| `StructureRegistry` | 현재 structure id, loaded file name, structure visibility, unit cell registry 관리 |
| `SurroundingAtomManager` | unit cell 주변 원자 생성/숨김 규칙 |
| `AtomDomainRuntimePort` | domain service가 runtime에 필요한 작업을 요청하는 port |
| `ChargeDensity` | charge density grid data와 domain value |

`AtomDomainRuntimePort`가 특히 중요하다. `SurroundingAtomManager` 같은 domain service는 renderer concrete class를 직접 알지 않고 port를 통해 batch update, atom/bond group update, unit cell 생성/삭제, render request를 요청한다.

`ScopedAtomDomainBatch`는 batch begin/end를 scope 단위로 묶기 위한 helper다. 원자나 결합을 대량 변경할 때 렌더러 갱신이 중간 상태로 반복되지 않게 하는 의도를 가진다.

### 10.4 StructureRegistry

`StructureRegistry`는 atoms scene의 구조 단위 상태를 모으는 domain registry다.

관리하는 주요 값은 다음과 같다.

| 상태 | 의미 |
| --- | --- |
| current structure id | 현재 작업 대상 structure |
| loaded file name | 현재 구조가 로드된 파일명 |
| structure visible | structure 표시 상태 |
| structure map | id별 structure metadata |
| unit cell map | id별 unit cell 상태 |
| structure bonds visible | id별 bond 표시 상태 |

파일 import, XSF structure 등록, model tree 표시, unit cell rendering은 모두 structure id 일관성에 의존한다. 따라서 새 구조를 추가하거나 삭제할 때는 registry, renderer, Model Tree placeholder, current id를 함께 확인해야 한다.

### 10.5 AtomsSceneRuntime의 책임

`AtomsSceneRuntime`은 atoms scene의 최상위 runtime facade다. 동시에 `atoms::domain::AtomDomainRuntimePort`를 구현하여 domain service가 renderer/runtime 기능을 요청할 수 있게 한다.

대표 책임은 다음과 같다.

- atoms scene 초기화
- structure id와 loaded file 상태 관리
- atom/bond/cell renderer update 조정
- boundary atoms, surrounding atoms, unit cell visibility 제어
- atom hover/selection/tooltip 상태 처리
- measurement mode와 atom picking 처리
- charge density, Brillouin Zone, model tree 상태와 연결
- file import 결과를 scene 상태로 반영
- renderer batch update와 render request 조정

`AtomsSceneRuntime`은 많은 feature와 연결되어 있으므로 순수 domain으로 분리된 객체가 아니다. 이 객체를 변경할 때는 atoms domain만 보지 말고 viewer, mesh model tree, measurement, data/charge density, build/edit 기능까지 호출 관계를 확인해야 한다.

### 10.6 Atom/Bond/Cell Manager

Atoms infrastructure에는 atom, bond, cell 상태를 renderer 입력 형태로 정리하는 manager들이 있다.

| Manager | 주요 책임 |
| --- | --- |
| `atom_manager` | symbol별 atom group, atom transform/color/id 배열, atom 변경 적용 |
| `bond_manager` | bond type별 group, bond 생성/삭제, thickness/opacity 갱신 |
| `cell_manager` | unit cell matrix, inverse matrix, Cartesian/Fractional 변환 |

`atom_manager`와 `bond_manager`의 group info는 VTK renderer가 소비하는 instance data의 기준 구조다. 실제 VTK actor pipeline은 `VTKRenderer` 또는 `BondRenderer`가 소유하므로 manager와 renderer의 책임을 섞지 않는 것이 중요하다.

`cell_manager`는 unit cell matrix뿐 아니라 coordinate 변환을 제공한다. cell matrix 변경은 atom position, reciprocal cell, camera alignment, boundary/surrounding atoms와 연결될 수 있으므로 단순 UI 값 변경으로 보지 않는다.

### 10.7 VTKRenderer와 Rendering Pipeline

`VTKRenderer`는 atoms scene의 VTK prop을 생성하고 갱신하는 infrastructure class다. atom group, bond group, unit cell, label actor를 관리한다.

대표 기능은 다음과 같다.

| 기능 | 메서드 계열 |
| --- | --- |
| atom group 초기화/갱신 | `initializeAtomGroupVTK()`, `updateAtomGroupVTK()` |
| atom group 제거 | `clearAtomGroupVTK()`, `clearAllAtomGroupsVTK()` |
| atom visibility | `setAtomGroupVisible()`, `setAllAtomGroupsVisible()` |
| atom/bond label | `syncAtomLabelActors()`, `syncBondLabelActors()`, clear 계열 |
| bond group | `initializeBondGroup()`, `updateBondGroup()`, `clearBondGroup()` |
| bond display property | `updateAllBondGroupThickness()`, `updateAllBondGroupOpacity()` |
| unit cell | `createUnitCell()`, `clearUnitCell()`, `setUnitCellVisible()` |

이 renderer는 VTK concrete type과 actor pipeline을 직접 다루므로 infrastructure 밖으로 노출되지 않는 것이 좋다. domain이나 UI가 renderer method를 직접 호출해야 하는 상황이 생기면, 먼저 `AtomDomainRuntimePort`, `AtomSceneActions`, 또는 feature별 gateway를 둘 수 있는지 검토한다.

### 10.8 UI/Common Action 연결

Atoms scene 상태는 여러 UI에서 필요하다. 리팩터링 후 일반 UI 호출은 `AtomSceneActions`를 통해 들어가는 것이 기본이다.

대표 항목은 다음과 같다.

| 호출 목적 | Facade |
| --- | --- |
| runtime 초기화 보장 | `AtomSceneActions::EnsureRuntimeInitialized()` |
| node info 표시 | `IsNodeInfoEnabled()`, `SetNodeInfoEnabled()` |
| boundary atoms | `IsBoundaryAtomsEnabled()`, `SetBoundaryAtomsEnabled()` |
| unit cell 존재 확인 | `HasUnitCell()` |
| builder/editor/advanced window forced layout | forced layout 요청 계열 |

Viewer toolbar, Settings menu, App shell에서 atoms scene 상태가 필요할 때는 `AtomsSceneRuntime` singleton에 직접 접근하기보다 action facade를 우선 사용한다.

### 10.9 Structure Import와 Runtime 반영 흐름

구조 파일 import 또는 build/edit 결과가 atoms scene에 반영되는 흐름은 대체로 다음과 같다.

```text
file parser 또는 build/edit service
  -> atoms/file 또는 build/edit gateway
  -> AtomsSceneRuntime
  -> StructureRegistry / atom_manager / bond_manager / cell_manager
  -> VTKRenderer / BondRenderer
  -> VtkViewer::RequestRender()
```

XSF 또는 charge density와 함께 mesh placeholder가 필요한 경우에는 mesh feature와도 연결된다.

```text
structure load
  -> AtomsSceneRuntime structure 등록
  -> MeshManager XSF structure placeholder 등록
  -> Model Tree 갱신
  -> atom/bond/cell renderer 갱신
```

이 흐름에서는 structure id가 가장 중요한 연결 키다. registry에는 있는데 renderer에는 없거나, model tree에는 남아 있는데 atoms runtime에는 없는 상태가 생기면 UI와 scene이 어긋난다.

### 10.10 Measurement, Selection, Tooltip

`AtomsSceneRuntime`은 atom hover, selection, tooltip, measurement mode 처리와도 연결된다. viewer picking 결과가 measurement 또는 atom selection으로 이어질 수 있기 때문이다.

기본 흐름은 다음과 같다.

```text
Viewer pick event
  -> VtkViewer / MouseInteractorStyle
  -> AtomsSceneRuntime 또는 ViewerInputDispatcher
  -> selection/tooltip/measurement action
  -> overlay 또는 scene update
```

Measurement feature는 별도 모듈로 분리되어 있지만, atoms scene의 pick 대상과 label/overlay 정보가 필요할 수 있다. 따라서 atoms runtime의 picking 관련 변경은 measurement chapter의 gateway와도 함께 확인해야 한다.

### 10.11 오류 처리와 주의점

- `AtomsSceneRuntime`은 domain 객체가 아니라 runtime facade이므로 VTK/rendering 상태와 함께 변경해야 한다.
- structure id, current id, loaded file name, Model Tree placeholder가 서로 어긋나지 않아야 한다.
- atom/bond/cell manager의 data array와 `VTKRenderer` actor pipeline은 같은 lifecycle로 갱신되어야 한다.
- batch begin/end가 누락되면 대량 변경 중 중간 상태가 화면에 반영될 수 있다.
- unit cell 변경은 camera axis align, surrounding atoms, boundary atoms, reciprocal cell 기능에 영향을 준다.
- surrounding atoms 생성은 원본 atom과 duplicate/visibility 규칙을 함께 확인해야 한다.
- renderer actor를 clear하지 않고 registry만 지우면 scene에 stale actor가 남을 수 있다.
- domain service에서 infrastructure concrete class include가 새로 생기면 `AtomDomainRuntimePort` 경계를 다시 확인한다.
- `common/atom_scene_actions.*`를 확장할 때 common helper인지 atoms facade인지 책임을 명확히 유지한다.

### 10.12 변경 시 체크리스트

- 새 atoms 상태를 추가하면 `StructureRegistry`, runtime, renderer, UI facade 중 어디에 저장할지 결정했는가.
- domain code가 VTK concrete type에 의존하지 않는가.
- structure 삭제 시 registry, atom group, bond group, unit cell, label actor, Model Tree 항목이 모두 정리되는가.
- atom/bond/cell 대량 변경에 batch update가 적용되는가.
- render request가 필요한 상태 변경 뒤 누락되지 않았는가.
- boundary/surrounding atoms가 원본 atom visibility와 충돌하지 않는가.
- measurement 또는 tooltip picking 흐름에 영향을 주는가.
- Build/Edit/File/Data feature gateway와 호출 방향이 맞는가.

### 10.13 요약

Atoms 모듈은 가장 큰 runtime 연결 영역이다. `atoms/domain`에는 element database, crystal structure, structure registry, surrounding atoms 같은 규칙이 있고, `atoms/infrastructure`에는 `AtomsSceneRuntime`, atom/bond/cell manager, VTK renderer가 있다.

리팩터링 후의 핵심 원칙은 domain이 renderer concrete 구현을 직접 알지 않도록 `AtomDomainRuntimePort`와 action facade를 유지하는 것이다. `AtomsSceneRuntime` 변경은 대부분 여러 feature에 파급되므로 structure id, renderer lifecycle, model tree, measurement/data 연동을 함께 점검해야 한다.

## 11. Build 기능 모듈 분석

### 11.1 장의 목적

Build 기능 모듈은 새 atom을 추가하거나 Bravais lattice template을 적용하는 사용자 흐름을 담당한다. 리팩터링 후 Build는 App/menu가 `AtomsSceneRuntime`의 legacy section enum이나 UI renderer를 직접 호출하지 않도록 `BuildActions`, `BuildService`, `BuildAtomsGateway` 경계를 둔다.

이 장에서는 다음 흐름을 기준으로 Build 코드를 설명한다.

- Build menu에서 Periodic Table 또는 Crystal Templates window가 열리는 흐름
- Periodic Table에서 atom 생성 요청이 atoms runtime으로 전달되는 흐름
- Bravais lattice parameter가 domain command로 묶여 unit cell 생성에 적용되는 흐름
- Build UI와 `AtomsSceneRuntime` 사이에 남아 있는 compatibility gateway 구조

### 11.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Domain command | `src/build/domain/bravais_lattice_command.h` | Bravais lattice 적용 요청 값 |
| Domain result | `src/build/domain/build_result.h` | Build action 처리 결과 |
| Domain section | `src/build/domain/build_section.h` | Build menu/window section 식별자 |
| Action facade | `src/build/application/build_actions.h`, `.cpp` | App/menu와 UI가 호출하는 Build entry |
| Service | `src/build/application/build_service.h`, `.cpp` | atom 생성, lattice 적용 요청을 gateway로 위임 |
| Window controller | `src/build/application/build_window_controller.h`, `.cpp` | Build 단독 window rendering 진입점 |
| Gateway port | `src/build/application/build_atoms_gateway.h` | Build가 atoms scene에 요구하는 작업 port |
| Gateway factory | `src/build/application/build_gateway_factory.h`, `src/atoms/infrastructure/build_gateway_factory.cpp` | default gateway 생성/제공 |
| Gateway 구현 | `src/atoms/infrastructure/atoms_scene_build_gateway.h`, `.cpp` | `AtomsSceneRuntime`에 연결하는 adapter |
| Build view model | `src/build/application/build_atoms_view_model.h`, `src/atoms/infrastructure/build_atoms_view_model.cpp` | overlap check, fractional/cartesian 변환 보조 |
| Build UI | `src/ui/build/periodic_table_ui.*`, `bravais_lattice_ui.*`, `build_windows.*` | Periodic Table, Bravais lattice ImGui UI |

`build_gateway_factory.cpp`와 `build_atoms_view_model.cpp` 구현이 `atoms/infrastructure` 아래에 있다는 점이 중요하다. Header는 Build application 경계에 있지만, 구현은 아직 atoms runtime/domain 상태에 기대는 compatibility 구현이다.

### 11.3 Domain 값 객체

Build domain은 작고 명확하다.

| 파일 | 주요 타입 | 의미 |
| --- | --- | --- |
| `bravais_lattice_command.h` | `BravaisLatticeCommand` | lattice type, parameter, 기존 atom 보존 여부 |
| `build_result.h` | `BuildResult` | action이 gateway에 전달되었는지 표현 |
| `build_section.h` | `BuildSection` | `AddAtoms`, `BravaisLatticeTemplates` |

`BravaisLatticeCommand`는 `atoms::domain::BravaisLatticeType`과 `BravaisParameters`를 그대로 사용한다. 즉 Build는 lattice parameter를 새로 해석하지 않고, atoms domain의 crystal structure 계약을 UI/use case 명령으로 감싼다.

현재 `BuildResult`는 성공/진단 메시지를 담는 얇은 값 타입이다. validation이 늘어나면 사용자-facing 오류 메시지와 실패 사유를 이 타입에 확장할 수 있다.

### 11.4 BuildActions 흐름

`BuildActions`는 App/menu가 호출하는 공개 facade다. 메뉴에서 Build 항목을 누르면 window flag와 focus target을 설정한 뒤 gateway를 통해 legacy runtime section request를 보낸다.

```text
MainMenuBar action
  -> App::renderDockSpaceAndMenu() callback
  -> BuildActions::OpenAddAtoms()
  -> WindowState.periodicTable = true
  -> FocusTarget::PeriodicTable request
  -> BuildService::RequestSection(BuildSection::AddAtoms)
  -> BuildAtomsGateway::RequestSection()
  -> AtomsSceneRuntime::RequestBuilderSection()
```

Bravais lattice template도 같은 구조다.

```text
MainMenuBar action
  -> BuildActions::OpenBravaisLatticeTemplates()
  -> WindowState.crystalTemplates = true
  -> FocusTarget::CrystalTemplates request
  -> BuildSection::BravaisLatticeTemplates
  -> AtomsSceneRuntime::RequestBuilderSection()
```

이 흐름에서 App은 `AtomsSceneRuntime::BuilderSectionRequest`를 직접 알지 않는다. Build domain enum과 gateway adapter가 중간 번역을 담당한다.

### 11.5 BuildService와 Gateway

`BuildService`는 실제 domain 로직을 크게 갖고 있지 않다. 현재는 기존 동작을 유지하면서 호출 방향을 정리하는 thin service다.

| Service 메서드 | Gateway 호출 | 의미 |
| --- | --- | --- |
| `RequestSection()` | `RequestSection(section)` | legacy builder section 요청 |
| `CreateAtom()` | `CreateAtom(symbol, color, radius, position)` | 새 atom 생성 |
| `ApplyBravaisLattice()` | `ApplyBravaisLattice(command)` | lattice parameter 적용 |

`BuildAtomsGateway`는 Build가 atoms scene에 기대는 작업을 interface로 정의한다.

- Build section 요청
- Periodic Table window 렌더링
- Crystal Templates window 렌더링
- unit cell 존재 여부 조회
- atom 생성
- Bravais lattice 적용

기본 구현은 `AtomsSceneBuildGateway`다. 이 adapter는 `AtomsSceneRuntime::Instance()` 또는 명시적으로 주어진 runtime pointer에 연결된다.

### 11.6 Periodic Table UI

Periodic Table UI는 `src/ui/build/periodic_table_ui.*`에 있다. 원소 선택, classification filter, periodic table button grid, atom 생성 form을 렌더링한다.

주요 연결은 다음과 같다.

| UI 동작 | 연결 |
| --- | --- |
| unit cell 존재 확인 | `BuildActions::HasUnitCell()` |
| fractional coordinate 변환 | `BuildAtomsViewModel::FractionalToCartesian()` |
| atom 생성 | `BuildActions::CreateAtom()` |
| 원소 metadata 표시 | `ElementDatabase` |

Periodic Table UI는 `AtomsSceneRuntime* parent`를 들고 있으므로 완전한 UI-runtime 분리는 아니다. 다만 atom 생성과 unit cell 조회는 Build action/view model 경계를 거치도록 정리되어 있다.

### 11.7 Bravais Lattice UI

Bravais Lattice UI는 `src/ui/build/bravais_lattice_ui.*`에 있다. 14개 Bravais lattice의 기본 parameter preset, crystal system filter, parameter input, lattice description, overlap warning popup을 제공한다.

중요한 계약은 다음과 같다.

- `BravaisLatticeType` enum 순서와 UI parameter array index가 1:1로 연결된다.
- lattice type을 추가하거나 순서를 바꾸면 `CrystalStructureGenerator`, `CrystalSystemMapper`, Bravais UI table, BZ special point/default path를 함께 확인해야 한다.
- overlap warning은 `BuildAtomsViewModel::CheckPredictedOverlap()`을 통해 예측한다.
- 최종 적용은 `BuildActions::ApplyBravaisLattice()`로 들어간다.

적용 흐름은 다음과 같다.

```text
BravaisLatticeUI
  -> BuildAtomsViewModel::CheckPredictedOverlap()
  -> BuildActions::ApplyBravaisLattice()
  -> BuildService::ApplyBravaisLattice()
  -> AtomsSceneBuildGateway::ApplyBravaisLattice()
  -> AtomsSceneRuntime::setBravaisLattice()
  -> CrystalStructureGenerator / cell/atom runtime update
```

### 11.8 Build Window Rendering

Build window rendering은 `BuildWindowController`와 `ui::build::BuildWindows`가 나누어 맡는다.

```text
App::renderImGuiWindows()
  -> BuildActions::RenderPeriodicTableWindow()
  -> BuildWindowController::RenderPeriodicTable()
  -> BuildAtomsGateway::RenderPeriodicTableWindow()
  -> AtomsSceneRuntime::RenderPeriodicTableWindow()
  -> ui::build::BuildWindows::RenderPeriodicTableContent()
```

Crystal Templates도 같은 구조다. `BuildWindows`는 Periodic Table UI와 Bravais Lattice UI instance를 지연 생성하고 content renderer를 호출한다.

### 11.9 오류 처리와 주의점

- `BravaisLatticeType` enum 순서를 바꾸면 UI parameter index와 domain mapper가 깨질 수 있다.
- `BuildAtomsViewModel` 구현은 atoms infrastructure에 있으므로 application 순수성만 보고 의존성을 판단하면 안 된다.
- `PeriodicTableUI`와 `BravaisLatticeUI`는 아직 `AtomsSceneRuntime*`를 갖고 있는 compatibility UI다.
- fractional coordinate 입력은 unit cell 존재 여부와 cell matrix 최신성에 의존한다.
- atom 생성 후 render request와 model tree/selection 상태가 갱신되는지 확인해야 한다.
- Bravais lattice 적용 시 기존 atom 보존 여부가 `preserveExistingAtoms`로 전달된다.
- overlap warning은 사용자 보호 장치이지만 최종 적용 경로의 validation을 대체하지 않는다.

### 11.10 변경 시 체크리스트

- 새 Build menu entry를 추가하면 `BuildSection`, `BuildActions`, App menu wiring, focus target, window state를 함께 수정했는가.
- 새 lattice type을 추가하면 enum 순서, UI table, default parameter, crystal system mapper, generator, BZ 관련 규칙을 같이 확인했는가.
- atom 생성 command가 `BuildActions -> BuildService -> BuildAtomsGateway` 흐름을 따르는가.
- UI에서 `AtomsSceneRuntime`을 직접 호출해야 한다면 gateway/view model로 옮길 수 있는지 먼저 검토했는가.
- Periodic Table 좌표 입력이 fractional/cartesian mode에 따라 올바르게 변환되는가.
- lattice 적용 후 unit cell, atom, bond, viewer reset/render 갱신이 일관되는가.

### 11.11 요약

Build 모듈은 리팩터링 후 App/menu에서 atoms runtime 직접 호출을 숨기는 얇은 use case 경계가 되었다. `BuildActions`가 entry를 제공하고, `BuildService`가 gateway로 명령을 넘기며, `AtomsSceneBuildGateway`가 legacy `AtomsSceneRuntime` 호출로 번역한다.

아직 Build UI와 view model 구현 일부는 atoms runtime에 가까운 위치에 남아 있으므로, 변경 시 facade 경계를 유지하면서 점진적으로 payload와 validation을 Build application 쪽으로 끌어오는 방향이 적절하다.

## 12. Edit 기능 모듈 분석

### 12.1 장의 목적

Edit 기능 모듈은 기존 atom, bond, unit cell을 수정하는 사용자 흐름을 담당한다. 리팩터링 후 Edit도 Build와 유사하게 App/menu가 `AtomsSceneRuntime`의 editor section과 legacy render wrapper를 직접 호출하지 않고 `EditActions`, service, `EditAtomsGateway`를 거쳐 접근한다.

이 장에서는 다음 흐름을 기준으로 Edit 코드를 설명한다.

- Edit menu에서 Created Atoms, Bonds Management, Cell Information window가 열리는 과정
- atom/cell 변경 적용이 service와 gateway를 통해 runtime으로 전달되는 과정
- bond 편집이 아직 marker service와 view model 중심으로 남아 있는 구조
- Edit UI와 AtomsSceneRuntime 사이의 compatibility 경계

### 12.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Domain command | `src/edit/domain/atom_edit_command.h`, `bond_edit_command.h`, `cell_edit_command.h` | edit 적용 요청 marker |
| Domain result | `src/edit/domain/edit_result.h` | edit action 처리 결과 |
| Domain section | `src/edit/domain/edit_section.h` | `Atoms`, `Bonds`, `Cell` section |
| Action facade | `src/edit/application/edit_actions.h`, `.cpp` | App/menu가 호출하는 Edit entry |
| Services | `src/edit/application/atom_edit_service.*`, `bond_edit_service.*`, `cell_edit_service.*` | atom/bond/cell edit use case service |
| Window controller | `src/edit/application/edit_window_controller.h`, `.cpp` | Edit 단독 window rendering 진입점 |
| Gateway port | `src/edit/application/edit_atoms_gateway.h` | Edit가 atoms scene에 요구하는 작업 port |
| Gateway factory | `src/edit/application/edit_gateway_factory.h`, `src/atoms/infrastructure/edit_gateway_factory.cpp` | default gateway 생성/제공 |
| Gateway 구현 | `src/atoms/infrastructure/atoms_scene_edit_gateway.h`, `.cpp` | `AtomsSceneRuntime`에 연결하는 adapter |
| View models | `src/edit/application/atom_edit_view_model.h`, `bond_edit_view_model.h`, `cell_edit_view_model.h` | Edit UI용 snapshot/action helper |
| View model 구현 | `src/atoms/infrastructure/atom_edit_view_model.cpp`, `bond_edit_view_model.cpp`, `cell_edit_view_model.cpp` | atoms runtime/domain 상태와 연결 |
| Edit UI | `src/ui/edit/atom_editor_ui.*`, `bond_ui.*`, `cell_info_ui.*`, `edit_windows.*` | Created Atoms, Bonds, Cell ImGui UI |

Build와 마찬가지로 view model 구현은 `atoms/infrastructure`에 남아 있다. Header는 Edit application에 있지만 runtime state 접근은 infrastructure 구현에서 수행된다.

### 12.3 Domain 값 객체

Edit domain command는 현재 marker 성격이 강하다.

| 타입 | 의미 |
| --- | --- |
| `AtomEditCommand` | legacy temp atom 변경 적용 여부 |
| `BondEditCommand` | 거리 parameter 기준 전체 bond rebuild marker |
| `CellEditCommand` | legacy cell matrix 변경 적용 여부 |
| `EditSection` | `Atoms`, `Bonds`, `Cell` window/section 요청 |
| `EditResult` | action이 gateway에 전달되었는지 표현 |

현재 command payload 대부분은 legacy runtime/editor state에 남아 있다. 이 타입들은 후속 분리에서 payload를 application/domain 쪽으로 옮길 지점을 표시하는 역할을 한다.

### 12.4 EditActions 흐름

Edit menu에서 window를 여는 기본 흐름은 다음과 같다.

```text
MainMenuBar action
  -> App callback
  -> EditActions::OpenAtoms()
  -> WindowState.createdAtoms = true
  -> FocusTarget::CreatedAtoms request
  -> EditAtomsGateway::RequestSection(EditSection::Atoms)
  -> AtomsSceneRuntime::RequestEditorSection()
```

Bonds와 Cell도 각각 `WindowState.bondsManagement`, `WindowState.cellInformation` 및 대응 `FocusTarget`을 설정한 뒤 `EditSection::Bonds`, `EditSection::Cell`로 runtime section request를 보낸다.

Edit 단독 window rendering은 다음 흐름을 따른다.

```text
App::renderImGuiWindows()
  -> EditActions::RenderCreatedAtomsWindow()
  -> EditWindowController::RenderCreatedAtoms()
  -> EditAtomsGateway::RenderCreatedAtomsWindow()
  -> AtomsSceneRuntime::RenderCreatedAtomsWindow()
  -> ui::edit::EditWindows::RenderCreatedAtomsContent()
```

### 12.5 EditAtomsGateway

`EditAtomsGateway`는 Edit feature가 atoms runtime에 기대는 작업을 interface로 정의한다.

- editor section 요청
- Created Atoms window rendering
- Bonds Management window rendering
- Cell Information window rendering
- atom 변경 적용
- cell matrix 변경 적용

기본 구현은 `AtomsSceneEditGateway`다. 이 adapter는 `EditSection`을 `AtomsSceneRuntime::EditorSectionRequest`로 번역하고, apply 요청을 `AtomsSceneRuntime::applyAtomChanges()` 또는 `applyCellChanges()`로 전달한다.

### 12.6 Atom Edit View Model과 UI

Atom edit UI는 Created Atoms window의 snapshot과 선택/수정 작업을 다룬다.

`AtomEditViewModel`이 제공하는 대표 타입은 다음과 같다.

| 타입 | 의미 |
| --- | --- |
| `AtomEditorAtomRow` | atom table 한 행의 표시/편집 상태 |
| `AtomEditorSnapshot` | atom count, bond count, boundary atom visibility, batch mode, row 목록 |
| `AtomSelectionSummary` | 선택된 display index와 원소별 선택 통계 |
| `AtomElementSelectionStats` | 원소별 total/selected count |

대표 기능은 다음과 같다.

- snapshot 조회
- boundary atoms 표시 전환
- atom temp symbol/coordinate/radius 수정
- atom 선택/해제/반전
- 원소별 선택 적용
- 선택 atom 이동 후 적용
- 선택 atom radius 일괄 적용
- 선택 atom 삭제/복원
- pending atom 변경 적용

적용 흐름은 다음과 같다.

```text
AtomEditorUI
  -> AtomEditViewModel 또는 EditActions::ApplyAtomChanges()
  -> AtomEditService::Apply()
  -> EditAtomsGateway::ApplyAtomChanges()
  -> AtomsSceneRuntime::applyAtomChanges()
  -> atom_manager / renderer / render request
```

### 12.7 Bond Edit View Model과 UI

Bond 편집은 현재 service 분리가 가장 얇은 영역이다. `BondEditService`는 `MarkHandled()` marker에 가깝고, 실제 bond UI 동작은 `BondEditViewModel`을 통해 runtime에 연결된다.

`BondEditViewModel`의 대표 기능은 다음과 같다.

| 기능 | 의미 |
| --- | --- |
| `IsConnected()` | runtime 연결 여부 |
| `IsBatchMode()` | batch mode 여부 |
| `CreateAllBonds()` | 전체 bond 생성 |
| `ClearAllBonds()` | 전체 bond 제거 |
| thickness/opacity getter/setter | bond 표시 속성 조정 |
| scaling/tolerance factor setter | bond 생성 기준 변경 후 rebuild |
| performance stats | bond update 성능 정보 |

Bond 편집 변경은 atom/bond manager, batch update system, bond renderer, VTK renderer와 바로 연결될 수 있다. 따라서 UI slider 하나를 바꾸더라도 전체 bond rebuild와 render cost를 고려해야 한다.

### 12.8 Cell Edit View Model과 UI

Cell edit UI는 unit cell matrix를 표시하고 수정한다.

`CellEditViewModel`의 주요 기능은 다음과 같다.

- runtime 연결 여부 확인
- `CellMatrixSnapshot` 조회
- matrix element 수정
- cell 변경 적용

적용 흐름은 다음과 같다.

```text
CellInfoUI
  -> CellEditViewModel::SetMatrixValue()
  -> EditActions::ApplyCellChanges()
  -> CellEditService::Apply()
  -> EditAtomsGateway::ApplyCellChanges()
  -> AtomsSceneRuntime::applyCellChanges()
  -> cell_manager / unit cell renderer / dependent state update
```

Cell matrix는 atom fractional/cartesian 변환, reciprocal cell, BZ, boundary atoms, surrounding atoms, camera axis alignment와 연결된다. 단순히 matrix 값만 바꾸는 작업으로 보면 안 된다.

### 12.9 Edit Window Rendering

`ui::edit::EditWindows`는 Created Atoms, Bonds Management, Cell Information content renderer를 제공한다. 각 UI instance의 소유권은 `AtomsSceneRuntime`에서 `ui/edit` 경계로 이동했다.

| Window | Content renderer | 주요 UI |
| --- | --- | --- |
| Created Atoms | `RenderCreatedAtomsContent()` | `AtomEditorUI` |
| Bonds Management | `RenderBondsManagementContent()` | `BondUI` |
| Cell Information | `RenderCellInformationContent()` | `CellInfoUI` |

App은 window flag만 보고 `EditActions::Render...Window()`를 호출한다. 실제 content는 gateway를 거쳐 runtime이 렌더링 경로를 연결한다.

### 12.10 오류 처리와 주의점

- Edit command payload는 아직 대부분 legacy runtime state에 있으므로 command 객체만 보고 변경 내용을 추적하면 안 된다.
- `BondEditService`는 marker에 가까우며 실제 bond 조작은 view model/runtime 경로를 확인해야 한다.
- view model 구현이 `atoms/infrastructure`에 있어 application header와 구현 위치가 다르다.
- atom temp state, selected state, deleted/restored state는 renderer state와 동기화되어야 한다.
- cell matrix 변경은 atom 좌표 변환과 dependent feature에 영향을 준다.
- bond scaling/tolerance 변경은 전체 bond rebuild를 유발할 수 있다.
- batch mode 중 UI snapshot이 중간 상태를 표시하지 않는지 확인해야 한다.
- Edit window open/focus 상태는 `WindowState`, `FocusTarget`, menu checked state와 함께 수정해야 한다.

### 12.11 변경 시 체크리스트

- 새 Edit section을 추가하면 `EditSection`, `EditActions`, `EditAtomsGateway`, App menu wiring, window state, focus target을 함께 수정했는가.
- atom table에 새 column/state를 추가하면 `AtomEditorAtomRow`, snapshot 생성, UI rendering, apply 경로를 모두 반영했는가.
- cell matrix 변경이 inverse matrix와 fractional/cartesian 변환에도 반영되는가.
- bond parameter 변경이 rebuild/render cost와 batch update를 고려하는가.
- UI가 `AtomsSceneRuntime` concrete API를 직접 새로 호출하지 않고 view model/service/gateway를 우선 사용하는가.
- apply 이후 render request와 model tree/label/measurement 관련 상태가 필요한 만큼 갱신되는가.

### 12.12 요약

Edit 모듈은 Build와 비슷하게 App/menu와 legacy atoms runtime 사이에 action/service/gateway 경계를 만든다. Atom과 Cell 적용은 service/gateway를 통해 runtime으로 들어가며, Bond 편집은 아직 view model 중심의 compatibility 구조가 많이 남아 있다.

변경 시 핵심은 editor UI state, atom/bond/cell manager, renderer lifecycle, dependent feature를 함께 보는 것이다. 특히 cell과 bond는 다른 기능으로 파급이 크므로 단일 window 수정으로 한정해 판단하면 위험하다.

## 13. File Import/Export 기능 모듈 분석

### 13.1 장의 목적

File Import/Export 기능 모듈은 mesh/structure 파일 선택, MemFS 적재, format 판별, parser routing, scene 적용 callback, export text 생성, host download/integrate bridge를 담당한다. 리팩터링 후 File 영역은 `FileLoader` singleton을 완전히 제거하지 않고, menu facade, import/export coordinator, format registry, host bridge, UI dialog renderer로 책임을 나누었다.

이 장에서는 다음 흐름을 기준으로 File 코드를 설명한다.

- File menu action이 legacy `FileLoader`로 연결되는 handler 설치 구조
- structure import request가 replace 확인, MemFS file, format routing, parser thread로 이어지는 과정
- export/integrate가 scene snapshot, formatter, host bridge로 이어지는 과정
- WebAssembly/Next.js/VSCode host 계약에서 주의해야 할 지점

### 13.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| File action facade | `src/file/application/file_actions.h`, `.cpp` | File menu가 호출하는 application entry |
| Import domain | `src/file/domain/import_request.h`, `import_error.h`, `structure_file_kind.h` | import 요청, 오류, format kind |
| Export domain | `src/file/domain/export_request.h`, `structure_export_format.h` | export 요청과 format enum |
| Import coordinator | `src/file/application/structure_import_coordinator.h`, `.cpp` | replace 확인, deferred MemFS file, routing dispatch |
| Export coordinator | `src/file/application/structure_export_coordinator.h`, `.cpp` | 단일 structure 선택, export/integrate 실행 |
| Format registry | `src/file/application/file_format_registry.h`, `.cpp` | 파일명/내용 기반 structure format 판별 |
| Export formatter | `src/file/application/structure_export_formatter.h`, `.cpp` | XSF/CIF/MOL text 생성 |
| Service ports | `src/file/application/structure_import_service.h`, `structure_export_service.h`, `file_dialog.h` | 후속 분리를 위한 application port |
| FileLoader facade | `src/file/infrastructure/file_loader_runtime_adapter.h`, `.cpp` | embind 호환 public API, parser thread/apply callback, rollback state |
| Legacy adapter | `src/file/infrastructure/legacy_file_loader_adapter.*`, `legacy_file_action_handlers.*` | FileActions와 FileLoader 연결 |
| Host import bridge | `src/file/infrastructure/host_import_bridge.h`, `.cpp` | browser file picker, MemFS 적재, embind callback |
| Host export bridge | `src/file/infrastructure/host_export_bridge.h`, `.cpp` | VSCode postMessage, browser download, integrate API POST |
| Export scene gateway | `src/file/infrastructure/legacy_structure_export_scene_gateway.*` | AtomsSceneRuntime/atom state를 export snapshot으로 변환 |
| File UI dialogs | `src/ui/file/structure_import_dialogs.*`, `export_warning_dialog.*` | import/replace/error/export warning modal rendering |

### 13.3 FileActions와 Handler 설치

`FileActions`는 File menu에서 호출하는 작은 facade다. 실제 작업은 `FileActionHandlers`로 주입된다.

```text
App startup
  -> file::application::InstallDefaultFileActionHandlers()
  -> file::infrastructure::InstallLegacyFileActionHandlers()
  -> FileActions::Configure(handlers)
```

App menu callback은 다음 entry를 호출한다.

| Menu 동작 | FileActions |
| --- | --- |
| Open Structure File | `OpenStructureFile()` |
| Export XSF | `ExportXsf()` |
| Export CIF | `ExportCif()` |
| Export MOL | `ExportMol()` |
| Integrate XSF | `IntegrateXsf()` |
| dialog rendering | `RenderFileDialogs()` |

현재 default handler는 `FileLoader::Instance()`에 연결된다. 따라서 App/menu는 legacy singleton을 모르지만, runtime 구현은 compatibility facade를 통해 유지된다.

### 13.4 Import Domain과 Coordinator

Import domain의 핵심 값은 다음과 같다.

| 타입 | 의미 |
| --- | --- |
| `ImportRequest` | MemFS root 기준 file name |
| `ImportError` | import failure popup과 cleanup에 전달할 title/message/file path |
| `StructureFileKind` | `XsfGrid`, `Chgcar`, `Xsf`, `Poscar`, `Cif`, `Mol`, `Fdf`, `Unknown` |

`StructureImportCoordinator`는 import 요청 흐름을 결정한다.

```text
FileActions::OpenStructureFile()
  -> FileLoader::RequestOpenStructureImport()
  -> StructureImportCoordinator::RequestOpenStructureImport()
  -> scene이 비어 있으면 OpenStructureFileBrowser()
  -> scene이 있으면 replace confirm popup
```

MemFS에 파일이 올라온 뒤에는 다음 흐름을 따른다.

```text
host import bridge
  -> VtkModule.handleStructureFile(file.name)
  -> FileLoader::HandleStructureFile()
  -> StructureImportCoordinator::HandleStructureFile()
  -> 필요 시 deferred file + replace popup
  -> processStructureFileInBackground()
  -> StructureImportCoordinator::RouteStructureFile()
  -> parser별 process...InBackground()
  -> main runtime thread Apply...ParseResult()
```

replace import인 경우 `beginReplaceTransaction()`으로 rollback snapshot을 잡고, 성공 시 확정, 실패 시 이전 scene 상태로 되돌리는 흐름을 유지한다.

### 13.5 Format Registry

`DetectStructureFileKind()`는 파일 내용과 파일명 관례를 함께 사용한다. 중요한 판별 순서는 다음과 같다.

1. `DATAGRID_3D` content marker가 있으면 `XsfGrid`
2. 확장자 기반: `.xsf`, `.cif`, `.mol`, `.fdf`
3. 내용 기반: CHGCAR, XSF structure, FDF
4. 파일명/내용 기반: POSCAR/CONTCAR
5. 나머지는 `Unknown`

`DATAGRID_3D`는 `.xsf` 확장자보다 먼저 판정해야 한다. 이 순서가 바뀌면 XSF grid 파일이 일반 XSF structure parser로 들어갈 수 있다.

CHGCAR/POSCAR/CONTCAR는 확장자가 없거나 파일명 관례로 구분되는 경우가 많다. 그래서 structure import file picker는 accept filter를 비워 두는 전략을 사용한다.

### 13.6 FileLoader Compatibility Facade

`FileLoader`는 아직 File 기능의 큰 transitional singleton이다. 그러나 책임 일부는 분리되었다.

| 분리된 책임 | 현재 위치 |
| --- | --- |
| menu facade | `FileActions` |
| import 결정 흐름 | `StructureImportCoordinator` |
| format 판별 | `FileFormatRegistry` |
| export 대상 선택/formatting | `StructureExportCoordinator`, `StructureExportFormatter` |
| host file picker/download | `host_import_bridge`, `host_export_bridge` |
| popup rendering | `ui/file` dialog renderer |

`FileLoader`에 남아 있는 주요 책임은 다음과 같다.

- embind public API 이름 유지
- 일반 mesh loading과 streaming chunk handle 관리
- parser background thread slot 관리
- main runtime thread apply callback ownership
- replace import rollback snapshot과 transaction state
- XSF grid atoms/cell confirm payload 보관
- progress popup과 cleanup 흐름 연결

따라서 FileLoader를 수정할 때는 단일 C++ class만 보는 것이 아니라 JS/WASM embind 이름, App progress popup, parser thread, main runtime apply callback, rollback state를 함께 확인해야 한다.

### 13.7 Host Import Bridge

`host_import_bridge.cpp`는 browser/Emscripten file picker와 MemFS 적재를 담당한다.

대표 host 계약은 다음과 같다.

| Bridge | JS/WASM 계약 |
| --- | --- |
| structure import | `VtkModule.FS.createDataFile('/', file.name, ...)` 후 `VtkModule.handleStructureFile(file.name)` |
| mesh import | `.vtk/.vtu/.unv`를 MemFS에 올린 뒤 `loadArrayBuffer()` 또는 `processFileInBackground()` |
| streaming mesh | File System Access API stream chunk를 `_malloc` buffer와 `writeChunk()`로 전달 |
| XSF grid | `handleXSFGridFile(file.name)` |
| CHGCAR | `loadChgcarFile(file.name)` |

선택 파일명은 MemFS root 기준 이름으로 C++에 전달된다. 같은 이름의 stale data를 피하기 위해 structure import는 기존 MemFS file이 있으면 unlink 후 새 data file을 만든다.

### 13.8 Export Coordinator와 Formatter

Export domain은 `StructureExportFormat::{Xsf, Cif, Mol}`과 `ExportRequest`를 사용한다.

Export 실행 흐름은 다음과 같다.

```text
FileActions::ExportXsf/Cif/Mol()
  -> FileLoader::ExportStructure()
  -> StructureExportCoordinator::ExportStructure()
  -> LegacyStructureExportSceneGateway::ResolveSingleStructure()
  -> LegacyStructureExportSceneGateway::CollectExportData()
  -> BuildXsfContent() / BuildCifContent() / BuildMolContent()
  -> DownloadTextFileToHost()
```

`LegacyStructureExportSceneGateway`는 현재 `AtomsSceneRuntime`의 current structure id와 loaded file name을 사용하고, `atoms::domain::createdAtoms`에서 ORIGINAL atom만 모아 export snapshot을 만든다. 단일 structure 조건을 만족하지 않거나 atom snapshot을 만들 수 없으면 warning popup을 띄운다.

Formatter 책임은 다음과 같다.

| Formatter | 출력 |
| --- | --- |
| `BuildXsfContent()` | `CRYSTAL`, `PRIMVEC`, `PRIMCOORD` |
| `BuildCifContent()` | minimal P1 CIF, fractional 좌표 변환 |
| `BuildMolContent()` | bond 정보 없는 MDL MOL V2000 |

CIF formatter는 cell matrix에서 길이/각도를 계산하고 Cartesian 좌표를 fractional 좌표로 변환한다. 따라서 cell matrix가 없거나 identity fallback인 경우 결과 의미를 확인해야 한다.

### 13.9 Integrate XSF와 Host Export Bridge

Integrate는 export와 같은 scene snapshot/XSF formatter를 사용하지만 download 대신 Next.js API bridge로 보낸다.

```text
FileActions::IntegrateXsf()
  -> FileLoader::IntegrateXSF()
  -> StructureExportCoordinator::IntegrateXsf()
  -> BuildXsfContent()
  -> PostXsfToIntegrateApi()
  -> fetch("/api/integrate-xsf")
```

`host_export_bridge.cpp`의 download 경로는 VSCode WebView 환경이면 `window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })`를 먼저 시도하고, 실패하거나 일반 browser이면 Blob download fallback을 실행한다.

주의할 점은 integrate header 계약이다. C++ host bridge는 `X-File-Name` header를 사용한다. Next.js route 쪽이 다른 표기(`X-Filename` 등)를 읽으면 filename 전달이 누락될 수 있다. 본문 text는 전송되더라도 filename propagation은 별도로 확인해야 한다.

### 13.10 File UI Dialogs

File 관련 popup rendering은 `src/ui/file`로 분리되어 있다.

| Dialog renderer | 역할 |
| --- | --- |
| `RenderStructureImportDialogs()` | scene replace confirm, import failure, XSF grid atoms/cell replace, XSF cell warning |
| `RenderExportWarningDialog()` | export/integrate 단일 structure 조건 warning |

`FileLoader::RenderXsfGridImportPopups()`는 legacy state reference와 callbacks를 만들어 `ui::file::RenderStructureImportDialogs()`에 넘긴다. `FileLoader::RenderExportWarningPopup()`도 warning state를 UI renderer에 넘긴다.

App frame에서는 `FileActions::RenderFileDialogs()`가 호출되고, default handler가 import/export warning popup들을 rendering한다.

### 13.11 오류 처리와 주의점

- embind public API 이름을 바꾸면 `bind_function.cpp`, `host_import_bridge.cpp`, React/TypeScript `VtkModule` 타입을 함께 맞춰야 한다.
- structure import picker는 확장자 없는 CHGCAR/POSCAR를 위해 accept filter를 비워 둔다.
- `DATAGRID_3D` 판별은 `.xsf` 확장자 판별보다 먼저 수행되어야 한다.
- parser thread에서 scene을 직접 변경하지 않고 main runtime thread apply callback으로 돌아와야 한다.
- replace import transaction 실패 시 rollback snapshot을 복원해야 한다.
- MemFS 임시 파일 cleanup은 성공/실패/취소 경로 모두에서 확인해야 한다.
- export는 현재 단일 structure 조건을 요구한다.
- export snapshot은 ORIGINAL atom만 모으므로 surrounding/boundary atom export 요구가 생기면 정책을 명확히 정해야 한다.
- VSCode export postMessage payload와 browser Blob fallback을 모두 확인해야 한다.
- integrate route header 표기와 Next.js API route의 읽기 header가 일치하는지 확인해야 한다.

### 13.12 변경 시 체크리스트

- 새 structure format을 추가하면 `StructureFileKind`, `DetectStructureFileKind()`, `RouteStructureFile()`, parser thread, apply callback, error cleanup을 모두 추가했는가.
- 새 export format을 추가하면 `StructureExportFormat`, menu action, formatter, extension, host download 경로를 함께 수정했는가.
- FileActions handler 설치가 App startup에서 한 번 실행되는가.
- MemFS file name과 absolute path(`/fileName`) 사용을 혼동하지 않았는가.
- parser 실패 시 progress popup이 닫히고 temporary file이 삭제되는가.
- replace import 중 실패하면 이전 mesh/structure/charge density 상태가 복원되는가.
- Next.js, VSCode WebView, 일반 browser 환경에서 import/export 동작이 각각 확인되었는가.
- direct JS/TypeScript 호출이 필요하면 embind export 여부와 타입 선언이 맞는가.

### 13.13 요약

File 모듈은 리팩터링 후 가장 많은 compatibility 책임을 남긴 영역이다. `FileActions`, import/export coordinator, format registry, formatter, host bridge, UI dialog renderer가 분리되었지만, `FileLoader`는 embind API, parser thread, main-thread apply callback, replace rollback transaction을 보존하는 중심 facade로 남아 있다.

새 파일 형식이나 export 경로를 추가할 때는 C++ application code만 수정해서 끝나지 않는다. MemFS 계약, embind 이름, TypeScript 호출, Host bridge, progress popup, cleanup, rollback까지 하나의 실행 경로로 검증해야 한다.

## 14. Data 및 Charge Density 기능 모듈 분석

### 14.1 장의 목적

Data 및 Charge Density 기능 모듈은 charge density grid, advanced surface/volume grid, 2D slice viewer, magnetization arrow 표시를 담당한다. 리팩터링 후 상위 UI는 `AtomsSceneRuntime`이나 `ChargeDensityWindow` concrete API를 직접 호출하지 않고 `DataActions` facade를 통해 Data feature에 진입한다.

이 장에서는 다음 흐름을 기준으로 Data 코드를 설명한다.

- Data menu, Model Tree, Viewer toolbar에서 Data action으로 들어가는 경로
- simple isosurface, advanced surface/volume, plane, magnetization arrow workflow 구분
- `ChargeDensityWindow`가 보관하는 UI/cache/renderer 상태
- `ChargeDensityRenderer`, `MagnetizationArrowRenderer`, PNG export bridge의 infrastructure 책임
- BZ mode, Model Tree, Mesh grid visibility와 만나는 지점

### 14.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Data action facade | `src/data/application/data_actions.h`, `.cpp` | menu, toolbar, Model Tree가 호출하는 Data entry |
| Application services | `charge_density_service.*`, `slice_view_service.*`, `magnetization_arrow_service.*` | workflow별 gateway 위임 service |
| Window controller | `src/data/application/data_window_controller.h`, `.cpp` | Data viewer window rendering entry |
| Charge density boundary | `src/data/application/charge_density_window_controller.h` | renderer session, grid data, PNG export, scene 조회 boundary |
| Gateway port | `src/data/application/data_atoms_gateway.h` | Data가 legacy atoms/grid scene에 요구하는 작업 interface |
| Gateway factory | `src/data/application/data_gateway_factory.h`, `src/data/infrastructure/data_gateway_factory.cpp` | default Data gateway 제공 |
| Gateway 구현 | `src/data/infrastructure/atoms_scene_data_gateway.*` | `AtomsSceneRuntime`, `ChargeDensityWindow`에 연결하는 adapter |
| Domain DTO | `src/data/domain/*.h` | grid, visibility, display setting, menu request DTO |
| Charge renderer | `src/data/infrastructure/charge_density_renderer.*` | grid를 isosurface/slice VTK actor로 변환 |
| Arrow renderer | `src/data/infrastructure/magnetization_arrow_renderer.*` | magnetization vector sample을 VTK arrow actor로 변환 |
| PNG bridge | `src/data/infrastructure/slice_png_export_bridge.*` | slice image 다운로드 host bridge |
| Data UI | `src/ui/data/charge_density_window.*`, `charge_density_toolbar_panel.*`, `data_menu_mapper.*` | Charge Density/Slice/Arrow UI와 toolbar panel |

### 14.3 Domain DTO와 Menu Request

Data domain은 UI와 application 경계가 공유하는 작은 값 객체를 제공한다.

| 타입 | 의미 |
| --- | --- |
| `DataMenuRequest` | `Isosurface`, `Surface`, `Volumetric`, `Plane`, `MagnetizationArrow` workflow 요청 |
| `GridDataEntry` | CHGCAR/XSF grid 원본 데이터, shape, origin, vectors, coordinate convention, values |
| `GridVisibilityEntry` | grid 이름과 표시 여부 |
| `AdvancedGridVisibility` | Mesh 기반 surface/volume grid visibility |
| `SimpleChargeDensityToolbarState` | viewer toolbar simple isosurface control 상태 |
| `SliceDisplaySettings` | slice plane, Miller index, display range |
| `VolumeDisplaySettings` | mesh volume window/level 동기화 값 |
| `MagnetizationArrowEntry` | atom별 magnetization arrow 표시 항목 |
| `MagnetizationArrowElementGroupEntry` | element별 arrow tree group |

`GridCoordinateConvention`은 parser 쪽 convention을 domain boundary로 복제한 값이다. 변환은 infrastructure 경계에서 수행해야 하며, UI나 application service가 parser enum에 직접 의존하지 않도록 유지한다.

### 14.4 DataActions 흐름

`DataActions::OpenDataMenu()`는 menu request에 따라 window flag와 focus target을 설정하고, `ChargeDensityService::RequestMenu()`를 통해 legacy Data section request를 보낸다.

```text
MainMenuBar Data item
  -> App callback
  -> DataActions::OpenDataMenu()
  -> WindowState.modelTree = true
  -> request별 Data window flag 설정
  -> FocusTarget 설정
  -> ChargeDensityService::RequestMenu()
  -> DataAtomsGateway::RequestDataMenu()
  -> AtomsSceneRuntime::RequestDataMenu()
```

request별 window/focus 연결은 다음과 같다.

| Request | 열리는 window | FocusTarget |
| --- | --- | --- |
| `Isosurface` | `chargeDensityViewer` | `ChargeDensityViewer` |
| `Surface` | `chargeDensityViewer` | `ChargeDensityViewer` |
| `Volumetric` | `chargeDensityViewer` | `ChargeDensityViewer` |
| `Plane` | `sliceViewer` | `SliceViewer` |
| `MagnetizationArrow` | `magnetizationArrowViewer` | `MagnetizationArrowViewer` |

Model Tree에서도 Data action을 사용한다. 구조별 grid 표시, simple/slice grid visibility, advanced surface/volume mesh visibility, magnetization arrow tree visibility는 모두 `DataActions`를 통해 처리된다.

### 14.5 Application Service와 Gateway

Data application service는 대부분 gateway 호출을 얇게 감싼다.

| Service | 담당 |
| --- | --- |
| `ChargeDensityService` | menu request, structure context, simple/advanced grid, simple toolbar animation |
| `SliceViewService` | slice grid 목록, visibility, slice 활성화 |
| `MagnetizationArrowService` | arrow data 존재 여부, group/entry visibility, element group 조회 |
| `DataWindowController` | Charge Density/Slice/Arrow window rendering 위임 |

`DataAtomsGateway`는 Data feature가 legacy scene과 UI host에 요구하는 기능을 모두 선언한다. 구현인 `AtomsSceneDataGateway`는 다음을 담당한다.

- `DataMenuRequest`를 `AtomsSceneRuntime::DataMenuRequest`로 변환
- `AtomsSceneRuntime`의 Data window render wrapper 호출
- current structure와 charge density structure context 동기화
- `ChargeDensityWindow` pointer를 통해 simple/slice grid와 arrow 상태 조회/변경
- advanced grid visibility를 atoms runtime/mesh grid 상태로 전달
- simple toolbar animation 상태 조회/변경

이 gateway는 compatibility layer다. Data application code는 runtime concrete API를 모르지만, gateway 구현은 여전히 `AtomsSceneRuntime`과 `ChargeDensityWindow`에 강하게 연결되어 있다.

### 14.6 ChargeDensityWindow와 UI 상태

`ui::data::ChargeDensityWindow`는 Data 기능 중 가장 많은 상태를 보유하는 UI/controller class다.

주요 상태는 다음과 같다.

| 상태 묶음 | 의미 |
| --- | --- |
| loaded data | 파일명, grid shape, min/max, grid data entries |
| histogram | value distribution cache, log scale, outlier warning |
| simple isosurface | iso value/color, positive/negative multi-isosurface |
| grid visibility | simple grid, slice grid, grid별 iso value/color |
| slice | plane, Miller h/k/l, position, display range, colormap curve |
| slice preview | CPU pixel buffer, OpenGL texture cache, popup/download cache |
| magnetization arrow | vector component grid cache, atom별 visibility, arrow scale/color, SAXIS |
| animation | simple level animation playing/duration/start level |

이 class는 UI만 그리는 얇은 view가 아니다. renderer session과 preview texture cache, grid visibility cache를 함께 조정한다. 따라서 변경 시 UI control, renderer state, preview/cache invalidation을 함께 확인해야 한다.

### 14.7 ChargeDensityWindowController와 Render Session

`ChargeDensityWindowController`는 `ChargeDensityWindow`가 사용하는 application-level boundary다.

대표 책임은 다음과 같다.

- `ChargeDensityRenderSession` 생성
- `MagnetizationArrowRenderSession` 생성
- CHGCAR/charge density file parse
- `GridDataEntry`를 renderer용 `ChargeDensityGridData`로 변환
- slice PNG 다운로드
- current structure/charge density structure id 조회/설정
- grid mesh 목록 수집과 visibility 변경
- magnetization arrow sampling 대상 atom source 수집

`ChargeDensityRenderSessionAdapter`는 `ChargeDensityRenderer`를 감싸고, `ChargeDensityWindow`가 VTK concrete type을 직접 다루지 않도록 한다. `MagnetizationArrowRenderSessionAdapter`도 같은 방식으로 arrow renderer를 감싼다.

### 14.8 ChargeDensityRenderer

`ChargeDensityRenderer`는 scalar grid를 VTK `vtkImageData`로 보관하고, isosurface와 slice actor를 생성한다.

주요 기능은 다음과 같다.

| 기능 | 메서드 계열 |
| --- | --- |
| data load | `loadFromFile()`, `loadFromParseResult()` |
| cleanup | `clear()` |
| single isosurface | `setIsosurfaceValue()`, `setIsosurfaceColor()`, `setIsosurfaceVisible()` |
| multi-isosurface | `addIsosurface()`, `setIsosurfaceColorForValue()`, `clearIsosurfaces()` |
| slice | `setSlicePlane()`, `setSlicePosition()`, `setSliceMillerIndices()`, `setSliceVisible()` |
| slice extraction | `getSliceValues()`, `captureRenderedSliceImage()` |
| color mapping | `setColorMap()`, `setValueRange()`, `setColorCurve()` |

이 renderer는 VTK actor lifecycle을 다루므로 `clear()`와 visibility update 경로가 중요하다. slice capture는 임시 visibility와 camera/render 상태를 건드릴 수 있어 복원 흐름을 확인해야 한다.

### 14.9 Slice Viewer와 PNG Export

Slice Viewer는 active grid 또는 여러 visible grid의 slice 값을 2D image로 표시한다. `ChargeDensityWindow`는 inline preview와 popup preview용 cache를 별도로 보유한다.

기본 흐름은 다음과 같다.

```text
Slice grid 선택
  -> DataActions::ActivateSliceGridFromTree()
  -> SliceViewService::ActivateSliceGridByName()
  -> ChargeDensityWindow::activateSliceGridByName()
  -> ChargeDensityRenderSession::setSlice...
  -> preview cache dirty
  -> CPU pixel buffer / OpenGL texture 갱신
```

PNG 다운로드는 `ChargeDensityWindowController::DownloadSlicePng()`를 거쳐 `slice_png_export_bridge`로 전달된다. WebAssembly host로 나가는 경로이므로 pixel buffer 크기, file name, RGBA ordering을 함께 확인해야 한다.

### 14.10 Magnetization Arrow

Magnetization arrow workflow는 `magnetization_x`, `magnetization_y`, `magnetization_z` grid component를 원자 위치에서 sampling하여 arrow sample을 만든다.

구성 흐름은 다음과 같다.

```text
grid data entries
  -> ChargeDensityWindow::rebuildMagnetizationArrowData()
  -> atom sources 수집
  -> vector field sampling
  -> MagnetizationArrowRenderSession::setSamples()
  -> MagnetizationArrowRenderer::rebuild()
  -> VTK arrow actor 생성/등록
```

`MagnetizationArrowRenderer`는 sample 계산을 하지 않고, 이미 계산된 vector sample을 shaft/head geometry로 렌더링한다. `setSamples()`와 scale setter는 내부 상태만 바꾸며, 실제 geometry 반영에는 `rebuild()`가 필요하다.

### 14.11 Viewer Toolbar와 Model Tree 연동

Viewer toolbar는 simple charge density control을 표시할 수 있을 때 `DataActions::ShouldShowSimpleToolbarControls()`를 확인하고 animation/update action을 호출한다.

Model Tree는 Data feature와 가장 많이 연결되는 UI다.

- 구조별 charge density 존재 여부 표시
- simple/slice grid entry tree 표시
- advanced surface/volume grid 표시
- magnetization arrow element/atom tree 표시
- 구조 숨김/표시 시 Data grid와 arrow visibility 동기화
- measurement 삭제와 Data grid 정리의 UI 순서 조정

따라서 Data visibility 정책을 바꾸면 Charge Density window뿐 아니라 Model Tree의 tree state와 context menu 동작도 함께 확인해야 한다.

### 14.12 오류 처리와 주의점

- `ChargeDensityWindow`는 UI, renderer, texture cache 상태를 함께 보유하므로 한쪽만 갱신하면 화면이 어긋난다.
- `GridCoordinateConvention` 변환을 잘못하면 grid 위치와 slice sampling이 틀어진다.
- simple isosurface visibility와 advanced surface/volume mesh visibility는 서로 다른 경로다.
- `ChargeDensityRenderer::setData()`처럼 header에 선언되어 있으나 구현 여부를 확인해야 하는 API가 있다.
- slice preview texture는 source/settings 변경 시 dirty 처리와 GL texture 해제가 필요하다.
- magnetization arrow scale/color 변경 후 renderer rebuild가 필요한지 확인해야 한다.
- BZ mode 진입 시 Data grid/volume이 suppression될 수 있으므로 visibility restore 경로를 유지해야 한다.
- structure id와 charge density structure id가 다르면 Model Tree 표시와 Data window context가 어긋난다.

### 14.13 변경 시 체크리스트

- 새 Data workflow를 추가하면 `DataMenuRequest`, menu mapper, `DataActions`, window state/focus, gateway 변환을 모두 수정했는가.
- 새 grid data source를 추가하면 coordinate convention, min/max, grid shape, structure id 연결을 확인했는가.
- renderer actor를 추가했다면 clear/remove 경로가 있는가.
- slice 관련 변경이면 preview cache, popup cache, PNG download 경로까지 확인했는가.
- magnetization arrow 변경이면 sample 계산, atom visibility, surrounding atom grouping, renderer rebuild를 함께 확인했는가.
- Model Tree grid/arrow visibility UI가 새 상태를 반영하는가.
- toolbar simple animation state가 data load/clear와 함께 초기화되는가.

### 14.14 요약

Data 모듈은 `DataActions`와 `DataAtomsGateway`를 통해 상위 UI와 legacy runtime 사이의 경계를 만든다. 그러나 `ChargeDensityWindow`는 아직 UI와 renderer/cache orchestration을 많이 보유하는 큰 compatibility component다.

Data 기능 변경의 핵심은 grid data, renderer actor, UI visibility, preview cache, structure context를 함께 일관되게 유지하는 것이다.

## 15. Measurement 기능 모듈 분석

### 15.1 장의 목적

Measurement 기능 모듈은 거리, 각도, 이면각, 기하 중심, 질량 중심 측정을 담당한다. 리팩터링 후 measurement mode/type/calculation/style은 domain으로 분리되었고, Viewer와 Model Tree는 `MeasurementActions` facade를 통해 measurement 기능에 접근한다.

이 장에서는 다음 흐름을 기준으로 Measurement 코드를 설명한다.

- menu에서 measurement mode를 선택하는 흐름
- viewer pick/drag 입력이 measurement service로 전달되는 흐름
- domain calculator가 계산하고 VTK overlay session이 actor lifecycle을 관리하는 구조
- Model Tree에서 measurement list, visibility, 삭제가 동작하는 방식

### 15.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Action facade | `src/measurement/application/measurement_actions.h`, `.cpp` | App, Viewer, Model Tree가 호출하는 entry |
| Service | `src/measurement/application/measurement_service.h`, `.cpp` | mode/list/picking 요청을 gateway로 위임 |
| Gateway port | `src/measurement/application/measurement_scene_gateway.h` | measurement가 scene owner에 요구하는 interface |
| Gateway 구현 | `src/measurement/infrastructure/atoms_scene_measurement_gateway.*` | `AtomsSceneRuntime`에 연결하는 adapter |
| Domain mode/type | `src/measurement/domain/measurement_mode.*`, `measurement_type.*` | mode 규칙, type label |
| Domain item/style | `measurement_item.h`, `measurement_style.h` | list item, style snapshot |
| Domain geometry | `measurement_geometry.h`, `measurement_calculator.*` | 순수 계산 결과와 계산 helper |
| Overlay session | `src/measurement/infrastructure/vtk_measurement_overlay_session.*` | id 기반 overlay actor lifecycle owner |
| Actor factory | `vtk_measurement_actor_factory.*` | measurement VTK actor 생성과 style 적용 |
| Overlay renderer | `vtk_measurement_overlay_renderer.*` | Viewer scene gateway에 actor 등록/삭제 |
| UI mapper/panel | `src/ui/measurement/measurement_menu_mapper.*`, `measurement_overlay_panel.*` | menu command 변환, overlay/style UI |

### 15.3 Measurement Domain

Measurement domain은 mode, type, list item, style, geometry, calculator로 나뉜다.

| Domain 요소 | 책임 |
| --- | --- |
| `MeasurementMode` | 현재 picking workflow 종류 |
| `MeasurementType` | 저장된 measurement item 종류 |
| `MeasurementListItem` | Model Tree/list에 전달할 measurement 요약 |
| `DistanceStyle`, `AngleStyle`, `DihedralStyle`, `CenterStyle` | VTK actor에 적용할 style snapshot |
| `AngleMeasurementGeometry`, `DihedralMeasurementGeometry` | actor 생성을 위한 계산 결과 |
| `MeasurementCalculator` | 거리, 각도, 이면각, 중심 계산과 표시 문자열 format |

mode helper는 중요한 workflow 규칙을 담는다.

| Helper | 의미 |
| --- | --- |
| `IsMeasurementModeActive()` | mode가 `None`이 아닌지 |
| `IsCenterMeasurementMode()` | geometric center 또는 center of mass인지 |
| `MeasurementTargetPickCount()` | distance 2, angle 3, dihedral 4, center 계열 0 |
| `IsMeasurementDragSelectionEnabled()` | center 계열 drag selection 허용 여부 |
| `MeasurementModeOverlayLabel()` | overlay title label |

### 15.4 MeasurementCalculator

`MeasurementCalculator`는 VTK actor 생성과 분리된 순수 계산 helper다.

주요 기능은 다음과 같다.

- 두 점 사이 distance 계산
- 세 점 angle geometry 계산
- 네 점 dihedral geometry 계산
- geometric center 계산
- mass weighted center 계산
- distance/angle/dihedral/center 표시 문자열 formatting

계산 함수는 invalid geometry를 `false`로 돌려준다. 예를 들어 angle에서 두 vector 길이가 0에 가깝거나, dihedral에서 plane normal이 만들 수 없는 경우 실패한다. UI나 runtime은 실패를 무시하지 말고 measurement 생성 자체를 중단하거나 사용자 흐름을 정리해야 한다.

### 15.5 Actions, Service, Gateway 흐름

menu에서 mode를 선택하는 흐름은 다음과 같다.

```text
MainMenuBar Measurement item
  -> ui::measurement::ToMeasurementMode()
  -> MeasurementActions::EnterMode()
  -> MeasurementService::EnterMode()
  -> MeasurementSceneGateway::EnterMode()
  -> AtomsSceneRuntime::EnterMeasurementMode()
```

viewer 입력은 `ViewerInputDispatcher`를 통해 들어온다.

```text
MouseInteractorStyle / VtkViewer picking
  -> ViewerInputDispatcher
  -> MeasurementActions::HandlePick()
  -> MeasurementService::HandlePick()
  -> AtomsSceneMeasurementGateway::HandlePick()
  -> AtomsSceneRuntime::HandleMeasurementClickByPicker()
```

empty click과 drag selection도 같은 gateway로 전달된다. drag selection은 `ScreenRect`에 renderer handle과 screen height를 포함하고, gateway 안에서 legacy renderer pointer로 복원된다.

### 15.6 AtomsSceneMeasurementGateway

`AtomsSceneMeasurementGateway`는 measurement application service와 legacy `AtomsSceneRuntime` 사이의 compatibility adapter다.

| Gateway 메서드 | Legacy 연결 |
| --- | --- |
| `GetMode()` | `AtomsSceneRuntime::GetMeasurementMode()` |
| `IsModeActive()` | `IsMeasurementModeActive()` |
| `IsDragSelectionEnabled()` | `IsMeasurementDragSelectionEnabled()` |
| `EnterMode()` | `EnterMeasurementMode()` |
| `HandlePick()` | `HandleMeasurementClickByPicker()` |
| `HandleEmptyClick()` | `HandleMeasurementEmptyClick()` |
| `HandleDragSelectionInScreenRect()` | `HandleDragSelectionInScreenRect()` |
| `RenderModeOverlay()` | `RenderMeasurementModeOverlay()` |
| list/visibility/delete | `Get/Set/RemoveMeasurement...()` |

opaque actor/renderer handle은 gateway 내부에서만 VTK pointer로 복원된다. application layer에서 VTK type을 직접 노출하지 않도록 이 경계를 유지해야 한다.

### 15.7 Overlay Session과 Actor Lifecycle

`VtkMeasurementOverlaySession`은 measurement overlay actor의 lifecycle을 id 기반으로 관리한다.

| Measurement | Session 메서드 | Actor 구성 |
| --- | --- | --- |
| Distance | `UpsertDistance()` | segmented line actor, 2D value text |
| Angle | `UpsertAngle()`, `RebuildAngleArcAndText()` | 두 line actor, arc actor, 2D text |
| Dihedral | `UpsertDihedral()` | 세 line actor, helper planes, helper arc, 2D text |
| Center | `UpsertCenter()` | center marker, coordinate text, selected atom markers |
| Pending pick | `SyncPickVisuals()` | pick shell actor, order text actor |

session은 `RemoveDistance()`, `RemoveAngle()`, `RemoveDihedral()`, `RemoveCenter()`를 제공해 actor를 scene에서 제거한다. measurement item을 삭제하거나 숨길 때 domain list만 바꾸고 overlay session을 갱신하지 않으면 화면에 stale actor가 남는다.

### 15.8 Overlay Renderer와 Actor Factory

`VtkMeasurementOverlayRenderer`는 viewer scene gateway에 actor를 등록/삭제하는 adapter다.

| 등록 함수 | Scene layer |
| --- | --- |
| `AddSceneActor()` | main 3D |
| `AddOverlayActor()` | `Overlay3D` |
| `AddScreenActor()` | 기본 `Main2D` 또는 `Overlay2D` |
| remove 계열 | 대응 actor 제거 |
| `RequestRender()` | viewer render 요청 |

`VtkMeasurementActorFactory`는 line, arc, helper plane, text, center marker, pick shell actor를 생성하고 style property를 적용한다. style 값은 domain snapshot을 받아 VTK property로 변환한다.

### 15.9 UI와 Model Tree 연동

Measurement menu label은 `MainMenuBar`에 있고, menu command는 `ui::measurement::ToMeasurementMode()`로 domain mode에 매핑된다.

mode overlay와 style control은 `MeasurementOverlayPanel`이 담당한다.

- 현재 mode label과 pick count 표시
- exit, clear, apply action callback
- distance/angle/dihedral/center style control
- angle style 변경 시 geometry rebuild 여부 반환

Model Tree는 structure별 measurement list를 `MeasurementActions::GetMeasurementsForStructure()`로 조회하고, visibility toggle과 삭제를 `SetMeasurementVisible()`, `RemoveMeasurement()`, `RemoveMeasurementsByStructure()`로 실행한다.

### 15.10 오류 처리와 주의점

- center 계열 mode는 fixed pick count가 아니라 selection/apply 흐름이므로 distance/angle/dihedral과 다르게 처리해야 한다.
- drag selection은 center 계열에서만 활성화된다.
- `PickingResult.actorHandle`과 `ScreenRect.rendererHandle`은 application 밖에서만 VTK pointer로 복원한다.
- measurement 계산 실패 시 overlay actor를 만들면 안 된다.
- style 변경은 actor property만 바꾸면 되는 경우와 geometry를 다시 만들어야 하는 경우가 있다.
- measurement 삭제 시 domain list와 overlay session actor를 모두 정리해야 한다.
- BZ mode 진입 시 measurement visibility가 suppression될 수 있으므로 restore 흐름을 유지해야 한다.
- 2D text actor는 camera/viewport 변화와 함께 위치 표시를 확인해야 한다.

### 15.11 변경 시 체크리스트

- 새 measurement type을 추가하면 `MeasurementMode`, `MeasurementType`, menu mapper, pick count, list item, calculator, overlay session을 모두 수정했는가.
- 계산이 VTK actor 생성과 분리되어 domain calculator에 들어갔는가.
- pick/drag 입력이 `ViewerInputDispatcher -> MeasurementActions` 흐름을 유지하는가.
- overlay actor 추가 시 remove/visibility/style 적용 경로가 있는가.
- Model Tree list와 overlay actor visibility가 같은 id 기준으로 동작하는가.
- style UI 변경이 필요한 actor rebuild를 트리거하는가.
- BZ/Data 등 cross-feature visibility suppression과 충돌하지 않는가.

### 15.12 요약

Measurement 모듈은 리팩터링 후 mode/type/calculation/style을 domain으로 분리하고, viewer input과 Model Tree는 `MeasurementActions` facade를 통해 legacy scene owner에 접근한다. VTK actor lifecycle은 `VtkMeasurementOverlaySession`이 담당한다.

변경 시 가장 중요한 기준은 measurement 상태 id, 계산 결과, overlay actor, Model Tree list가 같은 lifecycle로 움직이는지 확인하는 것이다.

## 16. Utilities 및 Brillouin Zone 기능 모듈 분석

### 16.1 장의 목적

Utilities 모듈은 현재 Brillouin Zone Plot workflow를 중심으로 구성된다. 리팩터링 후 App/Menu/BZ UI는 `AtomsSceneRuntime`의 legacy section이나 VTK renderer를 직접 호출하지 않고 `UtilitiesActions`, `BrillouinZoneService`, gateway, controller를 통해 BZ mode에 진입한다.

이 장에서는 다음 흐름을 기준으로 Utilities/BZ 코드를 설명한다.

- Utilities menu에서 BZ Plot window를 여는 흐름
- BZ mode 진입 시 Data/Measurement visibility suppression 순서
- real-space cell에서 reciprocal cell, BZ facet, special k-point path를 계산하는 구조
- VTK BZ actor session과 camera/crystal scene restore 흐름
- BZ UI option 변경과 special point table 표시

### 16.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Utilities action facade | `src/utilities/application/utilities_actions.h`, `.cpp` | menu/window/BZ mode entry |
| Window controller | `src/utilities/application/utilities_window_controller.*` | BZ Plot window rendering 위임 |
| Menu request | `src/utilities/application/utilities_menu_request.h` | Utilities menu request enum |
| BZ service | `src/utilities/application/brillouin_zone_service.*` | panel request, BZ enter/exit, special point table |
| BZ controller | `src/utilities/application/brillouin_zone_controller.*` | BZ scene mode orchestration |
| Gateway ports | `brillouin_zone_scene_gateway.h`, `brillouin_zone_visibility_gateway.h` | scene/window, Data/Measurement suppression port |
| Gateway factory | `utilities_gateway_factory.h`, `src/utilities/brillouin_zone/utilities_gateway_factory.cpp` | default gateway 제공 |
| Gateway 구현 | `src/utilities/brillouin_zone/atoms_scene_utilities_gateway.*` | `AtomsSceneRuntime`, `VtkViewer`, BZ session 연결 |
| BZ domain/calculator | `brillouin_zone_calculator.*`, `cell_info.h`, `options.h`, `mode_state.h`, `special_points.h` | BZ 계산, option, special point/path |
| VTK session | `src/utilities/brillouin_zone/vtk_brillouin_zone_plot_session.*` | BZ actor lifecycle owner |
| Utilities UI | `src/ui/utilities/bz_plot_ui.*`, `utilities_menu_mapper.*` | BZ Plot UI와 menu label |

### 16.3 UtilitiesActions 흐름

Utilities menu에서 BZ Plot을 여는 흐름은 다음과 같다.

```text
MainMenuBar Utilities > Brillouin Zone
  -> UtilitiesActions::OpenUtilitiesMenu()
  -> WindowState.brillouinZonePlot = true
  -> FocusTarget::BrillouinZonePlot request
  -> BrillouinZoneService::RequestPanel()
  -> BrillouinZoneSceneGateway::RequestBrillouinZoneSection()
  -> AtomsSceneRuntime::RequestBuilderSection(BrillouinZone)
```

Window rendering은 다음 흐름을 따른다.

```text
App::renderImGuiWindows()
  -> UtilitiesActions::RenderBrillouinZonePlotWindow()
  -> UtilitiesWindowController::RenderBrillouinZonePlot()
  -> BrillouinZoneSceneGateway::RenderBrillouinZonePlotWindow()
  -> AtomsSceneRuntime::RenderBrillouinZonePlotWindow()
  -> ui::utilities::BZPlotUI
```

### 16.4 BZ Mode 진입과 Visibility Suppression

BZ mode 진입은 `BrillouinZoneService::EnterMode()`가 조정한다. 여기서 중요한 것은 BZ actor 생성보다 먼저 Data/Measurement actor를 suppress한다는 점이다.

```text
BZPlotUI
  -> UtilitiesActions::EnterBrillouinZoneMode(options)
  -> BrillouinZoneService::EnterMode()
  -> target structure id 계산
  -> visible Data grid 여부 기록
  -> Measurement visibility suppress
  -> Data grid/volume suppress
  -> sceneGateway.EnterBrillouinZoneSceneMode()
  -> 실패 시 Data/Measurement restore
  -> 성공 후 필요 시 ResetViewAfterVisibleDataSuppression()
```

exit 흐름은 반대 순서다.

```text
UtilitiesActions::ExitBrillouinZoneMode()
  -> sceneGateway.ExitBrillouinZoneSceneMode()
  -> Data grid/volume restore
  -> Measurement visibility restore
```

이 순서는 Phase 9에서 보존한 cross-feature 계약이다. BZ 진입 실패 시에도 suppress 상태가 남지 않도록 같은 service 안에서 restore한다.

### 16.5 BrillouinZoneController

`BrillouinZoneController`는 BZ scene mode 진입/종료 orchestration을 담당한다. VTK concrete API를 직접 알지 않고 `BrillouinZoneRenderGateway` port를 통해 side effect를 수행한다.

진입 흐름은 다음과 같다.

```text
BrillouinZoneController::EnterSceneMode()
  -> GetCurrentCellInfo()
  -> BZCalculator::calculateBZVertices(reciprocalCell)
  -> camera state capture
  -> atom/bond groups hide
  -> unit cell visibility snapshot + hide
  -> path == All 이면 lattice type별 default path 선택
  -> CreateBrillouinZonePlot()
  -> FitViewToVisibleProps()
```

종료 흐름은 다음과 같다.

```text
ExitSceneMode()
  -> BZ plot hide/clear
  -> atom/bond groups restore
  -> unit cell visibility snapshot 기준 restore
  -> saved camera restore
  -> RequestRender()
```

unit cell은 사용자-visible domain state를 바꾸지 않고 renderer suppression만 적용한다. 종료 시점에는 진입 전 snapshot인 `m_wasCellVisible`을 기준으로 복원한다.

### 16.6 AtomsSceneUtilitiesGateway

`AtomsSceneUtilitiesGateway`는 세 가지 port를 동시에 구현한다.

| Port | 역할 |
| --- | --- |
| `BrillouinZoneSceneGateway` | window render, BZ mode enter/exit, special point table용 cell matrix |
| `BrillouinZoneVisibilityGateway` | Data grid/volume, Measurement visibility suppression/restore |
| `BrillouinZoneRenderGateway` | cell info, actor visibility, camera state, BZ plot actor 생성 |

이 adapter는 `AtomsSceneRuntime`, `VtkViewer`, `cell_manager`, `VtkBrillouinZonePlotSession`을 연결한다. application layer는 concrete runtime을 모르지만, 이 adapter는 compatibility 연결점이므로 변경 영향이 크다.

### 16.7 BZ Domain과 Special Points

BZ domain 쪽 주요 타입은 다음과 같다.

| 타입 | 의미 |
| --- | --- |
| `BrillouinZoneOptions` | path, npoints, vector/label 표시 option |
| `BrillouinZoneModeState` | UI가 표시하는 BZ/crystal mode 상태와 마지막 오류 |
| `BrillouinZoneCellInfo` | real-space cell과 reciprocal cell snapshot |
| `BZVerticesResult` | BZ facet 계산 결과 |
| `SpecialPointTable` | UI table에 표시할 lattice type과 special point 목록 |

`BZCalculator`는 3x3x3 reciprocal lattice point 집합을 만들고 중심점의 Voronoi cell을 계산해 1st Brillouin zone facet을 얻는다.

`SpecialPointsDatabase`는 lattice type별 special k-point와 기본 path를 제공한다. 지원 type은 `cubic`, `fcc`, `bcc`, `tetragonal`, `orthorhombic`, `hexagonal`이며, 지원되지 않는 경우 cubic으로 폴백한다.

`PathParser`는 `"GXMGRX,MR"` 같은 path 문자열을 branch별 label 배열로 파싱하고, `KpointsInterpolator`는 special point 사이의 k-point를 보간한다.

### 16.8 VtkBrillouinZonePlotSession

`VtkBrillouinZonePlotSession`은 BZ actor group의 lifecycle owner다.

`CreateComplete()`는 다음 actor들을 생성할 수 있다.

- BZ facet edge line actor
- reciprocal vector arrow actor
- reciprocal vector label actor
- band path polyline actor
- k-point sphere glyph actor
- special point label actor

생성된 3D actor와 2D label actor는 viewer scene gateway에 등록되고, session의 `m_actors`, `m_actors2D`에 보관된다. `Clear()`는 등록된 actor를 모두 scene에서 제거하고, `SetVisible()`은 보관 중인 actor visibility를 일괄 변경한다.

### 16.9 BZ Plot UI

`ui::utilities::BZPlotUI`는 다음 UI 상태를 보유한다.

| 상태 | 의미 |
| --- | --- |
| `m_pathInput` | band path 문자열. `All`이면 자동 default path |
| `m_npointsInput` | interpolation point 수. UI에서 10~500 범위 clamp |
| `m_showVectors` | reciprocal vector 표시 여부 |
| `m_showLabels` | special point label 표시 여부 |
| `m_state` | BZ mode 표시와 마지막 오류 메시지 |

UI는 계산이나 actor 생성을 직접 하지 않는다. toggle button이나 option 변경 시 `UtilitiesActions::EnterBrillouinZoneMode()` 또는 `ExitBrillouinZoneMode()`를 호출한다.

Special point table은 `UtilitiesActions::GetSpecialPointTable()`을 통해 현재 cell matrix 기준 table을 받아 표시한다.

### 16.10 오류 처리와 주의점

- BZ mode는 Data/Measurement visibility suppression과 연결되므로 진입 실패 시 restore가 반드시 필요하다.
- cell 정보가 없으면 BZ mode 진입은 실패해야 한다.
- reciprocal cell은 `2π * inv(cell).T` 기준이어야 한다.
- `path == All`은 lattice type별 default path로 변환된다.
- 지원되지 않는 lattice type은 cubic으로 폴백하므로 사용자 입력 cell과 path가 맞는지 확인해야 한다.
- path parser는 대문자로 시작하는 label을 기준으로 분리한다. 특수점 label 추가 시 parser 규칙을 확인한다.
- camera state는 BZ mode 진입 전 한 번 저장하고 exit에서 복원한다.
- BZ actor를 clear하지 않고 crystal mode로 돌아가면 hidden/stale actor가 남을 수 있다.
- unit cell visibility는 domain state가 아니라 renderer suppression snapshot 기준으로 복원한다.

### 16.11 변경 시 체크리스트

- 새 Utilities menu entry를 추가하면 `UtilitiesMenuRequest`, menu mapper, `UtilitiesActions`, window state/focus를 함께 수정했는가.
- BZ option을 추가하면 `BrillouinZoneOptions`, BZ UI, service/controller, VTK session 적용 경로를 모두 반영했는가.
- BZ 계산 변경 시 reciprocal cell scale과 coordinate convention을 확인했는가.
- special point/lattice type을 추가하면 database, default path, lattice detection, UI table을 함께 수정했는가.
- BZ mode enter 실패 경로에서 Data/Measurement restore가 되는가.
- exit 경로에서 actor clear, atom/bond visibility, unit cell visibility, camera restore, render request가 모두 실행되는가.
- BZ actor 생성 시 scene gateway add/remove 경로가 짝을 이루는가.

### 16.12 요약

Utilities/BZ 모듈은 `UtilitiesActions`와 `BrillouinZoneService`를 통해 App/UI에서 BZ mode로 진입하고, `BrillouinZoneController`가 scene mode 전환을 조정한다. BZ 계산은 domain/calculator에 있고, VTK actor lifecycle은 `VtkBrillouinZonePlotSession`이 소유한다.

BZ 기능의 핵심 위험은 계산 자체보다 mode 전환 side effect다. Data/Measurement suppression, atom/bond/unit cell visibility, camera state, BZ actor cleanup을 하나의 lifecycle로 관리해야 한다.

## 17. 공통 기반 코드 분석

### 17.1 장의 목적

`src/common`, `src/config`, `src/enum`, `src/macro`는 feature 모듈보다 낮은 위치에서 여러 모듈이 공유하는 얇은 계약을 제공한다. 리팩터링 후 이 영역의 핵심 기준은 "공유할 수밖에 없는 타입과 helper만 둔다"는 것이다.

공통 기반 코드는 다음 두 가지 성격으로 나뉜다.

- 여러 feature가 같은 의미로 해석해야 하는 value/action type
- 코드 전반에서 반복되는 string, colormap, log, pointer alias, singleton 선언 helper

이 장에서는 공통 기반 코드가 어떤 경계 역할을 하며, 새 기능을 추가할 때 이 영역을 어떻게 다뤄야 하는지 설명한다.

### 17.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Atom scene action facade | `src/common/atom_scene_actions.h` | UI/App에서 atoms runtime 기능을 호출하는 공통 action 계약 |
| Model tree action facade | `src/common/model_tree_structure_actions.h` | Model Tree가 structure/atom/bond 상태를 조회, 변경하는 action 계약 |
| Viewer 입력 DTO | `src/common/picking_result.h`, `screen_rect.h` | picking, drag selection 결과를 feature application layer에 전달하는 value type |
| 문자열 helper | `src/common/string_utils.*` | trim, case 변환, split, number 검사 |
| Color map helper | `src/common/colormap.*` | mesh/data volume color preset과 VTK lookup/transfer function 적용 |
| Log config | `src/config/log_config.h` | spdlog compile-time active level 설정 |
| Enum 계약 | `src/enum/*.h` | legacy UI와 resource layer가 공유하는 enum |
| Pointer/singleton macro | `src/macro/ptr_macro.h`, `singleton_macro.h` | pointer alias, singleton boilerplate 선언 |

### 17.3 AtomSceneActions

`AtomSceneActions`는 `src/common`에 있지만 namespace는 `atoms::application`이다. 위치상 공통 header로 노출되어 App, menu, tree, window 쪽에서 쉽게 include할 수 있게 했고, 의미상으로는 atoms feature의 application facade다.

주요 책임은 다음과 같다.

| 책임 | 대표 API | 설명 |
| --- | --- | --- |
| runtime 준비 | `EnsureRuntimeInitialized()` | UI가 atoms runtime을 쓰기 전에 초기화 보장 |
| structure/node 정보 | node info get/set 계열 | UI tree 또는 panel이 선택 structure 정보를 갱신 |
| boundary atoms | boundary atoms get/set 계열 | boundary atom 표시 상태를 runtime에 위임 |
| unit cell 확인 | `HasUnitCell()` | UI action enable/disable 판단 |
| window layout 요청 | forced builder/editor/advanced window layout request | App window layout과 atoms section 요청 연결 |

이 facade는 ImGui, VTK, concrete runtime type을 public API로 노출하지 않는다. 호출자는 "원자 scene에 어떤 action을 요청한다"는 계약만 알고, 실제 상태 소유자는 `AtomsSceneRuntime`과 그 하위 domain/infrastructure다.

### 17.4 ModelTreeStructureActions

`ModelTreeStructureActions`는 Model Tree UI가 structure, atom, bond, label, unit cell 표시 상태를 다루기 위한 공통 facade다.

주요 value type은 다음과 같다.

| 타입 | 의미 |
| --- | --- |
| `ModelTreeAtomType` | original atom과 surrounding atom 구분 |
| `ModelTreeBondType` | original bond와 surrounding bond 구분 |
| `ModelTreeAtomInfo` | symbol, id, structure id, original atom id, atom type |
| `ModelTreeBondInfo` | 양 끝 atom index/id, bond id, structure id, group key, bond type |
| `StructureEntry` | tree root에 표시할 structure 요약 |

대표 action은 다음 범주로 묶인다.

- structure 목록 조회, 삭제, visibility 변경
- created/surrounding atom 목록 조회
- created/surrounding bond 목록 조회
- atom/bond visibility batch 변경
- atom/bond label visibility 변경
- unit cell 존재 여부와 visibility 변경

Model Tree는 여러 feature의 결과를 한 화면에 모아 보여주지만, 각 feature 내부 상태를 직접 만지면 결합도가 급격히 증가한다. 따라서 tree UI는 이 facade를 통해 id 기반 snapshot과 action만 주고받는다.

### 17.5 PickingResult와 ScreenRect

viewer input은 여러 feature가 공유한다. 단일 click picking은 measurement, atom selection, editor 기능으로 이어질 수 있고, drag selection은 measurement center selection과 atom selection에 쓰인다.

`PickingResult`는 다음 정보를 가진다.

| 필드 | 의미 |
| --- | --- |
| `hit` | actor hit 여부 |
| `actorHandle` | concrete actor를 가리키는 opaque handle |
| `worldPosition` | world 좌표 |
| `ctrlDown`, `shiftDown`, `superDown` | modifier key 상태 |

`ScreenRect`는 drag selection에 필요한 화면 좌표와 renderer handle, selection mode를 가진다.

중요한 규칙은 opaque handle을 application/domain layer에서 해석하지 않는 것이다. VTK pointer 복원은 viewer/measurement infrastructure adapter 내부에서만 수행한다. 이 규칙을 깨면 feature application layer가 VTK lifecycle에 묶인다.

### 17.6 StringUtils

`StringUtils`는 다음 helper를 제공한다.

| 함수 | 설명 |
| --- | --- |
| `TrimLeft()`, `TrimRight()`, `Trim()` | 공백 제거 |
| `ToLower()`, `ToUpper()` | ASCII/C locale 기반 대소문자 변환 |
| `Split()` | delimiter 기준 문자열 분리 |
| `IsNumber()` | 숫자 문자열 여부 검사 |

주의할 점은 이 helper가 Unicode 또는 locale-aware 처리를 목표로 하지 않는다는 것이다. chemical symbol, file keyword, parser token처럼 ASCII 중심 입력에 사용하는 것이 적절하다.

`Split()`은 빈 delimiter를 방어하는 고수준 parser가 아니다. 호출자는 delimiter를 명확히 지정해야 하며, 복잡한 파일 문법은 parser 내부의 stream/token 처리로 다루는 편이 안전하다.

### 17.7 ColorMap Helper

`common::ColorMapPreset`은 mesh volume rendering과 charge density rendering이 공유하는 color preset 계약이다.

| Preset | 용도 |
| --- | --- |
| `Grayscale` | 흑백 농도 표시 |
| `Rainbow` | 넓은 값 범위의 색상 구분 |
| `CoolToWarm` | 음/양 또는 낮음/높음 대비 |
| `Viridis` | 지각 균일성에 가까운 scientific palette |
| `Plasma` | 고대비 scientific palette |

주요 API는 다음과 같다.

| 함수 | 역할 |
| --- | --- |
| `ClampColorMapPresetIndex()` | UI/storage index를 안전 범위로 보정 |
| `ColorMapPresetFromIndex()`, `ColorMapPresetToIndex()` | enum과 UI index 변환 |
| `GetColorMapPresetLabel()`, `GetColorMapPresetLabels()` | combo label 제공 |
| `EvaluateColorMap()` | preset과 normalized value로 RGB 평가 |
| `ApplyColorMapToLookupTable()` | `vtkLookupTable`에 preset 적용 |
| `ApplyColorMapToTransferFunction()` | `vtkColorTransferFunction`에 preset 적용 |
| `SampleColorMap()` | preview/sample color 배열 생성 |

이 enum의 숫자 순서는 UI combo와 저장 상태가 공유할 수 있으므로 임의로 재배열하면 안 된다. 새 preset을 추가할 때는 `Count` 앞에 추가하고 label, switch, clamp, UI 표시를 함께 갱신해야 한다.

### 17.8 Log Config

`src/config/log_config.h`는 spdlog header include 이전에 `SPDLOG_ACTIVE_LEVEL`을 정의한다.

| 빌드 조건 | active level |
| --- | --- |
| `DEBUG_BUILD` | `SPDLOG_LEVEL_DEBUG` |
| 그 외 | `SPDLOG_LEVEL_INFO` |

즉 debug build에서는 debug log가 compile-time으로 살아 있고, release build에서는 debug/trace log가 제거된다. 새 로그를 추가할 때는 다음 기준을 따른다.

- 사용자 action, import/export 시작/종료, recoverable error는 `info` 또는 `warn`
- 개발자가 문제를 추적하기 위한 상세 상태는 `debug`
- 사용자에게 보여줄 오류 메시지는 popup/error result와 log가 같은 원인을 가리키도록 작성

### 17.9 Macro 사용 범위

`DECLARE_PTR(ClassName)`은 다음 alias를 만든다.

```cpp
using ClassNameUPtr = std::unique_ptr<ClassName>;
using ClassNamePtr = std::shared_ptr<ClassName>;
using ClassNameWPtr = std::weak_ptr<ClassName>;
```

`DECLARE_TEMPLATE_PTR(ClassName)`은 template class에 같은 pointer alias 패턴을 제공한다.

`DECLARE_SINGLETON(ClassName)`은 function-local static instance 기반 `Instance()`를 만들고 copy/move를 삭제한다.

이 macro들은 기존 코드 스타일을 보존하기 위한 boilerplate helper다. 새 코드에서는 다음 기준으로 사용한다.

- 이미 singleton으로 관리되는 legacy manager와 같은 형태를 확장할 때만 `DECLARE_SINGLETON`을 사용한다.
- application/domain service에는 가능하면 명시적 dependency 주입이나 factory를 우선한다.
- pointer alias는 header 가독성을 위해 사용할 수 있지만, 소유권 의미가 흐려지지 않게 `UPtr`, `Ptr`, `WPtr`를 구분한다.

### 17.10 Enum 계약

`src/enum` 아래 enum은 Phase 12 이후에도 일부 legacy UI/resource 계약을 보존한다. 대표적으로 app/menu/tree/toolbar/font icon/mesh group 계열 enum이 있다.

enum을 변경할 때 확인할 항목은 다음과 같다.

- UI combo index나 serialized setting으로 쓰이는지 확인한다.
- switch 문에 default fallback이 있는지 확인한다.
- label mapper, icon mapper, action mapper가 같은 순서를 기대하는지 확인한다.
- TypeScript 또는 embind public API와 연결된 값인지 확인한다.
- 기존 파일, layout preset, hidden state가 enum 숫자를 저장하는지 확인한다.

리팩터링 후 domain enum은 각 feature의 `domain` 폴더로 이동했지만, 전역 UI enum은 아직 compatibility 성격이 남아 있다. 새 feature enum은 가능한 feature-local domain/application에 두고, 정말 여러 모듈이 같은 의미로 공유할 때만 `src/enum`에 둔다.

### 17.11 변경 시 체크리스트

- 공통 header에 concrete feature runtime, ImGui, VTK type을 노출하지 않았는가.
- action facade는 UI convenience가 아니라 application contract만 담고 있는가.
- opaque handle은 infrastructure adapter 밖에서 해석하지 않는가.
- `ColorMapPreset` 같은 enum의 숫자 순서를 바꾸지 않았는가.
- string helper를 복잡한 parser 대용으로 남용하지 않았는가.
- log level이 release build에서 필요한 정보까지 제거하지 않는가.
- singleton macro를 새 service의 기본 선택지로 쓰고 있지 않은가.

### 17.12 요약

공통 기반 코드는 feature 간 공유 계약을 담는 얇은 층이다. `AtomSceneActions`, `ModelTreeStructureActions`, `PickingResult`, `ScreenRect`, `ColorMapPreset`처럼 여러 feature가 같은 의미로 해석해야 하는 타입은 이곳에 둘 수 있다.

반대로 특정 feature의 정책, 계산, 상태 소유권은 공통층으로 올리면 안 된다. 공통층은 의존성 확산을 줄이기 위한 장소이지, feature 책임을 모으는 장소가 아니다.

## 18. 공통 UI 자원과 위젯 분석

### 18.1 장의 목적

공통 UI 자원은 feature UI가 동일한 font, icon, texture, metric, dialog 계약을 사용하도록 하는 기반이다. Phase 12 이후 UI는 feature별 폴더로 나뉘었지만, ImGui context, font atlas, OpenGL texture, popup modal 같은 자원은 여전히 공통 lifecycle 위에서 움직인다.

이 장에서는 `src/ui/fonts`, `src/ui/icons`, `src/ui/widgets`, `src/ui/dialogs`의 책임과 변경 시 주의점을 정리한다.

### 18.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Font manager | `src/ui/fonts/font_manager.*` | ImGui font atlas와 icon font merge 관리 |
| Icon headers | `src/ui/icons/*.h` | FontAwesome 등 icon glyph 상수 |
| Custom widget | `src/ui/widgets/custom_ui.*` | 공통 ImGui button helper |
| Image resource | `src/ui/widgets/image.*` | stb_image 기반 CPU-side image buffer 소유 |
| Texture resource | `src/ui/widgets/texture.*` | OpenGL/WebGL texture object RAII wrapper |
| UI metric facade | `src/ui/widgets/ui_metrics.*` | App sizing helper를 feature UI에 얇게 노출 |
| Color utility | `src/ui/widgets/ui_color_utils.h` | domain color와 ImGui color 변환, 대비 text color |
| About dialog | `src/ui/dialogs/about_dialog.*` | About modal renderer |
| Progress popup | `src/ui/dialogs/progress_popup.*` | loading progress modal state와 renderer |

### 18.3 FontManager

`FontManager`는 singleton으로 동작하며, ImGui font atlas에 text font와 icon font를 등록한다. 현재 runtime 기본 경로는 Noto Sans KR 계열 text font와 FontAwesome6 Solid icon font를 함께 쓰는 흐름이다.

주요 역할은 다음과 같다.

| 역할 | 설명 |
| --- | --- |
| text font 등록 | 한글 UI text를 포함한 기본 font 로딩 |
| icon font merge | icon glyph range를 기본 font atlas에 merge |
| active icon font 선택 | `SetFontIcon()`, `SetDefaultFontIcon()`로 icon family 선택 |
| debug preview | `SHOW_FONT_ICONS` 조건에서 icon preview rendering |

주의할 점은 `ImFont*` 소유권이 `FontManager`가 아니라 ImGui font atlas에 있다는 것이다. `FontManager`는 pointer를 보관하고 선택하지만 font memory/lifecycle의 최종 소유자는 ImGui context다.

새 icon font를 활성화하려면 다음 파일과 계약을 함께 맞춰야 한다.

- icon header 추가 또는 glyph constant 확인
- `FontIcon` enum 갱신
- font loader 함수 추가
- `SetFontIcon()` switch 갱신
- debug preview와 toolbar/menu icon 사용처 확인

### 18.4 Icon Header

`src/ui/icons` 아래 header는 대부분 generated 또는 vendored glyph constant 모음이다. 이 파일들은 business logic이 아니며, UI control에서 label 앞에 붙일 icon glyph를 제공한다.

사용 시 기준은 다음과 같다.

- 버튼 의미가 명확한 경우 text보다 icon 또는 icon+tooltip을 우선한다.
- icon constant는 font atlas에 실제 glyph가 merge되어 있을 때만 정상 표시된다.
- 다른 icon family constant를 쓰려면 `FontManager`가 해당 family를 로드하는지 확인한다.
- glyph header 자체를 수정하기보다 upstream/generated source를 교체하는 방식이 안전하다.

### 18.5 CustomUI와 Metric Facade

`CustomUI::IconButton()`은 transparent background와 0 padding을 적용한 ImGui button helper다.

```text
IconButton()
  -> ImGui::PushID(btnId)
  -> PushStyleVar(FramePadding = 0)
  -> PushStyleColor(Button = transparent)
  -> ImGui::Button(label, btnSize)
  -> PopStyleColor/PopStyleVar/PopID
```

이 helper는 간단하지만 Push/Pop 균형이 중요하다. 새 helper를 만들 때도 예외적 return path에서 style stack이 어긋나지 않게 해야 한다.

`ui::common::UiMetrics`는 기존 `App::DevicePixelRatio()`, `App::UiScale()`, `App::TextBaseWidth()`를 feature UI가 직접 호출하지 않도록 만든 얇은 facade다. 크기 계산 책임을 완전히 독립시킨 것은 아니지만, feature UI가 App singleton에 직접 결합되는 지점을 줄이는 역할을 한다.

### 18.6 UI Color Utility

`ui::widgets::ui_color_utils.h`는 domain color와 ImGui color 사이의 작은 변환을 제공한다.

| 함수 | 역할 |
| --- | --- |
| `Clamp01()` | 0~1 범위 clamp |
| `ToImVec4()` | `atoms::domain::Color4f`를 `ImVec4`로 변환 |
| `GetContrastTextColor()` | background luminance 기준 black/white text color 선택 |

이 helper는 UI 표시 편의를 위한 것이다. color palette 정책, scientific colormap 계산, VTK transfer function 생성은 `common::colormap` 또는 각 feature rendering layer에서 담당한다.

### 18.7 Image와 Texture

`Image`와 `Texture`는 toolbar icon 등 image asset 표시를 위한 2단계 resource wrapper다.

```text
Image::New(filePath)
  -> stb_image로 pixel buffer load
  -> width/height/channel 보관

Texture::New(image)
  -> 현재 OpenGL/WebGL context에 GL texture 생성
  -> Image pixel buffer upload
  -> ImGui::ImageButton 등에서 texture id 사용
```

`Image`는 CPU-side buffer만 소유하고, destructor에서 `stbi_image_free()`로 해제한다. `Texture`는 GL texture id와 size/format을 소유하고, destructor에서 texture resource를 삭제한다.

주의할 점은 다음과 같다.

- `Image::New()`는 실패 시 `nullptr`를 반환하므로 `Texture::New()` 호출 전에 확인한다.
- `Texture::New()`는 유효한 OpenGL/WebGL context가 있는 thread에서 호출해야 한다.
- texture destructor가 GL context 파괴 이후 호출되지 않도록 수명 순서를 확인한다.
- WASM에서는 file path가 virtual filesystem 기준일 수 있다.

### 18.8 AboutDialog와 ProgressPopup

`AboutDialog`는 About Crystal Viewer modal rendering만 담당한다. 표시 여부 flag는 호출자가 소유하고, dialog는 close action이 발생하면 flag를 false로 갱신한다.

`ProgressPopup`은 loading progress modal state와 renderer를 분리한다.

| 타입/API | 역할 |
| --- | --- |
| `ProgressPopupState` | `show`, `progress`, `title`, `text` 보관 |
| `ProgressPopup::Render()` | modal popup과 progress bar 렌더링 |
| `ResetForShow()` | 표시 전 progress 초기화 |
| `ResetForHide()` | 숨김 시 title/text 기본값 복원 |

Progress popup은 파일 import처럼 오래 걸리는 작업에서 사용된다. 실제 작업 수행, viewer pause, thread callback, error handling은 App/FileLoader 쪽 책임이고, dialog는 표시만 담당한다.

### 18.9 공통 UI 변경 원칙

공통 UI code를 바꿀 때는 다음 기준을 지킨다.

- feature-specific layout 정책을 `src/ui/widgets`로 올리지 않는다.
- ImGui style stack, id stack, font stack은 helper 내부에서 반드시 균형을 맞춘다.
- DPI와 UI scale은 `UiMetrics` 또는 기존 App metric 계약과 맞춘다.
- font/icon 변경은 font atlas lifecycle과 glyph range를 함께 확인한다.
- texture resource는 GL context lifecycle과 같은 thread 조건을 확인한다.
- modal popup은 상태 소유자와 renderer를 분리한다.

### 18.10 변경 시 체크리스트

- 새 icon을 추가할 때 font glyph가 실제로 로드되는가.
- `FontIcon` enum, loader, switch, preview, 사용처가 함께 수정되었는가.
- 공통 widget helper가 특정 feature의 상태나 service를 직접 참조하지 않는가.
- `Image::New()` 실패 처리가 있는가.
- texture 생성/삭제 시점이 GL context lifecycle 안에 있는가.
- progress popup 표시 상태와 작업 thread state가 경쟁하지 않는가.
- About/progress dialog가 App window state와 focus 흐름을 깨지 않는가.

### 18.11 요약

공통 UI 자원은 feature UI의 시각적 일관성과 resource lifecycle을 보존하는 층이다. `FontManager`, icon headers, `Image`, `Texture`, `UiMetrics`, dialog renderer는 모두 재사용 기반이지만 business rule을 가져서는 안 된다.

새 UI를 만들 때는 feature-specific 상태와 action은 각 feature UI/application에 두고, 공통층에는 font, icon, texture, metric, modal renderer처럼 반복되는 기술 기반만 남기는 것이 좋다.

## 19. Parser와 파일 형식 처리 분석

### 19.1 장의 목적

Parser 계층은 외부 파일 문법을 내부 application/domain이 소비할 수 있는 구조로 정규화한다. 리팩터링 후 중요한 원칙은 parser가 scene을 직접 변경하지 않는다는 것이다. parser는 parse result와 error message를 만들고, 실제 scene 적용은 `FileLoader`, `AtomsSceneRuntime`, `MeshManager`, Data/ChargeDensity UI 적용 단계가 담당한다.

이 장에서는 POSCAR/CONTCAR, CHGCAR, VASP 구조 parser, FDF, XSF grid, UNV reader의 역할과 output 전달 경계를 설명한다.

### 19.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| POSCAR wrapper | `src/atoms/infrastructure/poscar_parser.*` | POSCAR/CONTCAR 파일 또는 문자열을 VASP 구조 parser에 위임 |
| VASP structure parser | `src/atoms/infrastructure/vasp_structure_parser.*` | VASP 구조 header, cell, species, coordinate block 파싱 |
| CHGCAR parser | `src/atoms/infrastructure/chgcar_parser.*` | VASP 구조 block과 volumetric density/magnetization block 파싱 |
| FDF parser | `src/atoms/infrastructure/fdf_structure_parser.*` | SIESTA FDF 구조 block 파싱 |
| File IO manager | `src/atoms/infrastructure/file_io_manager.*` | XSF/POSCAR/CIF/MOL/FDF 구조와 XSF grid 결과 정규화 |
| Grid convention | `src/atoms/infrastructure/grid_coordinate_convention.h` | volumetric grid sample 위치 해석 enum |
| UNV reader | `src/mesh/infrastructure/unv_reader.*` | UNV mesh file을 VTK unstructured grid 묶음으로 읽기 |

### 19.3 Parser Result 공통 계약

parser 결과는 대체로 다음 형태를 따른다.

| 필드/패턴 | 의미 |
| --- | --- |
| `success` | 적용 가능한 결과인지 여부 |
| `errorMessage` | 실패 원인. FileLoader popup/log에 전달 |
| cell vectors | 구조 또는 grid의 cell basis |
| atom list | symbol과 Cartesian 좌표 |
| grid dimensions/origin/vectors/values | volumetric field 적용에 필요한 정보 |
| coordinate convention | grid sample을 cell 내부 어디로 해석할지 지정 |

대표 result type은 다음과 같다.

| 타입 | 설명 |
| --- | --- |
| `FileIOManager::AtomData` | symbol과 Cartesian 좌표 |
| `FileIOManager::ParseResult` | XSF/POSCAR/CIF/MOL/FDF 구조 import 공통 결과 |
| `FileIOManager::Grid3DResult` | XSF `DATAGRID_3D` 하나의 grid |
| `FileIOManager::Grid3DSet` | high/medium/low LOD grid 묶음 |
| `FileIOManager::Grid3DParseResult` | XSF grid 파일 전체 결과 |
| `VaspStructure` | VASP 계열 구조 parser 결과 |
| `FdfStructure` | FDF 구조 parser 결과 |
| `ChgcarParser::ParseResult` | 구조, volumetric block, convention을 포함한 CHGCAR 결과 |

이 result들은 infrastructure namespace에 있지만 scene side effect를 수행하지 않는다. 실패 시에는 result를 적용하지 않고 error message를 사용자에게 보여주는 쪽으로 흐름이 끝나야 한다.

### 19.4 POSCAR/CONTCAR와 VASP Structure Parser

`VaspStructureParser`는 VASP 구조 문법의 핵심 parser다. stream 또는 string 입력을 받아 scale, lattice vector, species/count, coordinate block을 읽고 `VaspStructure`로 반환한다.

`PoscarParser`는 POSCAR/CONTCAR에 대한 얇은 wrapper다.

```text
PoscarParser::parse(filePath)
  -> file stream open
  -> VaspStructureParser::parse(stream)
  -> PoscarParser::ParseResult
  -> FileIOManager::ParseResult로 변환
```

`looksLikePoscar()`와 `looksLikePoscarFile()`은 extension이 애매하거나 content routing이 필요한 경우 format 판별에 사용된다. 이 판별 함수는 완전한 validation이 아니라 import route를 고르기 위한 heuristic으로 보는 것이 안전하다.

### 19.5 CHGCAR Parser

`ChgcarParser`는 VASP 구조 block을 먼저 읽고, 이어지는 volumetric density block을 순차적으로 파싱한다. 결과에는 구조 정보와 하나 이상의 volumetric block이 포함된다.

흐름은 다음과 같다.

```text
ChgcarParser::parse(filePath, progressCallback)
  -> parseStructureBlock()
  -> parseDensityData()
  -> volumetric block label/legacy field 보정
  -> ChgcarParser::ParseResult
```

CHGCAR volumetric grid의 기본 convention은 `GridCoordinateConvention::PeriodicPoint`다. 즉 마지막 sample이 cell endpoint와 중복되지 않는 주기적 grid point로 해석한다.

CHGCAR 결과는 FileLoader 적용 단계에서 두 방향으로 전달된다.

- structure 정보는 `AtomsSceneRuntime::LoadChgcarParsedData()` 계열로 전달되어 atom/cell scene을 만든다.
- volumetric block은 ChargeDensity UI/grid entry와 mesh volume rendering 자료로 변환된다.

CHGCAR block 순서, normalization, magnetization block 해석을 바꾸면 FileLoader 적용 단계, charge density entry 생성, magnetization arrow 생성까지 함께 확인해야 한다.

### 19.6 FDF Structure Parser

`FdfStructureParser`는 SIESTA FDF 구조 입력을 읽어 `FdfStructure`로 반환한다. file stream과 string 입력을 모두 지원하고, `looksLikeFdfStructure()` 계열 판별 API를 제공한다.

FDF parser 결과는 `FileIOManager::parseFDFFile()`에서 공통 `ParseResult`로 변환된다. 이 변환 단계에서 내부 구조는 atom symbol, Cartesian 좌표, cell vector 중심의 공통 형태로 맞춰지고, 이후 적용 단계는 다른 구조 파일과 같은 경로를 탄다.

FDF는 keyword/block 문법이 파일마다 변형될 수 있으므로 format 판별과 parse 실패 message가 중요하다. 새 FDF 문법을 지원할 때는 실패 시 어떤 keyword 또는 block에서 멈췄는지 사용자에게 추정 가능한 message를 남기는 것이 좋다.

### 19.7 FileIOManager와 구조 파일 정규화

`FileIOManager`는 여러 구조 파일 parser 결과를 `AtomsSceneRuntime`이 소비할 수 있는 공통 형태로 정규화한다.

지원 흐름은 다음 범주로 나뉜다.

| API | 설명 |
| --- | --- |
| `loadXSFFile()` | XSF structure import |
| `loadPOSCARFile()` | POSCAR/CONTCAR import |
| `loadCIFFile()` | CIF import |
| `loadMOLFile()` | MOL V2000 import |
| `loadFDFFile()` | FDF import |
| `load3DGridXSFFile()` | XSF `DATAGRID_3D` import |

구조 parser의 공통 output은 `FileIOManager::ParseResult`다. cell을 찾지 못하는 포맷에서는 identity cell에서 시작할 수 있고, 적용 단계에서 scene 생성 정책을 따른다.

XSF grid parser는 `Grid3DParseResult`를 반환한다. 파일 안의 각 `DATAGRID_3D` block은 high/medium/low LOD grid set으로 정리될 수 있고, FileLoader는 이를 VTK dataset과 ChargeDensity/Mesh entry로 적용한다.

### 19.8 UNV Reader

`UnvReader`는 mesh infrastructure에 위치한다. `UnvReader::New(filename)`로 생성하고 `ReadUnvFile()`을 호출하면 edge, face, volume mesh를 각각 `vtkUnstructuredGrid`로 얻을 수 있다.

```text
UNV file
  -> UnvReader::ReadUnvFile()
  -> GetEdgeMesh()
  -> GetFaceMesh()
  -> GetVolumeMesh()
  -> MeshManager/FileLoader 적용
```

UNV reader는 VTK dataset을 직접 반환하므로 domain parser라기보다 infrastructure reader다. 따라서 이 결과를 domain/application header로 끌어올리지 말고, mesh infrastructure 적용 단계에서 VTK 의존성을 닫아야 한다.

### 19.9 GridCoordinateConvention

`GridCoordinateConvention`은 volumetric grid index를 실제 cell 좌표로 해석하는 규칙이다.

| 값 | 해석 |
| --- | --- |
| `PeriodicPoint` | `p(i) = origin + i / n * vector`. CHGCAR/VASP volumetric grid 기본 규칙 |
| `EndpointPoint` | `p(i) = origin + i / (n - 1) * vector`. endpoint를 포함해야 하는 downsample grid 등에 사용 |
| `CellCentered` | `p(i) = origin + (i + 0.5) / n * vector`. XSF `DATAGRID_3D` 기본 규칙 |

같은 dimension과 vector를 가진 grid라도 convention이 다르면 sample 위치가 달라진다. parser가 convention을 기록하고, renderer/UI가 같은 convention을 사용해 origin, spacing, bounds를 계산해야 한다.

### 19.10 Parser Output 적용 경계

파일 import의 일반 흐름은 다음과 같다.

```text
UI/File menu/host import
  -> FileActions
  -> FileLoader
  -> format 판별
  -> parser 또는 reader 실행
  -> ParseResult/Error 생성
  -> main-thread apply callback
  -> AtomsSceneRuntime/MeshManager/Data UI 적용
  -> viewer render request
```

parser가 직접 수행하지 않아야 하는 일은 다음과 같다.

- VTK actor를 scene에 추가
- App window state 또는 popup state 변경
- `AtomsSceneRuntime` 내부 container 직접 수정
- `MeshManager` registry 직접 수정
- viewer camera/render 상태 변경

parser는 파일 문법 해석과 result 구성에 집중하고, 적용 side effect는 application/infrastructure orchestration 단계가 담당한다.

### 19.11 오류 처리와 주의점

- `success == false`인 result는 scene에 적용하지 않는다.
- `errorMessage`는 log와 popup에서 원인을 추적할 수 있게 구체적으로 작성한다.
- content detector는 heuristic이므로 최종 parser 실패 경로도 안전해야 한다.
- grid dimension과 values count가 맞지 않으면 적용하지 않는다.
- coordinate convention을 누락하면 CHGCAR와 XSF grid가 서로 다른 위치에 표시될 수 있다.
- large volumetric data는 memory와 progress reporting을 함께 고려한다.
- background thread에서 parser를 실행하더라도 scene 적용은 main thread 경계를 지킨다.
- UNV reader 결과는 VTK type이므로 mesh infrastructure 밖으로 확산시키지 않는다.

### 19.12 변경 시 체크리스트

- 새 file format을 추가하면 FileLoader routing, FileIOManager/parser, error popup, apply callback을 모두 수정했는가.
- parser result가 scene side effect 없이 value로만 반환되는가.
- `success`, `errorMessage`, atom count, cell vector, grid dimension validation이 있는가.
- coordinate convention을 명시했는가.
- large file progress callback과 cancel/cleanup 정책을 확인했는가.
- main-thread apply와 background parse 경계를 지켰는가.
- parser 실패 후 기존 scene state가 부분 변경되지 않는가.

### 19.13 요약

Parser 계층은 외부 파일 문법을 내부 import result로 바꾸는 경계다. POSCAR/CONTCAR, VASP, CHGCAR, FDF, XSF grid, UNV는 서로 다른 문법과 data shape을 갖지만, 적용 단계로 넘어갈 때는 atom/cell/grid/mesh result로 정규화된다.

가장 중요한 원칙은 parser와 scene mutation을 분리하는 것이다. 파일을 읽는 코드는 실패 가능성이 높고, scene 적용은 lifecycle과 thread 제약이 강하므로 두 책임을 한 곳에 섞지 않아야 한다.

## 20. Legacy Adapter와 Compatibility Facade 분석

### 20.1 장의 목적

Phase 12 이후에도 일부 legacy singleton과 compatibility facade는 남아 있다. 이것은 리팩터링 실패라기보다, public API, embind/host 연동, VTK scene owner, 대형 runtime 상태를 한 번에 제거하지 않기 위한 전환 장치다.

이 장의 목적은 남아 있는 adapter/facade의 책임을 명확히 구분하고, 새 코드가 이 compatibility layer에 불필요하게 의존하지 않도록 기준을 제시하는 것이다.

### 20.2 Adapter 패턴의 기본 형태

리팩터링 후 반복되는 구조는 다음과 같다.

```text
feature UI
  -> feature application action/service
  -> application port interface
  -> default factory
  -> infrastructure adapter
  -> legacy singleton/runtime/VTK object
```

이 구조의 목적은 legacy owner를 즉시 제거하는 것이 아니라, feature application layer가 concrete legacy type을 직접 알지 않게 만드는 것이다. 제거 가능한 dependency와 아직 보존해야 하는 dependency가 이 adapter 경계에서 구분된다.

### 20.3 관련 파일 위치

| 영역 | 주요 파일 | 역할 |
| --- | --- | --- |
| Viewer adapter | `src/viewer/infrastructure/legacy_vtk_viewer_adapter.*` | `VtkViewer` singleton을 viewer ports 뒤로 감춤 |
| Viewer factories | `viewer_gateway_factory.cpp`, `vtk_scene_gateway_factory.*` | default viewer/camera/scene gateway 제공 |
| File action handler | `src/file/infrastructure/legacy_file_action_handlers.*` | `FileActions` handler를 legacy `FileLoader`로 연결 |
| File loader adapter | `src/file/infrastructure/legacy_file_loader_adapter.*` | file dialog/import/export service를 `FileLoader`로 위임 |
| Structure export gateway | `legacy_structure_export_scene_gateway.*` | export payload를 current atom scene에서 수집 |
| Host bridge | `host_import_bridge.*`, `host_export_bridge.*` | browser/VSCode/Next host와 file import/export 연결 |
| Build/Edit gateway | `atoms_scene_build_gateway.*`, `atoms_scene_edit_gateway.*` | Build/Edit application port를 `AtomsSceneRuntime`에 연결 |
| Data gateway | `src/data/infrastructure/atoms_scene_data_gateway.*` | Data UI/action을 atom scene과 charge density runtime에 연결 |
| Measurement gateway | `src/measurement/infrastructure/atoms_scene_measurement_gateway.*` | measurement service와 atom scene runtime 연결 |
| Utilities gateway | `src/utilities/brillouin_zone/atoms_scene_utilities_gateway.*` | BZ service/controller와 atom scene, viewer, data/measurement suppression 연결 |
| Mesh legacy gateway | `src/mesh/infrastructure/legacy_mesh_volume_settings_gateway.*` | old Mesh Detail volume setting 계약 보존 |
| Platform bridge | `src/platform/vscode_webview_bridge.*` | VSCode webview host capability/message 연결 |

### 20.4 LegacyVtkViewerAdapter

`LegacyVtkViewerAdapter`는 viewer infrastructure에서 가장 중요한 compatibility adapter다. 이 adapter는 여러 port를 구현해 `VtkViewer::Instance()` 호출을 한 곳으로 모은다.

대표 역할은 다음과 같다.

| Port/책임 | 설명 |
| --- | --- |
| render invalidation | scene 변경 후 render 요청 |
| scene actor add/remove | VTK actor, volume, 2D actor를 scene layer에 추가/삭제 |
| camera gateway | camera state capture/restore, fit/reset |
| opaque handle 변환 | common DTO의 `void*` handle을 VTK pointer로 해석 |

application layer가 이 adapter를 직접 생성하거나 `VtkViewer`를 include하지 않는 것이 핵심이다. viewer 접근이 필요하면 application port와 factory를 통해 받아야 한다.

### 20.5 FileLoader Compatibility Facade

File 영역은 compatibility 책임이 가장 많이 남아 있는 곳이다. 이유는 file import/export가 다음 책임을 한 번에 건드리기 때문이다.

- native/browser file dialog
- host import/export bridge
- parser thread와 progress state
- main-thread apply callback
- atom scene replacement transaction
- XSF/CHGCAR grid와 mesh/data 적용
- embind public API와 TypeScript 호출 계약

현재 흐름은 다음과 같다.

```text
FileActions
  -> installed handler
  -> legacy_file_action_handlers
  -> FileLoader singleton
  -> parser/host/export/apply flow
```

`legacy_file_loader_adapter`는 `IFileDialog`, `IStructureImportService`, `IStructureExportService` 같은 application port를 `FileLoader`로 위임한다. 이 adapter 덕분에 file application layer는 `FileLoader` 구체 타입을 직접 알 필요가 줄었다.

`legacy_structure_export_scene_gateway`는 export payload를 current scene에서 수집한다. 현재 export는 original atom 중심으로 payload를 만들며, surrounding atom이나 derived actor를 그대로 파일로 내보내지 않는다.

### 20.6 Build/Edit Gateway

Build/Edit은 application action/service가 `BuildAtomsGateway`, `EditAtomsGateway` port를 통해 atoms runtime에 접근한다.

| Gateway | 연결 대상 | 주요 의미 |
| --- | --- | --- |
| `AtomsSceneBuildGateway` | `AtomsSceneRuntime` | Bravais/manual build, structure 생성 요청 |
| `AtomsSceneEditGateway` | `AtomsSceneRuntime` | atom/cell 편집, selection/edit state 적용 |
| `build_gateway_factory.cpp` | default build gateway | application layer 기본 gateway 제공 |
| `edit_gateway_factory.cpp` | default edit gateway | edit service 기본 gateway 제공 |

이 구조는 Build/Edit domain과 UI를 분리하면서도 실제 scene mutation은 기존 runtime을 통해 수행하게 한다. 향후 `AtomsSceneRuntime` 책임이 더 쪼개지면 gateway 구현만 교체할 수 있어야 한다.

### 20.7 Data, Measurement, Utilities Gateway

Data, Measurement, Utilities는 모두 atom scene과 viewer side effect가 섞이는 기능이다. 그래서 application layer는 port로 분리하고, infrastructure gateway가 legacy runtime과 VTK layer를 연결한다.

| Gateway | 주요 연결 |
| --- | --- |
| `AtomsSceneDataGateway` | `AtomsSceneRuntime`, charge density viewer window, advanced grid visibility |
| `AtomsSceneMeasurementGateway` | `AtomsSceneRuntime` measurement mode, pick/drag, overlay, list/visibility/delete |
| `AtomsSceneUtilitiesGateway` | BZ scene mode, Data/Measurement suppression, viewer camera/actor session |

이 gateway들은 단순 delegation처럼 보이지만, cross-feature side effect를 한곳에 모아 application service가 순서를 제어할 수 있게 한다. 예를 들어 BZ mode 진입은 Data grid와 Measurement overlay suppression을 먼저 수행하고, 실패 시 restore한다.

### 20.8 Mesh Legacy Gateway

`LegacyMeshVolumeSettingsGateway`는 old Mesh Detail volume control 계약을 보존한다. mesh UI action은 새 snapshot/service 구조를 쓰지만, shared volume display setting 중 일부는 legacy setting owner와 연결된다.

`MeshUiActions` 구현 파일이 infrastructure 경로에 있는 것도 이 전환 상태를 보여준다. public action은 `mesh::application` namespace지만, 실제 구현은 `MeshManager`, VTK dataset, legacy volume setting과 가까운 곳에서 side effect를 수행한다.

향후 mesh setting store가 feature-local application/domain으로 완전히 이동하면 legacy volume gateway의 책임을 줄일 수 있다.

### 20.9 Host Bridge와 Compatibility API

`host_import_bridge`와 `host_export_bridge`는 browser/VSCode/Next host와 C++ runtime 사이의 boundary다. 이 계층은 legacy라기보다 외부 integration compatibility layer에 가깝다.

보존해야 하는 이유는 다음과 같다.

- TypeScript/Next route가 특정 C++ export/import 함수를 호출할 수 있다.
- VSCode webview host가 message protocol을 기대한다.
- browser download/upload UX는 native app file dialog와 lifecycle이 다르다.
- embind public function 이름은 외부 코드와 계약을 이룬다.

따라서 host bridge는 내부 refactoring과 별개로 public API stability를 우선한다. 내부 구현을 바꾸더라도 JavaScript 호출 이름, header 이름, MIME/file name 처리, async callback 흐름을 함께 검증해야 한다.

### 20.10 제거 가능성 분류

남은 compatibility layer는 다음처럼 분류할 수 있다.

| 분류 | 대상 | 방향 |
| --- | --- | --- |
| 당분간 유지 | host bridge, embind public API, VTK scene gateway | 외부 계약과 runtime lifecycle 때문에 안정성 우선 |
| 점진 축소 | `FileLoader`, `AtomsSceneRuntime` gateway 구현 | parser/apply/export 책임을 feature service로 이동 |
| 교체 후보 | `LegacyMeshVolumeSettingsGateway` | mesh setting store가 독립하면 제거 가능 |
| 위치 정리 후보 | 일부 application namespace 구현이 infrastructure에 남은 파일 | concrete dependency가 줄면 feature application 구현으로 이동 |
| 삭제 후보 | 단순 delegation만 남은 legacy action handler | 호출자가 모두 새 service/factory를 쓰면 제거 |

제거 작업은 파일 삭제가 아니라 호출 경로 전환이 먼저다. 새 service가 기존 public API와 같은 behavior를 제공하고, UI/host/build/test가 통과한 뒤 adapter를 줄여야 한다.

### 20.11 새 코드 작성 규칙

새 feature 또는 새 action을 추가할 때는 다음 순서를 따른다.

1. feature `domain`에 value type과 순수 규칙을 둔다.
2. feature `application`에 service/action과 port interface를 둔다.
3. concrete runtime, VTK, singleton 접근은 `infrastructure` adapter에 둔다.
4. default factory는 application header와 infrastructure implementation으로 분리한다.
5. UI는 action/service만 호출하고 singleton/runtime을 직접 include하지 않는다.
6. public embind/host API가 필요하면 compatibility bridge에 얇게 연결한다.

이 순서를 지키면 legacy owner가 남아 있어도 새 코드가 legacy 구조를 확산시키지 않는다.

### 20.12 Red Flags

다음 상황은 compatibility boundary가 무너지는 신호다.

- feature UI header가 `VtkViewer`, `AtomsSceneRuntime`, `FileLoader`를 직접 include한다.
- domain/application header에 VTK actor, mapper, renderer type이 나타난다.
- parser가 scene object를 직접 생성하거나 viewer render를 요청한다.
- singleton `Instance()` 호출이 service 곳곳에 흩어진다.
- adapter가 단순 위임을 넘어 feature 정책을 새로 구현한다.
- host bridge 변경 후 TypeScript/Next 호출부를 확인하지 않는다.
- legacy facade를 줄이면서 progress popup, rollback, restore 같은 side effect를 누락한다.

### 20.13 변경 시 체크리스트

- 새 호출 경로가 application port를 거치는가.
- compatibility adapter 내부에만 concrete legacy dependency가 있는가.
- factory default 구현이 한 곳에서만 생성되는가.
- legacy adapter 제거 전 모든 호출자가 새 service로 이동했는가.
- FileLoader 책임을 옮길 때 parser thread, progress, rollback, main-thread apply를 함께 옮겼는가.
- viewer adapter를 바꿀 때 actor add/remove, camera restore, render request가 모두 보존되는가.
- host bridge 변경 시 JavaScript/TypeScript 호출 계약도 확인했는가.

### 20.14 요약

Legacy adapter와 compatibility facade는 Phase 12 이후 구조의 "남은 빚"이면서 동시에 안전장치다. 중요한 것은 이 계층을 숨기지 않고 명시적으로 관리하는 것이다.

현재 구조에서는 UI와 application service가 legacy singleton을 직접 알지 않도록 adapter/factory가 완충 역할을 한다. 앞으로의 개선은 이 완충층을 기준으로 호출자를 먼저 새 port로 이동시키고, 마지막에 legacy facade 내부 책임을 줄이는 순서로 진행하는 것이 안전하다.

## 21. Web/Next.js 및 배포 통합 계층 분석

### 21.1 장의 목적

Crystal Viewer의 실행 surface는 C++/WASM runtime만으로 끝나지 않는다. web 배포에서는 Next.js workbench가 WASM bootstrap, canvas, file message bridge, API route, HTTP header, Docker 배포 이미지를 함께 책임진다. VSCode WebView 배포에서는 별도 host가 같은 WASM artifact를 다른 bootstrap 계약으로 사용한다.

이 장에서는 `src` 리팩터링 결과가 Web/Next.js/VSCode host와 어떻게 연결되는지, 그리고 변경 시 어떤 public 계약을 보존해야 하는지 설명한다.

### 21.2 관련 파일 위치

| 구분 | 주요 파일 | 역할 |
| --- | --- | --- |
| Next root redirect | `app/page.tsx` | `/` 요청을 `/workbench`로 redirect |
| Root layout | `app/layout.tsx` | full-screen body와 global style 적용 |
| Workbench page | `app/workbench/page.tsx` | canvas, WASM script load, `window.VtkModule`, file import message bridge |
| Health API | `app/api/health/route.ts` | container/runtime 상태 확인용 JSON endpoint |
| Fetch proxy API | `app/api/fetch-file/route.ts` | cross-origin structure file fetch proxy |
| XSF integrate API | `app/api/integrate-xsf/route.ts` | XSF text를 parent/opener `postMessage` payload로 반환 |
| Next config | `next.config.ts` | standalone output, COOP/COEP/CORP, WASM cache header |
| Docker deploy | `Dockerfile.deploy` | Next standalone image 생성, `build-wasm-output/web`을 `public/wasm`으로 복사 |
| WASM build image | `Dockerfile.build` | Emscripten 4.0.3 기반 WASM build image |
| WASM build scripts | `build-wasm-windows.bat`, `build-wasm-linux.sh` | `BUILD_TARGET=web/vscode`별 artifact 생성 |
| Host platform bridge | `src/platform/*.h/.cpp` | build profile, host capability, VSCode resize callback |
| Host file bridge | `src/file/infrastructure/host_import_bridge.*`, `host_export_bridge.*` | browser/VSCode import/export/integrate bridge |
| Embind binding | `src/bind_function.cpp` | JS에서 호출 가능한 WASM module method 이름 등록 |

### 21.3 Next.js App 구조

Next.js app은 매우 얇다. `/`는 곧바로 `/workbench`로 redirect되고, 실제 사용자 경험은 `app/workbench/page.tsx`의 canvas 하나가 담당한다.

```text
GET /
  -> app/page.tsx
  -> redirect("/workbench")

GET /workbench
  -> app/workbench/page.tsx
  -> canvas#canvas
  -> /wasm/VTK-Workbench.js load
  -> createViewer(moduleConfig)
  -> window.VtkModule = module
```

`app/layout.tsx`는 `html/body`를 full-screen으로 두고 overflow를 숨긴다. 이 레이아웃은 ImGui/VTK canvas가 browser viewport 전체를 차지한다는 전제를 가진다.

### 21.4 Workbench Page와 WASM Bootstrap

`app/workbench/page.tsx`는 client component다. 핵심 책임은 다음과 같다.

| 책임 | 설명 |
| --- | --- |
| WASM script load | `<Script src="/wasm/VTK-Workbench.js?...">`로 generated JS를 load |
| module config 생성 | `print`, `printErr`, `canvas`, `setStatus`, `onRuntimeInitialized`, `locateFile` 제공 |
| `createViewer()` 호출 | web pthread build의 modularized bootstrap contract |
| global module 노출 | 초기화 후 `window.VtkModule`에 module 저장 |
| IDBFS mount | `module.initIdbfs()` 호출 |
| canvas resize | display size와 buffer size를 device pixel ratio 기준으로 갱신 |
| import message 수신 | parent/opener/query string에서 file URL, text, ArrayBuffer payload 수신 |
| MemFS 적재 | `FS.createDataFile()` 또는 streaming chunk API로 WASM FS에 파일 생성 |

중요한 bootstrap 계약은 `createViewer(moduleConfig).then(...)`이다. 이 이름은 CMake의 web build 옵션인 `-sMODULARIZE=1`, `-sEXPORT_NAME='createViewer'`와 직접 연결된다.

### 21.5 Canvas와 Resize

Workbench는 `canvas#canvas`를 만들고, resize 시 다음 처리를 수행한다.

```text
window.innerWidth/innerHeight
  -> canvas style width/height = 100%
  -> canvas buffer width/height = viewport * devicePixelRatio
  -> VtkModule.resize(width, height) 호출 가능하면 호출
```

현재 TypeScript type에는 `resize?: (width, height) => void`가 optional로 정의되어 있다. 반면 `src/bind_function.cpp`의 embind public API에는 `resize`가 등록되어 있지 않다. 따라서 workbench의 resize 호출은 optional guard에 의존한다.

VSCode WebView resize는 별도 경로를 쓴다. `src/platform/vscode_webview_bridge.cpp`는 `WB_VSCODE_EXTENSION` build에서 `_onBrowserResize` C symbol을 export하고, host script가 이를 호출하면 GLFW window, ImGui display size, OpenGL viewport를 갱신한다.

### 21.6 Workbench Import Message 계약

Workbench는 mount 시 parent와 opener에게 다음 메시지를 보낸다.

```json
{ "type": "request_xsf" }
```

그리고 다음 payload 형태를 수신할 수 있다.

| Payload | 처리 |
| --- | --- |
| string URL | URL에서 파일명을 추정하고 fetch 또는 proxy fetch |
| `{ url, fileName? }` | URL fetch 후 `fileName` 또는 URL 마지막 segment 사용 |
| `{ type: "integrate_xsf_text", fileName, text }` | text를 UTF-8 bytes로 변환 |
| `{ data: ArrayBuffer, fileName? }` | ArrayBuffer를 bytes로 변환 |
| `{ arrayBuffer: ArrayBuffer, fileName? }` | ArrayBuffer를 bytes로 변환 |
| query `?file=...&name=...` | mount 후 같은 message handler로 자동 import |

bytes가 준비되면 `importBytesIntoModule()`이 WASM FS에 파일을 만든다.

```text
bytes < 16MB
  -> VtkModule.FS.createDataFile("/", fileName, bytes, ...)
  -> handleStructureFile(fileName) 또는 loadArrayBuffer(fileName, true)

bytes >= 16MB and streaming helpers exist
  -> _malloc()
  -> HEAPU8.set(chunk)
  -> writeChunk(fileName, offset, ptr, length)
  -> _free(ptr)
  -> closeFile(fileName)
  -> handleStructureFile(fileName) 또는 loadArrayBuffer(fileName, true)
```

이 흐름은 C++ `FileLoader::WriteChunk()`, `CloseFile()`, `HandleStructureFile()`과 연결된다.

### 21.7 Next API Routes

현재 route는 세 개다.

| Route | Method | 역할 |
| --- | --- | --- |
| `/api/health` | `GET` | `{ status, timestamp, uptime }` 반환 |
| `/api/fetch-file?url=...` | `GET` | http/https 원격 파일을 server-side fetch 후 bytes 반환 |
| `/api/integrate-xsf` | `POST` | XSF text를 HTML bridge로 감싸 parent/opener에 `postMessage` |

`/api/fetch-file`은 cross-origin 구조 파일 fetch fallback이다. protocol은 `http:`와 `https:`만 허용하고, upstream 실패는 `502`로 반환한다. 현재 allowlist는 없으므로 배포 환경에서 보안 정책이 필요하면 이 route가 우선 검토 대상이다.

`/api/integrate-xsf`는 request body를 text로 읽고, filename header를 확인한 뒤 HTML을 반환한다. 반환 HTML은 `integrate_xsf_text` payload를 parent/opener로 postMessage하고 임시 window를 닫는다.

주의할 점은 header 이름이다. C++ `host_export_bridge.cpp`는 integrate 요청에 `X-File-Name` header를 보내고, 현재 route는 `X-Filename`을 읽는다. HTTP header는 대소문자는 무시하지만 `X-File-Name`과 `X-Filename`은 다른 이름이므로, 이 불일치를 정리하지 않으면 filename이 fallback 값으로 처리될 수 있다.

### 21.8 WASM Artifact 위치와 로딩

빌드 결과물은 다음 위치에 생성된다.

```text
build-wasm-output/
├─ web/
│  ├─ VTK-Workbench.js
│  ├─ VTK-Workbench.wasm
│  └─ VTK-Workbench.data
└─ vscode/
   ├─ VTK-Workbench.js
   ├─ VTK-Workbench.wasm
   └─ VTK-Workbench.data
```

Next deploy image는 `build-wasm-output/web/`을 `public/wasm/`으로 복사한다. 로컬 `next dev`에서 테스트하려면 직접 `public/wasm`에 web artifact를 복사해야 한다.

Workbench의 `locateFile()`은 `.wasm`에 cache-busting query string을 붙인다.

```text
/wasm/VTK-Workbench.js?v=...
/wasm/VTK-Workbench.wasm?v=...
/wasm/VTK-Workbench.data
```

generated JS, WASM, DATA 세 파일은 같은 build에서 나온 세트여야 한다. 하나만 교체하면 preload file table, embind symbol, memory layout mismatch가 발생할 수 있다.

### 21.9 CMake Build Target 계약

CMake는 `WB_USE_PTHREADS` 값으로 web/vscode profile을 나눈다.

| Target | `WB_USE_PTHREADS` | Bootstrap | Exported functions/runtime |
| --- | --- | --- | --- |
| `web` | `ON` | modularized `createViewer` | `_main`, `_malloc`, `_free`, `FS`, `WORKERFS` |
| `vscode` | `OFF` | non-modular + `callMain` | `_main`, `_malloc`, `_free`, `_onBrowserResize`, `FS`, `WORKERFS`, `callMain` |

compile definition은 다음처럼 이어진다.

| Target | Compile definition |
| --- | --- |
| `web` | `WB_USE_PTHREADS=1`, `WB_VSCODE_EXTENSION=0` |
| `vscode` | `WB_USE_PTHREADS=0`, `WB_VSCODE_EXTENSION=1` |

이 차이는 단순 성능 옵션이 아니다. generated JS bootstrap 형태, resize callback, file menu visibility, default font size preset, host capability가 함께 달라진다.

### 21.10 Embind Public API

`src/bind_function.cpp`가 JS에서 호출 가능한 module method를 등록한다.

| JS method | C++ 연결 |
| --- | --- |
| `initIdbfs` | `App::InitIdbfs()` |
| `saveImGuiIniFile` | `App::SaveImGuiIniFile()` |
| `loadImGuiIniFile` | `App::LoadImGuiIniFile()` |
| `loadArrayBuffer` | `FileLoader::LoadArrayBuffer()` |
| `loadChgcarFile` | `FileLoader::LoadChgcarFile()` |
| `handleXSFGridFile` | `FileLoader::HandleXSFGridFile()` |
| `handleStructureFile` | `FileLoader::HandleStructureFile()` |
| `writeChunk` | `FileLoader::WriteChunk()` |
| `closeFile` | `FileLoader::CloseFile()` |
| `processFileInBackground` | `FileLoader::ProcessFileInBackground()` |
| `showProgressPopup` | `App::ShowProgressPopup()` |
| `setProgressPopupText` | `App::SetProgressPopupText()` |
| `printMeshTree` | debug build only |

TypeScript 쪽 `VtkWasmModule`에는 `exportXSF`, `integrateXSF`, `resize`가 optional로 남아 있다. 현재 embind 목록에는 이 이름들이 등록되어 있지 않으므로, React component 또는 host가 이 함수를 직접 호출하는 기능을 활성화하려면 C++ binding과 TS type, UI 호출부를 함께 맞춰야 한다.

### 21.11 Host Import/Export Bridge

browser import dialog는 `host_import_bridge.*`가 담당한다. 선택된 파일은 MemFS root에 생성되고, 기존 embind name을 통해 FileLoader routing으로 들어간다.

주요 import 경로는 다음과 같다.

| 경로 | 호출 |
| --- | --- |
| structure import | `VtkModule.handleStructureFile(file.name)` |
| mesh import | `loadArrayBuffer()` 또는 `processFileInBackground()` |
| streaming mesh import | `_malloc`, `writeChunk`, `closeFile`, load callback |
| XSF grid import | `handleXSFGridFile()` |
| CHGCAR import | `loadChgcarFile()` |

export/integrate는 `host_export_bridge.*`가 담당한다.

```text
ExportStructure
  -> StructureExportCoordinator
  -> DownloadTextFileToHost()
  -> VSCode window.vscodeApi.postMessage({ type: "exportFile", fileName, content })
  -> 실패/일반 web이면 Blob download fallback

IntegrateXSF
  -> StructureExportCoordinator
  -> PostXsfToIntegrateApi()
  -> POST /api/integrate-xsf
  -> parent/opener postMessage({ type: "integrate_xsf_text", fileName, text })
```

VSCode host는 `window.vscodeApi.postMessage`를 기대한다. 일반 browser는 Blob download fallback을 사용하므로, 저장 위치 popup 여부는 browser profile 설정에 영향을 받는다.

### 21.12 Docker 배포 구조

`Dockerfile.deploy`는 두 단계로 구성된다.

```text
node-builder
  -> package.json copy
  -> npm install
  -> app/components/lib/types/config copy
  -> mkdir public/wasm
  -> COPY build-wasm-output/web/ public/wasm/
  -> VTK-Workbench.{js,wasm,data} 존재 검증
  -> npm run build

runtime
  -> .next/standalone copy
  -> .next/static copy
  -> public copy
  -> node server.js
```

`next.config.ts`는 production에서 standalone output을 사용하고, 모든 route에 COOP/COEP/CORP header를 설정한다. pthread WASM은 `SharedArrayBuffer`를 요구하므로 `Cross-Origin-Opener-Policy: same-origin`과 `Cross-Origin-Embedder-Policy: require-corp`가 중요하다.

`/wasm/(.*)`에는 long cache header가 별도로 설정되어 있지만, workbench가 JS/WASM URL에 timestamp query를 붙이므로 개발/검증 중 stale artifact 위험을 줄인다.

`server.js`는 standalone server 실행 전 `http.createServer`를 monkey patch해 SharedArrayBuffer 관련 header를 추가한다. Docker runtime은 `node server.js`를 실행하므로 이 파일을 배포 이미지에서 누락하면 안 된다.

### 21.13 변경 시 주의점

- `build-wasm-windows.bat`의 기본 `SRC_DIR`은 현재 `src`이고, `build-wasm-linux.sh`의 기본 `SRC_DIR`은 과거 snapshot 디렉터리다. 현재 refactored source로 Linux build를 수행하려면 `SRC_DIR=src`를 명시해야 한다.
- `package.json`의 `build:docker` tag는 `0.0.3`이고 README는 `0.0.4`를 설명한다. release tag를 바꿀 때 package script, README, 배포 문서를 함께 맞춘다.
- `.dockerignore`는 `build-wasm-output/vscode`를 제외하고 `build-wasm-output/web`은 포함한다. web deploy image에는 web artifact만 들어간다.
- `next.config.ts`는 production build에서 ESLint를 ignore한다. lint 검증이 필요하면 별도 명령 또는 CI에서 수행해야 한다.
- `public/wasm`은 Docker build 중 생성될 수 있다. 로컬 `next dev`에서는 artifact copy 여부를 먼저 확인한다.
- host `postMessage("*")`는 통합 편의를 위해 열려 있다. 외부 배포 환경에서는 origin 검증 정책을 별도로 판단해야 한다.

### 21.14 요약

Web/Next.js 계층은 WASM runtime을 browser와 배포 환경에 붙이는 integration layer다. `/workbench`는 `createViewer` 기반 web artifact를 load하고, parent/opener message와 MemFS를 통해 structure file을 전달한다. Docker 배포는 `build-wasm-output/web` 세 파일을 `public/wasm`에 복사해 Next standalone server로 제공한다.

이 계층을 변경할 때 가장 중요한 기준은 CMake export option, embind method name, generated artifact 세트, Next route/header, VSCode WebView callback 계약을 함께 검증하는 것이다.

## 22. 변경 시 전체 체크리스트

### 22.1 장의 목적

이 장은 리팩터링 완료 후 코드를 변경할 때 사용하는 전체 점검표다. 각 feature 장의 세부 체크리스트를 반복하기보다, 변경 전후에 놓치기 쉬운 build, boundary, host contract, UI smoke, import/export, release 항목을 하나로 모았다.

작은 수정이라도 다음 기준으로 점검 범위를 고른다.

- domain 계산만 바뀌면 domain/service 단위 확인을 우선한다.
- UI action이나 window visibility가 바뀌면 App/Menu/Window/Focus 흐름을 확인한다.
- VTK actor, file import/export, WASM binding, host bridge가 바뀌면 web/vscode artifact와 수동 smoke를 함께 확인한다.

### 22.2 변경 전 기본 확인

- 현재 작업 대상이 `src`인지, 과거 snapshot 디렉터리인지 확인한다.
- 변경 파일이 feature-local `domain/application/ui/infrastructure` 중 어느 층인지 먼저 분류한다.
- public API, embind name, TypeScript host contract, CMake export option에 닿는지 확인한다.
- 기존 사용자 변경이 섞여 있으면 되돌리지 말고 변경 의도를 구분한다.
- 대형 리팩터링이면 먼저 파일 inventory와 호출 경로 scan을 남긴다.

권장 scan 예시는 다음과 같다.

```powershell
rg -n "VtkViewer::Instance|FileLoader::Instance|AtomsSceneRuntime|EMSCRIPTEN_BINDINGS|window\\.VtkModule|_onBrowserResize|createViewer|callMain" src app CMakeLists.txt
rg -n "#include .*vtk|vtkSmartPointer|vtkActor|vtkRenderer" src\*\domain src\*\application
rg -n "postMessage|integrate-xsf|fetch-file|X-File|exportFile|handleStructureFile|writeChunk|closeFile" src app
```

### 22.3 Source Boundary 체크리스트

- domain layer가 ImGui, VTK, Emscripten, App singleton을 include하지 않는가.
- application layer가 concrete VTK actor/renderer/mapper type을 public header에 노출하지 않는가.
- UI layer가 legacy singleton을 직접 호출하지 않고 feature action/service를 호출하는가.
- infrastructure adapter가 port 구현과 concrete runtime 연결만 담당하는가.
- `src/common`에 feature-specific 정책을 올리지 않았는가.
- 새 enum이 feature-local이어야 하는데 `src/enum`에 들어가지 않았는가.
- `AtomsSceneRuntime`, `FileLoader`, `VtkViewer`, `MeshManager` 직접 호출이 새 코드에 확산되지 않았는가.

### 22.4 Build Command 체크리스트

WASM build image가 없으면 먼저 생성한다.

```powershell
docker build -t crystalviewer-wasm-builder:emsdk-4.0.3 -f Dockerfile.build .
```

현재 refactored `src` 기준 web artifact를 만든다.

```powershell
$env:BUILD_TARGET="web"
$env:SRC_DIR="src"
cmd /c build-wasm-windows.bat
```

VSCode artifact를 만든다.

```powershell
$env:BUILD_TARGET="vscode"
$env:SRC_DIR="src"
cmd /c build-wasm-windows.bat
```

Linux script를 쓸 때도 현재 source를 보려면 `SRC_DIR=src`를 명시한다.

```bash
BUILD_TARGET=web SRC_DIR=src ./build-wasm-linux.sh
BUILD_TARGET=vscode SRC_DIR=src ./build-wasm-linux.sh
```

Next.js build는 web artifact가 준비된 뒤 실행한다.

```powershell
npm run build
```

Docker 배포 이미지는 `build-wasm-output/web`에 세 파일이 있을 때 만든다.

```powershell
docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

VSCode Extension 수동 테스트는 `build-wasm-output/vscode` 산출물을 extension project의 `media/`로 복사한 뒤 package/install 순서로 진행한다. 상세 절차와 extension root 예시는 1.10절을 따른다.

```powershell
$extensionRoot = "C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main"

Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.js "$extensionRoot\media\VTK-Workbench.js"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.wasm "$extensionRoot\media\VTK-Workbench.wasm"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.data "$extensionRoot\media\VTK-Workbench.data"

Push-Location $extensionRoot
vsce.cmd package
$vsix = Get-ChildItem -Filter "crystal-viewer-*.vsix" |
  Sort-Object LastWriteTime -Descending |
  Select-Object -First 1
code.cmd --install-extension $vsix.FullName --force
Pop-Location
```

### 22.5 Artifact 확인 체크리스트

- `build-wasm-output/web/VTK-Workbench.js`가 `createViewer` bootstrap을 갖는가.
- `build-wasm-output/web/VTK-Workbench.wasm`과 `.data`가 같은 build 시점 산출물인가.
- `build-wasm-output/vscode/VTK-Workbench.js`가 `callMain`, `_onBrowserResize` 계약을 갖는가.
- `build-wasm-output/vscode` 산출물을 VSCode Extension `media/`에 복사한 뒤 VSIX package/install을 확인했는가.
- `build-wasm-output/vscode` artifact를 Next `public/wasm`에 섞어 넣지 않았는가.
- Docker build log에서 `public/wasm/VTK-Workbench.{js,wasm,data}` 존재 검증이 통과했는가.
- 로컬 `next dev` 테스트 전 `public/wasm`에 web artifact를 복사했는가.

간단한 문자열 scan 예시는 다음과 같다.

```powershell
Select-String -Path build-wasm-output\web\VTK-Workbench.js -Pattern "createViewer","FS","WORKERFS"
Select-String -Path build-wasm-output\vscode\VTK-Workbench.js -Pattern "callMain","_onBrowserResize","window.vscodeApi","exportFile"
```

### 22.6 Host/API Contract 체크리스트

- `src/bind_function.cpp`의 embind method 이름과 `app/workbench/page.tsx`의 `VtkWasmModule` type이 일치하는가.
- `handleStructureFile`, `loadArrayBuffer`, `loadChgcarFile`, `handleXSFGridFile`, `writeChunk`, `closeFile`, `processFileInBackground` 이름을 변경하지 않았는가.
- 새 JS 호출을 추가했다면 C++ binding, TypeScript type, runtime guard를 함께 추가했는가.
- web build의 `createViewer` export name을 보존했는가.
- vscode build의 `_onBrowserResize`와 `callMain` 계약을 보존했는가.
- `window.VtkModule` global 노출 시점과 pending import 처리 흐름이 유지되는가.
- `/api/integrate-xsf` header 이름과 C++ `host_export_bridge.cpp`가 보내는 header 이름이 일치하는가.
- `/api/fetch-file`에 보안 정책을 추가한다면 Liferay/외부 URL import 시나리오를 함께 확인했는가.

### 22.7 File Import/Export 체크리스트

- browser file dialog import가 MemFS root에 파일을 만들고 `handleStructureFile(file.name)`로 들어가는가.
- large file streaming 경로에서 `_malloc`, `HEAPU8.set`, `writeChunk`, `_free`, `closeFile` 순서가 유지되는가.
- CHGCAR import가 structure와 charge density/magnetization data를 모두 적용하는가.
- XSF `DATAGRID_3D` import가 mesh/data grid entry를 정상 생성하는가.
- POSCAR/CONTCAR/FDF/CIF/MOL 구조 import 실패 시 기존 scene이 부분 변경되지 않는가.
- export XSF/CIF/MOL은 단일 current structure 조건과 warning popup을 유지하는가.
- VSCode export는 `window.vscodeApi.postMessage({ type: "exportFile", fileName, content })` 우선 경로를 쓰는가.
- browser export fallback은 Blob download로 동작하는가.
- integrate XSF는 `/api/integrate-xsf`와 parent/opener `postMessage` 경로를 확인했는가.

### 22.8 Viewer/UI Smoke 체크리스트

- `/workbench` 접속 후 console에 `VtkModule runtime initialized.`와 `VtkModule instance initialized.`가 출력되는가.
- canvas가 viewport 전체를 채우고 resize 후 render area가 깨지지 않는가.
- WebGL2 생성 실패 시 WebGL1 fallback 또는 오류 메시지가 예상대로 동작하는가.
- main menu의 File/Build/Edit/Data/Measurement/Utilities 항목이 열리는가.
- window open/close, focus request, layout preset, dockspace가 정상 동작하는가.
- About dialog와 progress popup이 표시/해제되는가.
- font/icon glyph가 깨지지 않는가.
- Model Tree에서 structure/atom/bond/unit cell/measurement visibility toggle이 반영되는가.

### 22.9 Feature별 Smoke 체크리스트

| Feature | 확인 항목 |
| --- | --- |
| Viewer | camera reset, projection, background, orientation axes, picker |
| Build | Bravais lattice 생성, manual atom/cell build, builder section 전환 |
| Edit | atom edit, bond edit, cell edit, selection 반영 |
| File | structure import, mesh import, export, integrate, progress/error popup |
| Mesh | tree snapshot, edge/face/volume visibility, color/opacity, group visibility |
| Data | charge density viewer, simple/advanced view, slice viewer, magnetization arrows |
| Measurement | distance/angle/dihedral/center mode, drag selection, overlay delete/visibility |
| Utilities/BZ | BZ mode enter/exit, special point table, Data/Measurement suppression restore |
| Settings/Window | font size, theme/setting persistence, initial layout |

### 22.10 Cross-feature State 체크리스트

- structure 삭제 시 atom, bond, unit cell, mesh, grid, measurement, BZ 상태가 함께 정리되는가.
- Data grid visibility와 BZ mode suppression/restore가 충돌하지 않는가.
- Measurement overlay visibility와 BZ mode suppression/restore가 충돌하지 않는가.
- current structure id가 바뀔 때 Build/Edit/Data/Measurement UI context가 갱신되는가.
- File import로 scene을 replace할 때 rollback/failure path가 기존 scene을 보존하는가.
- viewer render request가 scene mutation 이후 누락되지 않는가.

### 22.11 Parser/Grid 체크리스트

- parser가 scene mutation 없이 result만 반환하는가.
- `success == false`와 `errorMessage`가 모든 실패 경로에 설정되는가.
- atom coordinate가 Cartesian으로 정규화되는가.
- cell vector, grid dimension, values count validation이 있는가.
- CHGCAR는 `PeriodicPoint`, XSF `DATAGRID_3D`는 `CellCentered` convention을 유지하는가.
- downsample grid의 endpoint convention이 renderer 계산과 맞는가.
- large file progress callback이 UI progress popup과 충돌하지 않는가.

### 22.12 Web/Deploy 체크리스트

- `next.config.ts`의 COOP/COEP header가 유지되는가.
- `/wasm` resource가 올바른 cache/header로 응답하는가.
- Docker image build 전에 `build-wasm-output/web` 세 파일이 존재하는가.
- `.dockerignore`가 필요한 web artifact를 제외하지 않는가.
- production image에서 `/`, `/workbench`, `/api/health`, `/wasm/VTK-Workbench.js`가 정상 응답하는가.
- `server.js`가 standalone runtime에서 실행되고 SharedArrayBuffer 관련 header를 보강하는가.
- 배포 tag가 README, package script, Docker command와 일치하는가.

HTTP smoke 예시는 다음과 같다.

```powershell
curl.exe -I http://localhost:3000/
curl.exe -I http://localhost:3000/workbench
curl.exe -I http://localhost:3000/wasm/VTK-Workbench.js
curl.exe -I http://localhost:3000/wasm/VTK-Workbench.wasm
curl.exe http://localhost:3000/api/health
```

### 22.13 Release 전 확인 항목

- version/tag가 README, Docker image tag, 배포 문서에서 일치하는가.
- web/vscode artifact가 모두 현재 `src` 기준으로 다시 빌드되었는가.
- About dialog 또는 build profile 표시 문자열을 갱신해야 하는 경우 반영했는가.
- dependency archive 또는 Docker builder image 변경이 있으면 README에 반영했는가.
- 수동 smoke 결과와 알려진 제한 사항을 문서에 남겼는가.
- public API 변경이 있으면 downstream host, VSCode extension, Liferay integration 담당자에게 전달했는가.

### 22.14 요약

Phase 12 이후의 변경 검증은 단순 compile 여부보다 boundary와 host contract 보존이 중요하다. feature-local 코드 변경은 해당 feature의 domain/application/UI 흐름을 확인하고, VTK/WASM/File/Host에 닿는 변경은 web/vscode artifact, Next route, Docker 배포, 수동 UI smoke까지 넓혀서 확인한다.

이 체크리스트의 핵심은 "어떤 층을 바꿨는가"에 따라 검증 범위를 조절하는 것이다. domain 계산만 고쳤다면 작게 확인하고, public host 계약을 건드렸다면 artifact와 외부 통합까지 확인해야 한다.
