# CrystalViewer Project Code Guide

이 문서는 다른 개발자가 CrystalViewer 프로젝트의 C++/WASM 코드 구조를 빠르게 파악할 수 있도록 작성한다. 분석 기준은 최신 소스 폴더인 `src/`이며, `main.cpp`를 시작점으로 실제 실행 흐름과 의존관계를 따라 내려가는 순서를 사용한다.

## 목차

1. [빌드 기준 확인](#1-빌드-기준-확인)
   - 코드파일: `CMakeLists.txt`, `Dependency.cmake`, `build-wasm-windows.bat`, `build-wasm-linux.sh`
   - 보조 파일: `Dockerfile.build`, `Dockerfile.deploy`, `.dockerignore`, `package.json`, `next.config.ts`, `tsconfig.json`, `server.js`
2. [진입점 분석](#2-진입점-분석)
   - 코드파일: `src/main.cpp`
   - 직접 의존성: `src/app.h`, `src/font_manager.h`, `src/mesh_manager.h`
   - 보조 파일: `src/macro/singleton_macro.h`, `src/config/log_config.h`, `src/mesh.h`, `src/lcrs_tree.h`, `src/common/colormap.h`, `src/enum/*.h`, `src/icon/*.h`
3. [앱 오케스트레이터 분석](#3-앱-오케스트레이터-분석)
   - 코드파일: `src/app.h`, `src/app.cpp`
   - 연결 파일: `src/vtk_viewer.*`, `src/model_tree.*`, `src/mesh_detail.*`, `src/mesh_group_detail.*`, `src/file_loader.*`, `src/atoms/atoms_template.*`
   - 보조 파일: `src/font_manager.*`, `src/test_window.*`, `src/enum/app_enums.h`, `src/config/log_config.h`
4. [싱글턴/공통 기반 확인](#4-싱글턴공통-기반-확인)
   - 코드파일: `src/macro/singleton_macro.h`, `src/macro/ptr_macro.h`, `src/config/log_config.h`
   - 공통 유틸: `src/common/string_utils.*`, `src/common/colormap.*`
   - 공통 enum: `src/enum/app_enums.h`, `src/enum/font_icon_enums.h`, `src/enum/mesh_group_enum.h`, `src/enum/toolbar_enums.h`, `src/enum/tree_enums.h`, `src/enum/viewer_enums.h`
   - 보조 파일: `src/icon/*.h`
5. [렌더링 축 분석](#5-렌더링-축-분석)
   - 코드파일: `src/vtk_viewer.h`, `src/vtk_viewer.cpp`, `src/mouse_interactor_style.*`
   - Viewer UI/리소스: `src/toolbar.*`, `src/texture.*`, `src/image.*`
   - Atoms 렌더링: `src/atoms/infrastructure/vtk_renderer.*`, `src/atoms/infrastructure/bond_renderer.*`, `src/atoms/infrastructure/charge_density_renderer.*`, `src/atoms/infrastructure/magnetization_arrow_renderer.*`, `src/atoms/infrastructure/bz_plot_layer.*`
   - 보조 파일: `src/atoms/infrastructure/slice_renderer.h`, `src/atoms/infrastructure/rho_file_parser.h`, `src/common/colormap.*`, `src/enum/viewer_enums.h`, `src/enum/toolbar_enums.h`
6. [Mesh 데이터 축 분석](#6-mesh-데이터-축-분석)
   - 코드파일: `src/mesh_manager.h`, `src/mesh_manager.cpp`, `src/mesh.h`, `src/mesh.cpp`, `src/lcrs_tree.h`, `src/lcrs_tree.cpp`
   - Mesh 보조 파일: `src/mesh_group.*`, `src/mesh_detail.*`, `src/mesh_group_detail.*`
   - 연결 파일: `src/vtk_viewer.*`, `src/common/colormap.*`, `src/enum/mesh_group_enum.h`, `src/enum/tree_enums.h`, `src/enum/viewer_enums.h`
7. [UI 표시 축 분석](#7-ui-표시-축-분석)
   - 코드파일: `src/model_tree.*`, `src/mesh_detail.*`, `src/mesh_group_detail.*`, `src/toolbar.*`
   - 공통 UI/테스트: `src/custom_ui.*`, `src/test_window.*`, `src/font_manager.*`, `src/icon/*.h`
   - Atoms UI: `src/atoms/ui/atom_editor_ui.*`, `src/atoms/ui/bond_ui.*`, `src/atoms/ui/bravais_lattice_ui.*`, `src/atoms/ui/bz_plot_ui.*`, `src/atoms/ui/cell_info_ui.*`, `src/atoms/ui/charge_density_ui.*`, `src/atoms/ui/periodic_table_ui.*`, `src/atoms/ui/ui_color_utils.h`
   - 참고 파일: `src/atoms/ui/atoms_template_main_window_ui.*` (현재 `CMakeLists.txt`에서는 주석 처리된 파일)
8. [파일 로딩 파이프라인 분석](#8-파일-로딩-파이프라인-분석)
   - 코드파일: `src/file_loader.h`, `src/file_loader.cpp`, `src/unv_reader.*`, `src/bind_function.cpp`
   - Atoms 파일 I/O: `src/atoms/infrastructure/file_io_manager.*`, `src/atoms/infrastructure/chgcar_parser.*`, `src/atoms/infrastructure/poscar_parser.*`, `src/atoms/infrastructure/vasp_structure_parser.*`, `src/atoms/infrastructure/fdf_structure_parser.*`, `src/atoms/infrastructure/rho_file_parser.h`, `src/atoms/infrastructure/grid_coordinate_convention.h`
   - Web 연동 보조: `app/api/fetch-file/route.ts`, `app/api/integrate-xsf/route.ts`, `types/vtk.d.ts`, `app/workbench/page.tsx`, `components/LiferayIntegrateButton.tsx`
9. [Atoms 기능 총괄 분석](#9-atoms-기능-총괄-분석)
   - 코드파일: `src/atoms/atoms_template.h`, `src/atoms/atoms_template.cpp`
   - 연결 파일: `src/atoms/domain/*`, `src/atoms/infrastructure/*`, `src/atoms/ui/*`
   - 보조/legacy 후보: `src/atoms_template_bravais_lattice.cpp`, `src/atoms_template_periodic_table.cpp`, `src/atoms/ui/atoms_template_main_window_ui.*`
10. [atoms Domain 계층 분석](#10-atoms-domain-계층-분석)
    - Atom/Bond/Cell: `src/atoms/domain/atom_manager.*`, `src/atoms/domain/bond_manager.*`, `src/atoms/domain/cell_manager.*`, `src/atoms/domain/color.h`
    - Structure/Crystallography: `src/atoms/domain/crystal_structure.*`, `src/atoms/domain/crystal_system.*`, `src/atoms/domain/bz_plot.*`, `src/atoms/domain/special_points.h`
    - Data/Support: `src/atoms/domain/charge_density.*`, `src/atoms/domain/element_database.*`, `src/atoms/domain/surrounding_atom_manager.*`
11. [atoms Infrastructure 계층 분석](#11-atoms-infrastructure-계층-분석)
    - 렌더링/업데이트: `src/atoms/infrastructure/batch_update_system.*`, `src/atoms/infrastructure/vtk_renderer.*`, `src/atoms/infrastructure/bond_renderer.*`, `src/atoms/infrastructure/bz_plot_layer.*`
    - Charge density/field rendering: `src/atoms/infrastructure/charge_density_renderer.*`, `src/atoms/infrastructure/magnetization_arrow_renderer.*`, `src/atoms/infrastructure/slice_renderer.h`
    - 파일 I/O와 parser: `src/atoms/infrastructure/file_io_manager.*`, `src/atoms/infrastructure/chgcar_parser.*`, `src/atoms/infrastructure/poscar_parser.*`, `src/atoms/infrastructure/vasp_structure_parser.*`, `src/atoms/infrastructure/fdf_structure_parser.*`, `src/atoms/infrastructure/grid_coordinate_convention.h`, `src/atoms/infrastructure/rho_file_parser.h`
12. [atoms UI 계층 분석](#12-atoms-ui-계층-분석)
    - 편집/생성 UI: `src/atoms/ui/atom_editor_ui.*`, `src/atoms/ui/bond_ui.*`, `src/atoms/ui/bravais_lattice_ui.*`, `src/atoms/ui/periodic_table_ui.*`, `src/atoms/ui/cell_info_ui.*`
    - 분석/시각화 UI: `src/atoms/ui/bz_plot_ui.*`, `src/atoms/ui/charge_density_ui.*`
    - 공통/비활성 후보: `src/atoms/ui/ui_color_utils.h`, `src/atoms/ui/atoms_template_main_window_ui.*`
13. [Web/Next.js 통합 계층 분석](#13-webnextjs-통합-계층-분석)
    - App Router: `app/layout.tsx`, `app/page.tsx`, `app/workbench/page.tsx`, `app/globals.css`
    - API Routes: `app/api/fetch-file/route.ts`, `app/api/health/route.ts`, `app/api/integrate-xsf/route.ts`
    - Components/Utils: `components/LiferayIntegrateButton.tsx`, `components/ui/button.tsx`, `components/ui/navigation-menu.tsx`, `lib/utils.ts`, `types/vtk.d.ts`
    - 설정/배포: `package.json`, `next.config.ts`, `tsconfig.json`, `tailwind.config.ts`, `postcss.config.mjs`, `eslint.config.mjs`, `components.json`, `server.js`, `Dockerfile.deploy`

## 코드파일 설명 공통 양식

각 Chapter에서 개별 코드파일을 설명할 때는 아래 양식을 기본으로 사용한다. 파일 성격에 따라 일부 항목은 간략화할 수 있지만, `분석 주안점`, `직접 의존성`, `책임 범위`, `실행 흐름`, `요약`은 가능한 한 유지한다.

**파일명:** `src/path/to/file.cpp`

### N.1 분석 주안점

- 이 파일이 프로젝트 전체 흐름에서 어떤 위치에 있는지 설명한다.
- 이 파일을 읽기 전에 알아야 할 전제나 선행 분석 파일을 적는다.
- 반드시 추적해야 하는 핵심 클래스, 함수, 상태 변수를 정리한다.
- 세부 구현보다 먼저 파악해야 할 큰 흐름을 적는다.

### N.2 직접 의존성

`#include` 구문으로 직접 연결된 모듈을 내부 의존성과 외부 의존성으로 나누어 설명한다.

| include | 구분 | 역할 | 이 파일에서 필요한 이유 |
| --- | --- | --- | --- |
| `app.h` | 내부 | 앱 전체 오케스트레이터 | 렌더링 흐름을 `App`으로 위임하기 위해 사용 |
| `<GLFW/glfw3.h>` | 외부 | GLFW window/context | WebGL/OpenGL 컨텍스트 생성을 위해 사용 |

의존성 설명 시 단순 타입 참조인지, 실제 객체 생성이나 런타임 동작을 유발하는지 구분한다. 순환 참조나 결합도가 큰 지점이 있으면 함께 기록한다.

### N.3 책임 범위

이 파일이 담당하는 역할과 담당하지 않는 역할을 함께 적는다.

| 구분 | 내용 |
| --- | --- |
| 담당하는 것 | 이 파일이 직접 수행하는 초기화, 렌더링, 데이터 관리, UI 처리 등을 적는다. |
| 담당하지 않는 것 | 다른 파일이나 계층에 위임하는 기능을 적는다. |
| 분리/개선 후보 | 책임이 과도하게 섞인 부분이나 추후 리팩터링 후보를 적는다. |

### N.4 코드 구조

파일 내부를 구조 단위로 나누어 설명한다.

| 단위 | 종류 | 역할 |
| --- | --- | --- |
| `App` | class | 앱 전체 UI와 렌더링 호출을 조율 |
| `LayoutPreset` | enum class | DockSpace 레이아웃 preset |
| `Render()` | member function | 매 프레임 렌더링 진입점 |

구조 단위는 class, struct, enum, namespace-local helper, static function, public/private method 등으로 나눈다.

### N.5 실행 흐름

초기화 흐름, 프레임 단위 호출, 사용자 상호작용, 다른 모듈과의 상호작용을 구분해서 설명한다.

```text
초기화 흐름
-> 주요 객체 생성
-> 리소스 준비
-> main loop 또는 호출 대기

프레임/실행 흐름
-> public 진입 함수
-> 내부 helper 호출
-> 다른 모듈로 위임
```

필요하면 호출 방향을 표로 정리한다.

| 상호작용 대상 | 방향 | 설명 |
| --- | --- | --- |
| `App -> VtkViewer` | 호출 | Viewer 창 렌더링 |
| `MeshManager -> VtkViewer` | 호출 | Mesh actor/volume 등록 |

### N.6 데이터 구조와 상태

전역 변수, static 변수, 멤버 변수, 주요 지역 변수, container 타입을 설명한다.

| 이름 | 타입 | 역할 | 수명/소유권 |
| --- | --- | --- | --- |
| `m_IdToMeshMap` | `std::unordered_map<int32_t, MeshUPtr>` | Mesh id와 Mesh 객체 매핑 | Mesh 객체의 실제 소유자 |
| `m_bShowVtkViewer` | `bool` | Viewer 창 표시 여부 | `App` 생명주기 동안 유지 |

VTK actor/volume, GPU 리소스, thread, 대용량 buffer, WASM memory와 관련된 데이터는 성능상 주의점도 함께 적는다.

### N.7 오류 처리와 주의점

- 실패 시 return 경로를 정리한다.
- `assert`, null pointer check, 예외 처리 패턴을 적는다.
- 초기화 순서에 민감한 부분을 기록한다.
- Emscripten, ImGui, VTK, thread, 파일 I/O와 관련된 주의점을 적는다.
- 분석 대상 파일이 실제 빌드 기준(`CMakeLists.txt`, build script, 조건부 compile definition)에 포함되는지 확인한다.
- 헤더에 선언만 있고 `.cpp` 또는 inline 구현이 없는 함수, `.cpp`는 있지만 빌드 목록에서 빠진 파일, include는 되지만 실제 객체 사용이 없는 skeleton/legacy 파일을 기록한다.
- 호출 흔적이 없는 public/private 함수는 `src/` 내부뿐 아니라 프로젝트 루트 전체에서 참조를 확인하고, 제거 후보인지 향후 API 후보인지 구분한다.

예시:

```text
`FontManager::Instance()`는 반드시 `ImGui::CreateContext()` 이후 호출되어야 한다.
그 전에 호출하면 `ImGui::GetIO()` 접근이 유효하지 않다.

`some_feature.h`에 선언된 `DoSomething()`이 `some_feature.cpp`에 구현되어 있지 않다면,
현재 호출이 없더라도 향후 호출 시 link error가 발생할 수 있으므로 불완전 요소로 기록한다.
```

### N.8 변경 시 체크리스트

이 파일을 수정할 때 함께 확인해야 하는 파일과 실행 경로를 적는다.

- 함께 수정해야 할 가능성이 높은 파일
- 변경 후 확인할 빌드 타깃
- UI 상태 저장/복원 영향
- 렌더링 또는 파일 로딩 side effect
- Web/WASM 환경에서만 발생할 수 있는 차이

### N.9 요약

마지막에는 5~7줄 정도로 이 파일의 핵심만 정리한다.

```text
- 이 파일의 프로젝트 내 위치
- 가장 중요한 public 진입점
- 직접 관리하는 상태
- 다른 모듈로 위임하는 기능
- 수정 시 가장 조심해야 할 점
```

## 1. 빌드 기준 확인

코드 분석을 시작하기 전에 가장 먼저 확인해야 할 것은 "어떤 소스 폴더가 실제 빌드에 사용되는가"이다. 이 프로젝트에는 현재 `src/` 외에도 과거 스냅샷으로 보이는 `src_260617_0.0.3/`, `src_260706_0.0.4/`가 함께 존재한다. 따라서 파일 이름만 보고 분석하면 최신 소스가 아닌 과거 소스를 기준으로 판단할 수 있다.

현재 분석 기준은 다음과 같다.

```text
CrystalViewer-master/
├─ src/                  최신 분석 기준 소스
├─ src_260617_0.0.3/     이전 버전 스냅샷
├─ src_260706_0.0.4/     이전 버전 스냅샷
├─ CMakeLists.txt
├─ Dependency.cmake
├─ build-wasm-windows.bat
└─ build-wasm-linux.sh
```

### 1.1 Windows 환경에서 빌드 커맨드 입력 순서

Windows에서는 `build-wasm-windows.bat`를 실행하기 전에 환경변수로 `SRC_DIR`과 `BUILD_TARGET`을 지정할 수 있다. 따라서 스크립트 내부의 기본 `SRC_DIR` 값보다, 실행 시점에 개발자가 어떤 값을 지정했는지가 더 중요하다.

PowerShell 기준 실행 예시는 다음과 같다.

```powershell
cd C:\Users\user\Downloads\CrystalViewer-master
$env:SRC_DIR = "src"
$env:BUILD_TARGET = "vscode"
.\build-wasm-windows.bat
```

`cmd.exe` 기준으로는 다음처럼 실행할 수 있다.

```bat
cd C:\Users\user\Downloads\CrystalViewer-master
set SRC_DIR=src
set BUILD_TARGET=vscode
build-wasm-windows.bat
```

`SRC_DIR`에는 빌드할 소스 폴더명을 지정한다.

```text
SRC_DIR=src                  최신 분석 기준 소스
SRC_DIR=src_260706_0.0.4     이전 버전 스냅샷
SRC_DIR=src_260617_0.0.3     이전 버전 스냅샷
```

`BUILD_TARGET`은 다음 두 값을 사용할 수 있다.

```text
BUILD_TARGET=vscode  -> VSCode/WebView 확장용 빌드
BUILD_TARGET=web     -> 일반 웹 배포용 빌드
```

예를 들어 최신 `src/`를 일반 웹 배포용으로 빌드하려면 PowerShell에서 다음처럼 입력한다.

```powershell
$env:SRC_DIR = "src"
$env:BUILD_TARGET = "web"
.\build-wasm-windows.bat
```

빌드 결과물은 다음 위치에 생성된다.

```text
build-wasm-output\<BUILD_TARGET>\VTK-Workbench.js
build-wasm-output\<BUILD_TARGET>\VTK-Workbench.wasm
build-wasm-output\<BUILD_TARGET>\VTK-Workbench.data
```

정리하면 Windows 환경에서는 다음 순서로 확인하면 된다.

```text
1. 프로젝트 루트로 이동한다.
2. SRC_DIR에 분석/빌드할 소스 폴더를 지정한다.
3. BUILD_TARGET에 vscode 또는 web을 지정한다.
4. build-wasm-windows.bat를 실행한다.
5. build-wasm-output/<target>/ 결과물을 확인한다.
```

### 1.2 Linux 환경에서 빌드 커맨드 입력 순서

Linux에서도 `build-wasm-linux.sh` 실행 전에 환경변수로 `SRC_DIR`과 `BUILD_TARGET`을 지정할 수 있다. 따라서 스크립트 내부의 기본값은 fallback일 뿐이며, 실제 빌드 기준은 실행 커맨드에서 지정한 환경변수로 컨트롤하는 것이 가장 명확하다.

기본 실행 예시는 다음과 같다.

```sh
cd /path/to/CrystalViewer-master
SRC_DIR=src BUILD_TARGET=vscode ./build-wasm-linux.sh
```

일반 웹 배포용으로 빌드하려면 다음처럼 입력한다.

```sh
SRC_DIR=src BUILD_TARGET=web ./build-wasm-linux.sh
```

환경변수를 미리 export한 뒤 실행해도 된다.

```sh
cd /path/to/CrystalViewer-master
export SRC_DIR=src
export BUILD_TARGET=vscode
./build-wasm-linux.sh
```

`SRC_DIR`은 빌드할 소스 폴더를 의미한다.

```text
SRC_DIR=src                  최신 분석 기준 소스
SRC_DIR=src_260706_0.0.4     이전 버전 스냅샷
SRC_DIR=src_260617_0.0.3     이전 버전 스냅샷
```

`BUILD_TARGET`은 Windows와 동일하게 다음 두 값을 사용한다.

```text
BUILD_TARGET=vscode  -> VSCode/WebView 확장용 빌드
BUILD_TARGET=web     -> 일반 웹 배포용 빌드
```

빌드 결과물은 다음 위치에 생성된다.

```text
build-wasm-output/<BUILD_TARGET>/VTK-Workbench.js
build-wasm-output/<BUILD_TARGET>/VTK-Workbench.wasm
build-wasm-output/<BUILD_TARGET>/VTK-Workbench.data
```

정리하면 Linux 환경에서는 다음 순서로 확인하면 된다.

```text
1. 프로젝트 루트로 이동한다.
2. 실행 커맨드 앞에 SRC_DIR과 BUILD_TARGET을 명시한다.
3. build-wasm-linux.sh를 실행한다.
4. build-wasm-output/<target>/ 결과물을 확인한다.
```

이 방식으로 실행하면 Windows와 Linux 모두 동일하게 `SRC_DIR=src`를 명시하여 최신 소스 기준 빌드를 재현할 수 있다.

### 1.3 Windows WASM 빌드 이후 Docker 배포 확인

`build-wasm-windows.bat` 실행 후 Next.js 배포 이미지를 만들려면 `BUILD_TARGET=web` 산출물이 먼저 준비되어 있어야 한다. `Dockerfile.deploy`는 WASM을 새로 컴파일하지 않고 `build-wasm-output/web/` 아래의 세 파일을 이미지 내부 `/app/public/wasm/`으로 복사한다.

전제 조건은 다음과 같다.

```text
build-wasm-output/web/
├─ VTK-Workbench.js
├─ VTK-Workbench.wasm
└─ VTK-Workbench.data
```

Windows PowerShell 기준으로는 다음 순서로 실행한다.

```powershell
cd C:\Users\user\Downloads\CrystalViewer-master
$env:SRC_DIR = "src"
$env:BUILD_TARGET = "web"
.\build-wasm-windows.bat
docker build --network host -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

빌드 로그를 자세히 확인해야 하면 이미지 빌드 단계에 다음 옵션을 함께 사용한다.

```powershell
docker build --network host --no-cache --progress=plain -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
```

`--network host`는 Docker Desktop 기본 bridge 네트워크에서 외부 HTTPS 접근이 막히는 환경을 우회하기 위한 옵션이다. WASM 빌드 컨테이너가 GitHub 의존성 clone 단계에서 실패했던 환경이라면, Next.js 배포 이미지 빌드 중 `npm install` 같은 외부 네트워크 접근도 같은 문제를 만날 수 있으므로 Docker 이미지 빌드 명령에도 이 옵션을 명시한다.

컨테이너가 실행되면 브라우저에서 다음 주소를 확인한다.

```text
http://localhost:3000
http://localhost:3000/workbench
```

`/` 경로는 `/workbench`로 redirect된다. 실행 중 로그와 종료 명령은 다음과 같다.

```powershell
docker logs -f crystalviewer-test
docker stop crystalviewer-test
```

### 1.4 CMake의 소스 경로 해석

`CMakeLists.txt`의 `add_executable()`은 다음과 같은 형식으로 소스 파일을 나열한다.

```cmake
add_executable(${PROJECT_NAME}
  webassembly/src/main.cpp
  webassembly/src/app.cpp
  webassembly/src/vtk_viewer.cpp
  ...
)
```

겉으로 보면 `webassembly/src/`가 실제 저장소 경로처럼 보이지만, 이 경로는 Docker 마운트 이후의 컨테이너 내부 경로를 전제로 한다. 로컬의 `src/`는 빌드 시 `/work/webassembly/src`로 연결된다.

따라서 개발자가 로컬에서 코드를 읽을 때는 다음 방식으로 대응시켜 보면 된다.

```text
CMakeLists.txt의 webassembly/src/app.cpp
  == 로컬 저장소의 src/app.cpp

CMakeLists.txt의 webassembly/src/atoms/atoms_template.cpp
  == 로컬 저장소의 src/atoms/atoms_template.cpp
```

### 1.5 빌드 타깃과 런타임 성격

빌드 타깃은 크게 `vscode`와 `web` 두 가지로 나뉜다.

```text
BUILD_TARGET=vscode  -> WB_USE_PTHREADS=OFF, WB_VSCODE_EXTENSION=1
BUILD_TARGET=web     -> WB_USE_PTHREADS=ON,  WB_VSCODE_EXTENSION=0
```

이 설정은 `main.cpp`의 resize 처리, Emscripten export 옵션, pthread 사용 여부에 영향을 준다. 특히 `WB_VSCODE_EXTENSION`이 켜진 경우 `main.cpp` 안의 `onBrowserResize()` 함수가 활성화된다.

### 1.6 이 장에서 기억할 핵심

코드 분석을 시작할 때는 다음 세 가지를 먼저 고정한다.

```text
1. 분석 대상 소스 폴더는 src/이다.
2. CMake의 webassembly/src/* 경로는 Docker 내부 마운트 경로이다.
3. Windows/Linux 모두 실행 커맨드에서 SRC_DIR=src를 명시하면 최신 소스 기준 빌드를 재현할 수 있다.
4. Next.js 배포 이미지는 build-wasm-output/web 산출물을 포함하므로, Docker 배포 전에는 BUILD_TARGET=web 빌드 결과를 먼저 확인한다.
5. Docker Desktop 기본 네트워크에서 외부 HTTPS가 막히는 환경에서는 WASM 빌드 컨테이너와 Docker 이미지 빌드 명령에 --network host를 명시한다.
```

이 기준을 세워두면 이후 `main.cpp`, `app.cpp`, `atoms_template.cpp`를 읽을 때 "내가 보고 있는 파일이 실제 빌드되는 파일인가"라는 혼선을 줄일 수 있다.

## 2. 진입점 분석

**파일명:** `src/main.cpp`

### 2.1 분석 주안점

`src/main.cpp`는 CrystalViewer WASM 애플리케이션의 실행 진입점이다. 이 파일을 분석할 때는 세부 기능 구현보다 런타임 초기화 순서와 제어권 위임 구조를 먼저 봐야 한다.

핵심 질문은 다음과 같다.

```text
1. 어떤 순서로 App, MeshManager, FontManager 싱글턴이 생성되는가?
2. GLFW window와 ImGui context는 언제 만들어지는가?
3. Emscripten main loop는 어떤 형태로 등록되는가?
4. 매 프레임 실제 렌더링은 어느 객체로 위임되는가?
```

이 파일의 가장 중요한 결론은 `main.cpp`가 도메인 기능을 직접 처리하지 않고, 프레임마다 `App::Render()`로 제어권을 넘긴다는 점이다.

### 2.2 직접 의존성

`main.cpp`는 내부 프로젝트 모듈 세 개와 외부 런타임/렌더링 라이브러리를 직접 include한다.

| include | 구분 | 역할 | 이 파일에서 필요한 이유 |
| --- | --- | --- | --- |
| `"app.h"` | 내부 | 앱 전체 오케스트레이터 | 앱 초기화, 스타일 설정, ImGui 창 초기화, 매 프레임 렌더링 위임 |
| `"font_manager.h"` | 내부 | ImGui 폰트/아이콘 관리자 | ImGui context 생성 후 폰트 atlas를 구성하기 위해 사용 |
| `"mesh_manager.h"` | 내부 | Mesh 데이터 관리자 | Mesh tree root와 Mesh 관리 싱글턴을 조기 초기화 |
| `<GLFW/glfw3.h>` | 외부 | GLFW window/context | WebGL/OpenGL context 기반 window 생성 |
| `<imgui_impl_glfw.h>` | 외부 | ImGui GLFW backend | ImGui 입력 이벤트를 GLFW와 연결 |
| `<imgui_impl_opengl3.h>` | 외부 | ImGui OpenGL backend | ImGui draw data를 OpenGL ES/WebGL로 렌더링 |
| `<emscripten/emscripten.h>` | 외부 | Emscripten core API | WASM main loop 등록, exported function 유지 |
| `<emscripten/html5.h>` | 외부 | Emscripten HTML5 API | canvas 크기 조회와 브라우저 환경 연동 |
| `<functional>` | 표준 | callback 저장 | Emscripten main loop callback을 `std::function<void()>`로 보관 |

의존성 해석에서 특히 중요한 점은 `FontManager::Instance()`가 반드시 `ImGui::CreateContext()` 이후 호출되어야 한다는 것이다. `FontManager`는 생성자에서 `ImGui::GetIO()`와 font atlas에 접근한다.

### 2.3 책임 범위

| 구분 | 내용 |
| --- | --- |
| 담당하는 것 | GLFW 초기화, WebGL/OpenGL context 생성, ImGui context/backend 초기화, 기본 싱글턴 생성, Emscripten main loop 등록, 종료 시 backend 정리 |
| 담당하지 않는 것 | 메뉴 구성, DockSpace 구성, Viewer 렌더링, Mesh 조작, 파일 로딩, Atoms 도메인 처리, 각 ImGui 창 내부 구현 |
| 분리/개선 후보 | resize 처리와 main bootstrap 코드가 같은 파일에 있으므로, VSCode/WebView 전용 resize bridge가 커지면 별도 모듈로 분리 가능 |

`main.cpp`는 프로젝트의 "부트스트랩 파일"이다. 기능을 구현하는 곳이 아니라 기능을 실행할 수 있는 환경을 만드는 곳으로 이해하면 된다.

### 2.4 코드 구조

| 단위 | 종류 | 역할 |
| --- | --- | --- |
| `MainLoopForEmscriptenP` | file-scope static variable | Emscripten main loop에서 호출할 C++ lambda를 저장 |
| `MainLoopForEmscripten()` | file-scope static function | Emscripten C callback에서 `MainLoopForEmscriptenP()`를 호출하는 어댑터 |
| `EMSCRIPTEN_MAINLOOP_BEGIN`, `EMSCRIPTEN_MAINLOOP_END` | macro | C++ lambda 형태의 loop body를 `emscripten_set_main_loop()`에 연결 |
| `g_window` | file-scope static variable | `WB_VSCODE_EXTENSION` 빌드에서 browser resize 처리를 위해 `GLFWwindow*` 저장 |
| `onBrowserResize(int w, int h)` | exported C function | VSCode/WebView에서 canvas resize 시 GLFW/ImGui/OpenGL viewport 크기 갱신 |
| `OnGlfwError(int errorCode, const char* description)` | function | GLFW error code별 로그 출력 |
| `main(int argc, char* argv[])` | entry function | 전체 런타임 초기화, main loop 등록, 종료 처리 |

코드 구조상 `main()` 내부가 가장 중요하지만, `WB_VSCODE_EXTENSION` 조건부 블록도 빌드 타깃별 동작 차이를 만들기 때문에 함께 확인해야 한다.

### 2.5 실행 흐름

초기화 흐름은 다음 순서로 읽으면 된다.

```text
main()
-> App::Instance()
-> MeshManager::Instance()
-> glfwInit()
-> emscripten_get_canvas_element_size("#canvas", &width, &height)
-> glfwCreateWindow(width, height, "VTK-Workbench", ...)
-> glfwMakeContextCurrent(window)
-> ImGui::CreateContext()
-> FontManager::Instance()
-> app.SetInitColorStyle()
-> app.SetInitFontSize()
-> app.SetDetailedStyle()
-> ImGui_ImplGlfw_InitForOpenGL()
-> ImGui_ImplGlfw_InstallEmscriptenCallbacks()
-> ImGui_ImplOpenGL3_Init()
-> app.InitImGuiWindows()
-> emscripten_set_main_loop(...)
```

프레임 루프 내부는 다음과 같다.

```text
Emscripten frame callback
-> glfwPollEvents()
-> ImGui_ImplOpenGL3_NewFrame()
-> ImGui_ImplGlfw_NewFrame()
-> ImGui::NewFrame()
-> app.Render()
-> ImGui::Render()
-> ImGui_ImplOpenGL3_RenderDrawData()
-> ImGui::UpdatePlatformWindows()
-> ImGui::RenderPlatformWindowsDefault()
-> glfwSwapBuffers(window)
```

핵심 상호작용은 다음과 같다.

| 상호작용 대상 | 방향 | 설명 |
| --- | --- | --- |
| `main.cpp -> App` | 생성/호출 | 앱 스타일 설정, ImGui 창 초기화, 매 프레임 렌더링 위임 |
| `main.cpp -> MeshManager` | 생성 | Mesh tree root와 Mesh 관리 상태를 조기 준비 |
| `main.cpp -> FontManager` | 생성 | ImGui context 생성 후 폰트 atlas 초기화 |
| `Browser/VSCode -> onBrowserResize()` | 호출 | WebView resize 이벤트를 GLFW/ImGui/OpenGL 상태로 반영 |

### 2.6 데이터 구조와 상태

| 이름 | 타입 | 역할 | 수명/소유권 |
| --- | --- | --- | --- |
| `MainLoopForEmscriptenP` | `static std::function<void()>` | Emscripten main loop body 저장 | 파일 static, 프로그램 생명주기 동안 유지 |
| `g_window` | `static GLFWwindow*` | VSCode resize callback에서 사용할 GLFW window 포인터 | `WB_VSCODE_EXTENSION` 빌드에서만 사용, window 소유권은 GLFW |
| `app` | `App&` | 앱 오케스트레이터 싱글턴 참조 | `App::Instance()`가 소유 |
| `meshManager` | `MeshManager&` | Mesh 관리자 싱글턴 참조 | `MeshManager::Instance()`가 소유 |
| `fontManager` | `FontManager&` | 폰트 관리자 싱글턴 참조 | `FontManager::Instance()`가 소유 |
| `window` | `GLFWwindow*` | GLFW window/context | `glfwCreateWindow()`가 생성, `glfwDestroyWindow()`에서 해제 |
| `io` | `ImGuiIO&` | ImGui 전역 IO 상태 참조 | ImGui context가 소유 |
| `width`, `height` | `int` | canvas/window 크기 | `emscripten_get_canvas_element_size()`로 채움 |
| `glsl_version` | `const char*` | OpenGL ES shader version 문자열 | WebGL2 대응을 위해 `#version 300 es` 사용 |

성능/리소스 관점에서 `main.cpp`는 큰 container를 직접 소유하지 않는다. 대신 GLFW window, ImGui context, OpenGL backend처럼 전역 런타임 리소스를 생성하고 종료 시 정리한다.

### 2.7 오류 처리와 주의점

- `glfwInit()` 실패 시 `-1`을 반환한다. 다만 현재 코드는 실패 후 `glfwSetErrorCallback(OnGlfwError)`를 호출하므로, 일반적으로는 error callback을 `glfwInit()` 이전에 등록하는 편이 더 자연스럽다.
- `glfwCreateWindow()` 실패 시 에러 로그를 남기고 `glfwTerminate()` 후 종료한다.
- `FontManager::Instance()`는 반드시 `ImGui::CreateContext()` 이후 호출되어야 한다.
- `App::SetInitColorStyle()`, `App::SetInitFontSize()`는 Emscripten `EM_ASM`과 localStorage를 사용하므로 브라우저 환경 전제가 있다.
- `io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable`은 multi-viewport를 활성화한다. 브라우저/WebView 환경에서 platform window 동작이 예상과 다르면 이 설정과 backend callback을 함께 봐야 한다.
- `WB_VSCODE_EXTENSION` 빌드에서는 `onBrowserResize()`가 export되어야 하므로 CMake compile definition과 Emscripten exported function 설정을 함께 확인한다.
- 불완전 요소 검토 기준으로 `src/main.cpp`는 `CMakeLists.txt`의 `add_executable()`에 포함되어 있다. 별도 header와 구현을 맞춰야 하는 파일 구조가 아니므로 선언만 있고 구현이 없는 함수 문제는 현재 장의 대상에서는 확인되지 않는다.
- `onBrowserResize()`는 `WB_VSCODE_EXTENSION` 조건부 함수이므로 일반 web 빌드에서 호출 흔적이 없는 것은 정상이다. 다만 VSCode/WebView 빌드에서는 export 설정과 JS 호출 이름이 어긋나면 런타임 resize가 동작하지 않는다.

### 2.8 변경 시 체크리스트

- GLFW/ImGui 초기화 순서를 바꿀 때 `FontManager::Instance()` 호출 위치가 유지되는지 확인한다.
- 새로운 전역 callback을 추가할 경우 Emscripten export 설정과 C linkage 여부를 확인한다.
- `BUILD_TARGET=vscode`와 `BUILD_TARGET=web` 양쪽에서 `WB_VSCODE_EXTENSION`, `WB_USE_PTHREADS` 조건부 동작이 달라지는지 확인한다.
- ImGui backend 초기화 옵션을 바꾸면 `App::Render()`와 `VtkViewer::Render()`의 frame 흐름도 함께 점검한다.
- 종료 처리 코드를 수정할 경우 `ImGui_ImplOpenGL3_Shutdown()`, `ImGui_ImplGlfw_Shutdown()`, `ImGui::DestroyContext()`, `glfwDestroyWindow()`, `glfwTerminate()` 순서를 유지한다.

### 2.9 요약

```text
- main.cpp는 WASM 애플리케이션의 부트스트랩과 main loop 등록을 담당한다.
- 실제 기능 렌더링은 매 프레임 App::Render()로 위임된다.
- App, MeshManager, FontManager 싱글턴의 초기화 순서가 중요하다.
- FontManager는 ImGui context 생성 이후에 초기화되어야 한다.
- VSCode/WebView resize 처리는 WB_VSCODE_EXTENSION 조건부 코드로 분리되어 있다.
- 이 파일을 수정할 때는 GLFW, ImGui, Emscripten 초기화 순서와 빌드 타깃별 조건부 동작을 함께 확인해야 한다.
```

## 3. 앱 오케스트레이터 분석

**파일명:** `src/app.h`, `src/app.cpp`

### 3.1 분석 주안점

`App`은 `main.cpp`에서 매 프레임 호출되는 `App::Render()`의 주체이며, CrystalViewer의 ImGui 화면 구성을 총괄한다. 이 파일을 분석할 때는 개별 도메인 기능보다 "어떤 창을 언제 열고, 어떤 모듈의 Render를 호출하는가"에 집중해야 한다.

핵심 질문은 다음과 같다.

```text
1. App은 어떤 싱글턴들을 생성하거나 호출하는가?
2. 메뉴 클릭은 어떤 m_bShow... flag를 변경하는가?
3. 변경된 flag는 renderImGuiWindows()에서 어떤 Render() 호출로 이어지는가?
4. DockBuilder layout preset과 focus request는 어떤 상태 변수로 처리되는가?
5. 설정 저장/복원, progress popup, background color popup은 어떤 흐름으로 연결되는가?
```

`App`은 프로젝트의 UI 중심 허브이다. Mesh 계산, 원자/결합 계산, 파일 파싱, VTK actor 생성 같은 세부 기능은 다른 모듈로 위임한다.

### 3.2 직접 의존성

`app.cpp`는 여러 주요 모듈을 직접 include한다. 이 의존성 목록은 `App`이 UI orchestration 계층이라는 점을 잘 보여준다.

| include | 구분 | 역할 | 이 파일에서 필요한 이유 |
| --- | --- | --- | --- |
| `"app.h"` | 내부 | `App` 클래스 선언 | 구현 파일의 기본 헤더 |
| `"font_manager.h"` | 내부 | 폰트/아이콘 관리자 | 메뉴 아이콘, font scale, debug font icon window 처리 |
| `"file_loader.h"` | 내부 | 파일 로딩/팝업 관리자 | File 메뉴, import/export, XSF grid popup 렌더링 |
| `"vtk_viewer.h"` | 내부 | VTK Viewer 창 | Viewer 렌더링, background popup, render pause 처리 |
| `"test_window.h"` | 내부 | 테스트 창 | debug/test window 싱글턴 준비 |
| `"model_tree.h"` | 내부 | Mesh/structure tree UI | Model Tree 창 렌더링과 선택 Mesh id 조회 |
| `"mesh_detail.h"` | 내부 | Mesh 상세 UI | 선택 Mesh 상세 설정 창 렌더링 |
| `"mesh_manager.h"` | 내부 | Mesh 데이터 관리자 | 선택 Mesh 조회, Mesh group 유무 확인 |
| `"mesh_group_detail.h"` | 내부 | Mesh group 상세 UI | Mesh group detail 렌더링 |
| `"atoms/atoms_template.h"` | 내부 | Atoms 기능 총괄 | Builder/Editor/Data 관련 창과 요청 전달 |
| `<imgui.h>`, `<imgui_internal.h>` | 외부 | ImGui core/internal API | DockSpace, 메뉴, popup, DockBuilder 사용 |
| `<fstream>` | 표준 | 파일 입출력 | ImGui ini와 window visibility 설정 저장/로드 |
| `<emscripten/emscripten.h>` | 외부 | Emscripten JS bridge | IDBFS mount, localStorage 접근, fullscreen 처리 |
| `<spdlog/sinks/...>` | 외부 | logging sink | console/file logger 초기화 |

`app.h`는 `macro/singleton_macro.h`, `config/log_config.h`, `enum/app_enums.h`를 직접 include한다. 이 때문에 `App`은 싱글턴 생명주기와 logging, 앱 색상 enum에 직접 묶여 있다.

### 3.3 책임 범위

| 구분 | 내용 |
| --- | --- |
| 담당하는 것 | logger 초기화, ImGui style/font scale 설정, DockSpace/Menu 렌더링, 창 표시 flag 관리, layout preset 적용, focus request 처리, ImGui ini/window visibility 저장/로드, progress popup 관리 |
| 담당하지 않는 것 | VTK scene 내부 렌더링, Mesh 데이터 생성/삭제 세부 로직, 파일 포맷 파싱, Atoms domain 계산, 각 세부 UI 창의 내부 위젯 구성 |
| 분리/개선 후보 | `renderDockSpaceAndMenu()`가 메뉴 렌더링, layout preset, 창 표시 상태, Atoms 요청 전달을 모두 담당하므로 장기적으로 메뉴 구성/레이아웃 정책 분리 후보 |

`App`에 새 기능을 추가할 때는 "이 기능이 창을 여는 정책인가, 실제 기능 구현인가"를 먼저 구분해야 한다. 창 표시, focus, menu entry는 `App`에 둘 수 있지만 실제 데이터 처리 로직은 각 담당 모듈에 두는 것이 좋다.

### 3.4 코드 구조

| 단위 | 종류 | 역할 |
| --- | --- | --- |
| `App` | singleton class | 앱 전체 UI와 주요 창 렌더링 호출을 조율 |
| `FontSizePreset` | public enum class | Small/Medium/Large UI scale preset |
| `LayoutPreset` | private enum class | DockSpace layout preset 상태 |
| `FocusTarget` | private enum class | focus 이동 대상 창 |
| `ResetWindowLayout` | anonymous namespace struct | Reset layout에서 Viewer/패널 위치와 크기 계산 결과 |
| `parseVisibilityValue()` | anonymous namespace helper | `window_visibility.ini` 문자열 값을 bool로 변환 |
| `toUiScale()` | anonymous namespace helper | `FontSizePreset`을 float scale 값으로 변환 |
| `fontSizePresetFromInt()` | anonymous namespace helper | localStorage int 값을 `FontSizePreset`으로 변환 |
| `buildResetWindowLayout()` | anonymous namespace helper | viewport 기준 reset layout 좌표 계산 |
| `App::App()` | constructor | logger 초기화 |
| `App::~App()` | destructor | logger shutdown |
| `InitIdbfs()` | static method | `/settings`에 IDBFS mount |
| `SaveImGuiIniFile()` | static method | ImGui layout과 window visibility 저장 |
| `LoadImGuiIniFile()` | static method | ImGui layout과 window visibility 복원 |
| `SetInitColorStyle()` | method | localStorage에서 color style 초기화 |
| `SetInitFontSize()` | method | localStorage/target별 default font size 초기화 |
| `SetDetailedStyle()` | method | ImGui padding, rounding, alpha 등 세부 style 적용 |
| `InitImGuiWindows()` | method | 주요 창 싱글턴 생성 |
| `Render()` | method | 매 프레임 DockSpace/Menu와 창 렌더링 호출 |
| `renderDockSpaceAndMenu()` | private method | DockSpace, 메뉴, layout preset, window flag 변경 처리 |
| `renderImGuiWindows()` | public method | flag에 따라 실제 창별 Render 호출 |
| `renderProgressPopup()` | private method | loading progress modal 렌더링 |
| `requestFocus()` | private method | focus target을 몇 프레임 동안 예약 |

`app.h`는 상태 선언과 public API를 보여주고, `app.cpp`는 실제 메뉴/렌더링 흐름을 보여준다. 분석할 때는 `app.h`의 flag를 먼저 확인하고 `app.cpp`에서 그 flag가 어디서 변경되고 어디서 소비되는지 따라가면 좋다.

### 3.5 실행 흐름

초기화 흐름은 `main.cpp`에서 시작된다.

```text
main.cpp
-> App::Instance()
   -> App::App()
      -> initLogger()
-> ImGui context/backend 초기화
-> app.InitImGuiWindows()
   -> VtkViewer::Instance()
   -> TestWindow::Instance()
   -> ModelTree::Instance()
   -> MeshDetail::Instance()
   -> MeshGroupDetail::Instance()
   -> AtomsTemplate::Instance()
```

매 프레임 렌더링 흐름은 다음과 같다.

```text
main loop
-> app.Render()
   -> renderDockSpaceAndMenu()
      -> DockSpace window 생성
      -> pending layout preset 적용
      -> menu item 렌더링
      -> m_bShow... flag 변경
      -> AtomsTemplate/VtkViewer/FileLoader 등에 요청 전달
   -> renderImGuiWindows()
      -> m_bShow... flag 확인
      -> VtkViewer::Render()
      -> ModelTree::Render()
      -> AtomsTemplate::*Window()
      -> MeshDetail::Render()
      -> MeshGroupDetail::Render()
      -> FileLoader popup render
      -> pending focus 처리
```

대표적인 사용자 상호작용 흐름은 다음과 같다.

```text
사용자가 메뉴에서 "Charge Density Viewer" 관련 항목 클릭
-> m_bShowModelTree = true
-> m_bShowChargeDensityViewerWindow = true
-> requestFocus(FocusTarget::ChargeDensityViewer)
-> AtomsTemplate::Instance().RequestDataMenu(...)
-> renderImGuiWindows()
-> atomsTemplate.RenderChargeDensityViewerWindow(...)
-> pending focus 처리
```

모듈 간 호출 관계는 다음 표처럼 정리할 수 있다.

| 상호작용 대상 | 방향 | 설명 |
| --- | --- | --- |
| `App -> VtkViewer` | 호출 | Viewer 창, background color popup, render pause 처리 |
| `App -> ModelTree` | 호출 | Model Tree 창 렌더링과 선택 Mesh id 조회 |
| `App -> MeshDetail` | 호출 | 선택 Mesh 상세 UI 렌더링 |
| `App -> MeshGroupDetail` | 호출 | 선택 Mesh의 group detail 렌더링 |
| `App -> FileLoader` | 호출 | File 메뉴 동작, import/export popup 렌더링 |
| `App -> AtomsTemplate` | 호출 | Crystal Builder/Editor/Data 관련 창 렌더링과 section request 전달 |
| `FileLoader -> App` | 호출 | progress popup text/progress/show 상태 갱신 |

### 3.6 데이터 구조와 상태

`App`의 중요한 데이터는 대부분 UI 상태 flag와 pending request 상태이다.

| 이름 | 타입 | 역할 | 수명/소유권 |
| --- | --- | --- | --- |
| `m_ColorStyle` | `ColorStyle` | Dark/Light/Classic style 상태 | `App` 생명주기 동안 유지 |
| `m_FontSizePreset` | `FontSizePreset` | UI font scale preset | `App` 생명주기 동안 유지 |
| `m_kUiScale` | `float` | 실제 ImGui font global scale 값 | `FontSizePreset`에서 계산 |
| `m_bShowVtkViewer` | `bool` | Viewer 창 표시 여부 | 기본값 `true` |
| `m_bShowModelTree` | `bool` | Model Tree 창 표시 여부 | 메뉴/레이아웃/파일 흐름에서 변경 |
| `m_bShowPeriodicTableWindow` | `bool` | Periodic Table 창 표시 여부 | Crystal Builder UI와 연결 |
| `m_bShowCrystalTemplatesWindow` | `bool` | Crystal Templates 창 표시 여부 | Crystal Builder UI와 연결 |
| `m_bShowBrillouinZonePlotWindow` | `bool` | BZ Plot 창 표시 여부 | Utilities/Builder 메뉴와 연결 |
| `m_bShowCreatedAtomsWindow` | `bool` | Created Atoms 창 표시 여부 | Crystal Editor UI와 연결 |
| `m_bShowBondsManagementWindow` | `bool` | Bonds Management 창 표시 여부 | Crystal Editor UI와 연결 |
| `m_bShowCellInformationWindow` | `bool` | Cell Information 창 표시 여부 | Crystal Editor UI와 연결 |
| `m_bShowChargeDensityViewerWindow` | `bool` | Charge Density Viewer 창 표시 여부 | Data 메뉴와 연결 |
| `m_bShowSliceViewerWindow` | `bool` | 2D Slice Viewer 창 표시 여부 | Data 메뉴와 연결 |
| `m_bShowMagnetizationArrowViewerWindow` | `bool` | Magnetization Arrow Viewer 창 표시 여부 | Data 메뉴와 연결 |
| `m_bShowBgColorPopup` | `bool` | background color popup 표시 여부 | Settings 메뉴와 연결 |
| `m_bShowProgressPopup` | `bool` | loading progress popup 표시 여부 | `FileLoader`와 연결 |
| `m_bShowMeshDetail` | `bool` | Mesh detail 창 표시 여부 | 선택 Mesh id와 함께 사용 |
| `m_PendingLayoutPreset` | `LayoutPreset` | 적용 대기 중인 DockBuilder layout | 메뉴 버튼 클릭 후 한 프레임 이상 처리 |
| `m_PendingFocusTarget` | `FocusTarget` | focus 이동 대상 창 | `requestFocus()`에서 설정 |
| `m_PendingFocusPassesRemaining` | `int` | focus 재시도 횟수 | 창 생성/도킹 타이밍 보정 |
| `m_ResetWindowGeometryPassesRemaining` | `int` | Reset layout 강제 적용 잔여 frame 수 | reset geometry 적용 시 사용 |
| `m_Progress` | `float` | progress popup의 진행률 | `0.0f`~`1.0f` 범위 |
| `m_PopupTitle`, `m_PopupText` | `std::string` | progress popup 표시 문자열 | `FileLoader`에서 갱신 가능 |

설정 파일 경로와 key도 중요하다.

| 이름 | 값 | 역할 |
| --- | --- | --- |
| `IDBFS_MOUNT_PATH` | `"/settings"` | IDBFS mount 위치 |
| `IMGUI_SETTING_FILE_PATH` | `"/settings/imgui.ini"` | ImGui layout 저장 경로 |
| `WINDOW_SETTING_FILE_PATH` | `"/settings/window_visibility.ini"` | 창 표시 상태 저장 경로 |
| `IMGUI_STYLE_KEY` | `"App-ColorStyle"` | localStorage color style key |
| `IMGUI_FONT_SIZE_KEY` | `"App-FontSize"` | localStorage font size key |

### 3.7 오류 처리와 주의점

- `SaveImGuiIniFile()`과 `LoadImGuiIniFile()`은 `/settings` 경로가 준비되어 있다는 전제가 있다. IDBFS mount 순서와 함께 확인해야 한다.
- `LoadImGuiIniFile()`은 legacy group key(`crystal_builder`, `crystal_editor`, `advanced_view`)와 split-window key를 함께 처리한다. 새 창을 추가하면 저장/복원 양쪽을 모두 수정해야 한다.
- `renderDockSpaceAndMenu()`는 DockBuilder API와 창 표시 flag 변경이 섞여 있다. layout 관련 변경 시 window flag 변경까지 같이 봐야 한다.
- `ShowProgressPopup(true)`는 `VtkViewer::Instance().SetRenderPaused(true)`와 연결된다. 파일 로딩 중 Viewer가 멈춘 것처럼 보이면 이 경로를 확인한다.
- `renderImGuiWindows()`는 선택 Mesh id가 유효할 때만 `MeshDetail`을 렌더링한다. 선택 상태 문제는 `ModelTree::GetSelectedMeshId()`와 함께 봐야 한다.
- `requestFocus()`는 focus를 즉시 보장하지 않고 몇 프레임 동안 재시도한다. DockBuilder 직후 창 focus가 늦게 반영될 수 있다.
- `renderImGuiWindows()`가 public으로 열려 있다. 주석상 `FileLoader`에서 호출 가능하도록 변경된 흔적이 있으므로 외부 호출 여부를 확인해야 한다.
- 불완전 요소 검토 기준으로 `src/app.h`, `src/app.cpp`는 `CMakeLists.txt`의 빌드 대상에 포함되어 있다. 현재 장 대상에서는 헤더 선언만 있고 구현이 없는 함수나 `.cpp` 누락 파일은 확인되지 않는다.
- `App`에서 호출하는 `VtkViewer::RequestForcedWindowLayout()`, `RenderBgColorPopup()`, `SetPerformanceOverlayEnabled()`는 실제 호출 흐름이 있다. 따라서 5장에서 확인한 `VtkViewer` 미사용 후보와 구분해서 봐야 한다.

### 3.8 변경 시 체크리스트

- 새 창을 추가할 경우 `app.h`에 `m_bShow...` flag를 추가했는가?
- 메뉴에서 창을 열어야 한다면 `renderDockSpaceAndMenu()`에 menu item과 flag 변경을 추가했는가?
- 실제 렌더링은 `renderImGuiWindows()`에 연결했는가?
- 창 표시 상태를 저장/복원해야 한다면 `SaveImGuiIniFile()`과 `LoadImGuiIniFile()`에 key를 추가했는가?
- 메뉴 클릭 후 특정 창이 앞으로 와야 한다면 `FocusTarget`과 `requestFocus()` 처리에 추가했는가?
- layout preset이 새 창을 포함해야 한다면 DockBuilder dock window 목록과 `m_bShow...` flag 초기값을 함께 수정했는가?
- Atoms 관련 메뉴라면 `AtomsTemplate::RequestBuilderSection()`, `RequestEditorSection()`, `RequestDataMenu()` 중 필요한 요청을 함께 보냈는가?
- progress popup 동작을 수정하면 `VtkViewer::SetRenderPaused()`와 파일 로딩 thread 흐름에 영향이 없는지 확인했는가?

### 3.9 요약

```text
- App은 main.cpp 다음에 제어권을 받는 UI 중심 오케스트레이터이다.
- 핵심 진입점은 InitImGuiWindows(), Render(), renderDockSpaceAndMenu(), renderImGuiWindows()이다.
- App은 창 표시 flag, DockBuilder layout preset, focus target, progress popup 상태를 직접 관리한다.
- 실제 Viewer, Model Tree, Mesh Detail, Atoms 창, FileLoader popup 렌더링은 각 모듈로 위임한다.
- 새 UI 창을 추가할 때는 flag, 메뉴, Render 호출, 저장/복원, focus, layout preset을 함께 점검해야 한다.
- App에 도메인 계산 로직을 계속 추가하면 결합도가 커지므로 연결과 표시 제어 역할에 집중시키는 것이 좋다.
```

## 4. 싱글턴/공통 기반 확인

**파일명:** `src/macro/singleton_macro.h`, `src/macro/ptr_macro.h`, `src/config/log_config.h`, `src/common/string_utils.h`, `src/common/string_utils.cpp`, `src/common/colormap.h`, `src/common/colormap.cpp`, `src/enum/*.h`, `src/icon/*.h`

### 4.1 분석 주안점

4장은 앞 장에서 확인한 `main.cpp`와 `App`이 의존하는 공통 규약을 정리하는 단계이다. 여기서는 특정 화면이나 도메인 기능보다 프로젝트 전체에 반복 적용되는 생성 방식, 타입 이름 규칙, logging 정책, enum 계약, icon/font 리소스 계약을 먼저 파악한다.

핵심 질문은 다음과 같다.

```text
1. 싱글턴 객체는 어떤 매크로로 선언되고 언제 생성되는가?
2. 포인터 alias는 어떤 이름 규칙으로 만들어지는가?
3. logging macro의 compile-time level은 어떤 조건으로 결정되는가?
4. enum 값은 UI, 저장값, switch 문과 어떻게 연결되는가?
5. 공통 colormap과 string utility는 어느 기능 축에서 재사용되는가?
6. icon header와 FontManager의 실제 font loading 범위는 일치하는가?
```

이 장의 결론은 "공통 기반 파일은 작아 보여도 변경 영향이 넓다"는 것이다. 특히 `DECLARE_SINGLETON`, enum 순서, `SPDLOG_ACTIVE_LEVEL`, colormap preset index는 여러 장의 코드와 간접적으로 연결된다.

### 4.2 직접 의존성

공통 기반 파일은 include 깊이를 낮추기 위해 대부분 header-only 또는 작은 유틸 구조로 되어 있다. 파일별 직접 의존성은 다음과 같다.

| 파일 | 직접 의존성 | 역할 | 주의할 점 |
| --- | --- | --- | --- |
| `src/macro/singleton_macro.h` | 없음 | `DECLARE_SINGLETON(ClassName)` 매크로 제공 | 생성자/소멸자 구현은 각 `.cpp` 파일에 있어야 한다. |
| `src/macro/ptr_macro.h` | 없음 | `ClassNameUPtr`, `ClassNamePtr`, `ClassNameWPtr` alias 매크로 제공 | `std::unique_ptr`, `std::shared_ptr`, `std::weak_ptr`를 쓰지만 `<memory>`를 직접 include하지 않는다. |
| `src/config/log_config.h` | `<spdlog/spdlog.h>` | `SPDLOG_ACTIVE_LEVEL` 결정 후 spdlog macro 제공 | spdlog를 처음 include하기 전에 포함되어야 compile-time level이 의도대로 동작한다. |
| `src/common/string_utils.h` | `<string>`, `<vector>` | 문자열 trim, case 변환, split, 숫자 판별 API 선언 | namespace는 `StringUtils`이며 class가 아니다. |
| `src/common/string_utils.cpp` | `"string_utils.h"` | 문자열 유틸 구현 | `std::transform`, `std::all_of`, `::tolower`, `::isdigit` 사용에 필요한 표준 헤더 보강 후보가 있다. |
| `src/common/colormap.h` | `<array>`, `<cstddef>`, VTK forward declaration | colormap preset과 VTK 적용 API 선언 | VTK 타입은 포인터로만 노출해 include 부담을 줄인다. |
| `src/common/colormap.cpp` | VTK color/lookup table, `<algorithm>`, `<array>`, `<cmath>` | preset 보간, VTK lookup table/transfer function 적용 | VTK 객체에 직접 색상 point/table 값을 쓴다. |
| `src/enum/*.h` | 없음 | UI/렌더링/Mesh 상태를 공유 enum으로 정의 | enum 순서가 저장값이나 UI index와 연결된 경우가 있다. |
| `src/icon/*.h` | 없음 | icon font 파일명, glyph 범위, glyph 문자열 macro 제공 | generated header 성격이 강하므로 수동 수정보다 재생성 기준을 확인한다. |

대표적인 역방향 의존성은 다음과 같다.

| 공통 파일 | 주요 사용자 | 연결 의미 |
| --- | --- | --- |
| `singleton_macro.h` | `App`, `FontManager`, `MeshManager`, `ModelTree`, `VtkViewer`, `FileLoader`, `AtomsTemplate` 등 | 앱 주요 manager/window 객체의 전역 접근 패턴 |
| `ptr_macro.h` | `Mesh`, `MeshGroup`, `LcrsTree`, `Image` 등 | 소유권 타입 이름을 통일 |
| `log_config.h` | `main.cpp`, `app.cpp`, `file_loader.cpp`, `atoms_template.cpp`, atoms 하위 모듈 다수 | logging macro 사용 기준 |
| `string_utils.*` | `file_loader.cpp`, `unv_reader.cpp` | 파일 확장자 정규화, UNV line parsing |
| `colormap.*` | `mesh.cpp`, `mesh_detail.cpp`, `atoms/ui/charge_density_ui.cpp` | volume/slice/charge density 색상 preset 공유 |
| `enum/viewer_enums.h` | `vtk_viewer.*`, `toolbar.*`, `mesh.*`, `mesh_manager.*` | 카메라, display mode, projection mode 공통 계약 |
| `icon/*.h` | `font_manager.h`, `font_manager.cpp`, UI 코드의 `ICON_*` macro | ImGui icon font와 glyph 문자열 연결 |

### 4.3 책임 범위

이 장의 파일들은 대부분 "기능 구현"이 아니라 "다른 파일들이 어떤 이름과 값으로 대화하는가"를 정한다. 따라서 책임 범위도 파일별로 나누어 보면 변경 영향 범위를 더 쉽게 판단할 수 있다.

| 파일 | 담당하는 것 | 담당하지 않는 것 | 변경/분리 후보 |
| --- | --- | --- | --- |
| `src/macro/singleton_macro.h` | singleton class 선언 규약 제공. `Instance()` 함수, private 생성자/소멸자 선언, 복사/이동 금지 선언을 매크로로 생성한다. | 실제 생성자/소멸자 구현, singleton 간 초기화 순서 제어, 객체 소멸 순서 제어 | singleton 생명주기 제어가 필요해지면 명시적 init/shutdown API 또는 service registry 검토 |
| `src/macro/ptr_macro.h` | class 전방 선언과 `UPtr`/`Ptr`/`WPtr` 타입 alias 이름 규칙 제공 | 실제 객체 생성, 소유권 정책 결정, container 관리 | `<memory>` 직접 include 보강 후보. alias가 과도하게 퍼질 경우 파일별 명시 alias로 전환 검토 |
| `src/config/log_config.h` | `DEBUG_BUILD` 여부에 따른 `SPDLOG_ACTIVE_LEVEL` 설정과 spdlog macro 사용 기준 제공 | logger sink 생성, log file 경로 결정, runtime log level 변경 정책 | spdlog include 순서 의존성을 줄이려면 logging wrapper header/API 분리 검토 |
| `src/common/string_utils.h` | 문자열 유틸 API 선언. trim, case 변환, split, 숫자 판별 함수의 외부 계약을 정의한다. | 파일 포맷별 parsing 정책, encoding/locale 처리, 입력 검증 정책 | namespace/API 이름 정리, 빈 delimiter 처리 계약 명시 후보 |
| `src/common/string_utils.cpp` | `StringUtils` 함수 구현. 파일 확장자 정규화와 UNV line parsing 등에서 재사용되는 기본 문자열 처리를 수행한다. | 고급 tokenizer, CSV/구조화 파일 parser, Unicode case folding | `<algorithm>`, `<cctype>` 직접 include 보강 후보. 비 ASCII 입력이 중요해지면 별도 유틸 추가 검토 |
| `src/common/colormap.h` | colormap preset enum과 VTK 색상 적용 함수의 public API 선언 | preset stop 배열 구현, UI widget 렌더링, VTK 객체 생성/소유 | 저장값과 UI index 안정성을 위해 preset 추가 정책 문서화 후보 |
| `src/common/colormap.cpp` | preset별 색상 stop 정의, RGB 보간, `vtkLookupTable`/`vtkColorTransferFunction` 적용 구현 | volume rendering pipeline 구성, charge density 데이터 계산, Mesh scalar 값 생성 | `SampleColorMap()` 반복 호출 비용이 커지면 transfer function 재사용 API 검토 |
| `src/enum/app_enums.h` | 앱 color theme 선택값인 `ColorStyle` 정의 | 실제 ImGui style 적용, localStorage 저장/복원 구현 | enum 값이 저장값으로 쓰이므로 재정렬 대신 새 값 append 원칙 권장 |
| `src/enum/font_icon_enums.h` | `FontManager`가 사용할 icon font 종류를 `FontIcon`으로 정의 | font atlas loading, glyph range 지정, 실제 `.ttf` resource 제공 | enum과 `FontManager::load...()` 연결 상태를 함께 관리하는 registry 구조 검토 |
| `src/enum/mesh_group_enum.h` | Mesh group 종류 `NODE`, `EDGE`, `FACE`, `VOLUME` 정의 | group 생성 검증, group별 UI 표시, group 데이터 저장 | 새 group type 추가 시 `MeshGroup::GetMeshGroupTypeStr()`와 detail UI switch 동시 수정 필요 |
| `src/enum/toolbar_enums.h` | toolbar anchor 위치 기준 `Anchor` 정의 | toolbar 렌더링, docking/layout 계산, 버튼 동작 처리 | toolbar 위치가 늘어나면 enum과 layout 계산 정책을 함께 확장 |
| `src/enum/tree_enums.h` | tree node visibility 상태 `IconState` 정의 | tree node 계층 구조, 부모/자식 visibility 계산 구현 | 상태 값 추가 시 `MeshManager::GetChildrenVisibility()`와 `ModelTree` 표시 로직 점검 |
| `src/enum/viewer_enums.h` | viewer camera direction, mesh display mode, projection mode 정의 | 카메라 행렬 계산, actor property 변경, toolbar 버튼 UI | `CameraDirection` 값이 많으므로 새 방향 추가 시 switch 누락 위험 관리 필요 |
| `src/icon/*.h` | generated icon font header. font 파일명, glyph range, glyph 문자열 macro를 제공한다. | font atlas merge 실행, icon 선택 enum 관리, UI에서 어떤 icon을 쓸지 결정 | 수동 수정 대신 generator/source font 기준 관리 권장. include 범위가 넓어질 경우 compile time 영향 확인 |

정리하면 `macro/`, `config/`, `common/`, `enum/`, `icon/` 파일들은 직접 화면을 그리거나 데이터를 계산하는 파일이 아니다. 대신 앱 전체가 공유하는 생성 규약, 타입 이름, 상태 값, 리소스 상수를 정의한다. 따라서 여기서 타입 이름이나 enum 값을 바꾸면 컴파일 에러보다 런타임 UI 상태, 저장값, switch 누락 같은 형태로 문제가 나타날 수 있다.

### 4.4 코드 구조

| 파일 | 단위 | 종류 | 역할 |
| --- | --- | --- | --- |
| `src/macro/singleton_macro.h` | `DECLARE_SINGLETON(ClassName)` | macro | `Instance()` 함수와 복사/이동 금지 선언을 생성 |
| `src/macro/ptr_macro.h` | `DECLARE_PTR(ClassName)` | macro | 전방 선언과 `UPtr`/`Ptr`/`WPtr` alias 생성 |
| `src/macro/ptr_macro.h` | `DECLARE_TEMPLATE_PTR(ClassName)` | macro | template class용 pointer alias 생성 |
| `src/config/log_config.h` | `SPDLOG_ACTIVE_LEVEL` | macro | `DEBUG_BUILD` 여부에 따라 debug/info logging compile-time level 결정 |
| `src/common/string_utils.h` | `StringUtils::Trim*()` | free function declaration | leading/trailing whitespace 제거 API 선언 |
| `src/common/string_utils.cpp` | `StringUtils::Trim*()` | free function implementation | leading/trailing whitespace 제거 구현 |
| `src/common/string_utils.h` | `StringUtils::ToLower()` / `ToUpper()` | free function declaration | 문자열 대소문자 변환 API 선언 |
| `src/common/string_utils.cpp` | `StringUtils::ToLower()` / `ToUpper()` | free function implementation | 문자열을 in-place로 대소문자 변환 |
| `src/common/string_utils.h` | `StringUtils::Split()` | free function declaration | delimiter 기준 문자열 분리 API 선언 |
| `src/common/string_utils.cpp` | `StringUtils::Split()` | free function implementation | delimiter 기준 문자열 분리 구현 |
| `src/common/string_utils.h` | `StringUtils::IsNumber()` | free function declaration | 숫자 문자열 판별 API 선언 |
| `src/common/string_utils.cpp` | `StringUtils::IsNumber()` | free function implementation | 문자열이 숫자 문자만 포함하는지 확인 |
| `src/common/colormap.h` | `common::ColorMapPreset` | enum class | Grayscale, Rainbow, CoolToWarm, Viridis, Plasma preset 정의 |
| `src/common/colormap.h` | `common::kColorMapPresetCount` | `constexpr int` | UI combo와 preset index 검증에 쓰는 preset 개수 |
| `src/common/colormap.cpp` | `ColorStop` | anonymous namespace struct | colormap 보간 stop의 위치와 RGB 값을 저장 |
| `src/common/colormap.cpp` | `kGrayscaleStops`, `kRainbowStops`, `kCoolToWarmStops`, `kViridisStops`, `kPlasmaStops` | anonymous namespace `constexpr std::array` | preset별 색상 stop 정의 |
| `src/common/colormap.cpp` | `sampleStops()` | anonymous namespace template function | stop 배열을 기반으로 RGB 값을 선형 보간 |
| `src/common/colormap.cpp` | `addStopsToTransferFunction()` | anonymous namespace template function | stop 배열을 `vtkColorTransferFunction` point로 등록 |
| `src/common/colormap.h`, `src/common/colormap.cpp` | `common::EvaluateColorMap()` | free function | `0.0f`~`1.0f` 위치의 RGB 샘플 계산 |
| `src/common/colormap.h`, `src/common/colormap.cpp` | `common::ApplyColorMapToLookupTable()` | free function | `vtkLookupTable` table value 채움 |
| `src/common/colormap.h`, `src/common/colormap.cpp` | `common::ApplyColorMapToTransferFunction()` | free function | `vtkColorTransferFunction`에 preset stop을 등록 |
| `src/common/colormap.h`, `src/common/colormap.cpp` | `common::SampleColorMap()` | free function | 값/range를 받아 RGBA 샘플 반환 |
| `src/enum/app_enums.h` | `ColorStyle` | enum class | App color style 저장/선택 값 |
| `src/enum/font_icon_enums.h` | `FontIcon` | enum class | `FontManager`의 icon font 선택 key |
| `src/enum/mesh_group_enum.h` | `MeshGroupType` | enum class | NODE/EDGE/FACE/VOLUME group 분류 |
| `src/enum/toolbar_enums.h` | `Anchor` | enum class | toolbar 위치 기준 |
| `src/enum/tree_enums.h` | `IconState` | enum class | tree visibility 상태 |
| `src/enum/viewer_enums.h` | `CameraDirection` | enum class | viewer 카메라 정렬 방향 |
| `src/enum/viewer_enums.h` | `MeshDisplayMode` | enum class | wireframe/shaded/wire-shaded 표시 모드 |
| `src/enum/viewer_enums.h` | `ProjectionMode` | enum class | perspective/parallel projection 모드 |
| `src/icon/*.h` | `FONT_ICON_FILE_NAME_*` | macro | icon font resource 경로 |
| `src/icon/*.h` | `ICON_MIN_*`, `ICON_MAX_*` | macro | ImGui font merge에 쓰는 glyph range |
| `src/icon/*.h` | `ICON_*` | macro | UI에 표시할 glyph 문자열 |

`colormap.cpp` 내부 구조는 anonymous namespace에 숨겨져 있다. 외부에서는 `ColorStop`, preset stop 배열, 보간 helper를 직접 만지지 않고 `ColorMapPreset`과 public 함수만 사용한다.

### 4.5 실행 흐름

싱글턴 기반 객체의 일반적인 생성 흐름은 다음과 같다.

```text
main.cpp 또는 App
-> SomeManager::Instance()
   -> function-local static SomeManager s_Instance 생성
   -> SomeManager::SomeManager() 실행
   -> 이후 호출부터 같은 객체 참조 반환
```

이 패턴은 `App`, `FontManager`, `MeshManager`, `VtkViewer`, `ModelTree`, `MeshDetail`, `MeshGroupDetail`, `FileLoader`, `AtomsTemplate` 같은 핵심 객체에 반복된다. 생성 시점은 프로그램 시작이 아니라 `Instance()`가 처음 호출되는 순간이다.

logging 흐름은 다음과 같다.

```text
소스 파일
-> config/log_config.h include
   -> DEBUG_BUILD 여부로 SPDLOG_ACTIVE_LEVEL 결정
   -> spdlog/spdlog.h include
-> App::initLogger()
   -> Emscripten이면 console logger
   -> native이면 file logger
-> SPDLOG_DEBUG/INFO/WARN/ERROR macro 사용
```

colormap 적용 흐름은 렌더링 데이터 종류에 따라 두 갈래로 나뉜다.

```text
Mesh volume 또는 charge density UI
-> UI에서 ColorMapPreset index 선택
-> common::ColorMapPresetFromIndex()
-> common::ApplyColorMapToTransferFunction()
-> VTK volume/slice rendering에 색상 반영

Lookup table 기반 표시
-> common::ApplyColorMapToLookupTable()
-> vtkLookupTable table value 갱신
```

enum 기반 상호작용의 대표 흐름은 다음과 같다.

| 상호작용 대상 | 방향 | 설명 |
| --- | --- | --- |
| `Toolbar -> MeshManager` | `MeshDisplayMode` 전달 | toolbar 버튼 선택이 전체 Mesh 표시 모드 변경으로 이어짐 |
| `Toolbar -> VtkViewer` | `ProjectionMode` 전달 | perspective/parallel projection 변경 |
| `VtkViewer 내부` | `CameraDirection` 상태 갱신 | 카메라 회전과 정렬 상태 추적 |
| `ModelTree/MeshManager` | `IconState` 공유 | tree node 표시/숨김/부분 표시 상태 계산 |
| `App -> localStorage` | `ColorStyle` int 저장 | 앱 theme 선택을 browser storage에 보존 |
| `FontManager -> ImGui` | `FontIcon` key 사용 | 선택한 icon font를 `ImGui::PushFont()`로 적용 |

### 4.6 데이터 구조와 상태

| 이름 | 타입 | 역할 | 수명/소유권 |
| --- | --- | --- | --- |
| `s_Instance` | function-local `static ClassName` | `DECLARE_SINGLETON`이 만드는 singleton 실제 객체 | 첫 `Instance()` 호출부터 프로그램 종료까지 |
| `ClassNameUPtr` | `std::unique_ptr<ClassName>` alias | 단독 소유 객체 표현 | alias만 제공, 실제 소유권은 사용하는 container가 가짐 |
| `ClassNamePtr` | `std::shared_ptr<ClassName>` alias | 공유 소유 객체 표현 | alias만 제공 |
| `ClassNameWPtr` | `std::weak_ptr<ClassName>` alias | shared pointer 비소유 참조 | alias만 제공 |
| `SPDLOG_ACTIVE_LEVEL` | preprocessor macro | compile-time logging macro 활성화 수준 | translation unit compile 시점에 확정 |
| `kColorMapPresetCount` | `constexpr int` | UI combo와 preset index 검증 기준 | `ColorMapPreset::Count`에서 계산 |
| `kColorMapLabels` | `constexpr std::array<const char*, ...>` | UI 표시용 colormap label | `colormap.cpp` 내부 정적 데이터 |
| `kViridisStops`, `kPlasmaStops` 등 | `constexpr std::array<ColorStop, N>` | preset별 색상 보간 stop | `colormap.cpp` 내부 정적 데이터 |
| `ColorStyle` 값 | `enum class` | App theme 상태와 localStorage 저장값 | `App` 상태/브라우저 저장소에 반영 |
| `FontIcon` 값 | `enum class` | `FontManager::m_FontIcons` key | `FontManager` 생명주기 동안 map key로 사용 |
| `MeshGroupType` 값 | `enum class` | Mesh group 종류 | `MeshGroup` 객체 상태 |
| `IconState` 값 | `enum class` | tree node visibility 상태 | `TreeNode` 상태 |
| `CameraDirection` 값 | `enum class` | viewer camera orientation 상태 | `VtkViewer` 상태 |
| `MeshDisplayMode` 값 | `enum class` | Mesh actor 표시 방식 | `Toolbar`, `Mesh`, `MeshManager`가 공유 |
| `ProjectionMode` 값 | `enum class` | camera projection 방식 | `Toolbar`, `VtkViewer`가 공유 |
| `FONT_ICON_FILE_NAME_*` | string macro | icon font resource path | font atlas 구성 시 사용 |
| `ICON_MIN_*`, `ICON_MAX_*` | integer macro | ImGui font glyph range | font merge range 구성 시 사용 |
| `ICON_*` | string macro | UI에 표시할 glyph 문자열 | compile-time literal |

성능 관점에서는 `SampleColorMap()`에 주의해야 한다. 이 함수는 호출 시 `vtkColorTransferFunction`을 새로 만들고 preset을 적용한 뒤 색상을 샘플링한다. 대량 voxel이나 point를 반복 처리하는 tight loop에서는 `EvaluateColorMap()` 또는 재사용 가능한 transfer function을 고려하는 편이 낫다.

### 4.7 오류 처리와 주의점

- `DECLARE_SINGLETON`은 생성자와 소멸자를 private으로 선언만 한다. 해당 클래스의 `.cpp`에 생성자/소멸자 정의가 없으면 link 단계에서 실패한다.
- function-local static singleton은 첫 호출 시점에 초기화된다. 따라서 `FontManager::Instance()`처럼 ImGui context 이후에 호출되어야 하는 객체는 호출 순서가 중요하다.
- singleton 사이의 소멸 순서는 명시적으로 제어하지 않는다. 소멸자에서 다른 singleton을 다시 참조하는 코드는 피하는 것이 좋다.
- `ptr_macro.h`는 smart pointer alias를 만들지만 `<memory>`를 직접 include하지 않는다. 이 헤더를 단독으로 쓰는 새 파일에서는 include 누락이 드러날 수 있다.
- `log_config.h`는 spdlog보다 먼저 include되어야 한다. 다른 경로에서 `<spdlog/spdlog.h>`가 먼저 include되면 `SPDLOG_ACTIVE_LEVEL` 설정이 의도대로 적용되지 않을 수 있다.
- `StringUtils::ToLower()`와 `ToUpper()`는 현재 ASCII 중심 사용에 적합하다. 비 ASCII 파일명이나 locale-sensitive 변환에는 별도 처리가 필요하다.
- `StringUtils::Split()`은 delimiter가 빈 문자열인 경우 무한 루프 위험이 있다. 새 호출부에서는 빈 delimiter를 넘기지 않도록 해야 한다.
- `ColorMapPreset` 값은 UI index와 연결된다. enum 순서를 바꾸면 저장된 preset index나 UI 선택값 해석이 달라질 수 있다.
- `ApplyColorMapToLookupTable()`과 `ApplyColorMapToTransferFunction()`은 null pointer를 받으면 조용히 return한다. 호출부에서 색상이 바뀌지 않는 문제를 추적할 때 VTK 객체 생성 여부를 먼저 확인한다.
- `FontIcon` enum에는 주석 처리된 항목이 있고, `font_manager.cpp`에서도 일부 font loading 함수가 주석 처리되어 있다. enum 추가만으로 font를 사용할 수 있는 것은 아니다.
- `src/icon/*.h`는 generated header이며 파일 크기가 크다. include 위치가 늘어나면 compile time과 binary size에 영향을 줄 수 있다.
- 불완전 요소 검토 기준으로 `macro/`, `config/`, `enum/`, `icon/` 파일은 대부분 header-only 성격이므로 `CMakeLists.txt`의 `.cpp` 빌드 목록에 직접 나오지 않는 것이 곧 누락은 아니다.
- `src/common/string_utils.cpp`와 `src/common/colormap.cpp`는 `CMakeLists.txt`에 포함되어 있다. 반대로 새 공통 `.cpp` 파일을 추가할 때는 header include만으로는 빌드되지 않으므로 `add_executable()` 목록 반영 여부를 반드시 확인한다.
- `ptr_macro.h`는 `std::unique_ptr`, `std::shared_ptr`, `std::weak_ptr` alias를 만들지만 `<memory>`를 직접 include하지 않는다. 기존 include chain에 기대는 형태이므로 단독 사용 파일이 생기면 compile 불완전 요소가 될 수 있다.

### 4.8 변경 시 체크리스트

- 새 singleton class를 추가할 때 `DECLARE_SINGLETON`을 넣은 뒤 `.cpp`에 생성자/소멸자를 반드시 정의했는가?
- singleton 생성자 안에서 다른 singleton이나 ImGui/VTK runtime을 참조한다면 초기화 순서를 확인했는가?
- 새 pointer alias 매크로를 사용할 파일에 `<memory>` include가 보장되는가?
- logging을 추가하는 파일에서 `config/log_config.h`를 spdlog보다 먼저 include했는가?
- `ColorStyle`, `ColorMapPreset`, `FontIcon`처럼 저장값이나 UI index로 쓰이는 enum을 재정렬하지 않았는가?
- 새 enum 값을 추가했다면 관련 switch 문, UI label, 저장/복원 로직, default 값을 모두 갱신했는가?
- 새 colormap preset을 추가했다면 `ColorMapPreset`, `kColorMapPresetCount`, label 배열, stop 배열, `EvaluateColorMap()`, `ApplyColorMapToTransferFunction()` switch를 함께 수정했는가?
- 새 icon font를 추가했다면 `src/icon/*.h`, 실제 `.ttf` resource, `FontIcon`, `FontManager::init()`, `load...()`, `SetFontIcon()`을 모두 연결했는가?
- `StringUtils` 함수를 파일 파서에서 재사용할 때 whitespace, 빈 문자열, delimiter edge case를 확인했는가?
- 공통 헤더를 새로 include할 때 include cycle이나 과도한 generated header include가 생기지 않는지 확인했는가?

### 4.9 요약

```text
- 4장은 프로젝트 전체에 깔린 생성 규칙, 타입 alias, logging, enum, icon/font, colormap 계약을 정리한다.
- DECLARE_SINGLETON은 Instance() 중심 접근을 통일하지만 생성 순서와 소멸 순서를 숨긴다.
- ptr_macro.h는 포인터 타입 이름을 통일하지만 <memory> include 보강 여지가 있다.
- log_config.h는 spdlog compile-time level을 결정하므로 include 순서가 중요하다.
- enum 값은 UI, 저장값, switch 문과 연결되므로 추가/재정렬 시 영향 범위를 함께 봐야 한다.
- colormap.*은 Mesh volume과 charge density 계열 렌더링에서 공유하는 색상 preset 기반이다.
- icon/*.h는 FontManager와 ImGui font atlas를 연결하는 generated glyph 상수 모음이다.
```

## 5. 렌더링 축 분석

**파일명:** `src/vtk_viewer.h`, `src/vtk_viewer.cpp`, `src/mouse_interactor_style.h`, `src/mouse_interactor_style.cpp`, `src/toolbar.h`, `src/toolbar.cpp`, `src/texture.h`, `src/texture.cpp`, `src/image.h`, `src/image.cpp`, `src/atoms/infrastructure/vtk_renderer.h`, `src/atoms/infrastructure/vtk_renderer.cpp`, `src/atoms/infrastructure/bond_renderer.h`, `src/atoms/infrastructure/bond_renderer.cpp`, `src/atoms/infrastructure/charge_density_renderer.h`, `src/atoms/infrastructure/charge_density_renderer.cpp`, `src/atoms/infrastructure/magnetization_arrow_renderer.h`, `src/atoms/infrastructure/magnetization_arrow_renderer.cpp`, `src/atoms/infrastructure/bz_plot_layer.h`, `src/atoms/infrastructure/bz_plot_layer.cpp`, `src/atoms/infrastructure/slice_renderer.h`, `src/atoms/infrastructure/rho_file_parser.h`

### 5.1 분석 주안점

5장은 "화면에 실제로 무엇이 어떻게 그려지는가"를 추적하는 장이다. 시작점은 `App::renderImGuiWindows()`에서 호출되는 `VtkViewer::Render()`이며, 여기서 VTK render window의 출력 texture가 ImGui 창 안에 표시된다.

핵심 질문은 다음과 같다.

```text
1. VTK scene은 어떤 renderer/render window/interactor 조합으로 구성되는가?
2. VTK 렌더 결과는 어떻게 OpenGL texture가 되어 ImGui 창에 표시되는가?
3. Mesh, Atoms, Charge Density, BZ Plot, 측정 overlay는 어떤 경로로 actor/volume을 등록하는가?
4. 렌더링은 매 프레임 항상 수행되는가, 아니면 dirty flag로 제어되는가?
5. 사용자 입력은 ImGui 좌표와 VTK interactor 좌표 사이에서 어떻게 변환되는가?
6. toolbar 버튼은 Mesh display mode, projection mode, camera alignment, charge density animation에 어떤 영향을 주는가?
```

분석 순서는 다음을 권장한다.

```text
1. VtkViewer 초기화와 Render() 흐름
2. Actor/Volume 등록 API
3. MouseInteractorStyle과 processEvents()
4. Toolbar, Image, Texture
5. MeshManager/Mesh에서 VtkViewer로 actor를 등록하는 경로
6. atoms/infrastructure/VTKRenderer
7. ChargeDensityRenderer, MagnetizationArrowRenderer, BZPlotLayer
8. skeleton 또는 보조 후보인 slice_renderer.h, rho_file_parser.h
```

이 장의 핵심 결론은 `VtkViewer`가 렌더링 surface와 VTK scene의 중심이고, Mesh/Atoms 하위 모듈은 대부분 `VtkViewer::AddActor()`, `AddActor2D()`, `AddVolume()`, `Remove...()`, `RequestRender()`를 통해 렌더링 결과를 반영한다는 점이다.

### 5.2 직접 의존성

렌더링 축 파일의 직접 의존성은 Viewer 자체, Viewer UI, GPU texture 리소스, Atoms 특화 렌더러로 나눌 수 있다.

| 파일 | 직접 의존성 | 역할 | 이 파일에서 필요한 이유 |
| --- | --- | --- | --- |
| `src/vtk_viewer.h` | `imgui.h`, `imgui_internal.h`, `singleton_macro.h`, `mouse_interactor_style.h`, `enum/viewer_enums.h`, VTK renderer/window/interactor/cell picker | Viewer singleton 선언 | ImGui 창 안에서 VTK render window 결과를 표시하고 카메라/입력 상태를 관리하기 위해 사용 |
| `src/vtk_viewer.cpp` | `app.h`, `toolbar.h`, `mesh_manager.h`, `atoms/atoms_template.h`, VTK camera/widget/FBO 관련 header, Emscripten/GLFW/OpenGL API | Viewer 구현 | frame buffer 생성, VTK render, ImGui Image 표시, actor/volume 등록, hover picking, performance overlay 처리 |
| `src/mouse_interactor_style.*` | `vtkInteractorStyleTrackballCamera`, `vtk_viewer.h`, `log_config.h` | VTK interactor 확장 | wheel zoom 중 LOD를 적용하고 `VtkViewer::RequestRender()`를 호출하기 위해 사용 |
| `src/toolbar.*` | `app.h`, `mesh_manager.h`, `vtk_viewer.h`, `texture.h`, `atoms/atoms_template.h`, `atoms/ui/charge_density_ui.h`, icon header | Viewer overlay toolbar | display/projection/camera/charge density 관련 UI 명령을 Viewer와 Mesh/Atoms로 전달 |
| `src/image.*` | `ptr_macro.h`, `stb_image`, `log_config.h` | CPU image loader | toolbar icon PNG를 CPU memory로 읽기 위해 사용 |
| `src/texture.*` | `ptr_macro.h`, `image.h`, GLFW OpenGL ES header | GPU texture wrapper | `Image` 데이터를 OpenGL texture로 올려 ImGui image button에 사용 |
| `src/atoms/infrastructure/vtk_renderer.*` | `vtk_viewer.h`, atoms domain color/BZ data, VTK geometry/mapper/actor classes | Atoms VTK pipeline manager | 원자, 결합, unit cell, BZ plot, label actor를 Viewer에 등록하기 위해 사용 |
| `src/atoms/infrastructure/bond_renderer.*` | `vtk_renderer.h`, `domain/bond_manager.h` | bond rendering facade | `BondGroupInfo`를 `VTKRenderer::updateBondGroup()` 호출 형태로 변환 |
| `src/atoms/infrastructure/charge_density_renderer.*` | `chgcar_parser.h`, `domain/charge_density.h`, `vtk_renderer.h`, `common/colormap.h`, `vtk_viewer.h` | charge density 특화 렌더러 | isosurface, slice, colormap, grid-to-world transform을 구성하고 Viewer에 actor 등록 |
| `src/atoms/infrastructure/magnetization_arrow_renderer.*` | `vtk_viewer.h`, VTK cylinder/cone/append/mapper classes | magnetization arrow renderer | sample vector를 화살표 polydata actor로 합성해 Viewer에 등록 |
| `src/atoms/infrastructure/bz_plot_layer.*` | `vtk_viewer.h`, VTK actor | BZ Plot actor grouping | IBZ line, reciprocal vector, bandpath, kpoint, label actor를 그룹별로 표시/숨김 |
| `src/atoms/infrastructure/slice_renderer.h` | VTK cutter/plane/actor 계열 타입을 의도 | slice renderer 후보 | 현재 header만 존재하며 include/타입 정의가 완결된 빌드 대상 파일은 아니다 |
| `src/atoms/infrastructure/rho_file_parser.h` | `domain::ChargeDensityData`를 의도 | RHO parser 후보 | 현재 header만 존재하며 `CMakeLists.txt`의 빌드 대상에는 포함되지 않는다 |

대표적인 역방향 의존성은 다음과 같다.

| 렌더링 파일 | 주요 사용자 | 연결 의미 |
| --- | --- | --- |
| `VtkViewer` | `App`, `MeshManager`, `Mesh`, `AtomsTemplate`, atoms infrastructure/UI | 화면 표시와 render 요청의 중심 singleton |
| `Toolbar` | `VtkViewer::Render()` | Viewer 창 위에 overlay로 렌더링되는 조작 UI |
| `Image`/`Texture` | `Toolbar` | toolbar icon button 리소스 |
| `VTKRenderer` | `AtomsTemplate`, `BondRenderer`, atoms domain/UI 일부 | atoms 객체를 VTK actor 그룹으로 변환하는 중심 계층 |
| `ChargeDensityRenderer` | `ChargeDensityUI`, `AtomsTemplate` 경유 | CHGCAR/XSF grid의 isosurface/slice 시각화 |
| `MagnetizationArrowRenderer` | `ChargeDensityUI` | magnetization vector 화살표 표시 |
| `BZPlotLayer` | `VTKRenderer` | BZ Plot actor group 표시/숨김 보조 |

### 5.3 책임 범위

| 파일 | 담당하는 것 | 담당하지 않는 것 | 변경/분리 후보 |
| --- | --- | --- | --- |
| `src/vtk_viewer.*` | VTK renderer/render window/interactor 초기화, WebAssembly OpenGL framebuffer/texture 관리, ImGui Viewer 창 렌더링, actor/volume 등록/제거, render dirty flag, camera reset/alignment/projection, hover picking, measurement overlay renderer, performance overlay | Mesh/Atoms 데이터 생성, 파일 파싱, toolbar icon image loading, 각 도메인별 actor geometry 세부 생성 | 입력 처리와 렌더 surface 관리가 크므로 장기적으로 input bridge, capture, performance overlay를 분리 가능 |
| `src/mouse_interactor_style.*` | VTK trackball camera 입력 확장, mouse wheel zoom 시 interaction LOD 시작/종료, render 요청 | 일반 mouse drag 처리 구현 전체, picking logic, ImGui 좌표 변환 | wheel LOD 외 상호작용이 늘어나면 `VtkViewer::processEvents()`와 역할 재조정 필요 |
| `src/toolbar.*` | Viewer overlay toolbar UI, mesh display mode 전환, projection mode 전환, reset view, cell/icell camera align, boundary atoms toggle, charge density animation controls, arrow rotation step 입력 | VTK camera 내부 계산, Mesh actor property 직접 설정, charge density 데이터 계산 | toolbar가 AtomsTemplate/ChargeDensityUI까지 직접 참조하므로 Viewer 전용 UI와 domain별 quick control 분리 후보 |
| `src/image.*` | stb_image 기반 image file load, width/height/channel/data 보관, destructor에서 CPU image memory 해제 | GPU upload, image cache, texture lifetime 관리 | 반복 로딩이 늘어나면 resource cache 도입 후보 |
| `src/texture.*` | OpenGL texture 생성/삭제, image data upload, filter/wrap/mipmap 설정, texture id 제공 | image file load, ImGui button 렌더링, texture atlas 관리 | `Texture::New(nullptr)` 방어와 channel/format validation 보강 후보 |
| `src/atoms/infrastructure/vtk_renderer.*` | atom group, bond group, unit cell, BZ plot, reciprocal vector, bandpath, kpoint, label actor 생성/갱신/제거 | atoms domain 상태 계산, UI 입력 처리, VTK render window 소유 | actor 등록이 모두 `VtkViewer::Instance()`에 직접 묶여 있어 테스트용 renderer interface 분리 후보 |
| `src/atoms/infrastructure/bond_renderer.*` | `BondGroupInfo`를 VTKRenderer 호출로 전달하는 facade | bond 탐색/계산, geometry 직접 생성 | 현재 얇은 facade이므로 책임이 계속 작다면 유지 필요성 재검토 가능 |
| `src/atoms/infrastructure/charge_density_renderer.*` | charge density grid를 `vtkImageData`로 만들고 isosurface/slice actor와 colormap을 구성 | CHGCAR parser 세부 구현, UI control, Viewer window 렌더링 | slice sampling/capture/isosurface 생성이 커서 기능별 helper 분리 후보 |
| `src/atoms/infrastructure/magnetization_arrow_renderer.*` | magnetization sample을 cylinder+cone 화살표 polydata로 합성하고 단일 actor로 등록 | sample 생성, atom selection, UI 설정 panel | sample filtering과 actor build 비용이 커지면 incremental update 검토 |
| `src/atoms/infrastructure/bz_plot_layer.*` | BZ plot actor를 카테고리별 그룹으로 보관하고 표시/숨김/clear 처리 | BZ geometry 계산, actor 생성 세부 | `VTKRenderer` 내부 BZ actor vector와 역할 중복 여부 점검 |
| `src/atoms/infrastructure/slice_renderer.h` | slice renderer 설계 초안으로 보이는 API 선언 | 현재 빌드 대상 구현, include 완결성, 실제 runtime 연결 | 사용 계획이 없다면 문서상 참고/legacy 후보로 분리 |
| `src/atoms/infrastructure/rho_file_parser.h` | RHO parser 설계 초안으로 보이는 API 선언 | 현재 빌드 대상 구현, 실제 parser 연결 | CHGCAR/XSF/FDF 파서 계층과 통합 여부 결정 필요 |

### 5.4 코드 구조

| 파일 | 단위 | 종류 | 역할 |
| --- | --- | --- | --- |
| `src/vtk_viewer.h` | `VtkViewer` | singleton class | Viewer 창과 VTK scene/render surface를 총괄 |
| `src/vtk_viewer.h` | `InteractionLodState` | private struct | interaction 중 volume 품질/샘플링 설정을 임시 저장 |
| `src/vtk_viewer.h` | `DragSelectionState` | private struct | Viewer local 좌표 기준 drag selection 상태 보관 |
| `src/vtk_viewer.cpp` | `VtkViewer::init()` | member function | renderer layer, render window, interactor, picker, background, camera widget, toolbar 초기화 |
| `src/vtk_viewer.cpp` | `initFramebuffer()` / `resizeFramebuffer()` | member function | OpenGL framebuffer와 color texture 생성/크기 조정 |
| `src/vtk_viewer.cpp` | `VtkViewer::Render()` | member function | VTK render 수행, ImGui Viewer window 생성, texture 표시, toolbar/overlay/input/picking 처리 |
| `src/vtk_viewer.cpp` | `AddActor()` / `AddActor2D()` / `AddVolume()` | member function | VTK prop을 renderer에 추가하고 render dirty 처리 |
| `src/vtk_viewer.cpp` | `RemoveActor()` / `RemoveActor2D()` / `RemoveVolume()` | member function | VTK prop을 renderer에서 제거하고 render dirty 처리 |
| `src/vtk_viewer.cpp` | `CaptureActorImage()` | member function | 특정 actor만 isolate해 framebuffer pixels를 RGBA로 읽음 |
| `src/vtk_viewer.cpp` | `BeginInteractionLod()` / `EndInteractionLod()` | member function | volume rendering interaction 중 임시 저품질 렌더링 적용/복원 |
| `src/vtk_viewer.cpp` | `SetProjectionMode()` | member function | perspective/parallel 전환 시 apparent zoom 보존 |
| `src/mouse_interactor_style.*` | `MouseInteractorStyle` | VTK subclass | wheel zoom과 기본 trackball camera 입력 연결 |
| `src/toolbar.*` | `Toolbar` | singleton class | Viewer overlay control UI |
| `src/toolbar.cpp` | `Toolbar::init()` | member function | toolbar icon image를 load하고 OpenGL texture 생성 |
| `src/toolbar.cpp` | `renderMeshDisplayModeButtons()` | member function | Mesh display mode popup과 `MeshManager::SetAllDisplayMode()` 연결 |
| `src/toolbar.cpp` | `renderProjectionModeButtons()` | member function | projection popup과 `VtkViewer::SetProjectionMode()` 연결 |
| `src/toolbar.cpp` | `renderChargeDensityControls()` | member function | charge density play/restart/level slider 연결 |
| `src/image.*` | `Image` | class | stb image data와 크기/channel metadata 보관 |
| `src/texture.*` | `Texture` | class | OpenGL texture id와 upload/filter/wrap/mipmap 처리 |
| `src/atoms/infrastructure/vtk_renderer.h` | `VTKRenderer::AtomGroupVTK` | public struct | atom group용 base geometry/appender/mapper/actor 묶음 |
| `src/atoms/infrastructure/vtk_renderer.h` | `VTKRenderer::BondGroupVTK` | private struct | 2-color bond group용 appender/mapper/actor 묶음 |
| `src/atoms/infrastructure/vtk_renderer.*` | `initializeAtomGroupVTK()` / `updateAtomGroupVTK()` | member function | atom transform/color 배열을 actor polydata로 갱신 |
| `src/atoms/infrastructure/vtk_renderer.*` | `initializeBondGroup()` / `updateBondGroup()` | member function | bond transform/color 배열을 2개 actor로 갱신 |
| `src/atoms/infrastructure/vtk_renderer.*` | `createUnitCell()` / `clearUnitCell()` | member function | cell edge actor 생성/제거 |
| `src/atoms/infrastructure/vtk_renderer.*` | `createCompleteBZPlot()` | member function | BZ facets, reciprocal vector, bandpath, kpoint, label 렌더링 조합 |
| `src/atoms/infrastructure/charge_density_renderer.*` | `ChargeDensityRenderer` | class | charge density isosurface/slice 렌더링 |
| `src/atoms/infrastructure/magnetization_arrow_renderer.*` | `MagnetizationArrowSample` | struct | 화살표 시작점, vector, magnitude, atom metadata |
| `src/atoms/infrastructure/magnetization_arrow_renderer.*` | `MagnetizationArrowRenderer::rebuild()` | member function | cylinder/cone polydata를 append해 단일 arrow actor 생성 |
| `src/atoms/infrastructure/bz_plot_layer.*` | `BZPlotLayer::ActorGroup` | struct | actor vector와 카테고리별 visibility 상태 |
| `src/atoms/infrastructure/bond_renderer.*` | `BondRenderer` | facade class | domain bond group을 `VTKRenderer` 호출로 전달 |
| `src/atoms/infrastructure/slice_renderer.h` | `SliceRenderer` | incomplete class declaration | XY/XZ/YZ/custom slice plane, color map, value range, render API를 의도한 slice renderer 후보 |
| `src/atoms/infrastructure/slice_renderer.h` | `SlicePlane`, `setSlicePlane()`, `setCustomPlane()`, `setColorMap()`, `setValueRange()`, `render()` | enum/member function declaration | slice plane 설정과 렌더링 API 선언만 있으며 현재 필요한 VTK include, `ColorMapType`, `.cpp` 구현이 없다 |
| `src/atoms/infrastructure/rho_file_parser.h` | `RhoParseResult` | incomplete struct declaration | RHO parser 결과로 success, error message, charge density data를 담으려는 후보 구조체 |
| `src/atoms/infrastructure/rho_file_parser.h` | `RhoFileParser::parse()`, `parseVASP()`, `parseQE()`, `parseSIESTA()` | static function declaration | VASP/QE/SIESTA RHO 계열 파일 parser 진입점을 의도하지만 현재 include guard, 필요 include, `.cpp` 구현, 빌드 등록, 호출 경로가 없다 |

### 5.5 실행 흐름

Viewer 초기화 흐름은 `App::InitImGuiWindows()`에서 `VtkViewer::Instance()`가 호출될 때 시작된다.

```text
App::InitImGuiWindows()
-> VtkViewer::Instance()
   -> VtkViewer::VtkViewer()
      -> vtkRenderer 생성
      -> vtkWebAssemblyOpenGLRenderWindow 생성
      -> vtkWebAssemblyRenderWindowInteractor 생성
      -> MouseInteractorStyle 생성
      -> vtkCameraOrientationWidget 생성
      -> init()
         -> renderer layer 구성
         -> render window/interactor 연결
         -> background color localStorage 로드
         -> picker/camera widget/callback 설정
         -> Toolbar::Instance()
```

프레임 렌더링 흐름은 다음과 같다.

```text
main loop
-> App::Render()
-> App::renderImGuiWindows()
-> VtkViewer::Render()
   -> m_RenderDirty 또는 interaction LOD이면 m_RenderWindow->Render()
   -> VTK render 결과가 연결된 color texture 갱신
   -> ImGui::Begin("Viewer")
   -> Viewer 창 크기 변화 시 resizeFramebuffer()
   -> ImGui::Image(m_ColorTexture)
   -> Toolbar::Instance().Render()
   -> AtomsTemplate::RenderMeasurementModeOverlay()
   -> processEvents()
   -> hover picking
   -> drag selection/performance overlay
   -> AtomsTemplate::RenderAtomTooltip()
```

Mesh actor 등록 흐름은 다음과 같이 이어진다.

```text
FileLoader/UNV 등에서 Mesh 생성
-> MeshManager::AddMesh 계열 처리
-> VtkViewer::AddActor(edge/face/volume mesh actor)
-> 필요 시 VtkViewer::AddVolume(volume render actor)
-> VtkViewer::RequestRender()
-> 다음 VtkViewer::Render()에서 실제 VTK render 수행
```

Atoms 계열 렌더링은 Atom, Bond, Cell 세 축으로 나누어 보면 읽기 쉽다. 세 축 모두 domain 상태는 `AtomsTemplate`과 atoms domain 계층에서 준비하고, 실제 VTK actor 생성/등록은 infrastructure renderer가 담당한다.

Atom 렌더링 흐름은 원소별 group을 기준으로 actor를 갱신한다.

```text
File parse 또는 atoms UI
-> AtomsTemplate에 atom/domain 상태 갱신
-> 원소 symbol별 radius, transform, color 준비
-> VTKRenderer::initializeAtomGroupVTK(symbol, radius)
-> VTKRenderer::updateAtomGroupVTK(symbol, transforms, colors)
   -> sphere base geometry 생성
   -> transform별 polydata 생성/append
   -> color array, mapper, actor 갱신
   -> VtkViewer::AddActor(..., false) 또는 RequestRender()
```

Bond 렌더링 흐름은 bond group key를 기준으로 cylinder actor를 갱신한다.

```text
AtomsTemplate / BondManager
-> atoms::domain::initializeBondGroup(...)
-> initializeBondGroupRenderer(...)
-> BondRenderer::initializeBondGroup(...) 또는 VTKRenderer::initializeBondGroup(...)
-> bond 계산/변경
-> updateBondGroupRenderer(...)
-> BondRenderer::updateBondGroup(...)
-> VTKRenderer::updateBondGroup()
   -> bond별 transform/color 배열 준비
   -> cylinder base geometry를 각 bond 위치/방향으로 변환
   -> append polydata, mapper, actor 갱신
   -> VtkViewer::RequestRender()
```

Cell 렌더링 흐름은 lattice matrix를 기준으로 unit cell edge actor를 생성한다.

```text
File parse result 또는 CellManager/AtomsTemplate lattice 변경
-> cell matrix 준비
-> AtomsTemplate::clearUnitCell()
-> AtomsTemplate::createUnitCell(matrix)
-> VTKRenderer::createUnitCell(structureId, matrix)
   -> 기존 cell edge actors 제거
   -> cell edge line/cylinder actor 생성
   -> VtkViewer::AddActor(actor)
   -> VTKRenderer::setUnitCellVisible(...)
```

Atom/Bond/Cell의 책임 경계는 다음처럼 정리할 수 있다.

| 렌더링 대상 | 상태 준비 위치 | 렌더러 진입점 | Viewer 반영 |
| --- | --- | --- | --- |
| Atom | `AtomsTemplate`, file parse result, atoms UI | `VTKRenderer::initializeAtomGroupVTK()`, `VTKRenderer::updateAtomGroupVTK()` | 원소별 sphere actor 추가/갱신 |
| Bond | `BondManager`, `AtomsTemplate`의 bond group 상태 | `BondRenderer::initializeBondGroup()`, `BondRenderer::updateBondGroup()`, `VTKRenderer::updateBondGroup()` | bond type별 cylinder actor 추가/갱신 |
| Cell | `CellManager`, `AtomsTemplate`, file parse result의 lattice/cell matrix | `VTKRenderer::createUnitCell()`, `VTKRenderer::setUnitCellVisible()` | unit cell edge actor 추가/표시 상태 갱신 |

원자구조파일을 읽었을 때 파일 유형별 렌더링 흐름은 다음과 같다. `FileLoader::routeStructureFileInBackground()`가 확장자와 파일 내용을 기준으로 parsing 경로를 고르고, main runtime thread의 apply 함수가 `AtomsTemplate` 또는 density UI/renderer로 결과를 전달한다.

| 파일 유형 | parsing/apply 흐름 | 렌더링 흐름 |
| --- | --- | --- |
| XSF | `processXSFFileInBackground()` -> `FileIOManager::loadXSFFile()` -> `ApplyXSFParseResult()` -> `AtomsTemplate::LoadXSFParsedData()` | atom 데이터는 Atom 렌더링 흐름으로, cell 정보가 있으면 Cell 렌더링 흐름으로 이어진다. bond는 사용자 설정 또는 bond group 갱신 시 Bond 렌더링 흐름으로 반영된다. |
| XSF grid | `processXSFGridFileInBackground()` -> `FileIOManager::load3DGridXSFFile()` -> `ApplyXSFGridParseResult()` | 구조 payload가 있으면 `LoadXSFParsedData(parse, renderCell)`로 Atom/Cell을 갱신하고, grid payload는 density data entry로 등록된 뒤 Charge density renderer의 isosurface/slice actor 갱신으로 이어진다. |
| POSCAR/CONTCAR | `processPOSCARFileInBackground()` -> `FileIOManager::loadPOSCARFile()` -> `ApplyPOSCARParseResult()` -> `AtomsTemplate::LoadPOSCARParsedData()` | `LoadPOSCARParsedData()`가 내부적으로 `LoadXSFParsedData()` 계열 흐름을 재사용하므로 Atom/Cell 렌더링 흐름은 XSF와 거의 같다. |
| CHGCAR | `processChgcarFileInBackground()` -> `ChgcarParser::parse()` -> `ApplyChgcarParseResult()` -> `AtomsTemplate::LoadChgcarParsedData()` | lattice는 `createUnitCell(result.lattice)`로 Cell 렌더링에 반영되고, 원자 구조가 있으면 Atom 렌더링으로 이어진다. charge density grid는 data entry로 등록된 뒤 isosurface/slice 렌더링으로 이어진다. |
| CIF/MOL/FDF | 각 `process...FileInBackground()` -> `FileIOManager::load...File()` -> apply 함수 -> `LoadCIFParsedData()`, `LoadMOLParsedData()`, `LoadPOSCARParsedData()` 계열 | POSCAR 호환 parse result로 정규화된 뒤 Atom/Cell 렌더링 흐름을 사용한다. bond는 파일 로딩 직후 자동 생성 여부와 이후 bond group 갱신 경로를 함께 확인해야 한다. |

구조 파일과 grid 파일의 큰 차이는 다음처럼 볼 수 있다.

```text
XSF / POSCAR / CONTCAR / CIF / MOL / FDF
-> atoms + cell parse
-> AtomsTemplate::Load...ParsedData()
-> Atom 렌더링 + Cell 렌더링 + 선택적 Bond 렌더링

XSF grid / CHGCAR
-> atoms + cell + scalar grid parse
-> Atom 렌더링 + Cell 렌더링
-> grid data 등록
-> ChargeDensityRenderer의 isosurface/slice 렌더링
```

Charge density 흐름은 별도 특화 렌더러가 담당한다.

```text
ChargeDensityUI 또는 FileLoader 경로
-> ChargeDensityRenderer::loadFromParseResult() 또는 loadFromFile()
-> createVTKImageData()
-> setIsosurface... 또는 setSlice...
-> updateIsosurface() / updateSlice()
-> VtkViewer::AddActor()
```

Toolbar 입력 흐름은 다음 표처럼 요약할 수 있다.

| 사용자 입력 | 호출 흐름 | 결과 |
| --- | --- | --- |
| Mesh display mode 선택 | `Toolbar -> MeshManager::SetAllDisplayMode()` | 모든 Mesh actor property 변경 |
| Projection mode 선택 | `Toolbar -> VtkViewer::SetProjectionMode()` | camera perspective/parallel 전환 |
| Reset View 클릭 | `Toolbar -> VtkViewer::ResetView()` | camera reset과 render 요청 |
| a1/a2/a3 또는 b1/b2/b3 클릭 | `Toolbar -> VtkViewer::AlignCameraToCellAxis()` 또는 `AlignCameraToIcellAxis()` | cell/reciprocal cell 축 방향으로 camera 정렬 |
| Charge density play/restart/slider | `Toolbar -> ChargeDensityUI` | density level animation 또는 slice/isosurface 갱신 |
| Mouse wheel | `MouseInteractorStyle -> VtkViewer::BeginInteractionLod() -> Dolly() -> RequestRender() -> EndInteractionLod()` | zoom 중 volume rendering 품질 임시 조정 |

### 5.6 데이터 구조와 상태

| 이름 | 타입 | 위치 | 역할/수명 |
| --- | --- | --- | --- |
| `m_Renderer` | `vtkSmartPointer<vtkRenderer>` | `VtkViewer` | 기본 3D scene renderer |
| `m_MeasurementOverlayRenderer` | `vtkSmartPointer<vtkRenderer>` | `VtkViewer` | 측정 label/overlay용 2번째 layer renderer |
| `m_RenderWindow` | `vtkSmartPointer<vtkWebAssemblyOpenGLRenderWindow>` | `VtkViewer` | WASM/OpenGL 기반 VTK render window |
| `m_Interactor` | `vtkSmartPointer<vtkWebAssemblyRenderWindowInteractor>` | `VtkViewer` | VTK 입력 event bridge |
| `m_InteractorStyle` | `vtkSmartPointer<MouseInteractorStyle>` | `VtkViewer` | trackball camera 상호작용 확장 |
| `m_Framebuffer` | `uint32_t` | `VtkViewer` | VTK render 결과를 받을 OpenGL framebuffer id |
| `m_ColorTexture` | `uint32_t` | `VtkViewer` | ImGui::Image에 넘기는 color texture id |
| `m_Width`, `m_Height` | `int32_t` | `VtkViewer` | Viewer content/framebuffer 크기 |
| `m_RenderPaused` | `bool` | `VtkViewer` | 파일 로딩/progress 중 render 일시정지 상태 |
| `m_RenderDirty` | `bool` | `VtkViewer` | 실제 VTK render 필요 여부 |
| `m_CameraDirection` | `CameraDirection` | `VtkViewer` | camera orientation widget/keyboard 회전 상태 |
| `m_InteractionLodStates` | `std::unordered_map<int32_t, InteractionLodState>` | `VtkViewer` | interaction 중 volume quality 복원용 저장소 |
| `m_RenderMsHistory` | `std::array<float, 120>` | `VtkViewer` | performance overlay용 render time history |
| `m_DragSelection` | `DragSelectionState` | `VtkViewer` | Viewer local drag selection 상태 |
| `m_MeshDisplayIconMap` | `std::unordered_map<MeshDisplayMode, TextureUPtr>` | `Toolbar` | Mesh display mode별 icon texture |
| `m_ProjectionIconMap` | `std::unordered_map<ProjectionMode, TextureUPtr>` | `Toolbar` | projection mode별 icon texture |
| `m_Data` | `uint8_t*` | `Image` | stb가 할당한 CPU image buffer, destructor에서 해제 |
| `m_Texture` | `uint32_t` | `Texture` | OpenGL texture id, destructor에서 삭제 |
| `m_atomGroups` | `std::map<std::string, AtomGroupVTK>` | `VTKRenderer` | 원소 symbol별 atom actor pipeline |
| `m_bondGroups` | `std::map<std::string, BondGroupVTK>` | `VTKRenderer` | bond type key별 2-color actor pipeline |
| `m_cellEdgeActorsByStructure` | `std::unordered_map<int32_t, std::vector<vtkSmartPointer<vtkActor>>>` | `VTKRenderer` | 구조 id별 unit cell edge actor |
| `m_bzPlotActors`, `m_bzPlotActors2D` | `std::vector<vtkSmartPointer<...>>` | `VTKRenderer` | BZ plot 3D/2D actor 보관 |
| `m_imageData` | `vtkSmartPointer<vtkImageData>` | `ChargeDensityRenderer` | charge density scalar grid |
| `m_isosurfaces` | `std::vector<IsosurfaceInfo>` | `ChargeDensityRenderer` | 다중 isosurface actor 목록 |
| `m_sliceActor` | `vtkSmartPointer<vtkActor>` | `ChargeDensityRenderer` | 현재 slice actor |
| `m_samples` | `std::vector<MagnetizationArrowSample>` | `MagnetizationArrowRenderer` | magnetization vector sample 목록 |
| `m_actor` | `vtkSmartPointer<vtkActor>` | `MagnetizationArrowRenderer` | 합성된 arrow actor |

성능상 중요한 상태는 `m_RenderDirty`와 interaction LOD이다. `VtkViewer::Render()`는 `m_RenderDirty`가 false이고 interaction 중이 아니면 매 프레임 VTK render를 다시 하지 않는다. 대신 ImGui 창은 계속 그리되, VTK scene은 필요한 순간에만 갱신한다.

### 5.7 오류 처리와 주의점

- `VtkViewer::Render()`는 Viewer 창 크기가 바뀌면 즉시 `resizeFramebuffer()`를 호출한다. 이 함수는 framebuffer와 texture를 다시 만들기 때문에 잦은 resize는 비용이 크다.
- `initFramebuffer()`는 `glCheckFramebufferStatus()` 실패 시 error log만 남긴다. 화면이 검게 보이면 framebuffer complete 여부와 texture id를 먼저 확인한다.
- `m_RenderWindow->SetSize()`가 canvas 크기를 내부적으로 바꾸기 때문에 `initFramebuffer()`는 canvas 실제 크기와 CSS 크기를 저장했다가 복구한다.
- `FontManager`와 마찬가지로 `Toolbar`의 icon texture 생성은 OpenGL context가 준비된 뒤 호출되어야 한다. 현재는 `VtkViewer::init()`에서 `Toolbar::Instance()`를 호출한다.
- `Texture::New()`는 `image` null check를 하지 않는다. `Image::New()` 실패 후 바로 `Texture::New(img.get())`를 호출하면 null dereference 위험이 있다.
- `Image::loadWithStb()`는 실패 시 log를 남기고 `nullptr`을 반환한다. resource path 변경 시 toolbar icon load 실패가 먼저 나타날 수 있다.
- `MouseInteractorStyle::OnMouseWheelForward/Backward()`는 wheel zoom마다 LOD를 시작/종료하고 render를 요청한다. volume 렌더링 품질이 이상하게 남으면 `BeginInteractionLod()`와 `EndInteractionLod()` 복원 경로를 확인한다.
- `VtkViewer::CaptureActorImage()`는 actor visibility, camera, background를 임시 변경한 뒤 복원한다. 중간 return이 추가될 경우 복원 누락 위험이 크다.
- `VTKRenderer`와 `ChargeDensityRenderer`는 `VtkViewer::Instance()`에 직접 actor를 추가/제거한다. 객체 소멸자에서 Viewer 생명주기와 충돌하지 않도록 주의한다.
- `ChargeDensityRenderer::updateSlice()`와 `updateIsosurface()`는 기존 actor를 제거하고 새 actor를 추가하는 흐름이다. UI slider처럼 빠른 입력에서는 render 요청과 actor churn이 많아질 수 있다.
- `BZPlotLayer`를 실제 사용하게 될 경우 actor group을 자체 보관하면서 `VtkViewer`에도 actor를 등록하는 구조이므로, clear 시 Viewer에서 제거하는지 확인해야 actor가 scene에 남지 않는다.
- `CMakeLists.txt`에는 `bz_plot_layer.cpp/.h`가 두 구간에 반복 나열되어 있다. 렌더링 축 파일 목록을 정리할 때 중복 등록 여부를 함께 확인하는 것이 좋다.
- `slice_renderer.h`, `rho_file_parser.h`는 현재 `CMakeLists.txt`의 빌드 대상에 없고 include가 완결된 구현 파일 형태도 아니다. 현재 실행 흐름의 핵심 파일로 보지 말고 후보/초안 파일로 분류한다.
- `ChargeDensityRenderer::setData()`와 `ChargeDensityRenderer::setupColorMap()`은 header에 선언되어 있지만 현재 `charge_density_renderer.cpp`에 구현이 없다. 현재 호출 흔적은 없지만, 향후 호출되면 link error가 발생할 수 있는 선언/구현 불일치 항목이다.
- `VtkViewer::RequestInitialLayout()`, `VtkViewer::clearFramebuffer()`, `VTKRenderer::createBZPlot()`, `VTKRenderer::isBZPlotVisible()`, `BondRenderer::setRenderer()`는 구현은 있으나 현재 활성 `src/`와 프로젝트 루트 전체 기준 호출 흔적이 없는 미사용 API 후보이다.
- `VTKRenderer::setSphereResolution()`과 `getSphereResolution()`은 header inline 구현이 있으므로 구현 누락은 아니다. 다만 현재 호출 흔적이 없고, `setSphereResolution()`은 기존 actor geometry를 자동 재생성하지 않으므로 런타임 설정 API로 쓰려면 rebuild 정책이 추가로 필요하다.
- `BZPlotLayer`는 `vtk_renderer.h/cpp`에서 include되지만 실제 `BZPlotLayer` 객체 사용 흔적이 없다. 현재 BZ Plot은 `VTKRenderer` 내부의 `m_bzPlotActors`, `m_bzPlotActors2D` 경로가 직접 처리하므로 `BZPlotLayer`는 미사용 구현 후보로 분류한다.

### 5.8 변경 시 체크리스트

- Viewer에 새 actor를 추가할 때 `VtkViewer::AddActor()`, `AddActor2D()`, `AddVolume()` 중 올바른 renderer/layer를 선택했는가?
- actor 제거 경로에서 `RemoveActor()`, `RemoveActor2D()`, `RemoveVolume()`을 반드시 호출하는가?
- actor property만 바꾸는 변경이라도 `VtkViewer::RequestRender()`를 호출하는가?
- Viewer 창 크기나 framebuffer format을 바꾸면 WebGL texture format, ImGui::Image UV, canvas CSS 복구 로직을 함께 확인했는가?
- camera/projection 변경 시 `ResetCameraClippingRange()`와 apparent zoom 보존이 필요한지 확인했는가?
- toolbar icon을 추가하면 image file 경로, `Image::New()` 실패 처리, `Texture` 생성, enum key, tooltip을 함께 추가했는가?
- Mesh display mode를 추가하면 `MeshDisplayMode`, toolbar popup, `Mesh::SetDisplayMode()`, `MeshManager::SetAllDisplayMode()`를 함께 수정했는가?
- projection mode나 camera alignment를 추가하면 `viewer_enums.h`, toolbar, `VtkViewer` camera 계산, UI tooltip을 함께 수정했는가?
- Atoms renderer가 새 actor group을 만들면 clear/destructor에서 Viewer 제거 경로가 있는가?
- Charge density colormap을 수정하면 `common/colormap.*`, `ChargeDensityRenderer` 내부의 `ApplyColorMapToTransferFunction()` 호출부, UI preset index를 함께 확인하고, 현재 선언만 있는 `setupColorMap()`의 유지/구현 여부를 결정했는가?
- interaction LOD 설정을 바꾸면 volume render 품질/샘플 거리 복원 값이 정확히 저장되는지 확인했는가?
- `slice_renderer.h`, `rho_file_parser.h`를 실제 사용하려면 include, namespace, 타입 정의, `.cpp` 구현, `CMakeLists.txt` 등록을 먼저 정리했는가?

### 5.9 요약

```text
- 5장의 중심 파일은 VtkViewer이며, App은 매 프레임 VtkViewer::Render()를 호출한다.
- VtkViewer는 VTK render window 결과를 OpenGL texture로 받아 ImGui::Image로 표시한다.
- Mesh와 Atoms 렌더링 객체는 대부분 VtkViewer::AddActor/AddActor2D/AddVolume 경로로 scene에 들어온다.
- Toolbar는 Viewer 위에 올라가는 조작 UI이며 MeshManager, VtkViewer, AtomsTemplate, ChargeDensityUI를 직접 호출한다.
- Image와 Texture는 toolbar icon을 위한 CPU image/GPU texture 보조 계층이다.
- VTKRenderer는 Atoms의 원자, 결합, unit cell, BZ plot, label actor를 관리하는 핵심 infrastructure이다.
- ChargeDensityRenderer와 MagnetizationArrowRenderer는 특화 데이터를 VTK actor로 변환해 Viewer에 등록한다.
- 렌더링 변경 시 actor 등록/제거, RequestRender(), framebuffer resize, camera state, WebGL resource lifetime을 함께 확인해야 한다.
```

## 6. Mesh 데이터 축 분석

**파일명:** `src/mesh_manager.h`, `src/mesh_manager.cpp`, `src/mesh.h`, `src/mesh.cpp`, `src/lcrs_tree.h`, `src/lcrs_tree.cpp`, `src/mesh_group.h`, `src/mesh_group.cpp`, `src/mesh_detail.h`, `src/mesh_detail.cpp`, `src/mesh_group_detail.h`, `src/mesh_group_detail.cpp`

### 6.1 분석 주안점

6장은 일반 Mesh 데이터의 소유권, 계층 구조, 렌더링 actor 상태, 상세 UI 편집 상태를 한 번에 연결해서 보는 단계이다. 5장에서 `VtkViewer`가 actor를 scene에 등록하고 렌더링하는 방식을 확인했다면, 6장에서는 그 actor를 만드는 원천 데이터와 수명 관리 주체를 확인한다.

핵심 질문은 다음과 같다.

```text
1. Mesh 객체의 실제 소유자는 누구이며 id는 어떻게 발급되는가?
2. Mesh tree와 Mesh 객체 map은 어떤 관계를 유지하는가?
3. edge/face/volume dataset은 각각 어떤 mapper/actor로 변환되는가?
4. surface volume mesh와 VTK volume rendering은 어떤 상태 값으로 전환되는가?
5. ModelTree, Toolbar, MeshDetail, FileLoader는 MeshManager를 어떤 방향으로 호출하는가?
6. XSF/CHGCAR grid처럼 원자 구조에 딸린 grid mesh는 일반 mesh와 어떻게 같은 트리에 들어오는가?
7. MeshGroup은 UNV group 데이터를 어느 수준까지 표현하는가?
```

이 장의 결론은 "Mesh 축은 데이터 소유권과 VTK actor 수명 관리의 중심"이라는 것이다. `MeshManager`는 전체 Mesh 객체를 소유하고, `Mesh`는 개별 dataset과 actor pipeline을 소유하며, `LcrsTree`는 UI에 표시할 계층 구조와 visibility icon state를 표현한다.

### 6.2 직접 의존성

Mesh 축 파일은 렌더링 계층과 UI 계층 모두에 닿아 있다. `Mesh` 자체는 VTK actor와 mapper를 직접 만들고, `MeshManager`는 `VtkViewer`에 actor를 등록한다. `MeshDetail`과 `MeshGroupDetail`은 UI 파일이지만 Mesh 상태를 직접 수정하므로 6장에 함께 둔다.

| 파일 | 직접 의존성 | 역할 | 주의할 점 |
| --- | --- | --- | --- |
| `src/mesh_manager.h` | `singleton_macro.h`, `lcrs_tree.h`, `mesh.h`, `<unordered_map>`, `<vector>` | Mesh 전체 관리자 선언 | `Mesh::Volume...` 타입을 공유 설정 구조체에서 직접 사용하므로 `mesh.h` 의존성이 강하다. |
| `src/mesh_manager.cpp` | `mesh_manager.h`, `vtk_viewer.h`, `mesh_detail.h`, `<algorithm>`, `<cassert>`, VTK actor 계열 | Mesh 생성/삭제, show/hide, volume 공유 설정, XSF structure 등록 구현 | Mesh 데이터 관리 파일이지만 Viewer 등록과 UI visibility flag를 직접 참조한다. |
| `src/mesh.h` | `ptr_macro.h`, `viewer_enums.h`, `mesh_group.h`, `common/colormap.h`, VTK dataset forward/포함 | 개별 Mesh 객체와 volume rendering 상태 선언 | actor getter와 setter가 많아 UI, Viewer, Atoms 경로에서 직접 호출된다. |
| `src/mesh.cpp` | `mesh.h`, `app.h`, `vtk_viewer.h`, `toolbar.h`, VTK mapper/actor/property/volume/image 계열 | dataset을 mapper/actor/volume pipeline으로 변환 | 개별 property 변경마다 `VtkViewer::RequestRender()`를 호출한다. |
| `src/lcrs_tree.h` | `log_config.h`, `ptr_macro.h`, `tree_enums.h`, `<string>`, `<functional>`, `<cassert>` | LCRS tree와 node 구조 선언 | raw pointer 기반 tree이므로 delete/link 변경 순서가 중요하다. |
| `src/lcrs_tree.cpp` | `lcrs_tree.h` | root 생성, insert/delete, traversal 구현 | id 중복 검사는 전체 tree traversal로 처리된다. |
| `src/mesh_group.h` | `ptr_macro.h`, `mesh_group_enum.h`, VTK dataset | MeshGroup 선언 | enum은 NODE/EDGE/FACE/VOLUME을 갖지만 구현은 NODE 중심이다. |
| `src/mesh_group.cpp` | `mesh_group.h`, `<cassert>`, VTK mapper/actor/property/vertex glyph | MeshGroup actor 생성/표시 속성 구현 | NODE group은 `vtkVertexGlyphFilter`를 사용한다. 다른 group type은 TODO 상태이다. |
| `src/mesh_detail.h` | `singleton_macro.h`, `mesh_manager.h`, `<functional>` | Mesh 상세 UI 상태와 control 선언 | UI 파일이지만 `MeshManager::VolumeDisplaySettings`와 강하게 결합되어 있다. |
| `src/mesh_detail.cpp` | `mesh_detail.h`, `app.h`, `font_manager.h`, `mesh_manager.h`, ImGui, VTK actor | edge/face/volume 표시 옵션 UI 구현 | shared volume setting과 direct apply 상태를 함께 다룬다. |
| `src/mesh_group_detail.h` | `singleton_macro.h`, `<cstdint>` | MeshGroup 상세 UI 선언 | 선택 group id와 삭제 대기 id를 static 상태로 보관한다. |
| `src/mesh_group_detail.cpp` | `mesh_group_detail.h`, `mesh.h`, `app.h`, `font_manager.h`, `mesh_manager.h`, ImGui | group 목록, visibility, 삭제, point size/color 편집 구현 | MeshGroup 삭제는 선택 상태와 함께 처리해야 한다. |

직접 include로 드러나지 않는 주요 호출 관계도 중요하다.

| 연결 대상 | 호출 방향 | 의미 |
| --- | --- | --- |
| `FileLoader -> MeshManager` | mesh file load 후 호출 | VTK/VTU/UNV dataset을 Mesh로 등록 |
| `AtomsTemplate -> MeshManager` | XSF/CHGCAR grid 생성 시 호출 | 원자 구조 아래에 grid mesh를 child로 등록 |
| `ModelTree -> MeshManager` | UI 선택, 표시/숨김, 삭제 | tree node와 Mesh visibility를 동기화 |
| `Toolbar -> MeshManager` | display mode 변경 | 모든 Mesh actor의 wire/shaded 상태 변경 |
| `VtkViewer -> MeshManager` | interaction LOD에서 traversal | volume quality/sample distance를 일시 변경/복원 |

### 6.3 책임 범위

파일별 책임 범위는 다음처럼 나눌 수 있다.

| 파일 | 담당하는 것 | 담당하지 않는 것 | 분리/개선 후보 |
| --- | --- | --- | --- |
| `mesh_manager.*` | Mesh 객체 소유권, id map, LCRS tree, actor 등록, subtree show/hide/delete, shared volume display settings, XSF structure id 목록 | 파일 parsing, 상세 UI layout, 실제 VTK render window 관리 | Viewer 등록과 UI visibility flag 참조가 섞여 있어 순수 데이터 관리자와 scene 등록자의 경계가 흐리다. |
| `mesh.*` | 개별 dataset, mapper, actor, volume rendering pipeline, display property, mesh group 목록 | Mesh tree 계층, 파일 확장자 판별, ImGui widget | surface mesh와 volume render 상태가 한 클래스에 많이 모여 있어 volume 전용 상태 객체 분리 후보가 있다. |
| `lcrs_tree.*` | left-child/right-sibling tree node 생성, 삭제, traversal, icon state 저장 | Mesh 객체 소유, actor 제거, UI 렌더링 | raw pointer tree이므로 node ownership을 명확히 유지해야 한다. |
| `mesh_group.*` | Mesh group dataset을 별도 actor로 변환, group 표시 속성 관리 | group parser, group UI, Mesh 소유권 | NODE 외 group type 구현이 비어 있어 enum 범위와 구현 범위가 불일치한다. |
| `mesh_detail.*` | 선택 Mesh의 edge/face/volume 속성 UI, shared volume control, direct apply 처리 | ModelTree 선택 UI, Mesh 생성/삭제 | UI state와 모든 Mesh에 적용되는 shared setting이 한 class에 공존한다. |
| `mesh_group_detail.*` | MeshGroup 목록 표시, group 선택, show/hide, 삭제, point size/color 편집 | MeshGroup 생성, UNV parsing | group type별 UI 확장 시 `MeshGroup` 구현과 같이 수정해야 한다. |

### 6.4 코드 구조

Mesh 축의 구조 단위는 "관리자", "데이터 객체", "tree", "group", "상세 UI"로 구분한다.

| 파일 | 단위 | 종류 | 역할 |
| --- | --- | --- | --- |
| `src/mesh_manager.h` | `MeshManager::VolumeDisplaySettings` | struct | 모든 volume mesh에 공유 적용할 render mode, visibility, colormap, window/level, opacity, sample distance, quality, mesh color 상태 |
| `src/mesh_manager.*` | `MeshManager` | singleton class | Mesh tree와 id map을 소유하고 생성/삭제/표시 상태를 조율 |
| `src/mesh_manager.cpp` | `buildVolumeDisplaySettingsFromMesh()` | namespace-local helper | 특정 Mesh의 volume 상태를 shared setting 구조체로 복사 |
| `src/mesh_manager.cpp` | `InsertMesh()` | member function | `Mesh::New()`로 객체 생성, `VtkViewer`에 actor 등록, tree와 map에 저장 |
| `src/mesh_manager.cpp` | `ShowMesh()`, `HideMesh()` | member function | 선택 node subtree를 순회하며 Mesh visibility와 tree icon state 갱신 |
| `src/mesh_manager.cpp` | `DeleteMesh()` | member function | root 외 node subtree의 Mesh 객체를 map에서 제거하고 tree node 삭제 |
| `src/mesh_manager.cpp` | `SetSharedVolumeDisplaySettings()` 계열 | member function | volume 표시 설정을 저장하고 모든 volume Mesh에 적용 |
| `src/mesh_manager.cpp` | `RegisterXsfStructure()`, `DeleteXsfStructure()` | member function | 원자 구조를 ModelTree에 표시하기 위한 placeholder Mesh node 등록/삭제 |
| `src/mesh.h` | `Mesh::VolumeRenderMode` | enum class | surface actor 표시와 VTK volume rendering 표시를 구분 |
| `src/mesh.h` | `Mesh::VolumeQuality` | enum class | low/medium/high quality dataset 선택 |
| `src/mesh.*` | `Mesh` | class | 하나의 Mesh id/name, VTK dataset, mapper, actor, volume 상태, MeshGroup 목록을 보관 |
| `src/mesh.cpp` | `Mesh::New()` | static factory | id/name 부여, dataset 저장, mapper/actor pipeline 초기화 |
| `src/mesh.cpp` | `createMeshMapper()`, `createMeshActor()` | private member function | edge/face/volume surface용 `vtkDataSetMapper`와 `vtkActor` 생성 |
| `src/mesh.cpp` | `ensureVolumeRenderPipeline()` | private member function | `vtkSmartVolumeMapper`, `vtkVolumeProperty`, transfer/opacity function, `vtkVolume` 생성 |
| `src/mesh.cpp` | `updateVolumeDataRange()` 계열 | private member function | scalar range, colormap, opacity, sample distance, visibility 갱신 |
| `src/mesh.cpp` | `SetDisplayMode()` | member function | face/volume surface actor의 wireframe/shaded/wire-shaded property 설정 |
| `src/mesh.cpp` | `SetMeshGroups()`, `DeleteMeshGroup()` | member function | MeshGroup actor를 Viewer에 추가/제거하고 group vector 관리 |
| `src/lcrs_tree.*` | `TreeNode` | class | id, label, parent/child/sibling pointer, icon state 저장 |
| `src/lcrs_tree.*` | `LcrsTree` | class | root 생성, node insert/delete, const/mutable traversal 제공 |
| `src/mesh_group.*` | `MeshGroup` | class | group id/name/type, group dataset, mapper, actor, 표시 속성 관리 |
| `src/mesh_detail.*` | `MeshDetail` | singleton class | Mesh 상세 창과 volume control table 렌더링, UI 변경 flag 관리 |
| `src/mesh_group_detail.*` | `MeshGroupDetail` | singleton class | Mesh group 창, 선택 group 상태, group 속성 편집 UI 관리 |

### 6.5 실행 흐름

Mesh 축 초기화는 `MeshManager::Instance()`가 처음 호출될 때 시작된다. `main.cpp`는 `MeshManager::Instance()`를 명시적으로 호출해 singleton을 준비하고, 생성자에서 root Mesh와 root tree node를 만든다.

```text
main.cpp
-> MeshManager::Instance()
   -> MeshManager::MeshManager()
      -> Mesh::New("Mesh")
         -> Mesh::GenerateNewId()
         -> createMeshMapper()
         -> createMeshActor()
      -> LcrsTree::New(rootMeshId, rootMeshName)
      -> m_IdToMeshMap[rootId] = root Mesh
```

일반 mesh file이 로드될 때는 `FileLoader`가 dataset을 만들고 `MeshManager`에 등록한다.

```text
FileLoader::readVtkFile() / readVtuFile() / readUnvFile()
-> vtk reader 또는 UnvReader로 vtkDataSet 생성
-> MeshManager::InsertMesh(name, edgeDataSet, faceDataSet, volumeDataSet, parentId)
   -> Mesh::New()
      -> edge/face/volume mapper 생성
      -> edge/face/volume actor 생성
      -> volumeDataSet이 있으면 volume render pipeline 준비
   -> VtkViewer::AddActor(edge/face/volume surface actor)
   -> 필요 시 VtkViewer::AddVolume(volume render actor)
   -> LcrsTree::InsertItem(meshId, name, parentNode)
   -> m_IdToMeshMap[meshId]에 Mesh 소유권 저장
   -> shared volume setting이 있으면 새 Mesh에 적용
```

XSF grid와 CHGCAR grid는 일반 Mesh와 같은 `Mesh` 객체로 들어오지만, 부모 node가 원자 구조 node라는 점이 다르다.

```text
FileLoader 또는 AtomsTemplate
-> MeshManager::RegisterXsfStructure(structureName)
   -> actor 없는 placeholder Mesh 생성
   -> root 아래 structure node 등록
-> grid vtkDataSet 생성
-> MeshManager::InsertMesh(gridName, nullptr, nullptr, gridDataSet, structureId)
   -> structure node 아래 grid mesh 등록
-> Mesh::SetVolumeQualityDataSets(high/medium/low surface, high/medium/low volume)
-> MeshDetail::RenderVolumeControls() 또는 ChargeDensity UI에서 표시/색상/quality 제어
```

Mesh 표시/숨김은 tree subtree 단위로 작동한다. `ModelTree`의 눈 아이콘, `MeshDetail`의 visibility checkbox, `ChargeDensityUI`의 grid 표시 토글이 모두 이 경로를 사용할 수 있다.

```text
ModelTree 또는 MeshDetail
-> MeshManager::ShowMesh(id) / HideMesh(id)
   -> LcrsTree::GetTreeNodeByIdMutable(id)
   -> TraverseTreeMutable(startNode)
      -> MeshManager::GetMeshByIdMutable(nodeId)
      -> Mesh::SetEdgeMeshVisibility(...)
      -> Mesh::SetFaceMeshVisibility(...)
      -> Mesh::SetVolumeMeshVisibility(...)
      -> TreeNode::SetIconState(...)
   -> MeshManager::SetParentIconState(node)
```

삭제 흐름은 Mesh 객체 제거와 tree node 제거를 분리해서 봐야 한다. `Mesh` 소멸자가 `VtkViewer`에서 actor와 volume을 제거하므로, `m_IdToMeshMap`에서 객체가 erase되는 순간 scene 정리도 함께 일어난다.

```text
ModelTree delete 또는 FileLoader rollback
-> MeshManager::DeleteMesh(id) 또는 DeleteXsfStructure(id)
   -> target node subtree 순회
   -> m_IdToMeshMap.erase(nodeId)
      -> Mesh::~Mesh()
         -> VtkViewer::RemoveActor(edge/face/volume/streamline actor)
         -> VtkViewer::RemoveVolume(volume render actor)
         -> VtkViewer::RemoveActor2D(scalar bar actor)
   -> LcrsTree::DeleteItem(id)
      -> node link 정리
      -> child node recursive delete
```

Toolbar의 display mode 버튼은 Mesh 전체에 적용된다.

```text
Toolbar display mode 클릭
-> MeshManager::SetAllDisplayMode(mode)
-> 모든 Mesh::SetDisplayMode(mode)
   -> face/volume surface actor representation 변경
   -> edge visibility 변경
   -> VtkViewer::RequestRender()
```

MeshDetail의 volume control은 단일 Mesh와 shared setting 모드가 함께 존재한다.

```text
ModelTree에서 Mesh 선택
-> MeshDetail UI state를 선택 Mesh 상태로 동기화
-> App::renderImGuiWindows()
-> MeshDetail::Render(selectedMeshId)
   -> edge/face/volume table 렌더링
   -> direct apply 또는 Apply 버튼 처리
   -> Mesh setter 호출
      -> volume data range/color/opacity/sample distance/visibility 갱신
      -> VtkViewer::RequestRender()

Atoms/ChargeDensity 창의 grid control
-> MeshDetail::RenderVolumeControls(meshId, tableId, showRenderMode)
-> m_VolumeUseSharedSettings = false
-> 선택 grid Mesh에만 volume setting 적용
```

MeshGroup 흐름은 현재 UNV reader에서 만들어진 group을 Mesh에 붙이고, `MeshGroupDetail`에서 표시 속성을 바꾸는 형태이다.

```text
FileLoader::readUnvFile()
-> UnvReader::ReadUnvFile()
-> MeshManager::InsertMesh(...)
-> Mesh::SetMeshGroups(unvReader->MoveMeshGroups())
   -> VtkViewer::AddActor(meshGroup actor)

App::renderImGuiWindows()
-> MeshGroupDetail::Render(selectedMeshId)
   -> group table 렌더링
   -> visibility/point size/color/delete 처리
```

모듈 간 상호작용은 다음 표처럼 정리할 수 있다.

| 상호작용 대상 | 방향 | 설명 |
| --- | --- | --- |
| `FileLoader -> MeshManager` | 호출 | VTK/VTU/UNV와 XSF grid Mesh 등록 |
| `MeshManager -> Mesh` | 소유/호출 | `MeshUPtr` 소유, 표시/삭제/설정 적용 |
| `MeshManager -> LcrsTree` | 소유/호출 | UI tree node 생성/삭제/순회 |
| `MeshManager -> VtkViewer` | 호출 | Mesh actor/volume을 scene에 추가 |
| `Mesh -> VtkViewer` | 호출 | property 변경 후 render 요청, 소멸 시 actor 제거 |
| `ModelTree -> MeshManager/MeshDetail` | 호출 | 선택 Mesh id, show/hide/delete, UI state sync |
| `MeshDetail -> MeshManager/Mesh` | 호출 | 상세 UI 값 적용 |
| `Toolbar -> MeshManager` | 호출 | 전체 display mode 적용 |
| `VtkViewer -> MeshManager/Mesh` | 호출 | volume interaction LOD에서 sample distance 자동 모드 조정 |

### 6.6 데이터 구조와 상태

`MeshManager`의 핵심 상태는 tree와 map의 동기화이다.

| 이름 | 타입 | 위치 | 역할/수명 |
| --- | --- | --- | --- |
| `m_MeshTree` | `LcrsTreeUPtr` | `MeshManager` | ModelTree에 표시할 Mesh 계층 구조, `MeshManager` 생명주기 동안 유지 |
| `m_IdToMeshMap` | `std::unordered_map<int32_t, MeshUPtr>` | `MeshManager` | Mesh id와 실제 Mesh 객체 매핑, Mesh 객체의 유일 소유자 |
| `m_XsfStructureIds` | `std::vector<int32_t>` | `MeshManager` | XSF/POSCAR/CHGCAR 등 구조 placeholder node id 목록 |
| `m_HasSharedVolumeDisplaySettings` | `bool` | `MeshManager` | shared volume setting 초기화 여부 |
| `m_SharedVolumeDisplaySettings` | `VolumeDisplaySettings` | `MeshManager` | 모든 volume Mesh에 공유 적용할 표시 설정 |

`VolumeDisplaySettings`는 volume UI와 Mesh 상태 사이의 snapshot 구조이다.

| 필드 | 타입 | 의미 |
| --- | --- | --- |
| `renderMode` | `Mesh::VolumeRenderMode` | surface/volume rendering 모드 |
| `volumeVisibility` | `bool` | volume Mesh 전체 표시 여부 |
| `colorPreset` | `Mesh::VolumeColorPreset` | `common::ColorMapPreset` alias |
| `colorMidpoint`, `colorSharpness` | `double` | colormap curve 제어 |
| `window`, `level` | `double` | scalar range 표시 구간 |
| `opacityMin`, `opacityMax` | `double` | volume opacity function 양끝 값 |
| `sampleDistanceIndex` | `int` | sample distance ratio index, 현재 0~5 범위 |
| `quality` | `Mesh::VolumeQuality` | low/medium/high dataset 선택 |
| `meshColor`, `meshEdgeColor` | `double[3]` | surface actor 색상 |
| `meshOpacity` | `double` | surface actor opacity |

`Mesh`의 상태는 dataset, mapper, actor, volume rendering, group으로 나뉜다.

| 이름 | 타입 | 위치 | 역할/수명 |
| --- | --- | --- | --- |
| `m_LastId` | `static int32_t` | `Mesh` | 새 Mesh id 발급 counter |
| `m_Id` | `int32_t` | `Mesh` | Mesh 식별자, tree node id와 같아야 한다 |
| `m_Name` | `std::string` | `Mesh` | ModelTree와 UI에 표시되는 이름 |
| `m_IsXsfStructure` | `bool` | `Mesh` | actor 없는 원자 구조 placeholder 여부 |
| `m_EdgeDataSet`, `m_FaceDataSet`, `m_VolumeDataSet` | `vtkSmartPointer<vtkDataSet>` | `Mesh` | edge/face/volume surface 입력 데이터 |
| `m_EdgeMeshMapper`, `m_FaceMeshMapper`, `m_VolumeMeshMapper` | `vtkSmartPointer<vtkDataSetMapper>` | `Mesh` | surface actor용 mapper |
| `m_EdgeMeshActor`, `m_FaceMeshActor`, `m_VolumeMeshActor` | `vtkSmartPointer<vtkActor>` | `Mesh` | Viewer에 등록되는 surface actor |
| `m_VolumeMeshQualityDataSets` | `vtkSmartPointer<vtkDataSet>[3]` | `Mesh` | low/medium/high surface dataset |
| `m_VolumeRenderQualityDataSets` | `vtkSmartPointer<vtkDataSet>[3]` | `Mesh` | low/medium/high volume rendering dataset |
| `m_VolumeRenderMapper` | `vtkSmartPointer<vtkSmartVolumeMapper>` | `Mesh` | VTK volume rendering mapper |
| `m_VolumeRenderProperty` | `vtkSmartPointer<vtkVolumeProperty>` | `Mesh` | volume interpolation/color/opacity property |
| `m_VolumeRenderColor` | `vtkSmartPointer<vtkColorTransferFunction>` | `Mesh` | volume colormap transfer function |
| `m_VolumeRenderOpacity` | `vtkSmartPointer<vtkPiecewiseFunction>` | `Mesh` | volume opacity transfer function |
| `m_VolumeRenderActor` | `vtkSmartPointer<vtkVolume>` | `Mesh` | Viewer에 등록되는 volume actor |
| `m_VolumeRenderAdded` | `bool` | `Mesh` | `VtkViewer::AddVolume()` 중복 방지 flag |
| `m_VolumeDataRange` | `double[2]` | `Mesh` | scalar min/max range |
| `m_VolumeRenderMode` | `VolumeRenderMode` | `Mesh` | surface/volume mode 상태 |
| `m_VolumeQuality` | `VolumeQuality` | `Mesh` | 현재 quality index |
| `m_VolumeSampleDistanceIndex` | `int` | `Mesh` | sample distance ratio index |
| `m_VolumeMeshVisibility`, `m_VolumeSurfaceVisibility`, `m_VolumeRenderVisibility` | `bool` | `Mesh` | 전체 volume, surface actor, volume actor 표시 상태 |
| `m_VolumeMeshSuppressed` | `bool` | `Mesh` | 외부 UI에서 volume mesh를 임시로 숨기는 억제 flag |
| `m_MeshGroups` | `std::vector<MeshGroupUPtr>` | `Mesh` | MeshGroup 객체 소유 |

`LcrsTree`와 `TreeNode`는 UI tree의 구조적 상태를 가진다.

| 이름 | 타입 | 위치 | 역할/수명 |
| --- | --- | --- | --- |
| `TreeNode::m_Id` | `int32_t` | `TreeNode` | Mesh id와 같은 node id |
| `TreeNode::m_Label` | `std::string` | `TreeNode` | node 표시 이름 |
| `TreeNode::m_Parent` | `TreeNode*` | `TreeNode` | 부모 node raw pointer |
| `TreeNode::m_LeftChild` | `TreeNode*` | `TreeNode` | 첫 child raw pointer |
| `TreeNode::m_RightSibling` | `TreeNode*` | `TreeNode` | 다음 sibling raw pointer |
| `TreeNode::m_LeftSibling` | `TreeNode*` | `TreeNode` | 이전 sibling raw pointer |
| `TreeNode::m_IconState` | `IconState` | `TreeNode` | visible/hidden/partial UI 상태 |
| `LcrsTree::m_Root` | `TreeNode*` | `LcrsTree` | root node, destructor에서 recursive delete |

UI 파일의 상태는 대부분 현재 선택 Mesh에 대한 임시 편집값과 변경 flag이다.

| 이름 | 타입 | 위치 | 역할/수명 |
| --- | --- | --- | --- |
| `MeshDetail::m_UiEdgeMeshColor` | `float[3]` | `MeshDetail` | edge color 편집값 |
| `MeshDetail::m_UiFaceMeshColor`, `m_UiFaceMeshEdgeColor` | `float[3]` | `MeshDetail` | face color/edge color 편집값 |
| `MeshDetail::m_UiVolumeMeshColor`, `m_UiVolumeMeshEdgeColor` | `float[3]` | `MeshDetail` | volume surface color/edge color 편집값 |
| `MeshDetail::m_UiVolumeWindow`, `m_UiVolumeLevel` | `float` | `MeshDetail` | volume window/level UI 값 |
| `MeshDetail::m_UiVolumeDirectApply` | `bool` | `MeshDetail` | slider 변경 즉시 Mesh에 반영할지 여부 |
| `MeshDetail::m_VolumeUseSharedSettings` | `bool` | `MeshDetail` | 전체 volume Mesh 공유 적용 여부 |
| `MeshDetail::s_Has...Changed` | `static bool` | `MeshDetail` | Apply 버튼 표시와 변경 상태 추적 |
| `MeshGroupDetail::s_SelectedMeshGroupId` | `static int32_t` | `MeshGroupDetail` | 현재 선택 group id |
| `MeshGroupDetail::s_DeleteMeshGroupId` | `static int32_t` | `MeshGroupDetail` | 삭제 대기 group id |
| `MeshGroupDetail::m_UiPointSize` | `float` | `MeshGroupDetail` | group point size 편집값 |
| `MeshGroupDetail::m_UiGroupColor` | `float[3]` | `MeshGroupDetail` | group color 편집값 |

### 6.7 오류 처리와 주의점

- `MeshManager::InsertMesh()`는 `parentId < 0`, `Mesh::New()` 실패, parent node 없음에 대해 `nullptr`을 반환한다. 호출자는 반환값을 확인해야 한다.
- `Mesh::New()`는 `name == nullptr`이면 `nullptr`을 반환한다. dataset이 모두 null이면 actor가 없는 Mesh가 만들어질 수 있는데, XSF structure placeholder는 이 특성을 사용한다.
- `Mesh` 소멸자는 `VtkViewer::Instance()`를 호출해 actor와 volume을 제거한다. 앱 종료 순서에서 `VtkViewer` singleton 수명과 충돌하지 않는지 확인해야 한다.
- `MeshManager::ShowMesh()`는 `MeshDetail`의 UI visibility flag를 참조해 edge/face/volume visibility를 복원한다. 데이터 관리자와 현재 UI 상태가 결합되어 있으므로, UI 값이 오래된 상태이면 show 동작이 예상과 다를 수 있다.
- `LcrsTree`는 raw pointer 기반이며 `DeleteItem()`이 link를 정리한 뒤 subtree를 recursive delete한다. tree node를 외부에서 장기 보관하면 삭제 후 dangling pointer가 된다.
- `LcrsTree::isExistingId()`는 id 중복 시 `assert(false)` 후 true를 반환한다. release build에서는 assert가 사라지므로 중복 id 실패 경로를 return 값으로 확인해야 한다.
- `Mesh::ensureVolumeRenderPipeline()`은 `vtkImageData` 또는 `vtkRectilinearGrid`가 아니면 warning을 남기고 surface 모드로 되돌린다. 일반 unstructured grid를 volume rendering으로 보려고 할 때 이 경로를 확인한다.
- `Mesh::SetVolumeQuality()`는 quality dataset이 비어 있으면 high 또는 surface dataset을 fallback으로 사용한다. low/medium dataset을 추가할 때 surface와 volume dataset 배열 3개 슬롯을 함께 채워야 한다.
- `Mesh::SetVolumeRenderMode()`는 mode 변경 시 surface visibility와 volume render visibility를 함께 바꾼다. 외부에서 `SetVolumeSurfaceVisibility()`와 `SetVolumeRenderVisibility()`를 따로 호출하는 경로와 충돌하지 않는지 봐야 한다.
- `MeshGroup`은 enum상 `NODE`, `EDGE`, `FACE`, `VOLUME`을 지원하지만 `createGroupMapper()`는 현재 `NODE`에서만 `vtkVertexGlyphFilter`를 연결한다. 다른 group type을 실제 생성하면 mapper 입력이 비어 있을 수 있으므로 구현 보강이 필요하다.
- `MeshGroup::SetVisibility()`, `SetPointSize()`, `SetGroupColor()`는 actor property를 바꾸지만 직접 `VtkViewer::RequestRender()`를 호출하지 않는다. group UI 변경 직후 즉시 갱신이 필요하면 render 요청 경로를 추가해야 한다.
- `Mesh::DeleteMeshGroup()`은 개별 group 삭제 시 `VtkViewer::RemoveActor()`를 호출하지만, `Mesh::~Mesh()`는 `m_MeshGroups`에 남은 group actor를 순회 제거하지 않는다. group이 있는 Mesh를 통째로 삭제할 때 group actor가 scene에 남는지 추가 검증이 필요하다.
- 불완전 요소 검토 기준으로 6장 대상 `.cpp/.h` 파일은 현재 `CMakeLists.txt`의 executable source 목록에 포함되어 있다. 빌드 스크립트가 선택한 `SRC_DIR`을 `webassembly/src`로 staging한 뒤 CMake 목록을 사용한다는 전제를 함께 확인해야 한다.
- 6장 대상에서 헤더 선언만 있고 구현이 없는 함수는 확인되지 않는다. 다만 `mesh_manager.h`에는 실제 타입명 `LcrsTreeUPtr`와 다른 `class LcrsTreUPtr;` forward declaration이 남아 있다. 현재 사용되지 않는 선언이라 동작 문제는 없지만 오타성 잔재로 정리 후보이다.
- `Mesh::createStreamLineMapper()`, `createStreamLineActor()`, `createScalarBarActor()`는 구현되어 있지만 `Mesh::New()`의 호출부가 주석 처리되어 있다. `GetStreamLineActor()`와 `GetScalarBarActor()`도 현재 프로젝트 루트 기준 활성 호출 흔적이 없어 비활성/실험 기능 후보로 분류한다.
- `MeshManager::DeleteAllXsfStructures()`와 `MeshManager::HasXsfStructures()`는 구현 또는 inline 선언은 있으나 현재 프로젝트 루트 기준 호출 흔적이 없다. 향후 일괄 clear API로 유지할지 제거할지 판단이 필요하다.
- `MeshManager::SetDisplayMode(int32_t id, MeshDisplayMode mode)`는 단일 Mesh display mode API로 구현되어 있으나 현재 toolbar는 `SetAllDisplayMode()`를 사용한다. 단일 적용 UI가 없다면 미사용 public API 후보이다.
- `MeshGroupDetail::GetSelectedMeshGroupId()`, `SetHasPointSizeChanged()`, `SetHasGroupColorChanged()`는 현재 프로젝트 루트 기준 외부 호출 흔적이 없다. group selection 외부 연동을 계획한 API인지 확인할 필요가 있다.

### 6.8 변경 시 체크리스트

- 새 mesh 파일 포맷을 추가하면 parser/reader가 `vtkDataSet`을 만든 뒤 `MeshManager::InsertMesh()`로 들어오는가?
- Mesh id와 tree node id가 항상 같은 값으로 유지되는가?
- Mesh 삭제 경로에서 `m_IdToMeshMap` erase, `Mesh` destructor의 actor 제거, `LcrsTree::DeleteItem()`이 모두 실행되는가?
- MeshGroup이 붙은 Mesh를 삭제할 때 group actor가 `VtkViewer`에서 함께 제거되는가?
- actor 또는 volume을 새로 만들면 `VtkViewer::AddActor()`, `AddVolume()`, 제거 시 `RemoveActor()`, `RemoveVolume()` 경로가 맞는가?
- 새 `MeshDisplayMode`를 추가하면 `viewer_enums.h`, `Toolbar`, `Mesh::SetDisplayMode()`, 전체 적용 경로를 함께 수정했는가?
- 새 volume 표시 속성을 추가하면 `Mesh` 멤버/getter/setter, `MeshManager::VolumeDisplaySettings`, `buildVolumeDisplaySettingsFromMesh()`, `applyVolumeDisplaySettingsToMesh()`, `MeshDetail` UI state, `ModelTree` 선택 동기화를 함께 수정했는가?
- volume quality를 바꾸면 high/medium/low surface dataset과 volume rendering dataset 배열의 fallback 정책이 의도대로 동작하는가?
- shared volume setting을 수정하면 기존 Mesh뿐 아니라 이후 `InsertMesh()`로 추가되는 새 Mesh에도 같은 설정이 적용되는가?
- XSF/CHGCAR grid Mesh를 추가하거나 삭제하면 parent structure node, `m_XsfStructureIds`, AtomsTemplate 구조 visibility, charge density data entry가 함께 정리되는가?
- 새 `MeshGroupType`을 추가하면 `mesh_group_enum.h`, `MeshGroup::createGroupMapper()`, `MeshGroupDetail` icon/table/property UI, `UnvReader` group 생성 경로를 함께 보강했는가?
- tree 구조를 바꾸면 `LcrsTree`의 parent/child/sibling pointer link, recursive traversal, parent icon state 갱신을 함께 검증했는가?
- Mesh property setter를 추가하면 마지막에 `VtkViewer::RequestRender()`가 필요한지 확인했는가?
- 6장 대상 파일을 새로 추가하거나 분리하면 `CMakeLists.txt` source 목록과 build script의 `SRC_DIR` staging 결과를 같이 확인했는가?

### 6.9 요약

```text
- 6장의 중심은 MeshManager, Mesh, LcrsTree이다.
- MeshManager는 Mesh 객체의 유일 소유자이며 id map과 UI tree를 함께 관리한다.
- Mesh는 VTK dataset을 mapper/actor/volume pipeline으로 변환하고 표시 속성을 직접 갱신한다.
- 일반 VTK/VTU/UNV mesh와 XSF/CHGCAR grid mesh는 모두 MeshManager::InsertMesh() 경로로 등록된다.
- LcrsTree는 ModelTree 표시와 subtree show/hide/delete의 기준 구조이다.
- MeshDetail은 Mesh 속성을 직접 변경하는 UI이며 shared volume setting까지 관리한다.
- MeshGroup은 현재 NODE group 중심 구현이며 EDGE/FACE/VOLUME group은 구현 보강 후보이다.
- Mesh 축을 수정할 때는 객체 소유권, tree node, actor 등록/제거, RequestRender(), shared volume setting을 함께 확인해야 한다.
```

## 7. UI 표시 축 분석

**파일명:** `src/model_tree.h`, `src/model_tree.cpp`, `src/mesh_detail.h`, `src/mesh_detail.cpp`, `src/mesh_group_detail.h`, `src/mesh_group_detail.cpp`, `src/toolbar.h`, `src/toolbar.cpp`, `src/custom_ui.h`, `src/custom_ui.cpp`, `src/test_window.h`, `src/test_window.cpp`, `src/font_manager.h`, `src/font_manager.cpp`, `src/icon/*.h`, `src/atoms/ui/atom_editor_ui.h`, `src/atoms/ui/atom_editor_ui.cpp`, `src/atoms/ui/bond_ui.h`, `src/atoms/ui/bond_ui.cpp`, `src/atoms/ui/bravais_lattice_ui.h`, `src/atoms/ui/bravais_lattice_ui.cpp`, `src/atoms/ui/bz_plot_ui.h`, `src/atoms/ui/bz_plot_ui.cpp`, `src/atoms/ui/cell_info_ui.h`, `src/atoms/ui/cell_info_ui.cpp`, `src/atoms/ui/charge_density_ui.h`, `src/atoms/ui/charge_density_ui.cpp`, `src/atoms/ui/periodic_table_ui.h`, `src/atoms/ui/periodic_table_ui.cpp`, `src/atoms/ui/ui_color_utils.h`, `src/atoms/ui/atoms_template_main_window_ui.h`, `src/atoms/ui/atoms_template_main_window_ui.cpp`

### 7.1 분석 주안점

7장은 실제 사용자가 보는 ImGui 창과 조작 패널이 어떤 객체 상태를 읽고 쓰는지 확인하는 단계이다. 3장에서 `App`이 창 표시 flag와 dock layout을 관리한다는 점을 봤고, 5장과 6장에서 Viewer/Mesh 렌더링 축을 확인했다. 여기서는 그 상태들이 `ModelTree`, `Toolbar`, detail 창, atoms UI 창을 통해 어떻게 표시되고 변경되는지 추적한다.

핵심 질문은 다음과 같다.

```text
1. App::renderImGuiWindows()는 어떤 순서로 UI 창을 호출하는가?
2. ModelTree는 일반 Mesh tree와 원자 구조 tree를 어떤 방식으로 함께 표시하는가?
3. Toolbar는 Viewer 위에서 어떤 즉시 실행 명령을 발생시키는가?
4. MeshDetail/MeshGroupDetail은 선택 상태와 UI 편집값을 어떻게 동기화하는가?
5. Atoms UI 모듈은 AtomsTemplate과 domain/infrastructure 계층을 어떤 방향으로 호출하는가?
6. FontManager와 icon header는 ImGui font atlas, glyph macro, resource 파일과 어떻게 연결되는가?
7. 디버그/비활성 UI 파일은 실제 빌드와 실행 흐름에서 어떻게 분류해야 하는가?
```

이 장의 결론은 "UI 축은 단순 표시 계층이 아니라 상태 변경 진입점"이라는 것이다. 많은 UI 함수가 `AtomsTemplate`, `MeshManager`, `VtkViewer`, `ChargeDensityRenderer`를 직접 호출하므로, UI 변경은 도메인 상태와 렌더링 side effect를 함께 검토해야 한다.

### 7.2 직접 의존성

UI 표시 축은 include가 넓고 호출 방향도 다양하다. 파일별 직접 의존성은 다음과 같이 정리할 수 있다.

| 파일 | 직접 의존성 | 역할 | 주의할 점 |
| --- | --- | --- | --- |
| `src/model_tree.h` | `singleton_macro.h`, ImGui, `<cstdint>` | Model Tree singleton 선언 | 선택 Mesh id와 삭제 대기 상태를 static으로 보관한다. |
| `src/model_tree.cpp` | `app.h`, `font_manager.h`, `mesh_manager.h`, `lcrs_tree.h`, `mesh_detail.h`, ImGui, `AtomsTemplate`, `ChargeDensityUI`, atoms domain manager | Mesh tree, Crystal Structure tree, 삭제/측정 삭제 popup 렌더링 | UI 파일이지만 atom/bond/measurement/grid visibility를 직접 조작한다. |
| `src/mesh_detail.*` | `mesh_manager.h`, `app.h`, `font_manager.h`, ImGui, VTK actor | 선택 Mesh의 edge/face/volume 속성 UI | Mesh 상태 변경과 shared volume setting 적용 경로를 가진다. |
| `src/mesh_group_detail.*` | `mesh.h`, `app.h`, `font_manager.h`, `mesh_manager.h`, ImGui | MeshGroup 목록과 group 속성 UI | group 삭제/선택 상태를 static 변수로 관리한다. |
| `src/toolbar.h` | `singleton_macro.h`, `toolbar_enums.h`, `viewer_enums.h`, `texture.h`, `<unordered_map>` | Viewer overlay toolbar 선언 | icon texture map을 enum key로 보관한다. |
| `src/toolbar.cpp` | `app.h`, `atoms_template.h`, `cell_manager.h`, `mesh_manager.h`, `vtk_viewer.h`, `charge_density_ui.h`, ImGui/internal, icon header | Viewer 상단/하단 조작 UI 구현 | Mesh, camera, cell axis, charge density animation을 직접 호출한다. |
| `src/custom_ui.*` | `app.h`, ImGui | 투명 icon button helper | 현재 활성 호출 흔적이 없는 공통 UI helper 후보이다. |
| `src/test_window.*` | `vtk_viewer.h`, `font_manager.h`, `log_config.h`, VTK source/mapper/actor | VTK actor 생성 테스트 창 | 렌더 호출은 현재 App에서 주석 처리되어 있다. |
| `src/font_manager.*` | `log_config.h`, `app.h`, `font_icon_enums.h`, `icon/*.h`, ImGui | 기본 폰트와 icon font atlas 구성 | 현재 init은 FontAwesome6 Solid만 실제 load한다. |
| `src/icon/*.h` | 없음 또는 generated macro | icon font 파일명, glyph range, glyph macro 제공 | font 파일과 glyph range, `FontIcon`, load 함수가 같이 맞아야 한다. |
| `src/atoms/ui/atom_editor_ui.*` | `AtomsTemplate`, `ui_color_utils.h`, atom/bond/cell domain, log, ImGui | Created Atoms 편집 UI | atom table이 domain 전역 상태를 직접 읽는다. |
| `src/atoms/ui/bond_ui.*` | `AtomsTemplate`, `bond_manager`, log, ImGui | Bond 생성/삭제/스타일/거리 UI | 실제 bond 계산과 렌더 갱신은 domain/AtomsTemplate로 위임한다. |
| `src/atoms/ui/bravais_lattice_ui.*` | crystal structure/system, atom/cell domain, `App`, `AtomsTemplate`, log | 14개 Bravais lattice 선택/파라미터 UI | lattice 적용 전 overlap warning popup을 가진다. |
| `src/atoms/ui/bz_plot_ui.*` | `AtomsTemplate`, `special_points.h`, `cell_manager.h`, `App`, log | BZ plot path/options/toggle UI | BZ 계산/렌더링은 `AtomsTemplate`/domain controller로 위임한다. |
| `src/atoms/ui/cell_info_ui.*` | `AtomsTemplate`, `cell_manager`, log, ImGui | cell matrix 표시/편집 UI | edit mode 종료 시 `AtomsTemplate::applyCellChanges()`를 호출한다. |
| `src/atoms/ui/charge_density_ui.*` | `AtomsTemplate`, `ChargeDensityRenderer`, `MagnetizationArrowRenderer`, `MeshManager`, `MeshDetail`, `LcrsTree`, colormap, VTK/GLFW/Emscripten | density info, isosurface, slice, magnetization arrow UI | UI, renderer, mesh grid visibility, PNG export가 한 파일에 많이 모여 있다. |
| `src/atoms/ui/periodic_table_ui.*` | `AtomsTemplate`, `ElementDatabase`, `cell_manager`, `ui_color_utils.h`, log | 주기율표/원소 선택/원자 추가 UI | 선택 원소와 입력 좌표를 UI 상태로 보관한다. |
| `src/atoms/ui/ui_color_utils.h` | ImGui, `<algorithm>`, `atoms/domain/color.h` | domain color와 ImGui 색 변환 helper | header-only inline helper이다. |
| `src/atoms/ui/atoms_template_main_window_ui.*` | 하위 atoms UI 모듈, ImGui | Atoms UI 통합 창 파사드 후보 | 현재 `CMakeLists.txt`에서 주석 처리되어 실제 빌드 대상이 아니다. |

### 7.3 책임 범위

UI 축 파일은 창을 그리는 역할뿐 아니라 상태 변경을 트리거하는 역할도 갖는다.

| 파일 | 담당하는 것 | 담당하지 않는 것 | 분리/개선 후보 |
| --- | --- | --- | --- |
| `model_tree.*` | Mesh tree, Crystal Structure tree, atom/bond/measurement/grid 하위 tree, visibility toggle, 삭제 popup | Mesh/Atom 데이터의 실제 소유, VTK actor 생성 | 파일 크기가 크고 atoms domain 상태를 많이 직접 참조하므로 tree row renderer 단위 분리 후보이다. |
| `mesh_detail.*` | 선택 Mesh의 표시 속성 편집, volume rendering control | Mesh 생성/삭제, tree 렌더링 | 6장에서 본 shared volume setting과 UI state 결합이 강하다. |
| `mesh_group_detail.*` | MeshGroup 목록/선택/표시/삭제/point style 편집 | MeshGroup 생성, group type별 mapper 구현 | group type이 늘어나면 UI와 `MeshGroup` 구현을 함께 확장해야 한다. |
| `toolbar.*` | Viewer overlay 조작 버튼, mesh display mode, projection, reset view, cell axis align, charge density animation, arrow rotation step | dock window 표시/숨김, 상세 설정창 UI | Viewer/Atoms/Mesh 명령이 한 toolbar에 모여 있어 버튼 추가 시 영향 범위를 확인해야 한다. |
| `font_manager.*`, `icon/*.h` | ImGui 기본 font와 icon font 병합, icon debug table | UI 창 배치, 리소스 파일 배포 | enum과 load 함수, 실제 resource file의 일치성 점검이 필요하다. |
| `custom_ui.*` | 공통 icon button helper | 특정 기능 UI | 현재 미사용 후보라 유지 목적을 확인해야 한다. |
| `test_window.*` | VTK actor 생성 실험, WASM memory allocation 실험 | 제품 기능 UI | debug/test 용도이며 production UI에서 비활성이다. |
| `atoms/ui/*` | Atoms 기능별 편집/표시 UI | domain 상태의 최종 소유권, renderer 내부 pipeline | 대체로 `AtomsTemplate* parent`를 통해 domain/infrastructure 변경을 호출한다. |

### 7.4 코드 구조

주요 구조 단위는 다음과 같다.

| 파일 | 단위 | 종류 | 역할 |
| --- | --- | --- | --- |
| `src/model_tree.cpp` | `TextColoredCentered()`, `TextCentered()` 계열 | helper function | table column 안에서 icon/text를 가운데 정렬 |
| `src/model_tree.*` | `ModelTree` | singleton class | Model Tree 창의 최상위 renderer |
| `src/model_tree.cpp` | `Render()` | member function | Mesh Tree, Crystal Structure, confirm popup을 순서대로 렌더링 |
| `src/model_tree.cpp` | `renderMeshTable()`, `renderMeshTree()` | private member function | 일반 Mesh tree 표시, 선택, show/hide, 삭제 대기 처리 |
| `src/model_tree.cpp` | `renderXsfStructureTable()` | private member function | 구조별 atoms, bonds, measurements, grid data tree 표시 |
| `src/model_tree.cpp` | `renderDeleteConfirmPopup()`, `renderClearMeasurementsConfirmPopup()` | private member function | Mesh/structure 삭제와 measurement clear 확인 popup |
| `src/toolbar.*` | `Toolbar` | singleton class | Viewer overlay toolbar 상태와 rendering |
| `src/toolbar.cpp` | `init()` | private member function | mesh display/projection icon image를 `Texture`로 로드 |
| `src/toolbar.cpp` | `Render()` | member function | toolbar 위치 계산, child window 생성, 각 버튼 renderer 호출 |
| `src/toolbar.cpp` | `renderMeshDisplayModeButtons()` | private member function | wireframe/shaded/wireshaded popup과 `MeshManager::SetAllDisplayMode()` 호출 |
| `src/toolbar.cpp` | `renderProjectionModeButtons()` | private member function | perspective/parallel popup과 `VtkViewer::SetProjectionMode()` 호출 |
| `src/toolbar.cpp` | `renderBoundaryAtomsQuickButton()` | private member function | boundary atoms 표시 상태 토글 |
| `src/toolbar.cpp` | `renderChargeDensityControls()` | private member function | play/pause/restart/level slider와 `ChargeDensityUI` animation 제어 |
| `src/font_manager.*` | `FontManager` | singleton class | ImGui font atlas와 icon font map 관리 |
| `src/font_manager.cpp` | `loadFontAwesome6S()` 등 | private member function | NotoSansKR와 icon font를 merge load |
| `src/font_manager.cpp` | `SetFontIcon()`, `SetDefaultFontIcon()` | member function | 특정 icon font push/pop |
| `src/custom_ui.*` | `CustomUI::IconButton()` | static function | transparent button style helper |
| `src/test_window.*` | `TestWindow` | singleton class | VTK cone/sphere actor 생성 테스트와 memory allocation test |
| `src/atoms/ui/atom_editor_ui.*` | `AtomEditorUI` | class | atom 목록/선택/편집/이동/반경 변경 UI |
| `src/atoms/ui/bond_ui.*` | `BondUI` | class | bond operation/style/distance/performance UI |
| `src/atoms/ui/bravais_lattice_ui.*` | `BravaisLatticeUI` | class | lattice filter, parameter table, overlap warning popup |
| `src/atoms/ui/bz_plot_ui.*` | `BZPlotUI` | class | bandpath 입력, 옵션, BZ/crystal toggle, special point table |
| `src/atoms/ui/cell_info_ui.*` | `CellInfoUI` | class | cell matrix table과 edit mode apply |
| `src/atoms/ui/periodic_table_ui.*` | `PeriodicTableUI` | class | periodic table, category filter, element detail, atom add |
| `src/atoms/ui/charge_density_ui.*` | `ChargeDensityUI` | class | charge density data 정보, isosurface/slice/magnetization arrow UI |
| `src/atoms/ui/charge_density_ui.h` | `GridDataEntry`, `SimpleGridEntry`, `SliceGridEntry` | struct | grid data와 tree/simple list 표시용 entry |
| `src/atoms/ui/charge_density_ui.h` | `MagnetizationArrow...Entry` | struct | magnetization arrow tree/group 표시용 entry |
| `src/atoms/ui/charge_density_ui.h` | `SliceDisplaySettings`, `SlicePreviewCache` | struct | slice viewer 설정과 GPU texture preview cache |
| `src/atoms/ui/ui_color_utils.h` | `Clamp01()`, `ToImVec4()`, `GetContrastTextColor()` | inline function | UI 색상 변환/가독성 helper |
| `src/atoms/ui/atoms_template_main_window_ui.*` | `AtomsTemplateMainWindowUI` | class | 여러 atoms UI를 한 창에 묶는 비활성 파사드 후보 |

### 7.5 실행 흐름

UI 표시 축의 최상위 실행 흐름은 `App::renderImGuiWindows()`에서 시작한다.

```text
main loop
-> App::Render()
-> App::renderDockSpaceAndMenu()
-> App::renderImGuiWindows()
   -> VtkViewer::Render()
      -> Toolbar::Render(viewerContentSize)
   -> ModelTree::Render()
   -> AtomsTemplate::Render...Window()
   -> MeshDetail::Render(selectedMeshId)
   -> MeshGroupDetail::Render(selectedMeshId)
   -> ImGui demo / Font icon debug / background popup / progress popup
```

`ModelTree`는 일반 Mesh tree와 원자 구조 tree를 같은 창에 순서대로 표시한다.

```text
ModelTree::Render()
-> ImGui::Begin("Model Tree")
-> renderMeshTable()
   -> MeshManager::GetMeshTree()
   -> renderMeshTree(rootNode)
      -> Mesh 선택 시 MeshDetail UI state 동기화
      -> eye icon 클릭 시 MeshManager::ShowMesh()/HideMesh()
      -> trash icon 클릭 시 delete confirm popup 대기
-> renderXsfStructureTable()
   -> AtomsTemplate::GetStructures()
   -> structure별 Atoms/Bonds/Measurements/Grid data tree 구성
   -> atom/bond/label/grid visibility API 호출
   -> 필요 시 ChargeDensity/Slice/Magnetization window focus 요청
-> renderDeleteConfirmPopup()
-> renderClearMeasurementsConfirmPopup()
-> ImGui::End()
```

`Toolbar`는 Viewer 창 내부에서 overlay처럼 그려지고 즉시 명령을 발생시킨다.

```text
VtkViewer::Render()
-> ImGui::Image(m_ColorTexture)
-> Toolbar::Render(viewerContentSize)
   -> renderBoundaryAtomsQuickButton()
      -> AtomsTemplate::SetBoundaryAtomsEnabled()
   -> renderMeshDisplayModeButtons()
      -> MeshManager::SetAllDisplayMode()
   -> renderProjectionModeButtons()
      -> VtkViewer::SetProjectionMode()
   -> renderResetViewButton()
      -> VtkViewer::ResetView()
   -> renderCellAlignButtons()
      -> VtkViewer::AlignCameraToCellAxis() 또는 AlignCameraToIcellAxis()
   -> renderChargeDensityControls()
      -> ChargeDensityUI::startAnimation()/stopAnimation()/setLevelPercent()
   -> renderArrowRotationStepInput()
      -> VtkViewer::SetArrowRotateStepDeg()
```

Atoms UI 창은 `App`이 직접 atoms UI 클래스를 호출하지 않고 `AtomsTemplate`의 wrapper 함수를 통해 열린다.

```text
App::renderImGuiWindows()
-> AtomsTemplate::RenderPeriodicTableWindow()
   -> PeriodicTableUI::render()
-> AtomsTemplate::RenderCrystalTemplatesWindow()
   -> BravaisLatticeUI::render()
-> AtomsTemplate::RenderBrillouinZonePlotWindow()
   -> BZPlotUI::render()
-> AtomsTemplate::RenderCreatedAtomsWindow()
   -> AtomEditorUI::render()
-> AtomsTemplate::RenderBondsManagementWindow()
   -> BondUI::render()
-> AtomsTemplate::RenderCellInformationWindow()
   -> CellInfoUI::render()
-> AtomsTemplate::RenderChargeDensityViewerWindow()
   -> ChargeDensityUI::renderDataInformation()
   -> ChargeDensityUI::render()
-> AtomsTemplate::RenderSliceViewerWindow()
   -> ChargeDensityUI::renderDataInformation()
   -> MeshDetail::RenderVolumeControls(...)
   -> ChargeDensityUI::renderSliceViewer()
-> AtomsTemplate::RenderMagnetizationArrowViewerWindow()
   -> ChargeDensityUI::renderMagnetizationArrowViewer()
```

Charge density UI는 file/grid data와 renderer, Mesh tree visibility가 함께 연결된다.

```text
FileLoader 또는 AtomsTemplate
-> ChargeDensityUI::setGridDataEntries() 또는 loadFromParseResult()
-> ChargeDensityUI::render()
   -> renderFileSection()
   -> renderInfoSection()
   -> renderValueDistributionGraph()
   -> renderIsosurfaceSection()
      -> updateIsosurface() / rebuildMultipleIsosurfaces()
   -> renderSliceControls()
      -> updateSlice()
   -> renderSlicePreview()
      -> buildSliceImage...()
      -> uploadSlicePreviewTexture()
   -> renderMagnetizationArrowSection()
      -> updateMagnetizationArrowRenderer()
```

Font와 icon은 `main.cpp`에서 `ImGui::CreateContext()` 이후 `FontManager::Instance()`가 호출될 때 준비된다.

```text
main.cpp
-> ImGui::CreateContext()
-> FontManager::Instance()
   -> FontManager::init()
      -> NotoSansKR-Light.ttf load
      -> FontAwesome6 Solid merge load
      -> m_FontIcons[FontIcon::FontAwesome6S] 저장
```

### 7.6 데이터 구조와 상태

UI 축에서 중요한 상태는 "창 표시 flag", "선택 id", "임시 편집값", "icon/font resource"이다. 창 표시 flag는 3장의 `App`에서 관리하고, 각 UI 파일은 자신의 선택/편집 상태를 별도로 보관한다.

| 이름 | 타입 | 위치 | 역할/수명 |
| --- | --- | --- | --- |
| `ModelTree::s_SelectedMeshId` | `static int32_t` | `ModelTree` | 현재 선택된 Mesh id, `MeshDetail`/`MeshGroupDetail` 표시 기준 |
| `ModelTree::s_DeleteMeshId` | `static int32_t` | `ModelTree` | 일반 삭제 대기 id로 보이나 현재 주요 삭제 흐름은 pending popup을 사용 |
| `ModelTree::s_PendingDeleteMeshId` | `static int32_t` | `ModelTree` | 삭제 확인 popup 대상 Mesh/structure id |
| `ModelTree::s_ShowDeleteConfirmPopup` | `static bool` | `ModelTree` | 삭제 확인 popup 표시 여부 |
| `ModelTree::s_PendingClearMeasurementsStructureId` | `static int32_t` | `ModelTree` | measurement clear 대상 structure id |
| `ModelTree::s_ShowClearMeasurementsConfirmPopup` | `static bool` | `ModelTree` | measurement clear 확인 popup 표시 여부 |
| `Toolbar::m_Anchor` | `Anchor` | `Toolbar` | toolbar 상단/하단 위치 기준 |
| `Toolbar::m_MeshDisplayMode` | `MeshDisplayMode` | `Toolbar` | 현재 mesh display mode |
| `Toolbar::m_MeshDisplayIconMap` | `std::unordered_map<MeshDisplayMode, TextureUPtr>` | `Toolbar` | display mode별 icon texture |
| `Toolbar::m_ProjectionMode` | `ProjectionMode` | `Toolbar` | 현재 camera projection mode |
| `Toolbar::m_ProjectionIconMap` | `std::unordered_map<ProjectionMode, TextureUPtr>` | `Toolbar` | projection mode별 icon texture |
| `FontManager::m_FontIcons` | `std::unordered_map<FontIcon, ImFont*>` | `FontManager` | icon font 선택용 ImFont pointer map |
| `FontManager::m_DefaultFontConfig` | `ImFontConfig` | `FontManager` | icon font merge 설정 |
| `TestWindow::m_TestPtrs` | `std::vector<void*>` | `TestWindow` | memory allocation test pointer 목록 |
| `AtomEditorUI::m_parent` | `AtomsTemplate*` | `AtomEditorUI` | domain/renderer 상태 접근 통로 |
| `AtomEditorUI::m_boundaryAtomsEnabled` | `bool` | `AtomEditorUI` | boundary atoms quick state 캐시 |
| `BravaisLatticeUI::m_latticeParams` | `std::array<BravaisParameters, 14>` | `BravaisLatticeUI` | 14개 Bravais lattice별 입력 파라미터 |
| `BravaisLatticeUI::m_show...` | `bool` | `BravaisLatticeUI` | 결정계 필터 표시 상태 |
| `BZPlotUI::m_pathInput` | `char[128]` | `BZPlotUI` | bandpath 입력 문자열 |
| `BZPlotUI::m_npointsInput` | `int` | `BZPlotUI` | bandpath 보간 점 개수 |
| `BZPlotUI::m_showingBZ` | `bool` | `BZPlotUI` | crystal/BZ 표시 전환 상태 |
| `CellInfoUI::m_editMode`, `m_prevEditMode` | `bool` | `CellInfoUI` | cell matrix 편집 모드와 종료 감지 |
| `PeriodicTableUI::m_selectedElementSymbol` | `std::string` | `PeriodicTableUI` | 선택된 원소 symbol |
| `PeriodicTableUI::m_category` | `int` | `PeriodicTableUI` | element category filter |
| `PeriodicTableUI::m_atomPosition` | `float[3]` | `PeriodicTableUI` | Cartesian atom position 입력값 |
| `ChargeDensityUI::m_renderer` | `std::unique_ptr<ChargeDensityRenderer>` | `ChargeDensityUI` | 현재 선택/기본 density renderer |
| `ChargeDensityUI::m_auxRenderers` | `std::unordered_map<std::string, std::unique_ptr<ChargeDensityRenderer>>` | `ChargeDensityUI` | grid별 보조 renderer |
| `ChargeDensityUI::m_gridDataEntries` | `std::vector<GridDataEntry>` | `ChargeDensityUI` | XSF/CHGCAR grid data entry 목록 |
| `ChargeDensityUI::m_simpleGridVisibility`, `m_sliceGridVisibility` | `std::unordered_map<std::string, bool>` | `ChargeDensityUI` | grid별 isosurface/slice 표시 상태 |
| `ChargeDensityUI::m_slicePreviewCaches`, `m_slicePopupCaches` | `std::unordered_map<std::string, SlicePreviewCache>` | `ChargeDensityUI` | slice preview/popup texture cache |
| `ChargeDensityUI::m_isPlaying` | `bool` | `ChargeDensityUI` | density level animation 상태 |

`MeshDetail`과 `MeshGroupDetail`의 UI 상태는 6.6절에서 이미 상세히 정리했다. 7장에서는 이들이 `App::renderImGuiWindows()`에서 선택 Mesh id를 기준으로 표시되는 UI 창이라는 점을 기억하면 된다.

### 7.7 오류 처리와 주의점

- `ModelTree::Render()`는 `ImGui::Begin()` 반환값을 확인하지 않고 바로 table과 popup을 렌더링한다. 창이 collapsed 상태일 때도 내부 렌더 비용이 발생할 수 있다.
- `model_tree.cpp`의 `TextColoredCentered()`, `TextCentered()`, `TextCenteredInt()`, `TextCenteredSizeT()`는 header에 없지만 전역 외부 linkage 함수로 정의되어 있다. 파일 내부 helper 의도라면 anonymous namespace 또는 `static` 후보이다.
- `renderXsfStructureTable()`은 atom, bond, measurement, charge density, slice, magnetization arrow visibility를 모두 다룬다. 작은 UI 수정도 `AtomsTemplate`, `ChargeDensityUI`, `MeshManager`, `App` focus 요청까지 영향을 줄 수 있다.
- `Toolbar::init()`은 icon image load 실패를 직접 확인하지 않고 `Texture::New(img.get())`로 이어진다. 5.7절에서 언급한 이미지/텍스처 null 처리 주의점이 toolbar에도 그대로 적용된다.
- `Toolbar::Render()`는 Viewer content region 기준으로 toolbar 위치를 계산한다. Viewer 창 크기나 docking 상태가 바뀌면 버튼 겹침 여부를 실제 viewport에서 확인해야 한다.
- `FontManager::init()`은 현재 `loadFontAwesome6S()`만 호출한다. 반면 `FontIcon` enum과 `SetFontIcon()`은 여러 icon font를 지원하므로, load하지 않은 font를 `SetFontIcon()`으로 push하면 `m_FontIcons.at(...)`에서 예외/abort 위험이 있다.
- `SHOW_FONT_ICONS` compile definition은 `CMakeLists.txt`에서 주석 처리되어 있다. 따라서 `FontManager::Render()`와 icon debug table은 현재 production 빌드에서 비활성이다.
- `SHOW_IMGUI_DEMO`는 현재 `CMakeLists.txt`에 활성 compile definition으로 남아 있다. 배포 빌드에서 ImGui demo window가 필요 없는 경우 정의를 제거해야 한다.
- `TestWindow::Render()` 호출은 `App::renderImGuiWindows()`에서 주석 처리되어 있다. `TestWindow::Instance()`는 초기화 경로에 남아 있지만 실제 창은 열리지 않는다.
- `TestWindow::Render()`의 memory allocation test는 1GB를 `malloc()`하고 `m_TestPtrs`에 저장하지만 해제 경로가 없다. 활성화하면 WASM memory를 빠르게 소모할 수 있으므로 debug 전용으로만 취급한다.
- `CustomUI::IconButton()`은 구현과 빌드 포함은 되어 있지만 현재 활성 호출 흔적이 없다. 공통 UI helper로 유지할지 제거할지 확인할 수 있다.
- `AtomEditorUI` header에는 `m_editMode`, `m_hasChanges`, `m_useFractionalCoords` 멤버가 있지만 `render()` 구현은 같은 의미의 `static` 지역 변수를 사용한다. 현재 singleton성 사용에서는 동작할 수 있으나, 여러 instance나 state reset을 고려하면 멤버 상태와 구현이 불일치한다.
- `PeriodicTableUI::renderSelectedElementDetails()`에는 fractional position용 `static float fracPosition[3]`가 있다. `m_atomPosition`과 별도 상태이므로 좌표 모드 전환 시 상태 동기화 기대를 확인해야 한다.
- `BZPlotUI::render()`에서는 `renderBZplot()` 호출이 주석 처리되어 있고, `renderBZplot()` 구현은 파일 안에 남아 있다. 현재는 `renderBandpathConfig()`, `renderOptions()`, `renderToggleAndClearButtons()` 등 새 흐름이 활성으로 보이며 `renderBZplot()`은 legacy/비활성 구현 후보이다.
- `ChargeDensityUI::loadFile()`과 `ChargeDensityUI::startAnimation()` 주변에 `#if 0`으로 막힌 과거 구현 블록이 남아 있다. 빌드 오류는 아니지만 유지보수 시 현재 활성 경로와 혼동하지 않도록 정리 후보로 분류한다.
- `ChargeDensityUI`는 UI, data entry 관리, renderer 제어, PNG export, OpenGL texture preview cache, magnetization arrow까지 한 파일에 모여 있다. 기능 추가 시 작은 변경도 side effect가 넓으므로 renderer/data/viewer 책임을 구분해서 읽어야 한다.
- `atoms_template_main_window_ui.*`는 구현이 있지만 `CMakeLists.txt`에서 주석 처리되어 있고 현재 `AtomsTemplate`도 이 파사드를 사용하지 않는다. 실제 적용하려면 CMake 등록과 `AtomsTemplate` wrapper 흐름 교체가 함께 필요하다.
- 불완전 요소 검토 기준으로 7장 대상 중 `atoms_template_main_window_ui.*`를 제외한 `.cpp` 파일은 현재 `CMakeLists.txt`의 executable source 목록에 포함되어 있다. header-only인 `ui_color_utils.h`도 CMake 목록에 들어 있으나 실제 빌드는 include 경로를 통해 반영된다.
- 7장 대상에서 현재 확인된 헤더 선언만 있고 구현이 없는 함수는 없다. 다만 비활성 함수, 주석 처리된 호출, compile definition에 따라 사라지는 debug UI가 많으므로 "미구현"과 "비활성"을 구분해서 기록해야 한다.

### 7.8 변경 시 체크리스트

- 새 UI 창을 추가하면 `App`의 표시 flag, menu item, `renderImGuiWindows()` 호출, 저장/복원, focus request, dock layout을 함께 수정했는가?
- `ModelTree`에 새 row/group을 추가하면 count, visibility icon, label icon, click action, popup/delete 경로가 모두 일관적인가?
- 구조 visibility를 변경하는 UI를 수정하면 `AtomsTemplate::SetStructureVisible()`, `MeshManager::ShowMesh()/HideMesh()`, charge density grid visibility가 함께 맞는가?
- Mesh 선택 UI를 수정하면 `ModelTree::s_SelectedMeshId`, `MeshDetail` UI state sync, `MeshGroupDetail` 표시 조건이 함께 유지되는가?
- Toolbar 버튼을 추가하면 icon resource, texture load 실패 처리, tooltip, fixed button size, Viewer 작은 창에서의 겹침 여부를 확인했는가?
- Mesh display mode나 projection mode를 추가하면 enum, toolbar popup, `Mesh`/`VtkViewer` 적용 함수가 함께 수정되었는가?
- 새 icon font를 추가하면 `src/icon/*.h`, `.ttf` resource, `FontIcon`, `FontManager::init()`, `load...()`, `SetFontIcon()`, debug draw 함수가 모두 연결되었는가?
- atoms UI에서 새 domain 상태를 조작하면 `AtomsTemplate` wrapper, domain manager, renderer update, `VtkViewer::RequestRender()` 호출 여부를 함께 확인했는가?
- `ChargeDensityUI`에 새 grid 표시 상태를 추가하면 `ModelTree`, `AtomsTemplate`, `MeshManager`, renderer visibility, slice/isosurface cache를 함께 확인했는가?
- `atoms_template_main_window_ui.*`를 다시 활성화하려면 CMake 주석 해제뿐 아니라 현재 `AtomsTemplate::Render...Window()` 흐름과 중복되지 않도록 창 구조를 결정했는가?
- debug/test UI를 활성화하면 WASM memory, actor cleanup, compile definition, production build 제외 정책을 확인했는가?

### 7.9 요약

```text
- 7장의 중심은 App에서 호출되는 ImGui 창과 Viewer overlay toolbar이다.
- ModelTree는 일반 Mesh와 원자 구조/atoms/bonds/measurements/grid data를 한 tree UI에서 표시한다.
- Toolbar는 Viewer 위에서 MeshManager, VtkViewer, AtomsTemplate, ChargeDensityUI를 직접 호출하는 즉시 실행 UI이다.
- MeshDetail과 MeshGroupDetail은 선택 Mesh id를 기준으로 표시되는 상세 편집 UI이다.
- atoms/ui 파일들은 AtomsTemplate을 parent로 받아 기능별 UI를 분리하지만, 실제 상태 변경은 domain/infrastructure로 이어진다.
- FontManager와 icon header는 UI glyph 표시의 기반이며, 현재 기본으로 로드되는 icon font는 FontAwesome6 Solid이다.
- CustomUI, TestWindow, Font icon debug, AtomsTemplateMainWindowUI, 일부 legacy 함수는 비활성/디버그/후보 코드로 구분해서 봐야 한다.
- UI 변경은 보이는 화면뿐 아니라 선택 상태, visibility state, renderer update, RequestRender(), compile definition까지 함께 점검해야 한다.
```

## 8. 파일 로딩 파이프라인 분석

**파일명:** `src/file_loader.h`, `src/file_loader.cpp`, `src/unv_reader.h`, `src/unv_reader.cpp`, `src/bind_function.cpp`, `src/atoms/infrastructure/file_io_manager.h`, `src/atoms/infrastructure/file_io_manager.cpp`, `src/atoms/infrastructure/chgcar_parser.h`, `src/atoms/infrastructure/chgcar_parser.cpp`, `src/atoms/infrastructure/poscar_parser.h`, `src/atoms/infrastructure/poscar_parser.cpp`, `src/atoms/infrastructure/vasp_structure_parser.h`, `src/atoms/infrastructure/vasp_structure_parser.cpp`, `src/atoms/infrastructure/fdf_structure_parser.h`, `src/atoms/infrastructure/fdf_structure_parser.cpp`, `src/atoms/infrastructure/grid_coordinate_convention.h`, `src/atoms/infrastructure/rho_file_parser.h`, `app/workbench/page.tsx`, `app/api/fetch-file/route.ts`, `app/api/integrate-xsf/route.ts`, `components/LiferayIntegrateButton.tsx`, `types/vtk.d.ts`

### 8.1 분석 주안점

8장은 사용자가 선택하거나 웹에서 전달한 파일이 WASM 파일 시스템, C++ 로더, 포맷별 파서, Mesh/Atoms 렌더링 계층으로 이어지는 경계를 분석한다. `main.cpp`에서 직접 호출되는 축은 아니지만, `App`의 File 메뉴와 `app/workbench/page.tsx`의 메시지 수신 경로가 모두 `FileLoader`로 모이므로 실제 사용 흐름에서는 중요한 진입점이다.

- `App::renderMainMenuBar()`에서 `FileLoader::RequestOpenStructureImport()`와 `FileLoader::ExportStructure()`가 어떻게 호출되는지 확인한다.
- `bind_function.cpp`에서 JavaScript가 호출할 수 있는 C++ 함수가 무엇인지 먼저 확인한다.
- 파일을 MemFS에 올리는 경로와 C++에서 `LoadArrayBuffer()`, `HandleStructureFile()`, `WriteChunk()`, `CloseFile()`을 호출하는 경로를 구분한다.
- 일반 mesh 파일(`.vtk`, `.vtu`, `.unv`)과 원자 구조 파일(XSF, XSF grid, CHGCAR, POSCAR/CONTCAR, CIF, MOL, FDF)을 별도 파이프라인으로 읽는다.
- 파싱은 background thread에서 수행하고, Mesh/Atoms/VTK 상태 변경은 main runtime thread로 되돌리는 구조를 추적한다.
- import 실패 시 기존 scene을 교체하던 중인지, 새 구조 등록 후 실패했는지에 따라 rollback 경로가 달라진다는 점을 확인한다.
- `src/` 외부의 Next.js 파일은 파일 전달과 Liferay 연동의 보조 계층으로 읽되, 실제 렌더링 책임은 C++/WASM 쪽에 있다.

### 8.2 직접 의존성

파일 로딩 파이프라인은 C++ 내부 의존성과 브라우저 런타임 의존성이 함께 섞인다. 특히 `file_loader.cpp`는 `MeshManager`, `VtkViewer`, `AtomsTemplate`, 포맷별 parser, Emscripten JavaScript bridge를 동시에 참조하므로 결합도가 가장 높다.

| 파일 | 직접 의존성 | 역할 |
| --- | --- | --- |
| `file_loader.h` | `macro/singleton_macro.h`, `atoms/infrastructure/file_io_manager.h`, STL thread/container, `vtkSmartPointer` | singleton 로더 선언, 포맷 enum, thread 상태, parse result payload 타입 선언 |
| `file_loader.cpp` | `mesh_manager.h`, `vtk_viewer.h`, `app.h`, `unv_reader.h`, `atoms/atoms_template.h`, atoms domain/UI/parser, Emscripten, ImGui, VTK reader/image 계열 | 파일 선택 UI, MemFS 파일 처리, 포맷 판별, background parse, main thread apply, export/integrate 수행 |
| `bind_function.cpp` | `app.h`, `file_loader.h`, `mesh_manager.h`, `<emscripten/bind.h>` | JS에서 호출 가능한 WASM API를 노출 |
| `unv_reader.*` | `mesh_group.h`, `common/string_utils.h`, VTK grid/cell 타입, Emscripten | UNV dataset을 VTK grid와 `MeshGroup`으로 변환 |
| `file_io_manager.*` | `grid_coordinate_convention.h`, `fdf_structure_parser.h`, `poscar_parser.h`, `AtomsTemplate`, atoms domain, log config, STL file stream | XSF/POSCAR/CIF/MOL/FDF와 XSF DATAGRID_3D 파싱, 공통 `ParseResult` 변환, progress report |
| `chgcar_parser.*` | `grid_coordinate_convention.h`, `vasp_structure_parser.h`, log config, STL stream/container | CHGCAR 구조/전하밀도/magnetization block 파싱 |
| `poscar_parser.*` | `vasp_structure_parser.h`, STL stream | POSCAR 파일 입력을 VASP 구조 parser에 위임하는 얇은 wrapper |
| `vasp_structure_parser.*` | STL array/stream/vector | POSCAR/CONTCAR 구조, scale factor, lattice, coordinate type 판별 |
| `fdf_structure_parser.*` | atoms `ElementDatabase`, STL parser helper | SIESTA FDF 구조, species, 좌표 단위, SuperCell 확장을 파싱 |
| `grid_coordinate_convention.h` | 없음 | grid 좌표 해석 방식을 enum으로 공유 |
| `rho_file_parser.h` | 실질 include 없음 | RHO 계열 파일 파싱을 위한 skeleton 선언 |
| `app/workbench/page.tsx` | React/Next.js, `Script`, 브라우저 `postMessage`, WASM `FS`/heap API | WASM 모듈 로딩, canvas 준비, 외부 메시지로 받은 파일을 MemFS에 적재 |
| `app/api/fetch-file/route.ts` | Web `Request`, `fetch`, `URL` | 원격 파일을 서버 route에서 받아 브라우저에 전달하는 proxy |
| `app/api/integrate-xsf/route.ts` | `NextRequest`, `NextResponse` | XSF text를 받아 parent/opener window로 `postMessage`하는 HTML bridge 생성 |
| `components/LiferayIntegrateButton.tsx` | 브라우저 `window.VtkModule` | React 버튼에서 `integrateXSF` WASM 함수를 호출하려는 보조 UI |
| `types/vtk.d.ts` | TypeScript global declaration | `createViewer()`와 전역 `VtkModule` 타입 선언 |

### 8.3 책임 범위

파일 로딩 축 파일은 "파일을 받아오는 책임", "파일 내용을 파싱하는 책임", "파싱 결과를 렌더링 상태에 적용하는 책임"이 한 흐름 안에서 연결된다. 각 파일을 읽을 때는 어디까지 직접 담당하고 어디부터 다른 계층에 위임하는지 분리해서 봐야 한다.

| 파일 | 담당하는 것 | 담당하지 않는 것 | 분리/개선 후보 |
| --- | --- | --- | --- |
| `src/file_loader.h`, `src/file_loader.cpp` | 파일 선택 dialog, streaming write, 임시 파일 close/delete, 파일 형식 판별, background thread 시작, parse 결과 적용, import popup, export download, XSF integrate 요청 | 포맷별 세부 문법 파싱, Mesh/Atom/ChargeDensity 객체의 최종 소유권, VTK primitive 내부 구현 | 파일 선택, parser routing, apply callback, popup, export가 한 singleton에 모여 있어 import controller와 export controller 분리 후보이다. |
| `src/bind_function.cpp` | C++ 함수를 Emscripten embind 이름으로 노출, JS에서 호출 가능한 WASM API 목록 결정 | 파일 파싱, UI 처리, TypeScript 타입 자동 생성 | 실제 binding 목록과 `types/vtk.d.ts`, `app/workbench/page.tsx`의 기대 함수가 어긋나지 않도록 단일 API 목록으로 정리할 수 있다. |
| `src/unv_reader.h`, `src/unv_reader.cpp` | UNV dataset 읽기, node/edge/face/volume grid 생성, UNV group을 `MeshGroup`으로 변환 | VTK/VTU 파일 읽기, 일반 Mesh tree 등록, viewer actor 추가 | 지원 element type이 제한적이며 `// Test` include가 남아 있어 parser 기능과 실험 코드를 분리할 수 있다. |
| `src/atoms/infrastructure/file_io_manager.*` | XSF 구조, XSF DATAGRID_3D, POSCAR/CONTCAR, CIF, MOL, FDF를 공통 `ParseResult` 또는 `Grid3DParseResult`로 변환 | 파일 선택 UI, background thread 관리, parse 결과의 최종 scene 적용 | 여러 포맷 parser와 `AtomsTemplate` 초기화 helper가 함께 있어 포맷별 parser class로 더 명확히 나눌 수 있다. |
| `src/atoms/infrastructure/chgcar_parser.*` | CHGCAR의 VASP 구조 블록, volumetric density block, spin/magnetization block, augmentation block 파싱 | CHGCAR 결과를 UI/renderer에 적용, 구조 id 등록 | 대형 density parsing과 progress reporting이 중요하므로 streaming/메모리 사용량 테스트 보강 후보이다. |
| `src/atoms/infrastructure/poscar_parser.*`, `src/atoms/infrastructure/vasp_structure_parser.*` | POSCAR/CONTCAR 파일/string wrapper, scale factor, lattice, 원소/count, Direct/Cartesian 좌표 판별 | Atoms 렌더링 생성, charge density parsing, export | `PoscarParser`는 얇은 wrapper이므로 유지 목적을 명확히 하거나 `VaspStructureParser`와 역할 경계를 문서화해야 한다. |
| `src/atoms/infrastructure/fdf_structure_parser.*` | SIESTA FDF 구조, species, 좌표 단위, `SuperCell` 확장을 Cartesian atom 배열로 정규화 | FDF의 모든 SIESTA 기능 지원, Z-matrix geometry import, 외부 redirect 파일 읽기 | 지원하지 않는 FDF 기능이 명확하므로 error/warning 정책과 테스트 fixture를 보강할 수 있다. |
| `src/atoms/infrastructure/grid_coordinate_convention.h` | volumetric grid 좌표 해석 enum 공유 | grid 값 저장, renderer 생성, parser 구현 | header-only enum이라 현재 구조는 적절하지만 새 convention 추가 시 parser와 renderer를 함께 수정해야 한다. |
| `src/atoms/infrastructure/rho_file_parser.h` | charge density RHO 계열 parser 후보 API 선언 | 실제 parsing 구현, include 완결성, 빌드 대상 제공, 호출 경로 제공 | 현재 skeleton 상태이므로 실제 기능으로 전환하려면 include guard, domain include, `.cpp`, CMake 등록부터 필요하다. |
| `app/workbench/page.tsx` | WASM script 로드, canvas/WebGL context 준비, 외부 메시지 file bytes 수신, MemFS 적재, 대형 파일 chunk streaming | C++ parser 구현, Mesh/Atoms 렌더링 로직, 서버 API의 보안 정책 | local `VtkWasmModule` 타입과 `types/vtk.d.ts`가 분리되어 있어 타입 정의를 한 곳으로 모을 수 있다. |
| `app/api/fetch-file/route.ts` | 외부 URL을 서버 route에서 fetch해 array buffer로 반환, `http:`/`https:` protocol 검증 | 파일 내용 검증, 구조 포맷 판별, 렌더링 적용 | 운영 환경에서는 SSRF 방지를 위한 allowlist 또는 origin 정책 보강 후보이다. |
| `app/api/integrate-xsf/route.ts` | XSF text를 받아 HTML bridge로 감싸 parent/opener window에 `postMessage` 전달 | 실제 Liferay 저장/등록 처리, C++ export content 생성 | `postMessage(..., '*')`와 HTML bridge 방식은 target origin 검증과 수신 측 검증을 보강할 수 있다. |
| `components/LiferayIntegrateButton.tsx` | 전역 `VtkModule.integrateXSF()` 호출 버튼, 준비되지 않은 모듈에 대한 사용자 알림 | C++ 함수 binding 생성, XSF text 생성, API route 처리 | 현재 `integrateXSF` embind가 없으므로 버튼을 유지할지 binding을 추가할지 결정해야 한다. |
| `types/vtk.d.ts` | `createViewer()`와 전역 `VtkModule`의 TypeScript 선언 | 런타임 함수 노출, WASM 모듈 초기화 구현 | 실제 사용 함수가 `initIdbfs()`보다 많으므로 `page.tsx`의 local interface와 통합하는 것이 좋다. |

### 8.4 코드 구조

| 코드파일 | 단위 | 종류 | 기능 |
| --- | --- | --- | --- |
| `file_loader.h` | `FileLoader` | singleton class | 파일 로딩, 구조 import, export, popup 상태를 모으는 최상위 로더 |
| `file_loader.h` | `ExportFormat` | enum class | `XSF`, `CIF`, `MOL` export format 구분 |
| `file_loader.h` | `XsfGridAtomsPayload` | private struct | XSF grid 안에 포함된 atoms/cell payload를 import popup 이후 적용하기 위한 임시 데이터 |
| `file_loader.cpp` | `download_text_file`, `post_xsf_to_api` | `EM_JS` helper | WASM에서 브라우저 download 또는 `/api/integrate-xsf` POST를 실행 |
| `file_loader.cpp` | `XsfParseTask`, `XsfGridParseTask`, `ChgcarParseTask`, `PoscarParseTask`, `CifParseTask`, `MolParseTask`, `FdfParseTask` | namespace-local struct | background thread에서 main runtime thread로 넘기는 parse 결과 payload |
| `file_loader.cpp` | `looksLike...` helpers | namespace-local function | file path와 파일 내용을 보고 XSF grid, CHGCAR, XSF, POSCAR, CIF, MOL, FDF 여부를 판별 |
| `file_loader.cpp` | `Open...FileBrowser()` | member function | Emscripten JavaScript로 file input을 열고 MemFS에 파일을 생성 |
| `file_loader.cpp` | `LoadArrayBuffer()` | static function | `.vtk`, `.vtu`, `.unv` 일반 mesh 파일을 읽고 `MeshManager`에 등록 |
| `file_loader.cpp` | `WriteChunk()`, `CloseFile()` | static function | 큰 파일을 JS heap에서 C `FILE*`로 streaming write |
| `file_loader.cpp` | `routeStructureFileInBackground()` | member function | 구조 파일 유형을 판별해 포맷별 `process...InBackground()`로 분기 |
| `file_loader.cpp` | `process...InBackground()` | member function | parser 호출을 pthread 사용 여부에 따라 즉시 실행 또는 background thread 실행으로 전환 |
| `file_loader.cpp` | `Apply...ParseResult()` | static callback | parse 결과를 main runtime thread에서 `MeshManager`/`AtomsTemplate`/`ChargeDensityUI`에 적용 |
| `file_loader.cpp` | replace transaction helpers | member function | 기존 scene 교체 import의 시작, 성공 확정, 실패 rollback을 처리 |
| `file_loader.cpp` | `ExportStructure()`, `IntegrateXSF()` | member function | 현재 구조를 XSF/CIF/MOL text로 만들거나 XSF text를 integrate API로 전송 |
| `bind_function.cpp` | `EMSCRIPTEN_BINDINGS(Constant)` | embind block | `loadArrayBuffer`, `handleStructureFile`, `writeChunk`, `closeFile` 등 JS 노출 함수 등록 |
| `unv_reader.*` | `UnvReader` | class | UNV 파일을 읽어 edge/face/volume `vtkUnstructuredGrid`와 `MeshGroup` 목록을 생성 |
| `file_io_manager.*` | `AtomData`, `ParseResult` | struct | cell vector와 atom 배열을 담는 공통 구조 import 결과 |
| `file_io_manager.*` | `Grid3DResult`, `Grid3DSet`, `Grid3DParseResult` | struct | XSF DATAGRID_3D의 grid 값, multi-resolution grid set, atoms/cell payload를 담는 결과 |
| `file_io_manager.*` | `load...File()` | public function | 확장자를 점검하고 실제 `parse...File()`로 위임 |
| `file_io_manager.*` | `parse...File()` | private function | XSF, POSCAR, CIF, MOL, FDF, XSF grid 세부 형식을 파싱 |
| `chgcar_parser.*` | `ChgcarParser::ParseResult` | struct | lattice, atom position, density, spin/magnetization block, augmentation block을 담는 결과 |
| `vasp_structure_parser.*` | `VaspStructureParser` | class | POSCAR/CONTCAR 텍스트를 `VaspStructure`로 변환하고 `looksLikePoscarFile()`을 제공 |
| `fdf_structure_parser.*` | `FdfStructureParser` | class | FDF 구조 텍스트를 `FdfStructure`로 변환하고 FDF 여부를 판별 |
| `app/workbench/page.tsx` | `streamBytesToFile()` | local function | 4MB chunk 단위로 WASM heap에 복사한 뒤 `writeChunk()` 호출 |
| `app/workbench/page.tsx` | `importBytesIntoModule()` | local function | MemFS 파일 생성 후 `handleStructureFile()` 또는 `loadArrayBuffer()` 호출 |
| `app/api/fetch-file/route.ts` | `GET()` | route handler | 원격 URL을 fetch해 array buffer 응답으로 반환 |
| `app/api/integrate-xsf/route.ts` | `POST()` | route handler | XSF text를 받아 메시지 relay용 HTML을 생성 |

### 8.5 실행 흐름

이 절에서 말하는 `web`과 `vscode`는 모두 WASM 산출물을 의미한다. `web`은 `BUILD_TARGET=web`으로 만든 일반 Web/Next.js 배포용 pthread 빌드이고, `vscode`는 `BUILD_TARGET=vscode`로 만든 VS Code Extension/WebView용 non-pthread 빌드이다. 따라서 파일 포맷 판별과 parser 자체는 거의 같지만, 실행 위치, thread 사용, export 전달 방식이 달라진다.

| 구분 | `BUILD_TARGET=web` | `BUILD_TARGET=vscode` |
| --- | --- | --- |
| CMake option | `WB_USE_PTHREADS=ON` | `WB_USE_PTHREADS=OFF` |
| compile definition | `WB_USE_PTHREADS=1`, `WB_VSCODE_EXTENSION=0`, `__EMSCRIPTEN_PTHREADS__` 사용 | `WB_USE_PTHREADS=0`, `WB_VSCODE_EXTENSION=1`, `__EMSCRIPTEN_PTHREADS__` 없음 |
| link/runtime 성격 | `-sUSE_PTHREADS=1`, `PTHREAD_POOL_SIZE=5`, `MODULARIZE=1`, `EXPORT_NAME=createViewer` | `-sUSE_PTHREADS=0`, `_onBrowserResize`, `callMain` export |
| 주 사용 위치 | Next.js `app/workbench/page.tsx`가 `/wasm/VTK-Workbench.js`를 로드 | VS Code Extension/WebView의 media 자산으로 로드 |
| 파일 처리 체감 | parser와 routing을 background thread로 넘기고 main runtime thread에서 결과 적용 | 같은 함수 이름을 쓰지만 대부분 현재 runtime thread에서 동기 실행 |
| export 전달 | `download_text_file()`이 일반 브라우저 Blob download로 동작 | `window.vscodeApi.postMessage({ type: 'exportFile', ... })`가 있으면 extension host로 전달 |

일반 mesh 파일 흐름은 `FileLoader::LoadArrayBuffer()`가 중심이다. 이 경로는 VTK/VTU/UNV처럼 독립 mesh를 viewer에 올리는 흐름이며, 원자 구조의 cell/atom/bond/domain 상태와는 분리해서 읽어야 한다. 다만 `processFileInBackground()`의 실제 동작은 빌드 타깃에 따라 다르다.

```text
App 또는 JS
-> FileLoader::OpenFileBrowser() 또는 VtkModule.loadArrayBuffer()
-> FileLoader::LoadArrayBuffer(fileName, deleteFile)
   -> readVtkFile() / readVtuFile() / readUnvFile()
   -> MeshManager::InsertMesh()
   -> runInMainRuntimeThreadSync(DisplayNewMesh, mesh)
   -> VtkViewer::AddActor()
```

```text
web 빌드
-> VtkModule.processFileInBackground(fileName, true)
-> FileLoader::processFileInBackground()
   -> std::thread 시작
   -> LoadArrayBuffer()
   -> runInMainRuntimeThreadSync(DisplayNewMesh, mesh)
      -> emscripten_sync_run_in_main_runtime_thread()

vscode 빌드
-> VtkModule.processFileInBackground(fileName, true)
-> FileLoader::processFileInBackground()
   -> LoadArrayBuffer()를 즉시 호출
   -> runInMainRuntimeThreadSync(DisplayNewMesh, mesh)
      -> fn(0, data)를 직접 호출
```

Next.js web 화면에서 큰 파일을 전달하는 경우는 바로 `FS.createDataFile()`을 쓰지 않고 chunk API를 사용한다. 이 흐름은 `app/workbench/page.tsx`가 있는 Web/Next.js 통합 경로이며, VSCode WebView에서도 같은 C++ `writeChunk()`/`closeFile()` API를 쓸 수는 있지만 `page.tsx` 자체가 VSCode extension runtime의 기본 진입점은 아니다.

```text
web 빌드의 app/workbench/page.tsx
-> importBytesIntoModule()
   -> bytes.length >= 16MB이면 streamBytesToFile()
      -> _malloc()
      -> HEAPU8.set()
      -> VtkModule.writeChunk(fileName, offset, ptr, length)
      -> _free()
      -> VtkModule.closeFile(fileName)
   -> VtkModule.handleStructureFile(fileName)
```

구조 파일 import는 먼저 기존 scene을 교체할지 확인한 뒤 포맷 판별로 들어간다. Web/Next.js에서 외부 메시지로 받은 파일은 `app/workbench/page.tsx`가 `handleStructureFile()`을 호출하고, C++ 메뉴에서 직접 파일을 여는 경우는 `OpenStructureFileBrowser()`의 `EM_ASM` file input이 MemFS에 파일을 만든 뒤 같은 `handleStructureFile()`을 호출한다.

```text
App::renderMainMenuBar()
-> FileLoader::RequestOpenStructureImport()
   -> 기존 scene이 있으면 replace 확인 popup
   -> OpenStructureFileBrowser()
      -> JS file input
      -> FS.createDataFile()
      -> VtkModule.handleStructureFile(file.name)
-> FileLoader::HandleStructureFile()
-> processStructureFileInBackground()
-> routeStructureFileInBackground()
```

구조 파일의 thread 차이는 다음과 같이 읽으면 된다.

```text
web 빌드
-> processStructureFileInBackground()
   -> m_StructureRoutingThread에서 routeStructureFileInBackground()
-> processXSFFileInBackground() / processChgcarFileInBackground() / ...
   -> 포맷별 m_*LoadingThread에서 parser 실행
-> runInMainRuntimeThreadAsync(Apply...ParseResult, task)
   -> emscripten_async_run_in_main_runtime_thread()로 main runtime thread에서 scene 적용

vscode 빌드
-> processStructureFileInBackground()
   -> routeStructureFileInBackground()를 즉시 호출
-> processXSFFileInBackground() / processChgcarFileInBackground() / ...
   -> parser를 현재 runtime thread에서 실행
-> runInMainRuntimeThreadAsync(Apply...ParseResult, task)
   -> Apply...ParseResult()를 즉시 호출
```

파일 유형별 분기와 적용 흐름은 다음 순서로 읽으면 된다.

| 파일 유형 | 판별 기준 | parser | 적용 callback | 렌더링/상태 적용 |
| --- | --- | --- | --- | --- |
| XSF grid | `DATAGRID_3D` token | `FileIOManager::load3DGridXSFFile()` | `ApplyXSFGridParseResult()` | grid mesh와 charge density entry를 만들고, 파일 안에 atoms/cell이 있으면 `LoadXSFParsedData()` 경로로 함께 적용 |
| CHGCAR | VASP 구조와 density block | `ChgcarParser::parse()` | `ApplyChgcarParseResult()` | `AtomsTemplate::LoadChgcarParsedData()`가 cell/atoms와 charge density/magnetization data를 적용 |
| XSF structure | XSF 구조 token | `FileIOManager::loadXSFFile()` | `ApplyXSFParseResult()` | 구조 id 등록 후 `AtomsTemplate::LoadXSFParsedData()`로 atom, bond, cell 렌더링 상태 생성 |
| POSCAR/CONTCAR | `VaspStructureParser::looksLikePoscarFile()` | `FileIOManager::loadPOSCARFile()` | `ApplyPOSCARParseResult()` | `AtomsTemplate::LoadPOSCARParsedData()`가 공통 XSF 적용 경로를 재사용 |
| CIF | `.cif` 또는 CIF token | `FileIOManager::loadCIFFile()` | 현재 `ApplyPOSCARParseResult()`로 연결 | parser 결과는 공통 `ParseResult`이며, 별도 `ApplyCIFParseResult()`도 존재하지만 현재 process 함수에서는 사용되지 않는다 |
| MOL | `.mol` 또는 MOL token | `FileIOManager::loadMOLFile()` | 현재 `ApplyPOSCARParseResult()`로 연결 | parser 결과는 공통 `ParseResult`이며, 별도 `ApplyMOLParseResult()`도 존재하지만 현재 process 함수에서는 사용되지 않는다 |
| FDF | `FdfStructureParser::looksLikeFdfStructureFile()` | `FileIOManager::loadFDFFile()` | `ApplyFDFParseResult()` | FDF 구조를 공통 `ParseResult`로 정규화한 뒤 `LoadPOSCARParsedData()` 경로로 적용 |
| 미지원 구조 파일 | 위 조건 불일치 | 없음 | `ApplyStructureImportError()` | import error popup을 띄우고 교체 transaction 중이면 rollback |

XSF grid는 단순 구조 파일보다 단계가 더 많다. DATAGRID_3D block을 grid data로 등록하고, 파일 안의 atom payload를 기존 구조에 붙일지 새 구조로 만들지 popup에서 결정한다. 여러 DATAGRID_3D block의 cell vector가 서로 다르면 cell rendering을 건너뛰고 warning popup을 띄운다.

```text
processXSFGridFileInBackground()
-> FileIOManager::load3DGridXSFFile()
-> ApplyXSFGridParseResult()
   -> MeshManager::RegisterXsfStructure()
   -> grid data/mesh 생성
   -> ChargeDensityUI 또는 AtomsTemplate grid entry 갱신
   -> atoms payload가 있으면 applyXsfGridAtomsPayload()
   -> VtkViewer::ResetView()
```

CHGCAR는 구조와 volumetric field가 한 파일에 들어 있으므로 parser와 적용 단계가 XSF grid와 다르다.

```text
processChgcarFileInBackground()
-> ChgcarParser::parse(filePath, progressCallback)
-> ApplyChgcarParseResult()
   -> MeshManager::RegisterXsfStructure()
   -> AtomsTemplate::LoadChgcarParsedData()
      -> cell/atoms 적용
      -> charge density 및 spin/magnetization block 등록
```

export는 import와 반대로 현재 `AtomsTemplate`/domain 상태를 text 포맷으로 직렬화한다.

```text
App::renderMainMenuBar()
-> FileLoader::ExportStructure(ExportFormat::XSF/CIF/MOL)
   -> 현재 구조 id와 atom/cell 정보 수집
   -> buildXSFContent() / buildCIFContent() / buildMOLContent()
   -> download_text_file()
```

`download_text_file()`은 빌드 산출물이 실행되는 host 환경에 따라 전달 방식을 고른다.

```text
web 빌드의 일반 브라우저/Next.js host
-> download_text_file()
   -> Blob 생성
   -> <a download> click
   -> 브라우저 다운로드

vscode 빌드의 VS Code WebView host
-> download_text_file()
   -> window.vscodeApi.postMessage({ type: 'exportFile', fileName, content })
   -> extension host가 파일 저장 처리
   -> window.vscodeApi가 없으면 Blob download fallback
```

Liferay 연동 후보 흐름은 XSF text를 API route로 POST한 뒤 HTML bridge가 parent/opener window에 메시지를 전달하는 구조이다. 다만 현재 `app.cpp`의 `IntegrateXSF()` 메뉴 호출은 주석 처리되어 있고, `bind_function.cpp`에도 `integrateXSF` embind 등록이 없다.

```text
FileLoader::IntegrateXSF()
-> buildXSFContent()
-> post_xsf_to_api("/api/integrate-xsf")
-> app/api/integrate-xsf/route.ts
-> HTML bridge script
-> window.parent.postMessage() 또는 window.opener.postMessage()
```

### 8.6 데이터 구조와 상태

`FileLoader`의 상태는 대체로 "파일 I/O 수명", "background thread 수명", "import popup/rollback 상태"로 나눌 수 있다.

| 이름 | 타입 | 역할 | 수명/소유권 |
| --- | --- | --- | --- |
| `FileLoader::s_FileMap` | `std::unordered_map<std::string, FILE*>` | JS chunk stream으로 열린 파일 handle 저장 | `WriteChunk()`에서 열고 `CloseFile()`에서 닫음 |
| `m_LoadingThread`, `m_StructureRoutingThread`, `m_XsfLoadingThread`, `m_XsfGridLoadingThread`, `m_ChgcarLoadingThread`, `m_PoscarLoadingThread`, `m_FdfLoadingThread` | `std::thread` | 파일 유형별 background parse 실행 | 시작 후 `detach()`되므로 apply callback과 shared state 접근 순서를 주의 |
| `m_ProgressCallback` | `vtkSmartPointer<vtkCallbackCommand>` | VTK reader progress를 `App` progress popup에 연결 | `FileLoader` singleton 생명주기 |
| `m_ShowStructureReplacePopup`, `m_ReplaceSceneOnNextStructureImport`, `m_ReplaceSceneImportTransactionActive` | `bool` | 새 구조 import 시 기존 scene 교체 여부와 transaction 상태 | import popup부터 성공/실패 처리까지 유지 |
| `m_PreImportRootMeshIds`, `m_PreImportLoadedFileName` | `std::vector<int32_t>`, `std::string` | 교체 import 실패 시 rollback에 필요한 이전 scene 정보 | replace transaction 동안 유지 |
| `m_PendingXsfGridAtoms` | `std::unique_ptr<XsfGridAtomsPayload>` | XSF grid 안의 atoms/cell payload 임시 저장 | XSF grid import popup 선택 전까지 유지 |
| `m_ShowXsfGridReplacePopup`, `m_ShowXsfGridCellWarningPopup`, `m_XsfGridCellWarningText` | `bool`, `std::string` | XSF grid import confirm/warning popup 상태 | `RenderXsfGridImportPopups()`에서 소비 |
| `m_ShowExportWarningPopup`, `m_ExportWarningText` | `bool`, `std::string` | export 실패 또는 제한 사항 안내 | `RenderExportWarningPopup()`에서 소비 |

포맷별 parser 결과는 모두 렌더링 계층에 넘길 수 있는 형태로 정규화된다.

| 구조 | 위치 | 주요 필드 | 설명 |
| --- | --- | --- | --- |
| `FileIOManager::AtomData` | `file_io_manager.h` | `std::string symbol`, `float position[3]` | 원자 하나의 symbol과 Cartesian 좌표 |
| `FileIOManager::ParseResult` | `file_io_manager.h` | `bool success`, `float cellVectors[3][3]`, `std::vector<AtomData> atoms`, `errorMessage` | XSF/POSCAR/CIF/MOL/FDF 구조 import 공통 결과 |
| `FileIOManager::Grid3DResult` | `file_io_manager.h` | `int dims[3]`, `float origin[3]`, `float vectors[3][3]`, `std::vector<float> values`, `GridCoordinateConvention` | 단일 volumetric grid |
| `FileIOManager::Grid3DSet` | `file_io_manager.h` | `high`, `medium`, `low`, `hasMedium`, `hasLow` | 원본 grid와 downsampled grid 묶음 |
| `FileIOManager::Grid3DParseResult` | `file_io_manager.h` | `std::vector<Grid3DSet> grids`, atoms/cell payload, consistency flag | XSF DATAGRID_3D import 결과 |
| `ChgcarParser::ParseResult` | `chgcar_parser.h` | lattice, elements, atomCounts, positions, density, spinDensity, volumetricBlocks, augmentationBlocks | CHGCAR 구조와 charge/magnetization field 결과 |
| `VaspStructure` | `vasp_structure_parser.h` | `systemName`, `scale`, `coordinateScale[3]`, `lattice[3][3]`, `elements`, `atomCounts`, `positions`, `isDirect` | POSCAR/CONTCAR 원본 구조 표현 |
| `FdfStructure` | `fdf_structure_parser.h` | `warnings`, `hasCell`, `cellVectors[3][3]`, `std::vector<Atom> atoms` | FDF 구조를 Cartesian atom 배열로 정규화한 결과 |
| `UnvReader` 상태 | `unv_reader.h` | `vtkPoints`, edge/face/volume `vtkUnstructuredGrid`, UNV id to VTK id maps, `MeshGroup` vector | UNV dataset을 Mesh로 변환하기 위한 중간 상태 |
| `GridCoordinateConvention` | `grid_coordinate_convention.h` | `PeriodicPoint`, `EndpointPoint`, `CellCentered` | grid sample 좌표가 cell 안에서 어디에 놓이는지 표현 |
| `Uint8Array` file bytes | `app/workbench/page.tsx` | browser memory buffer | React/Next.js가 WASM MemFS로 넘기기 전의 원본 file bytes |

`Grid3DResult::values`와 `ChgcarParser::ParseResult::density`는 파일 크기에 비례해 커질 수 있다. CHGCAR, XSF grid, 대형 원격 파일을 다룰 때는 WASM heap, JS heap, C++ vector가 동시에 메모리를 점유할 수 있으므로 streaming threshold와 downsample 정책을 함께 확인해야 한다.

### 8.7 오류 처리와 주의점

- 8장 대상 C++ `.cpp` 중 `file_loader.cpp`, `bind_function.cpp`, `unv_reader.cpp`, `file_io_manager.cpp`, `chgcar_parser.cpp`, `vasp_structure_parser.cpp`, `poscar_parser.cpp`, `fdf_structure_parser.cpp`는 현재 `CMakeLists.txt`의 executable source 목록에 포함되어 있다.
- `grid_coordinate_convention.h`는 header-only enum이므로 CMake source 목록에 없거나 header로만 포함되어도 문제 되지 않는다.
- `rho_file_parser.h`는 현재 skeleton에 가깝다. include guard나 `#pragma once`가 없고, `<string>` include와 `domain::ChargeDensityData` 선언 include가 없으며, 대응 `.cpp` 구현과 `CMakeLists.txt` 등록도 없다. `src/` 내부 활성 호출 흔적도 없으므로 불완전 요소로 기록한다.
- `FileIOManager::saveXSFFile()`은 구현이 존재하지만 "not implemented yet" log를 남기고 `false`를 반환한다. 현재 `src/`의 활성 호출은 없지만, public API처럼 보이므로 저장 기능을 기대하고 호출하면 항상 실패한다.
- `FileLoader::processCIFFileInBackground()`와 `processMOLFileInBackground()`는 각각 `CifParseTask`, `MolParseTask`를 만들지만 main thread apply는 현재 `ApplyPOSCARParseResult()`로 연결한다. 별도 `ApplyCIFParseResult()`와 `ApplyMOLParseResult()` 구현은 존재하므로, 의도적 공통화인지 연결 누락인지 확인해야 한다.
- `AtomsTemplate::LoadCIFParsedData()`와 `LoadMOLParsedData()`도 내부적으로 `LoadPOSCARParsedData()`를 재사용한다. 현재 결과가 같더라도 callback 이름과 로그, 실패 메시지, 확장별 후처리를 추가할 때 혼동할 수 있다.
- `FileLoader::IntegrateXSF()`는 구현되어 있지만 `app.cpp` 메뉴 호출은 주석 처리되어 있고 `bind_function.cpp`에도 `integrateXSF`가 등록되어 있지 않다. 반면 `components/LiferayIntegrateButton.tsx`와 `app/workbench/page.tsx`의 local type에는 `integrateXSF` 후보가 있다.
- `app/workbench/page.tsx`는 `exportXSF`와 `integrateXSF`를 optional 함수로 기대하지만 `bind_function.cpp`의 실제 embind 목록에는 없다. C++ UI 메뉴를 통한 export와 React 전역 API를 통한 export/integrate를 구분해야 한다.
- `types/vtk.d.ts`의 전역 `VtkModuleInstance`는 현재 `initIdbfs()`만 선언한다. 실제 `page.tsx`는 local interface로 `loadArrayBuffer`, `handleStructureFile`, `writeChunk`, `closeFile` 등을 보강하므로 타입 정의가 단일 기준으로 정리되어 있지 않다.
- `OpenXSFFileBrowser()`의 `handleXSFFile` 전용 static binding은 없지만, 일반 구조 import 경로의 `handleStructureFile()`이 XSF를 판별해 처리하므로 현재 주 흐름에는 문제가 없다. 직접 JS에서 XSF 전용 handler를 호출하려면 별도 embind 등록이 필요하다.
- `WriteChunk()`와 `CloseFile()`은 `s_FileMap`의 `FILE*` 수명에 의존한다. JS streaming 중 예외가 나면 `closeFile()` 호출이 누락될 수 있으므로 웹 쪽 error cleanup이 필요하다.
- background thread는 `detach()` 후 main runtime thread callback으로 결과를 넘긴다. callback payload는 `new`로 만들고 `Apply...ParseResult()`에서 `std::unique_ptr`로 회수하므로, callback이 실행되지 않는 비정상 종료 상황에서는 누수 가능성을 염두에 둔다.
- `runInMainRuntimeThreadAsync()`는 `__EMSCRIPTEN_PTHREADS__` 여부에 따라 실행 방식이 달라진다. pthread 설정이 바뀌면 UI freeze, progress popup, VTK 객체 접근 thread 제약을 다시 확인해야 한다.
- `LoadArrayBuffer()`는 확장자 기준으로 `.vtk`, `.vtu`, `.unv`를 처리한다. 구조 파일을 이 경로로 넣으면 구조 parser가 아니라 일반 mesh loader 경로로 해석될 수 있으므로 JS 쪽은 가능하면 `handleStructureFile()`을 우선 호출해야 한다.
- `UNVReader`는 dataset 2411(node), 2412(element), 2467(group)을 중심으로 처리하며 element type은 현재 11(line), 44(quad), 115(hexahedron) 중심이다. triangle, tetra 등 추가 UNV element가 필요하면 `processElementData()` 확장이 필요하다.
- `unv_reader.cpp`에는 `app.h`, `vtk_viewer.h`, 일부 VTK actor/mapper include에 `// Test` 주석이 남아 있다. 실제 사용 여부가 낮다면 include 정리 후보이다.
- `app/api/fetch-file/route.ts`는 외부 URL proxy 역할을 한다. `http:`와 `https:`만 허용하지만, 접근 가능한 외부 URL 범위 제한은 별도로 없으므로 운영 환경에서는 SSRF 관점의 allowlist 정책을 검토해야 한다.
- `app/api/integrate-xsf/route.ts`는 받은 XSF text를 HTML 안에 JSON 문자열로 삽입하고 `postMessage(..., '*')`를 사용한다. 운영 연동에서는 target origin 검증과 메시지 수신 측 검증이 필요하다.
- `FileLoader`의 import 실패 rollback은 `MeshManager`, `AtomsTemplate`, `ChargeDensityUI`, viewer actor 상태를 함께 되돌려야 한다. 구조 등록 후 apply 실패한 경우와 parser 실패한 경우의 경로를 분리해서 테스트해야 한다.

### 8.8 변경 시 체크리스트

- 새 파일 포맷을 추가하면 `routeStructureFileInBackground()`, `looksLike...` 판별 helper, `process...InBackground()`, `Apply...ParseResult()`, `FileIOManager` 또는 별도 parser, `AtomsTemplate` 적용 함수, export/import UI 문구를 함께 수정했는가?
- JS에서 호출할 새 C++ 함수를 추가하면 `bind_function.cpp`, `app/workbench/page.tsx`의 local `VtkWasmModule`, `types/vtk.d.ts`, React component의 함수 이름을 함께 맞췄는가?
- 대형 파일 경로를 수정하면 `streamBytesToFile()`의 threshold/chunk size, `WriteChunk()` offset 처리, `CloseFile()` cleanup, WASM heap 사용량을 함께 확인했는가?
- 구조 import 흐름을 바꾸면 기존 scene replace popup, transaction start/finalize/rollback, error popup, progress popup close가 모두 유지되는가?
- XSF grid 또는 CHGCAR를 바꾸면 grid coordinate convention, downsample, density min/max, charge density UI entry, slice/isosurface/magnetization renderer가 함께 맞는가?
- POSCAR/CONTCAR parser를 수정하면 negative scale factor, three scale factors, Direct/Cartesian 좌표, Selective dynamics line, no-extension file 판별을 함께 확인했는가?
- CIF/MOL 경로를 수정하면 현재 `ApplyPOSCARParseResult()`로 연결된 상태를 유지할지, `ApplyCIFParseResult()`/`ApplyMOLParseResult()`를 활성화할지 결정했는가?
- FDF parser를 수정하면 unsupported file redirect, Z-matrix 미지원, unit 변환, SuperCell atom count safety limit, warnings 전달을 확인했는가?
- export나 integrate를 활성화하면 C++ 메뉴, embind 함수, TypeScript 타입, `/api/integrate-xsf` route, parent/opener message 수신 측을 end-to-end로 확인했는가?
- `rho_file_parser.h`를 실제 기능으로 전환하려면 include guard, 필요한 domain include, `.cpp` 구현, CMake 등록, 호출 경로, 테스트 파일을 먼저 갖췄는가?

### 8.9 요약

```text
- 8장의 중심은 FileLoader이며, 파일 선택/streaming/포맷 분기/thread/apply/popup을 모두 조율한다.
- 일반 VTK/VTU/UNV mesh 파일은 LoadArrayBuffer()에서 MeshManager와 VtkViewer로 이어진다.
- 원자 구조 파일은 handleStructureFile()에서 routeStructureFileInBackground()로 들어간 뒤 포맷별 parser와 Apply...ParseResult()를 거친다.
- XSF, POSCAR/CONTCAR, CIF, MOL, FDF는 공통 ParseResult를 통해 AtomsTemplate의 구조 렌더링 경로를 공유한다.
- XSF grid와 CHGCAR는 volumetric grid를 포함하므로 ChargeDensityUI/renderer 상태까지 함께 갱신한다.
- app/workbench/page.tsx는 WASM 모듈 로딩과 MemFS 적재를 맡고, 16MB 이상 파일은 4MB chunk 단위로 writeChunk()/closeFile()을 사용한다.
- bind_function.cpp가 실제 JS 노출 API의 기준이다. TypeScript 선언이나 React component가 기대하는 함수와 반드시 대조해야 한다.
- rho_file_parser.h, saveXSFFile(), integrateXSF binding, CIF/MOL apply callback 연결은 현재 불완전하거나 비활성인 요소로 기록해 두어야 한다.
```

## 9. Atoms 기능 총괄 분석

**파일명:** `src/atoms/atoms_template.h`, `src/atoms/atoms_template.cpp`, `src/atoms_template_bravais_lattice.cpp`, `src/atoms_template_periodic_table.cpp`, `src/atoms/ui/atoms_template_main_window_ui.h`, `src/atoms/ui/atoms_template_main_window_ui.cpp`

### 9.1 분석 주안점

9장의 중심은 `AtomsTemplate`이다. 이름은 template처럼 보이지만 실제 역할은 원자 구조 기능의 최상위 파사드이자 오케스트레이터에 가깝다. `App`, `VtkViewer`, `ModelTree`, `FileLoader`, atoms 하위 UI/domain/infrastructure 모듈이 모두 `AtomsTemplate::Instance()`를 통해 서로 이어진다.

- `AtomsTemplate`가 직접 소유하는 infrastructure/UI 객체와, `atoms::domain` 전역 상태를 구분해서 읽는다.
- `App` 메뉴와 개별 창이 `AtomsTemplate::Render...Window()` 계열로 들어가는 흐름을 확인한다.
- `FileLoader`가 구조 id를 등록한 뒤 `LoadXSFParsedData()`, `LoadChgcarParsedData()` 같은 적용 함수로 들어오는 흐름을 확인한다.
- `VtkViewer` picking 이벤트가 hover, selection, measurement 모드로 분기되는 흐름을 확인한다.
- 구조 단위 visibility, atom/bond label visibility, charge density visibility가 `ModelTree`와 함께 동작하는 방식을 읽는다.
- `AtomsTemplate`에 남아 있는 legacy wrapper와 root-level legacy `.cpp` 파일을 현재 활성 코드와 구분한다.
- 10~12장에서는 domain, infrastructure, UI 하위 파일을 세부 분석할 예정이므로, 9장에서는 전체 연결 지도를 먼저 잡는다.

### 9.2 직접 의존성

`atoms_template.h`는 하위 계층을 많이 include한다. 이는 `AtomsTemplate`가 단순 interface가 아니라 domain, renderer, file I/O, UI 객체의 소유자 역할을 함께 맡기 때문이다.

| 파일 | 직접 의존성 | 역할 |
| --- | --- | --- |
| `src/atoms/atoms_template.h` | `singleton_macro.h`, `log_config.h` | singleton 선언과 logging macro 사용 |
| `src/atoms/atoms_template.h` | `batch_update_system.h`, `bond_renderer.h`, `vtk_renderer.h`, `file_io_manager.h`, `chgcar_parser.h` | batch update, atom/bond/cell 렌더링, 파일 I/O, CHGCAR 적용 API 노출 |
| `src/atoms/atoms_template.h` | `atom_manager.h`, `bond_manager.h`, `cell_manager.h`, `crystal_structure.h`, `element_database.h`, `special_points.h`, `bz_plot.h`, `surrounding_atom_manager.h` | 원자, 결합, cell, BZ, 주변 원자 domain 상태와 알고리즘 사용 |
| `src/atoms/atoms_template.h` | `imgui.h`, STL container | UI window API, selection/measurement/visibility 상태 container |
| `src/atoms/atoms_template.cpp` | `app.h`, `vtk_viewer.h`, `model_tree.h`, `mesh_detail.h`, `mesh_manager.h` | 앱/뷰어/트리/mesh 상태와 직접 상호작용 |
| `src/atoms/atoms_template.cpp` | `ui/atom_editor_ui.h`, `bond_ui.h`, `cell_info_ui.h`, `bravais_lattice_ui.h`, `periodic_table_ui.h`, `bz_plot_ui.h`, `charge_density_ui.h` | 개별 atoms UI 창 렌더링 위임 |
| `src/atoms/atoms_template.cpp` | VTK geometry/actor/text 관련 header | atom picking, measurement actor, label actor, CHGCAR grid dataset 생성 |
| `src/atoms_template_bravais_lattice.cpp` | 명시 include 없음 | 과거 `AtomsTemplate::renderCrystalTemplate()` 구현 후보 |
| `src/atoms_template_periodic_table.cpp` | 명시 include 없음 | 과거 `AtomsTemplate::renderPeriodicTable()` 구현 후보 |
| `src/atoms/ui/atoms_template_main_window_ui.*` | 하위 atoms UI header, ImGui, `<memory>` | `AtomsTemplate::Render()` 대체를 의도한 통합 UI 파사드 후보 |

### 9.3 책임 범위

`AtomsTemplate`는 하위 모듈을 단순 호출만 하는 얇은 wrapper가 아니다. 구조 registry, visibility, measurement actor, charge density 표시 상태, UI 요청 상태까지 직접 갖는다. 그래서 책임을 읽을 때 "총괄"과 "직접 구현"을 나눠서 봐야 한다.

| 파일 | 담당하는 것 | 담당하지 않는 것 | 분리/개선 후보 |
| --- | --- | --- | --- |
| `src/atoms/atoms_template.h` | `AtomsTemplate` public API, structure/visibility/measurement 상태 타입, UI 요청 enum, 하위 객체 소유 포인터 선언 | domain 함수의 세부 구현, VTK renderer 내부 구현, 개별 UI control의 세부 layout | include 범위가 넓고 friend 선언이 많아 interface 축소와 전방 선언 확대를 검토할 수 있다. |
| `src/atoms/atoms_template.cpp` | 하위 manager/UI 초기화, Builder/Editor/Advanced 창 렌더링, 파일 parse 결과 적용, atom/bond/cell 생성 요청, measurement 생성/삭제/표시, BZ plot mode, charge density 표시 상태, 구조 등록/삭제 | 포맷별 텍스트 parser 세부 문법, VTK actor 생성의 모든 저수준 구현, App 메뉴 표시 flag의 소유권 | 7000줄 이상으로 많은 책임이 모여 있어 structure controller, measurement controller, charge density bridge, UI facade로 분리 후보이다. |
| `src/atoms_template_bravais_lattice.cpp` | 과거 Bravais lattice UI 함수 구현 후보 | 현재 활성 Bravais lattice UI, 빌드 대상 제공 | 현재 class 선언과 빌드 목록에 연결되지 않는 legacy 파일이다. `src/atoms/ui/bravais_lattice_ui.*`와 중복되므로 제거 또는 명시적 archive 후보이다. |
| `src/atoms_template_periodic_table.cpp` | 과거 주기율표 UI 함수 구현 후보 | 현재 활성 periodic table UI, 빌드 대상 제공 | 현재 `src/atoms/ui/periodic_table_ui.*`로 기능이 이동한 것으로 보이며, 미사용 legacy 파일로 분류한다. |
| `src/atoms/ui/atoms_template_main_window_ui.*` | 여러 atoms UI를 하나의 ImGui 창에 묶는 파사드 후보 | 현재 `App::renderImGuiWindows()`에서 열리는 개별 창 구조, `AtomsTemplate` 내부 UI 소유권 | `CMakeLists.txt`에서 주석 처리되어 있다. 다시 쓰려면 기존 `AtomsTemplate::Render...Window()` 흐름과 중복되지 않도록 창 구조를 먼저 결정해야 한다. |

### 9.4 코드 구조

| 파일 | 단위 | 종류 | 역할 |
| --- | --- | --- | --- |
| `atoms_template.h` | `AtomsTemplate` | singleton class | atoms 기능의 최상위 파사드와 상태 소유자 |
| `atoms_template.h` | `MeasurementMode`, `MeasurementType` | enum class | distance, angle, dihedral, center measurement 모드/타입 구분 |
| `atoms_template.h` | `MeasurementListItem`, `DistanceMeasurementListItem` | public struct | `ModelTree` 또는 UI 목록 표시용 measurement 요약 데이터 |
| `atoms_template.h` | `StructureEntry`, `UnitCellEntry` | public struct | 구조 id/name/visibility와 structure별 unit cell 상태 |
| `atoms_template.h` | `BuilderSectionRequest`, `EditorSectionRequest`, `DataMenuRequest` | enum class | `App` 메뉴에서 특정 UI 창/섹션을 열도록 요청하는 값 |
| `atoms_template.h` | private measurement structs | private struct | distance/angle/dihedral/center measurement와 VTK actor pointer 보관 |
| `atoms_template.h` | `ChargeDensityAdvancedGridVisibilityState` | private struct | grid mesh별 surface/volume 표시 상태 |
| `atoms_template.cpp` | file-scope `resolution`, `surroundingsVisible`, `g_performanceStats`, `nextBondId` | static state | legacy/전역 성격의 렌더링/주변 원자/bond id/performance 상태 |
| `atoms_template.cpp` | `initializeAtomGroup()`, `updateUnifiedAtomGroupVTK()`, `removeAtomFromGroup()` | global wrapper function | domain 또는 batch system에서 `AtomsTemplate` renderer 갱신으로 넘어가기 위한 bridge |
| `atoms_template.cpp` | anonymous namespace helpers | helper function | CHGCAR downsample/grid dataset, measurement geometry, vector math, text style 계산 |
| `atoms_template.cpp` | constructor/destructor | lifecycle | ElementDatabase, BatchUpdateSystem, VTKRenderer, BondRenderer, FileIOManager, UI 객체 생성과 정리 |
| `atoms_template.cpp` | `Render...Window()`, `Render()`, `RenderAdvancedView()` | UI render function | Builder, Editor, Advanced 및 개별 atoms 창을 ImGui로 렌더링 |
| `atoms_template.cpp` | `LoadXSFParsedData()`, `LoadPOSCARParsedData()`, `LoadCIFParsedData()`, `LoadMOLParsedData()`, `LoadChgcarParsedData()` | import apply function | parser 결과를 cell, atoms, bonds, charge density 상태로 적용 |
| `atoms_template.cpp` | `RegisterStructure()`, `RemoveStructure()`, `RemoveUnassignedData()` | structure registry function | structure id 단위로 atom/bond/cell/grid/measurement 상태를 등록 또는 제거 |
| `atoms_template.cpp` | `createAtomSphere()`, `createUnitCell()`, `createBondsForAtoms()`, `createBond()` | domain/render bridge | domain 상태를 만들고 renderer/batch update로 전달 |
| `atoms_template.cpp` | `EnterMeasurementMode()`, `HandleMeasurementClickByPicker()`, `RenderMeasurementModeOverlay()` | interaction function | viewer picking 기반 measurement workflow 제어 |
| `atoms_template.cpp` | `enterBZPlotMode()`, `exitBZPlotMode()` | BZ mode function | BZPlotController에 진입/종료를 위임하고 기존 표시 상태를 억제/복구 |
| `atoms_template.cpp` | `ClearChargeDensity()`, `SetChargeDensityVisible()`, `SetChargeDensityAdvancedGridVisible()` | charge density bridge | `ChargeDensityUI`, grid mesh, structure visibility를 동기화 |
| `atoms_template_main_window_ui.*` | `AtomsTemplateMainWindowUI` | class | 비활성 통합 UI 파사드 후보 |

### 9.5 실행 흐름

초기화 흐름은 `App::init()`에서 `AtomsTemplate::Instance()`를 호출하면서 시작된다. 생성자에서 domain 기본 cell을 identity로 초기화하고, 하위 infrastructure/domain/UI 객체를 준비한다.

```text
App::init()
-> AtomsTemplate::Instance()
   -> ElementDatabase::getInstance()
   -> cellInfo identity matrix 설정
   -> BatchUpdateSystem 생성
   -> VTKRenderer 생성
   -> BondRenderer 생성
   -> FileIOManager 생성
   -> AtomEditorUI / BondUI / CellInfoUI / BZPlotUI 생성
   -> BZPlotController / SurroundingAtomManager 생성
   -> PeriodicTableUI / BravaisLatticeUI / ChargeDensityUI 생성
```

UI 렌더링은 `App`이 창 표시 flag를 소유하고, `AtomsTemplate`가 실제 내용을 그리는 방식이다.

```text
App::renderMainMenuBar()
-> Edit / Build / Data / Measure 메뉴
   -> m_bShow...Window = true
   -> AtomsTemplate::RequestBuilderSection()
   -> AtomsTemplate::RequestEditorSection()
   -> AtomsTemplate::RequestDataMenu()

App::renderImGuiWindows()
-> AtomsTemplate::RenderPeriodicTableWindow()
-> AtomsTemplate::RenderCrystalTemplatesWindow()
-> AtomsTemplate::RenderBrillouinZonePlotWindow()
-> AtomsTemplate::RenderCreatedAtomsWindow()
-> AtomsTemplate::RenderBondsManagementWindow()
-> AtomsTemplate::RenderCellInformationWindow()
-> AtomsTemplate::RenderChargeDensityViewerWindow()
-> AtomsTemplate::RenderSliceViewerWindow()
-> AtomsTemplate::RenderMagnetizationArrowViewerWindow()
```

파일 import 후 원자 구조가 적용되는 흐름은 `FileLoader`가 structure id를 먼저 등록하고 `AtomsTemplate`가 데이터 적용을 맡는 형태다.

```text
FileLoader::ApplyXSFParseResult()
-> MeshManager::RegisterXsfStructure(fileNameOnly)
-> AtomsTemplate::SetCurrentStructureId(structureId)
-> AtomsTemplate::RegisterStructure(structureId, fileNameOnly)
-> AtomsTemplate::SetLoadedFileName(fileNameOnly)
-> AtomsTemplate::LoadXSFParsedData(result)
   -> BatchGuard
   -> cellInfo.matrix 갱신
   -> createUnitCell()
   -> createAtomSphere() 반복
   -> createBondsForAtoms(newAtomIds)
   -> surroundings 숨김
```

POSCAR, CIF, MOL, FDF 계열은 공통 `FileIOManager::ParseResult`를 사용하므로 대부분 XSF 적용 경로를 재사용한다.

```text
LoadPOSCARParsedData()
-> LoadXSFParsedData()

LoadCIFParsedData()
-> LoadPOSCARParsedData()
-> LoadXSFParsedData()

LoadMOLParsedData()
-> LoadPOSCARParsedData()
-> LoadXSFParsedData()

ApplyFDFParseResult()
-> LoadPOSCARParsedData()
-> LoadXSFParsedData()
```

CHGCAR는 atom/cell 외에 charge density grid를 함께 적용한다.

```text
FileLoader::ApplyChgcarParseResult()
-> AtomsTemplate::LoadChgcarParsedData(result)
   -> cellInfo / cell matrix 갱신
   -> createUnitCell()
   -> createAtomSphere() 반복
   -> createBondsForAtoms(newAtomIds)
   -> ClearChargeDensity()
   -> CHGCAR volumetric block별 grid Mesh 생성
   -> ChargeDensityUI::setGridDataEntries()
   -> SetChargeDensityStructureId()
   -> applyChargeDensityViewType()
```

사용자가 viewer에서 원자를 클릭하거나 hover할 때는 `VtkViewer`가 picking을 수행하고 `AtomsTemplate`에 semantic 처리를 넘긴다.

```text
VtkViewer::Render()
-> hover pick
   -> AtomsTemplate::UpdateHoveredAtomByPicker()
   -> AtomsTemplate::RenderAtomTooltip()

VtkViewer click/release
-> measurement mode이면 HandleMeasurementClickByPicker()
-> 일반 선택이면 SelectAtomByPicker()
-> 같은 원소 선택이면 SelectSameElementAtomsByPicker()
-> 빈 곳이면 ClearCreatedAtomSelection() 또는 HandleMeasurementEmptyClick()
```

`ModelTree`는 structure/atom/bond/measurement/grid 표시를 제어할 때 `AtomsTemplate`의 structure별 API를 호출한다.

```text
ModelTree
-> AtomsTemplate::SetStructureVisible(id, visible)
-> AtomsTemplate::SetBondsVisible(id, visible)
-> AtomsTemplate::SetAtomVisibleById()
-> AtomsTemplate::SetBondVisibleById()
-> AtomsTemplate::SetChargeDensityVisible()
-> AtomsTemplate::SetChargeDensityAdvancedGridVisible()
-> AtomsTemplate::RemoveMeasurementsByStructure()
-> AtomsTemplate::RemoveStructure()
```

### 9.6 데이터 구조와 상태

`AtomsTemplate`는 C++ 객체 소유 상태와 `atoms::domain` 전역 상태를 함께 사용한다. 문서를 읽을 때 가장 헷갈리기 쉬운 지점이므로, 소유권과 실제 데이터 위치를 분리해서 봐야 한다.

| 이름 | 타입 | 역할 | 수명/소유권 |
| --- | --- | --- | --- |
| `m_batchSystem` | `std::unique_ptr<BatchUpdateSystem>` | atom/bond group renderer 갱신을 묶어서 처리 | `AtomsTemplate` 소유 |
| `m_vtkRenderer` | `std::unique_ptr<VTKRenderer>` | atom group, label, unit cell VTK pipeline 관리 | `AtomsTemplate` 소유 |
| `m_bondRenderer` | `std::unique_ptr<BondRenderer>` | bond group rendering pipeline 관리 | `AtomsTemplate` 소유 |
| `m_fileIOManager` | `std::unique_ptr<FileIOManager>` | XSF 등 파일 I/O helper | `AtomsTemplate` 소유, 현재 주 import 흐름은 `FileLoader`가 별도 manager를 쓰기도 함 |
| `m_elementDB` | `ElementDatabase*` | 원소 색상/반지름 lookup | singleton raw pointer 캐시, 비소유 |
| `m_bzPlotController` | `std::unique_ptr<BZPlotController>` | BZ plot mode 진입/종료 제어 | `AtomsTemplate` 소유 |
| `m_surroundingAtomManager` | `std::unique_ptr<SurroundingAtomManager>` | 주변 원자 생성/숨김 처리 | `AtomsTemplate` 소유 |
| `m_*UI` | `std::unique_ptr<...UI>` | atoms 기능별 ImGui UI | `AtomsTemplate` 소유 |
| `m_chargeDensityUI` | `std::unique_ptr<ChargeDensityUI>` | charge density, slice, magnetization arrow UI/data bridge | `AtomsTemplate` 소유 |

구조와 표시 상태는 `AtomsTemplate` 멤버 map에 저장된다.

| 이름 | 타입 | 역할 |
| --- | --- | --- |
| `m_LoadedFileName` | `std::string` | 현재 로드된 구조 파일 이름 |
| `m_CurrentStructureId` | `int32_t` | 새 atom/cell/bond가 귀속될 현재 structure id |
| `m_Structures` | `std::unordered_map<int32_t, StructureEntry>` | structure id별 이름과 표시 상태 |
| `m_UnitCells` | `std::unordered_map<int32_t, UnitCellEntry>` | structure별 unit cell matrix와 표시 상태 |
| `m_ChargeDensityStructureId` | `int32_t` | charge density가 귀속된 structure id |
| `m_StructureBondsVisible` | `std::unordered_map<int32_t, bool>` | structure별 bond 표시 상태 |
| `m_AtomGroupVisibility` | `std::map<std::string, bool>` | 원소 symbol별 atom group 표시 상태 |
| `m_AtomVisibilityById`, `m_AtomLabelVisibilityById` | `std::unordered_map<uint32_t, bool>` | atom id별 sphere/label 표시 상태 |
| `m_BondVisibilityById`, `m_BondLabelVisibilityById` | `std::unordered_map<uint32_t, bool>` | bond id별 geometry/label 표시 상태 |

실제 atom/bond/cell domain 데이터는 주로 `atoms::domain` 쪽 전역 상태에 있다.

| 이름 | 위치 | 역할 |
| --- | --- | --- |
| `createdAtoms`, `surroundingAtoms` | `atoms::domain` | 원본 원자와 주변 원자 목록 |
| `createdBonds`, `surroundingBonds` | `atoms::domain` | 원본/주변 결합 목록 |
| `atomGroups` | `atoms::domain` | symbol별 instancing transform/color/id 묶음 |
| `bondGroups` | `atoms::domain` | bond type별 geometry 묶음 |
| `cellInfo` | `atoms::domain` | cell matrix, inverse matrix, modified/hasCell 상태 |
| `surroundingsVisible` | `atoms_template.cpp` file-static | 주변 원자 표시 flag, TODO상 manager 이전 후보 |
| `nextBondId` | `atoms_template.cpp` file-static | bond id 발급 counter |
| `g_performanceStats` | `atoms_template.cpp` file-static | batch update 성능 통계 |

Measurement 상태는 `AtomsTemplate`가 직접 소유한다. distance, angle, dihedral, center measurement는 각각 VTK actor pointer와 표시 상태를 함께 갖고, structure가 삭제될 때 structure id 기준으로 제거된다.

| 이름 | 타입 | 역할 |
| --- | --- | --- |
| `m_MeasurementMode` | `MeasurementMode` | 현재 측정 모드 |
| `m_MeasurementPickedAtomIds` | `std::vector<uint32_t>` | 측정 생성 중 선택한 atom id 목록 |
| `m_DistanceMeasurements` | `std::vector<DistanceMeasurement>` | 거리 측정과 line/text actor |
| `m_AngleMeasurements` | `std::vector<AngleMeasurement>` | 각도 측정과 두 line, arc, text actor |
| `m_DihedralMeasurements` | `std::vector<DihedralMeasurement>` | dihedral 측정과 helper plane/arc actor |
| `m_CenterMeasurements` | `std::vector<CenterMeasurement>` | geometric center/center of mass marker와 label actor |
| `m_MeasurementPickVisuals` | `std::vector<MeasurementPickVisual>` | 측정 중 선택 순서 표시 actor |
| `m_NextMeasurementId` | `uint32_t` | measurement id 발급 counter |

### 9.7 오류 처리와 주의점

- `src/atoms/atoms_template.cpp`와 `src/atoms/atoms_template.h`는 현재 `CMakeLists.txt`의 executable source 목록에 포함되어 있다.
- `src/atoms_template_bravais_lattice.cpp`와 `src/atoms_template_periodic_table.cpp`는 현재 `CMakeLists.txt`에 포함되어 있지 않다. 파일 내부도 `#include` 없이 `AtomsTemplate::renderCrystalTemplate()`와 `AtomsTemplate::renderPeriodicTable()`을 정의하므로 현재 활성 빌드 파일로 보면 안 된다.
- `AtomsTemplate` class에는 현재 `renderCrystalTemplate()`와 `renderPeriodicTable()` 선언이 보이지 않는다. 루트 legacy 파일을 그대로 빌드에 추가하면 선언 불일치 또는 include 누락 문제가 날 가능성이 높다.
- `src/atoms/ui/atoms_template_main_window_ui.*`는 구현이 있지만 `CMakeLists.txt`에서 주석 처리되어 있다. 현재 `AtomsTemplate`도 이 파사드를 소유하거나 호출하지 않는다.
- `AtomsTemplate`의 public 선언 중 `batchSystem()`, `vtkRenderer()`, `chargeDensityUI()`, `HasStructures()`, `SetCurrentStructureId()` 등은 header inline 구현이다. 별도 `.cpp` 정의가 없어도 미구현 함수가 아니다.
- `resolution` file-static 변수는 현재 `atoms_template.cpp` 안에서 활성 참조가 확인되지 않는다. 과거 sphere resolution 설정의 잔재일 수 있으므로 사용 계획이 없으면 정리 후보이다.
- `surroundingsVisible`은 file-static 전역이며 주석상 manager 이전 TODO가 남아 있다. `SurroundingAtomManager`가 이미 존재하므로 표시 상태의 단일 소유자가 어디인지 정리할 필요가 있다.
- `AtomsTemplate`는 `atoms::domain` 전역 container를 직접 수정하고, 동시에 `m_vtkRenderer`와 `m_bondRenderer`도 갱신한다. 한쪽만 수정하면 domain 상태와 VTK actor 상태가 쉽게 어긋난다.
- `RegisterStructure()`는 structure id/name/visibility만 등록한다. 실제 atom/cell 생성은 이후 `Load...ParsedData()` 또는 UI 조작이 수행하므로, 호출 순서가 중요하다.
- `LoadXSFParsedData()`는 `m_CurrentStructureId`에 의존해 atom과 unit cell을 현재 structure에 귀속시킨다. `FileLoader`처럼 먼저 `SetCurrentStructureId()`와 `RegisterStructure()`를 호출해야 structure별 tree와 visibility가 맞는다.
- `LoadPOSCARParsedData()`, `LoadCIFParsedData()`, `LoadMOLParsedData()`는 현재 모두 `LoadXSFParsedData()` 계열을 재사용한다. 포맷별 후처리나 로그를 추가할 때 이 공통화를 의식해야 한다.
- `LoadChgcarParsedData()`는 atom/cell 생성 후 grid mesh를 `MeshManager`에 추가하고 `ChargeDensityUI`를 갱신한다. 중간 실패 시 이미 생성된 atom/cell/grid 일부가 남지 않는지 rollback 관점으로 확인해야 한다.
- `RemoveStructure()`는 atom/bond/group/measurement/unit cell/charge density 상태를 광범위하게 지운다. 구조 삭제 기능을 수정할 때 `MeshManager::DeleteXsfStructure()`와 호출 순서를 함께 봐야 한다.
- measurement actor는 `AtomsTemplate`가 직접 VTK actor pointer를 갖고 viewer overlay renderer에 붙인다. renderer layer, actor 제거, structure 삭제, BZ mode suppression을 함께 확인해야 한다.
- `friend class` 선언이 많아 하위 UI/infrastructure가 private 상태에 접근할 수 있다. 빠르게 기능을 붙이기엔 편하지만, 상태 변경 경로를 추적하기 어려워지는 구조다.

### 9.8 변경 시 체크리스트

- 새 atoms 기능을 추가할 때 `AtomsTemplate`에 직접 넣을지, domain/infrastructure/UI 중 어느 계층에 둘지 먼저 결정했는가?
- 새 UI 창이나 menu request를 추가하면 `App` 표시 flag, `Request...Section()`, `Render...Window()`, focus/layout request가 함께 연결되었는가?
- 파일 import 적용 함수를 수정하면 `FileLoader`의 `SetCurrentStructureId()`, `RegisterStructure()`, `SetLoadedFileName()` 호출 순서와 맞는가?
- atom 생성/삭제를 수정하면 `createdAtoms`, `atomGroups`, visibility map, label actor, batch update, `VtkViewer::RequestRender()`가 함께 맞는가?
- bond 생성/삭제를 수정하면 `createdBonds`, `bondGroups`, `nextBondId`, bond renderer, label actor, structure별 visibility가 함께 맞는가?
- cell matrix를 수정하면 `cellInfo.matrix`, `cellInfo.invmatrix`, `m_UnitCells`, `VTKRenderer::createUnitCell()`, surrounding atom 재생성 여부를 확인했는가?
- charge density를 수정하면 `m_ChargeDensityStructureId`, `ChargeDensityUI`, grid mesh visibility, simple/advanced view state, ModelTree 표시 상태가 함께 맞는가?
- BZ plot mode를 수정하면 atom/bond/measurement/charge density suppression과 `exitBZPlotMode()` 복구가 맞는가?
- measurement 기능을 수정하면 actor 생성/삭제, structure 삭제 시 제거, style clamp, drag selection, hover/selection 충돌을 함께 확인했는가?
- legacy 파일을 되살리려면 CMake 등록뿐 아니라 class 선언, include, 현재 `atoms/ui/*` 구현과 중복 여부를 먼저 정리했는가?

### 9.9 요약

```text
- 9장의 중심은 AtomsTemplate이며, atoms 기능의 UI/domain/infrastructure를 묶는 최상위 파사드이다.
- App은 창 표시 flag를 소유하고, AtomsTemplate은 각 atoms 창의 실제 내용을 렌더링한다.
- FileLoader는 structure id를 등록한 뒤 AtomsTemplate의 Load...ParsedData()로 parser 결과 적용을 넘긴다.
- AtomsTemplate은 domain 전역 상태(createdAtoms, atomGroups, cellInfo 등)와 renderer 상태를 동시에 다룬다.
- atom/bond/cell 생성은 BatchUpdateSystem, VTKRenderer, BondRenderer와 연결되어 있다.
- VtkViewer의 picking 이벤트는 AtomsTemplate의 hover, selection, measurement workflow로 들어간다.
- charge density와 BZ plot은 표시 상태 suppression/복구가 많아 structure visibility와 함께 봐야 한다.
- 루트 legacy atoms_template_*.cpp와 AtomsTemplateMainWindowUI는 현재 활성 빌드/호출 경로가 아니므로 구분해서 읽어야 한다.
```

## 10. atoms Domain 계층 분석

**파일명:** `src/atoms/domain/atom_manager.h`, `src/atoms/domain/atom_manager.cpp`, `src/atoms/domain/bond_manager.h`, `src/atoms/domain/bond_manager.cpp`, `src/atoms/domain/cell_manager.h`, `src/atoms/domain/cell_manager.cpp`, `src/atoms/domain/color.h`, `src/atoms/domain/crystal_structure.h`, `src/atoms/domain/crystal_structure.cpp`, `src/atoms/domain/crystal_system.h`, `src/atoms/domain/crystal_system.cpp`, `src/atoms/domain/bz_plot.h`, `src/atoms/domain/bz_plot.cpp`, `src/atoms/domain/special_points.h`, `src/atoms/domain/charge_density.h`, `src/atoms/domain/charge_density.cpp`, `src/atoms/domain/element_database.h`, `src/atoms/domain/element_database.cpp`, `src/atoms/domain/surrounding_atom_manager.h`, `src/atoms/domain/surrounding_atom_manager.cpp`

10장은 atoms 기능의 데이터 의미와 상태 기준을 잡는 단계이다. 새 목차에서는 `Domain -> Infrastructure -> UI` 순서를 유지하지만, 현재 구현은 순수한 계층 분리가 아니다. `atom_manager`, `bond_manager`, `cell_manager`, `bz_plot`, `surrounding_atom_manager`는 `AtomsTemplate*`를 통해 renderer 또는 viewer 상태를 직접 갱신한다. 따라서 이 장은 "완전히 독립적인 domain layer"가 아니라 "atom/bond/cell/결정학 데이터의 기준이 어디에 있는가"를 설명하는 장으로 읽어야 한다.

### 10.1 분석 주안점

- `createdAtoms`, `surroundingAtoms`, `createdBonds`, `surroundingBonds`, `atomGroups`, `bondGroups`, `cellInfo`가 atoms 기능의 핵심 전역 상태라는 점을 먼저 확인한다.
- `AtomInfo`, `BondInfo`, `CellInfo`, `ChargeDensity`, `ElementInfo`, `BZFacet` 같은 구조체와 클래스가 renderer/UI에서 어떤 의미로 소비되는지 추적한다.
- `AtomGroupInfo`와 `BondGroupInfo` 안에 VTK transform/geometry pointer가 포함되어 있어 Domain과 Infrastructure 경계가 섞인다는 점을 기록한다.
- `applyAtomChanges()`, `createBondsForAtoms()`, `applyCellChanges()`, `BZPlotController::enterBZPlotMode()`, `SurroundingAtomManager::createSurroundingAtoms()`처럼 domain 함수가 `AtomsTemplate`을 통해 렌더러 갱신까지 유발하는 지점을 확인한다.
- 원자 구조 import 결과가 `AtomsTemplate::Load...ParsedData()`를 지나 domain 전역 상태에 들어오고, 그 뒤 renderer group으로 반영되는 순서를 확인한다.
- `ElementDatabase`와 `Color4f`는 UI 독립적인 원소 기본값의 기준이고, `special_points.h`와 `bz_plot.*`는 BZ/k-point 계산의 기준이다.
- 11장 Infrastructure를 읽기 전에 여기서 데이터 구조의 의미를 잡아 두면 `VTKRenderer`, `BondRenderer`, `ChargeDensityRenderer`가 무엇을 그리는지 이해하기 쉬워진다.

### 10.2 직접 의존성

Domain 계층은 파일 이름상 domain이지만 실제 include를 보면 세 부류로 나뉜다. 첫째는 비교적 순수한 데이터/수학 유틸이고, 둘째는 VTK 타입을 데이터 구조에 포함하는 상태 관리자이며, 셋째는 `AtomsTemplate`을 통해 렌더링 조작까지 수행하는 bridge 성격의 코드이다.

| 파일 | 직접 의존성 | 구분 | 이 파일에서 필요한 이유 |
| --- | --- | --- | --- |
| `atom_manager.*` | `../atoms_template.h`, `bond_manager.h`, `element_database.h`, `cell_manager.h`, VTK transform/polydata/actor 계열 | 내부 + 외부 | atom 전역 상태와 symbol별 group을 수정하고, 편집 적용 시 bond/cell/renderer 갱신으로 이어가기 위해 사용 |
| `bond_manager.*` | `atom_manager.h`, `element_database.h`, `../../vtk_viewer.h`, VTK transform/matrix 계열 | 내부 + 외부 | atom 간 거리와 반지름 기준으로 bond를 만들고, 2-color bond transform을 계산하며, renderer 갱신을 호출하기 위해 사용 |
| `cell_manager.*` | `vtkActor`, `AtomsTemplate` forward declaration | 내부 + 외부 | cell matrix/inverse matrix를 보관하고, cell 변경 시 atom 좌표와 unit cell actor를 갱신하기 위해 사용 |
| `color.h` | `<cstdint>` | 표준 | ImGui 독립적인 RGBA 색상 타입을 제공하기 위해 사용 |
| `element_database.*` | `color.h`, STL container/string | 내부 + 표준 | 원소 기호, 원자량, 공유결합 반지름, Jmol 색상, 주기율표 위치를 lookup하기 위해 사용 |
| `crystal_structure.*` | STL array/vector/string | 표준 | Bravais lattice type에서 cell matrix와 기본 fractional atom position을 생성하기 위해 사용 |
| `crystal_system.*` | `crystal_structure.h`, STL vector | 내부 + 표준 | 14개 Bravais lattice와 7개 crystal system의 매핑을 제공하기 위해 사용 |
| `special_points.h` | `log_config.h`, STL map/array/vector/string | 내부 + 표준 | BZ path, special k-point, lattice type 자동 판별, k-point 보간을 header-only helper로 제공하기 위해 사용 |
| `bz_plot.*` | `../atoms_template.h`, `../infrastructure/vtk_renderer.h`, `../../vtk_viewer.h`, `cell_manager.h`, `voro++.hh`, VTK camera | 내부 + 외부 | BZ Voronoi 계산 자체와 BZ plot mode 진입/복구를 함께 수행하기 위해 사용 |
| `charge_density.*` | `../infrastructure/chgcar_parser.h`, `log_config.h`, STL vector/array/memory | 내부 + 표준 | CHGCAR grid data를 `ChargeDensity` 객체로 보관하고 값 조회, 보간, slice 추출을 제공하기 위해 사용 |
| `surrounding_atom_manager.*` | `../atoms_template.h`, `atom_manager.h`, `bond_manager.h`, `cell_manager.h`, `element_database.h`, `batch_update_system.h` | 내부 | unit cell 경계 근처 원자의 periodic image를 생성/제거하고 renderer group 갱신까지 연결하기 위해 사용 |

`atom_manager.h`, `bond_manager.h`, `cell_manager.h`에 VTK 타입이 직접 들어와 있는 것은 순수 domain 관점에서는 경계가 흐린 부분이다. 현재 구현에서는 domain group이 renderer가 사용할 transform/color/id 묶음을 함께 들고 있으므로, 11장 Infrastructure는 이 상태를 입력으로 받아 실제 VTK actor를 만든다고 보면 된다.

### 10.3 책임 범위

| 파일 | 담당하는 것 | 담당하지 않는 것 | 분리/개선 후보 |
| --- | --- | --- | --- |
| `atom_manager.*` | atom 생성 후 보관되는 `AtomInfo`, symbol별 `AtomGroupInfo`, atom id 발급, atom 편집 적용, original/surrounding atom 구분 | ImGui 입력 UI, 실제 sphere actor 생성의 세부 VTK pipeline 전체 | VTK pointer가 들어간 group data와 순수 atom model을 분리할 후보이다. |
| `bond_manager.*` | `BondInfo`, `BondGroupInfo`, bond type key 생성, bond radius/거리 판정, 2-color bond transform 계산, 선택 atom 기준 bond 생성/삭제 | bond 설정 UI, cylinder actor의 실제 mapper/actor 관리 전체 | `AtomsTemplate`, `VtkViewer`, `BondRenderer` 호출이 섞여 있어 bond domain service와 renderer adapter를 나눌 후보이다. |
| `cell_manager.*` | `CellInfo`, cell matrix/inverse matrix, Cartesian/Fractional 좌표 변환, cell 수정 적용 | cell 편집 UI layout, unit cell actor의 세부 rendering style | `CellInfo`가 전역이며 `cellEdgeActors`도 함께 있어 cell data와 actor 상태를 분리할 후보이다. |
| `color.h` | UI toolkit에 묶이지 않는 `Color4f` 타입 | 색상 팔레트, colormap, ImGui 변환 함수 | 현재처럼 얇게 유지하는 것이 좋다. 필요하면 변환 함수는 UI 또는 infrastructure 쪽에 둔다. |
| `element_database.*` | 원소 기본 데이터, 원소 분류, 주기율표 위치, 기본 반지름/색상 lookup | periodic table UI 렌더링, 사용자 정의 원소 편집 저장 | singleton 대신 immutable data provider 또는 injectable service로 바꾸면 테스트가 쉬워진다. |
| `crystal_structure.*` | Bravais lattice parameter에서 lattice vector와 기본 fractional position 생성 | 사용자가 선택한 원소를 실제 atom으로 등록하는 작업 | 수학 유틸 성격이 강하므로 현재 위치가 비교적 적절하다. |
| `crystal_system.*` | Bravais lattice와 crystal system 사이의 매핑 및 설명 문자열 | lattice vector 계산, UI 표시 상태 | `crystal_structure.*`와 함께 결정학 metadata 모듈로 묶을 수 있다. |
| `special_points.h` | lattice type별 special point, default path, path parser, k-point 보간 helper | BZ surface actor 생성, path UI 입력 처리 | header-only가 길어지고 logging까지 포함하므로 `.cpp` 분리 후보이다. |
| `bz_plot.*` | BZ Voronoi 계산, BZ facet 결과, BZ plot mode 진입/종료, camera/visibility 저장과 복구 | BZ plot 설정 UI, VTKRenderer 내부 actor 생성 세부 구현 | `BZCalculator`는 domain에 남기고 `BZPlotController`의 viewer/renderer 제어는 infrastructure 또는 orchestration 쪽으로 분리할 후보이다. |
| `charge_density.*` | 3D scalar field 보관, grid index 접근, trilinear interpolation, 기본 통계, 2D slice 추출 | CHGCAR parser의 문법 처리, isosurface/volume/slice actor 생성, UI 조작 | 선언만 있고 구현이 없는 메서드가 있어 API 범위를 현재 구현 수준으로 줄이거나 구현을 채워야 한다. |
| `surrounding_atom_manager.*` | cell 경계 주변 original atom을 찾아 periodic image atom/bond를 생성 또는 제거 | 사용자가 주변 원자 표시를 켜는 UI, atom sphere renderer의 세부 구현 | 주변 원자 생성 알고리즘과 renderer/batch 갱신 호출을 분리할 후보이다. |

### 10.4 코드 구조

| 파일 | 단위 | 종류 | 기능 |
| --- | --- | --- | --- |
| `atom_manager.h` | `AtomType` | enum class | original atom과 surrounding atom을 구분한다. |
| `atom_manager.h` | `AtomInfo` | struct | symbol, color, radius, Cartesian/Fractional 좌표, temp 편집값, selection/modified flag, id, structure id, group instance index를 보관한다. |
| `atom_manager.h` | `AtomGroupInfo` | struct | symbol별 atom instance transform, color, atom id, atom type, original index와 일부 VTK pipeline pointer를 함께 보관한다. |
| `atom_manager.cpp` | `createdAtoms`, `surroundingAtoms`, `atomGroups` | global state | atoms 기능 전체에서 공유하는 atom 원본 상태와 renderer group 입력 상태이다. |
| `atom_manager.cpp` | `generateUniqueAtomId()` | function | original/surrounding atom이 공유하는 atom id를 발급한다. |
| `atom_manager.cpp` | `initializeAtomGroup()`, `addAtomToGroup()`, `removeAtomFromGroup()`, `clearAllAtomGroups()` | function | symbol별 group container를 생성, 갱신, 정리한다. |
| `atom_manager.cpp` | `applyAtomChanges()` | function | temp 편집값을 실제 atom 값에 반영하고 symbol/radius/position 변경에 따른 group, bond, surrounding atom 상태를 갱신한다. |
| `bond_manager.h` | `BondType` | enum class | original bond와 surrounding bond를 구분한다. |
| `bond_manager.h` | `BondInfo` | struct | bond id, 양 끝 atom index/id, structure id, bond group key, instance index, original/surrounding type을 보관한다. |
| `bond_manager.h` | `BondGroupInfo` | struct | bond type별 2-color cylinder transform, 양쪽 색상, bond id 목록을 보관한다. |
| `bond_manager.cpp` | `createdBonds`, `surroundingBonds`, `bondGroups` | global state | bond 원본 상태와 renderer group 입력 상태이다. |
| `bond_manager.cpp` | `generateBondTypeKey()` | function | 원소쌍을 정렬해 `C-H` 같은 안정적인 bond group key를 만든다. |
| `bond_manager.cpp` | `calculateBondRadius()`, `shouldCreateBond()` | function | 공유결합 반지름과 scaling factor를 기준으로 bond 생성 여부와 두께를 결정한다. |
| `bond_manager.cpp` | `calculateBondTransforms2Color()` | function | 하나의 bond를 두 색상 segment로 나눠 그리기 위한 transform 두 개를 계산한다. |
| `bond_manager.cpp` | `createBond()`, `createBondsForAtoms()`, `addBondsToGroups()`, `clearAllBonds()` | function | atom 목록에서 bond를 생성/삭제하고 group 및 renderer 갱신으로 이어간다. |
| `cell_manager.h` | `CellInfo` | struct | 3x3 lattice matrix, inverse matrix, modified flag, hasCell flag를 보관한다. |
| `cell_manager.cpp` | `cellInfo`, `cellEdgeActors`, `cellVisible` | global state | 현재 unit cell 데이터와 표시 상태, cell edge actor 목록을 공유한다. |
| `cell_manager.cpp` | `setCellMatrix()`, `calculateInverseMatrix()` | function | cell matrix를 설정하고 Cartesian/Fractional 변환을 위한 inverse matrix를 계산한다. |
| `cell_manager.cpp` | `cartesianToFractional()`, `fractionalToCartesian()` | function | atom 좌표를 cell 기준 좌표계 사이에서 변환한다. |
| `cell_manager.cpp` | `applyCellChanges()` | function | 수정된 cell matrix를 적용하고 atom fractional 좌표와 unit cell rendering을 갱신한다. |
| `color.h` | `Color4f` | struct | domain/infrastructure에서 ImGui 없이 사용할 수 있는 float RGBA 색상이다. |
| `element_database.h` | `ElementClassification`, `PeriodicTablePosition`, `ElementInfo` | enum/struct | 원소 분류, 주기율표 위치, 원소별 물성 기본값을 표현한다. |
| `element_database.cpp` | `ElementDatabase` | singleton class | 원소 symbol별 `ElementInfo`를 초기화하고 radius/color/name/mass/period/group lookup을 제공한다. |
| `crystal_structure.h` | `BravaisLatticeType`, `BravaisParameters` | enum/struct | 14개 Bravais lattice와 lattice parameter를 표현한다. |
| `crystal_structure.cpp` | `CrystalStructureGenerator` | static utility class | lattice vector, 기본 fractional atom position, lattice 이름/설명/제약조건 문자열을 생성한다. |
| `crystal_system.h/cpp` | `CrystalSystem`, `CrystalSystemMapper` | enum/static utility class | 7개 crystal system과 Bravais lattice type을 서로 매핑한다. |
| `special_points.h` | `SpecialPointsDatabase` | static utility class | lattice type별 special point와 default BZ path, lattice type 자동 판별을 제공한다. |
| `special_points.h` | `PathParser`, `KpointsInterpolator` | static utility class | path 문자열을 label segment로 파싱하고 special point 사이 k-point를 보간한다. |
| `bz_plot.h/cpp` | `BZFacet`, `BZVerticesResult` | struct | BZ Voronoi 계산 결과인 면, 법선, 성공 여부, 오류 메시지를 표현한다. |
| `bz_plot.cpp` | `BZCalculator` | static utility class | 3x3x3 역격자점에서 Voro++로 BZ facet을 계산한다. |
| `bz_plot.cpp` | `BZTestUtils` | namespace function | cubic reciprocal lattice 생성, 결과 출력, Python 결과 비교용 테스트 helper를 제공한다. |
| `bz_plot.cpp` | `BZPlotController` | class | BZ plot mode 진입/종료 시 기존 atom/cell/measurement/charge density 표시 상태와 camera 상태를 저장/복구한다. |
| `charge_density.h/cpp` | `ChargeDensity` | class | grid data, grid shape, lattice/inverse lattice, min/max/total charge를 보관하고 값 조회, 보간, slice, normalize를 수행한다. |
| `surrounding_atom_manager.h/cpp` | `SurroundingAtomManager` | class | unit cell 경계 근처 원자의 periodic image를 만들고 숨기는 workflow를 담당한다. |

### 10.5 실행 흐름

Atom 상태는 대체로 `AtomsTemplate` 또는 파일 import 적용 함수에서 만들어진 뒤 `atom_manager` 전역 container와 group container에 동시에 반영된다.

```text
파일 import 또는 UI atom 생성
-> AtomsTemplate::createAtomSphere()
   -> ElementDatabase::getDefaultColor()/getDefaultRadius()
   -> AtomInfo 생성
   -> createdAtoms 또는 surroundingAtoms에 추가
   -> initializeAtomGroup(symbol, radius)
   -> addAtomToGroup(symbol, transform, color, atomId, atomType, originalIndex)
   -> BatchUpdateSystem 또는 VTKRenderer를 통해 group actor 갱신
```

Atom 편집은 임시값을 실제값으로 승격하는 흐름이다. symbol이나 radius가 바뀌면 atom group과 bond group이 모두 영향을 받는다.

```text
AtomEditorUI
-> AtomsTemplate::applyAtomChanges()
   -> atoms::domain::applyAtomChanges(parent, bondScalingFactor, elementDB)
      -> modified atom 탐색
      -> symbol/position/radius 변경 반영
      -> atomGroups transform/color/id 재배치
      -> 주변 원자 표시 중이면 surrounding atom도 동기화
      -> bond에 영향을 주는 변경이면 bond 재생성 또는 group 갱신
      -> VtkViewer::RequestRender()
```

Bond 생성은 atom id 목록을 기준으로 original/surrounding 포함 여부를 정한 뒤 거리 판정을 수행한다. 전체 쌍을 무작정 비교하지 않고 공간 grid를 만들어 후보 pair를 줄인다.

```text
AtomsTemplate::createBondsForAtoms(atomIds)
-> atoms::domain::createBondsForAtoms(parent, atomIds, includeOriginal, includeSurrounding, clearExisting, scaling, elementDB)
   -> 처리할 AtomInfo 포인터 목록 구성
   -> 원소쌍별 bond type key cache 생성
   -> 최대 bond 거리 기준 spatial grid 구성
   -> 인접 grid cell의 atom pair만 검사
   -> shouldCreateBond(atom1, atom2, elementDB, scaling)
   -> createBond()
      -> calculateBondTransforms2Color()
      -> addBondToGroup2Color()
      -> BondRenderer group 초기화/갱신
```

Cell 변경은 lattice matrix를 기준으로 inverse matrix를 재계산하고, atom의 Cartesian/Fractional 좌표를 다시 맞춘다.

```text
CellInfoUI에서 cell matrix 편집
-> AtomsTemplate::applyCellChanges()
   -> atoms::domain::applyCellChanges(parent)
      -> calculateInverseMatrix(cellInfo.matrix, cellInfo.invmatrix)
      -> parent->createUnitCell(cellInfo.matrix)
      -> createdAtoms/surroundingAtoms의 fractional 좌표 재계산
      -> cellInfo.modified = false
      -> VtkViewer::RequestRender()
```

Bravais lattice 생성은 `crystal_structure.*`에서 cell matrix와 기본 fractional atom position을 만든 뒤 `AtomsTemplate`이 실제 atom/cell 등록을 수행한다.

```text
BravaisLatticeUI
-> CrystalStructureGenerator::generateLatticeVectors(type, params, cellMatrix)
-> CrystalStructureGenerator::generateAtomPositions(type)
-> AtomsTemplate::createUnitCell(cellMatrix)
-> fractionalToCartesian()
-> AtomsTemplate::createAtomSphere()
```

주변 원자 생성은 cell이 있는 상태에서 original atom의 fractional 좌표가 cell 경계에 가까운지 판단하고, 필요한 방향의 lattice translation을 더해 surrounding atom을 만든다.

```text
SurroundingAtomManager::createSurroundingAtoms()
-> cellInfo.hasCell 확인
-> createdAtoms 순회
-> cartesianToFractional(atom.position)
-> 0 또는 1 경계 근처인지 판단
-> 필요한 translation vector 조합 생성
-> surroundingAtoms에 AtomInfo 추가
-> atomGroups에 SURROUNDING instance 추가
-> createBondsForAtoms(... includeSurrounding=true ...)
-> batch/renderer update
```

BZ plot은 계산과 mode 전환이 한 파일에 같이 있다. `BZCalculator`는 역격자점으로부터 BZ facet을 만들고, `BZPlotController`는 기존 scene 표시 상태를 숨긴 뒤 BZ layer를 표시한다.

```text
BZPlotUI 또는 AtomsTemplate
-> BZPlotController::enterBZPlotMode(parent, cellInfo, path, npoints, showVectors, showLabels, error)
   -> camera/visibility 상태 저장
   -> cell matrix에서 reciprocal lattice 계산
   -> BZCalculator::calculateBZVertices(icell)
   -> SpecialPointsDatabase::detectLatticeType(cell)
   -> SpecialPointsDatabase::getDefaultPath()/getSpecialPoints()
   -> parent->vtkRenderer()->createBZPlot(...)
   -> 기존 atom/bond/cell/measurement/charge density 표시 억제

exitBZPlotMode()
-> BZ actor/layer 제거
-> 저장한 camera와 표시 상태 복구
```

Charge density domain 객체는 현재 CHGCAR import의 중심 상태라기보다, grid 값을 보관하고 조회하는 데이터 클래스에 가깝다. 실제 CHGCAR parsing과 rendering은 8장, 11장, 12장에서 다룬다.

```text
ChgcarParser::ParseResult
-> AtomsTemplate::LoadChgcarParsedData()
   -> atom/cell domain 상태 갱신
   -> volumetric grid를 MeshManager/ChargeDensityUI/renderer로 전달

ChargeDensity::fromFile(filePath)
-> ChgcarParser 사용
-> ChargeDensity(data, gridShape, lattice)
   -> computeInverseLattice()
   -> updateStatistics()
```

### 10.6 데이터 구조와 상태

Domain 상태는 전역 container, singleton data provider, controller instance가 섞여 있다. 가장 중요한 것은 atom/bond/cell 상태가 `AtomsTemplate` 멤버가 아니라 `atoms::domain` 전역 상태라는 점이다.

| 이름 | 위치 | 타입/크기 기준 | 역할 |
| --- | --- | --- | --- |
| `createdAtoms` | `atom_manager.cpp` | `std::vector<AtomInfo>` | 원본 atom 목록이다. 사용자가 생성하거나 파일에서 읽은 atom이 들어간다. |
| `surroundingAtoms` | `atom_manager.cpp` | `std::vector<AtomInfo>` | periodic boundary 표시를 위해 생성된 주변 atom 목록이다. |
| `atomGroups` | `atom_manager.cpp` | `std::map<std::string, AtomGroupInfo>` | symbol별 atom instancing 입력 데이터이다. key는 원소 기호이다. |
| `nextAtomId` | `atom_manager.cpp` | `static uint32_t` | atom id 발급 counter이다. 1부터 시작한다. |
| `surroundingsVisible` | `atom_manager.cpp` | `static bool` | 주변 원자 표시 상태이다. `SurroundingAtomManager`의 `m_visible`과 의미가 겹칠 수 있어 주의한다. |
| `createdBonds` | `bond_manager.cpp` | `std::vector<BondInfo>` | 원본 atom 사이의 bond 목록이다. |
| `surroundingBonds` | `bond_manager.cpp` | `std::vector<BondInfo>` | surrounding atom이 포함된 bond 목록이다. |
| `bondGroups` | `bond_manager.cpp` | `std::map<std::string, BondGroupInfo>` | bond type별 2-color cylinder instancing 입력 데이터이다. key는 `C-H` 같은 원소쌍 문자열이다. |
| `cellInfo` | `cell_manager.cpp` | `CellInfo` | 3x3 lattice matrix, inverse matrix, modified/hasCell flag를 가진 현재 cell 상태이다. |
| `cellEdgeActors` | `cell_manager.cpp` | `std::vector<vtkSmartPointer<vtkActor>>` | unit cell edge actor 목록이다. Domain 파일에 있지만 actor 상태라 Infrastructure 성격도 있다. |
| `cellVisible` | `cell_manager.cpp` | `bool` | unit cell 표시 여부이다. |
| `ElementDatabase::m_elements` | `element_database.cpp` | `std::unordered_map<std::string, ElementInfo>` | 원소별 기본 물성 lookup table이다. |
| `ChargeDensity::m_data` | `charge_density.h` | `std::vector<float>` | 3D scalar grid 값이다. `flatIndex()`는 periodic wrapping을 적용한다. |
| `ChargeDensity::m_gridShape` | `charge_density.h` | `std::array<int, 3>` | grid 차원 `[nx, ny, nz]`이다. |
| `ChargeDensity::m_lattice`, `m_invLattice` | `charge_density.h` | `float[3][3]` | scalar field가 놓인 lattice와 inverse lattice이다. |
| `BZVerticesResult::facets` | `bz_plot.h` | `std::vector<BZFacet>` | Voro++ 계산 결과인 BZ 면 목록이다. 각 facet은 vertex 배열과 normal을 가진다. |
| `BZPlotController::m_savedCameraState` | `bz_plot.h` | private struct | BZ mode 진입 전 camera position/focal point/view up/clipping/parallel projection을 저장한다. |
| `SurroundingAtomManager::m_parent` | `surrounding_atom_manager.h` | `AtomsTemplate*` | 주변 원자 생성/제거가 renderer와 batch system으로 이어지도록 하는 owner pointer이다. |

좌표계는 `AtomInfo`와 `CellInfo`를 함께 봐야 한다.

| 좌표 | 저장 위치 | 의미 |
| --- | --- | --- |
| `AtomInfo::position` | `float[3]` | 현재 Cartesian 좌표이다. VTK transform의 translation 기준이다. |
| `AtomInfo::fracPosition` | `float[3]` | 현재 cell matrix 기준 fractional 좌표이다. 주변 원자 생성과 cell 편집에 필요하다. |
| `AtomInfo::tempPosition` | `float[3]` | UI 편집 중인 임시 Cartesian 좌표이다. apply 전까지 실제 position과 분리된다. |
| `AtomInfo::tempFracPosition` | `float[3]` | UI 편집 중인 임시 fractional 좌표이다. |
| `CellInfo::matrix` | `float[3][3]` | lattice vector matrix이다. 파일 import와 Bravais 생성에서 갱신된다. |
| `CellInfo::invmatrix` | `float[3][3]` | Cartesian을 fractional로 바꾸기 위한 inverse matrix이다. |

### 10.7 오류 처리와 주의점

- 10장의 대상 Domain 파일 중 `atom_manager.cpp`, `bond_manager.cpp`, `cell_manager.cpp`, `element_database.cpp`, `surrounding_atom_manager.cpp`, `bz_plot.cpp`, `crystal_system.cpp`, `crystal_structure.cpp`, `charge_density.cpp`는 현재 `CMakeLists.txt`의 executable source 목록에 포함되어 있다. 다만 CMake 파일에는 `webassembly/src/...` 경로가 적혀 있고, 실제 분석 기준은 `src/...`이므로 빌드 스크립트의 `SRC_DIR` 매핑 전제를 함께 확인해야 한다.
- `color.h`와 `special_points.h`는 header-only 성격이므로 별도 `.cpp`가 없어도 정상이다.
- `charge_density.h`에는 `toFile()`, `getTransformed()`, `getCustomSlice()`, `smooth()`, private `regridFFT()` 선언이 있지만 현재 `charge_density.cpp`에는 구현이 보이지 않는다. 현재 `src/`에서 활성 호출 흔적은 확인되지 않지만, 새 코드에서 호출하면 링크 오류가 날 수 있다.
- `bz_plot.h`의 `BandpathCalculator`는 public static 함수가 선언되어 있지만 현재 `bz_plot.cpp`에 `BandpathCalculator::...` 구현이 보이지 않는다. 대신 `special_points.h`의 `PathParser`, `KpointsInterpolator`가 실제 경로 생성에 사용된다. `BandpathCalculator`를 사용하려면 구현을 추가하거나 선언을 정리해야 한다.
- `BZTestUtils`는 구현이 있지만 현재 활성 호출 흔적이 없다. 테스트 helper로 유지할 수 있지만, production domain API와 섞여 보이는 점은 정리 후보이다.
- `atom_manager.h`와 `bond_manager.h`의 group 구조체에는 VTK smart pointer와 transform이 들어 있다. 이 구조를 수정하면 domain container뿐 아니라 `VTKRenderer`, `BondRenderer`, `BatchUpdateSystem`의 입력 계약도 함께 바뀐다.
- `cell_manager.h`의 `CellInfo`는 `atoms::domain` namespace 밖 전역 scope에 선언되어 있고, 함수들은 `atoms::domain` namespace 안에 있다. 기존 코드와 호환을 위한 형태로 보이며, namespace 정리를 시도하면 include 범위 전체를 확인해야 한다.
- `applyAtomChanges()`, `clearAllBonds()`, `createBond()`, `createBondsForAtoms()`, `applyCellChanges()`는 domain 함수지만 `AtomsTemplate* parent`가 null이면 렌더러 갱신이 불가능하다. 호출부에서 parent lifetime을 보장해야 한다.
- `shouldCreateBond()`는 원소 기본 반지름과 scaling factor에 민감하다. `ElementDatabase` 반지름 값을 바꾸면 bond 생성 개수가 크게 달라질 수 있으므로 XSF/POSCAR/CHGCAR import 결과를 함께 확인해야 한다.
- `createBondsForAtoms()`는 spatial grid를 사용하지만 atom 수가 크고 scaling factor가 크면 후보 pair가 급격히 늘 수 있다. 대용량 구조 import와 주변 원자 표시를 함께 켠 경우 성능을 확인해야 한다.
- `SurroundingAtomManager`는 cell 경계 threshold와 translation vector 조합에 따라 surrounding atom 수가 늘어난다. original atom 수정, cell 수정, bond 재생성 시 중복 surrounding atom이나 stale bond가 남지 않는지 확인해야 한다.
- `BZCalculator`는 Voro++에 의존한다. 빌드 환경에서 `VOROPP_INCLUDE_DIR`, `VOROPP_LIBRARY`가 맞지 않으면 BZ 관련 파일이 전체 WASM 빌드를 막을 수 있다.
- `SpecialPointsDatabase::detectLatticeType()`는 격자 길이/각도 허용 오차로 lattice type을 추정하고 기본값으로 `cubic`을 반환한다. 애매한 cell에서 잘못된 default path가 선택될 수 있으므로 UI에서 표시되는 lattice type과 BZ path를 함께 검증해야 한다.
- `ChargeDensity::flatIndex()`와 `getInterpolatedValue()`는 periodic wrapping을 적용한다. grid convention은 11장 infrastructure의 `grid_coordinate_convention.h`와 함께 봐야 하며, XSF grid/CHGCAR 간 sample 위치 차이를 혼동하지 않아야 한다.

### 10.8 변경 시 체크리스트

- atom 필드를 추가하면 `AtomInfo`, `createdAtoms`, `surroundingAtoms`, `AtomGroupInfo`, `AtomsTemplate::createAtomSphere()`, atom editor UI, file import 적용 함수가 함께 갱신되는가?
- atom id나 structure id 처리 방식을 바꾸면 `ModelTree`, selection, measurement, label visibility, structure 삭제 흐름이 함께 맞는가?
- atom group 구조를 바꾸면 `BatchUpdateSystem`, `VTKRenderer::initializeAtomGroupVTK()`, `VTKRenderer::updateAtomGroupVTK()`의 입력 계약을 확인했는가?
- bond 생성 조건을 바꾸면 `shouldCreateBond()`, `calculateBondRadius()`, `createBondsForAtoms()`, surrounding bond 생성, UI scaling factor가 함께 맞는가?
- bond group 구조를 바꾸면 `BondRenderer::initializeBondGroup()`, `BondRenderer::updateBondGroup()`, bond visibility/label visibility가 함께 맞는가?
- cell matrix 또는 좌표 변환을 바꾸면 `cellInfo.matrix`, `cellInfo.invmatrix`, `cartesianToFractional()`, `fractionalToCartesian()`, Bravais lattice 생성, POSCAR/CHGCAR Direct 좌표 적용이 함께 맞는가?
- 원소 기본값을 바꾸면 atom 색상, atom radius, bond radius, periodic table UI, imported structure의 기본 시각화가 함께 바뀌는지 확인했는가?
- Bravais lattice type을 추가하면 `BravaisLatticeType`, `CrystalStructureGenerator`, `CrystalSystemMapper`, `BravaisLatticeUI`, special point/default path 지원 여부를 함께 확인했는가?
- BZ 계산을 수정하면 `BZCalculator`, `SpecialPointsDatabase`, `PathParser`, `KpointsInterpolator`, `BZPlotController`, `VTKRenderer`의 BZ actor 생성 계약을 함께 확인했는가?
- charge density API를 사용하거나 확장하면 선언만 있는 메서드의 구현 여부, CHGCAR parser 결과, renderer grid convention, slice/isosurface UI를 함께 확인했는가?
- 주변 원자 알고리즘을 바꾸면 original/surrounding atom 분리, surrounding bond, visibility flag, batch update, hide flow의 cleanup을 함께 확인했는가?

### 10.9 요약

```text
- 10장의 핵심은 atoms domain 전역 상태와 데이터 의미를 이해하는 것이다.
- 현재 Domain은 순수 domain layer가 아니라 AtomsTemplate, VTK, renderer 갱신과 결합된 상태 관리 계층에 가깝다.
- Atom/Bond/Cell은 createdAtoms, createdBonds, cellInfo 같은 전역 상태와 group container를 중심으로 동작한다.
- AtomGroupInfo와 BondGroupInfo는 renderer 입력 데이터까지 포함하므로 Infrastructure와의 경계가 강하게 연결되어 있다.
- ElementDatabase와 Color4f는 원소 기본값과 UI 독립 색상 타입의 기준이다.
- CrystalStructureGenerator, CrystalSystemMapper, SpecialPointsDatabase는 Bravais lattice와 BZ path 계산의 metadata/수학 기준이다.
- BZCalculator는 Voro++로 BZ facet을 계산하고, BZPlotController는 mode 전환 중 viewer/camera/visibility 상태를 저장하고 복구한다.
- ChargeDensity는 3D scalar field data class이지만 일부 선언은 아직 구현되지 않았으므로 확장 전 확인이 필요하다.
- SurroundingAtomManager는 periodic image atom/bond를 만들며, cell/atom/bond/renderer 상태를 동시에 건드린다.
```

## 11. atoms Infrastructure 계층 분석

**파일명:** `src/atoms/infrastructure/batch_update_system.h`, `src/atoms/infrastructure/batch_update_system.cpp`, `src/atoms/infrastructure/vtk_renderer.h`, `src/atoms/infrastructure/vtk_renderer.cpp`, `src/atoms/infrastructure/bond_renderer.h`, `src/atoms/infrastructure/bond_renderer.cpp`, `src/atoms/infrastructure/bz_plot_layer.h`, `src/atoms/infrastructure/bz_plot_layer.cpp`, `src/atoms/infrastructure/charge_density_renderer.h`, `src/atoms/infrastructure/charge_density_renderer.cpp`, `src/atoms/infrastructure/magnetization_arrow_renderer.h`, `src/atoms/infrastructure/magnetization_arrow_renderer.cpp`, `src/atoms/infrastructure/slice_renderer.h`, `src/atoms/infrastructure/file_io_manager.h`, `src/atoms/infrastructure/file_io_manager.cpp`, `src/atoms/infrastructure/chgcar_parser.h`, `src/atoms/infrastructure/chgcar_parser.cpp`, `src/atoms/infrastructure/poscar_parser.h`, `src/atoms/infrastructure/poscar_parser.cpp`, `src/atoms/infrastructure/vasp_structure_parser.h`, `src/atoms/infrastructure/vasp_structure_parser.cpp`, `src/atoms/infrastructure/fdf_structure_parser.h`, `src/atoms/infrastructure/fdf_structure_parser.cpp`, `src/atoms/infrastructure/grid_coordinate_convention.h`, `src/atoms/infrastructure/rho_file_parser.h`

11장은 10장에서 정리한 Domain 상태를 실제 VTK actor, parser 결과, grid renderer로 바꾸는 계층을 다룬다. 구현상 `Infrastructure`는 독립 adapter라기보다 `AtomsTemplate`, `VtkViewer`, `atoms::domain` 전역 상태와 직접 연결되어 있다. 따라서 이 장에서는 "Domain 데이터가 어떤 rendering/file I/O 계약으로 변환되는가"와 "어느 지점에서 VtkViewer actor가 추가/제거되는가"를 중심으로 읽는다.

### 11.1 분석 주안점

- `VTKRenderer`가 atom group, bond group, unit cell, BZ plot, 2D label actor를 모두 관리하는 핵심 renderer라는 점을 먼저 확인한다.
- `BatchUpdateSystem`이 여러 atom/bond group update를 모아 `VtkViewer::RequestRender()` 호출을 줄이는 흐름을 확인한다.
- `BondRenderer`는 별도 renderer라기보다 `VTKRenderer`의 bond API를 감싸는 얇은 facade라는 점을 구분한다.
- `ChargeDensityRenderer`가 CHGCAR parse result 또는 `ChargeDensity` domain object를 `vtkImageData`, isosurface actor, slice actor로 바꾸는 방식을 확인한다.
- `FileIOManager`와 포맷별 parser가 구조 파일을 공통 `ParseResult` 또는 포맷별 결과 구조로 정규화하는 방식을 확인한다.
- `GridCoordinateConvention`이 XSF grid, CHGCAR grid, renderer sampling 위치를 맞추는 기준이라는 점을 기억한다.
- `rho_file_parser.h`, `slice_renderer.h`, `BZPlotLayer`처럼 현재 구현/호출 상태가 불완전하거나 비활성에 가까운 파일은 활성 렌더링 경로와 분리해서 읽는다.

### 11.2 직접 의존성

Infrastructure 파일은 대부분 `VtkViewer`, VTK class, `AtomsTemplate`, Domain type을 동시에 참조한다. 이 때문에 include 관계만 보면 Infrastructure가 Domain 아래에 있는 것처럼 보이지만, 실제 런타임에서는 `AtomsTemplate`가 양쪽을 소유하고 연결한다.

| 파일 | 직접 의존성 | 구분 | 이 파일에서 필요한 이유 |
| --- | --- | --- | --- |
| `batch_update_system.*` | `../atoms_template.h`, `../../vtk_viewer.h`, spdlog, STL set/chrono | 내부 + 외부 | pending atom/bond group을 모은 뒤 `AtomsTemplate` wrapper와 `VtkViewer::RequestRender()`를 호출하기 위해 사용 |
| `vtk_renderer.*` | `../../vtk_viewer.h`, `bz_plot_layer.h`, `../domain/bz_plot.h`, `../domain/color.h`, `../domain/special_points.h`, 다수 VTK header | 내부 + 외부 | domain group 데이터를 VTK geometry/actor/label/BZ actor로 변환하기 위해 사용 |
| `bond_renderer.*` | `vtk_renderer.h`, `../domain/bond_manager.h` | 내부 | `BondGroupInfo`를 `VTKRenderer::updateBondGroup()` 호출로 넘기는 facade 역할 |
| `bz_plot_layer.*` | `../../vtk_viewer.h`, VTK actor | 내부 + 외부 | BZ actor를 카테고리별로 보관하고 표시/숨김/제거하기 위해 사용 |
| `charge_density_renderer.*` | `chgcar_parser.h`, `../domain/charge_density.h`, `vtk_renderer.h`, `../../common/colormap.h`, `../../vtk_viewer.h`, VTK image/contour/actor 계열 | 내부 + 외부 | scalar grid를 VTK image data, isosurface, slice image, color map으로 변환하기 위해 사용 |
| `magnetization_arrow_renderer.*` | `../../vtk_viewer.h`, VTK cylinder/cone/append/transform 계열 | 내부 + 외부 | magnetization vector sample을 하나의 arrow actor로 재구성하기 위해 사용 |
| `file_io_manager.*` | `fdf_structure_parser.h`, `poscar_parser.h`, `../atoms_template.h`, `element_database.h`, `atom_manager.h`, `cell_manager.h`, `grid_coordinate_convention.h` | 내부 | 구조 파일을 읽고, 필요한 경우 `AtomsTemplate`를 통해 atom/cell을 생성하기 위해 사용 |
| `chgcar_parser.*` | `vasp_structure_parser.h`, `grid_coordinate_convention.h`, `log_config.h` | 내부 | CHGCAR의 VASP 구조 block과 volumetric block을 함께 파싱하기 위해 사용 |
| `vasp_structure_parser.*` | STL stream/string/vector/array | 표준 | POSCAR/CONTCAR/CHGCAR 공통 구조 block을 파싱하기 위해 사용 |
| `poscar_parser.*` | `vasp_structure_parser.h` | 내부 | 파일 경로 또는 문자열 입력을 `VaspStructureParser`로 위임하기 위해 사용 |
| `fdf_structure_parser.*` | `../domain/element_database.h`, STL stream/string/vector/map 계열 | 내부 + 표준 | SIESTA FDF 구조, species, cell, 좌표, SuperCell을 Cartesian atom 목록으로 변환하기 위해 사용 |
| `grid_coordinate_convention.h` | 없음 | 독립 header | grid point가 endpoint, periodic point, cell center 중 어디에 놓이는지 표현하기 위해 사용 |
| `rho_file_parser.h`, `slice_renderer.h` | 선언상 `domain::ChargeDensityData`, `ColorMapType`, VTK type 필요 | 불완전 | 현재 skeleton 성격이며 필요한 include/type 정의가 빠져 있다. |

### 11.3 책임 범위

| 파일 | 담당하는 것 | 담당하지 않는 것 | 분리/개선 후보 |
| --- | --- | --- | --- |
| `batch_update_system.*` | atom/bond group update 지연, pending set 관리, RAII `BatchGuard`, 단일 render request | cell/charge density/BZ update batching, domain 상태 변경 자체 | `endBatch()`에서 pending set을 clear한 뒤 통계를 기록하므로 실제 처리 개수 통계가 0으로 남을 가능성을 확인할 후보이다. |
| `vtk_renderer.*` | atom sphere group, 2-color bond group, unit cell, BZ plot, atom/bond label actor 생성/갱신/삭제 | atom/bond 생성 조건, 파일 parser, ImGui UI | 책임이 넓으므로 atom renderer, bond renderer, cell renderer, BZ renderer, label renderer로 나눌 후보이다. |
| `bond_renderer.*` | `BondGroupInfo`를 `VTKRenderer` bond API로 전달 | bond geometry 계산, actor 보관, UI 처리 | 현재는 thin wrapper이다. 유지할지 제거할지, 또는 진짜 bond renderer로 확장할지 결정 후보이다. |
| `bz_plot_layer.*` | BZ actor group별 visibility와 cleanup | BZ 계산, VTKRenderer의 현재 BZ actor 생성 경로 | 구현은 있지만 현재 활성 경로에서 직접 사용 흔적이 적다. `VTKRenderer`의 `m_bzPlotActors` 방식과 통합 후보이다. |
| `charge_density_renderer.*` | CHGCAR/grid data를 `vtkImageData`로 만들고 isosurface, slice, slice capture, color map을 관리 | CHGCAR 문법 파싱, charge density UI 상태, mesh tree 등록 | `vtk_renderer.h` include가 필요 최소보다 넓고, renderer와 UI의 grid entry 상태가 분리되어 있어 동기화 경계를 명확히 할 후보이다. |
| `magnetization_arrow_renderer.*` | magnetization sample vector를 cylinder+cone arrow polydata로 append하고 actor 하나로 표시 | sample 생성, CHGCAR spin block 해석, UI slider | sample filtering/visibility와 geometry rebuild 비용을 분리할 후보이다. |
| `file_io_manager.*` | XSF/POSCAR/CIF/MOL/FDF 파싱 entry, XSF grid 파싱, downsample grid 생성, 구조 초기화 bridge | background thread orchestration, import popup/rollback, JS file streaming | parser와 `AtomsTemplate` 구조 생성 bridge가 섞여 있어 file parser service와 structure apply service로 나눌 후보이다. |
| `chgcar_parser.*` | CHGCAR 구조 block, grid shape, density value, spin/magnetization volumetric block, augmentation block 파싱 | renderer 생성, UI 선택 상태 | VASP 구조 parser 재사용은 좋지만 density normalization과 block labeling 정책은 문서화/테스트 후보이다. |
| `vasp_structure_parser.*` | POSCAR/CONTCAR 공통 구조 문법, scale factor, species/count, Direct/Cartesian 좌표 파싱 | 파일 확장자 routing, atom 생성 | CHGCAR와 POSCAR가 공유하므로 regression test 가치가 높다. |
| `poscar_parser.*` | 파일/string 입력 wrapper | 실제 문법 처리 | 유지해도 좋지만 대부분 `VaspStructureParser` 위임이다. |
| `fdf_structure_parser.*` | SIESTA FDF structural label/block, unit 변환, species, atomic origin, SuperCell 확장 | Z-matrix 구조 import, 외부 redirect file include | 지원 범위가 명확하므로 unsupported 항목의 오류 메시지와 warning 정책을 유지해야 한다. |
| `grid_coordinate_convention.h` | grid sample 위치 convention enum | 실제 spacing/origin 계산 | 현재처럼 얇게 유지하는 것이 좋다. |
| `rho_file_parser.h`, `slice_renderer.h` | 향후 rho/slice renderer 의도 | 현재 활성 빌드 가능한 구현 | 사용 계획이 없다면 정리하거나, 실제 구현에 맞춰 include/type/namespace를 채워야 한다. |

### 11.4 코드 구조

| 파일 | 단위 | 종류 | 기능 |
| --- | --- | --- | --- |
| `batch_update_system.h` | `BatchUpdateSystem` | class | batch mode 상태와 pending atom/bond group set을 관리한다. |
| `batch_update_system.h` | `BatchUpdateSystem::BatchGuard` | nested RAII class | scope 진입 시 batch를 시작하고 scope 종료 시 자동으로 batch를 끝낸다. |
| `batch_update_system.cpp` | `scheduleAtomGroupUpdate()`, `scheduleBondGroupUpdate()` | function | batch 중이면 set에 넣고, batch 중이 아니면 단일 item batch로 처리한다. |
| `batch_update_system.cpp` | `endBatch()` | function | `updateUnifiedAtomGroupVTK()`, `parent->updateBondGroupVTK()`, `VtkViewer::RequestRender()`를 순서대로 호출한다. |
| `vtk_renderer.h` | `VTKRenderer::AtomGroupVTK` | struct | atom group별 sphere base geometry, appender, mapper, actor, base radius를 보관한다. |
| `vtk_renderer.h` | `VTKRenderer::BondGroupVTK` | private struct | bond group별 2-color cylinder pipeline 두 벌을 보관한다. |
| `vtk_renderer.h` | `LabelActorSpec` | struct | atom/bond label actor를 동기화하기 위한 id, text, world position, visible flag이다. |
| `vtk_renderer.cpp` | `initializeAtomGroupVTK()`, `updateAtomGroupVTK()` | function | `AtomGroupInfo`의 transform/color를 sphere polydata와 cell color array로 변환한다. |
| `vtk_renderer.cpp` | `initializeBondGroup()`, `updateBondGroup()` | function | 2-color bond transform/color 배열을 두 actor pipeline으로 변환한다. |
| `vtk_renderer.cpp` | `createUnitCell()`, `clearUnitCell()`, `setUnitCellVisible()` | function | structure별 unit cell edge actor를 만들고 표시 상태를 관리한다. |
| `vtk_renderer.cpp` | `createCompleteBZPlot()`, `renderReciprocalVectors()`, `renderBandpath()`, `renderKpoints()`, `renderSpecialPointLabels()` | function | BZ facet, reciprocal vector, band path, k-point, label actor를 생성한다. |
| `vtk_renderer.cpp` | `syncAtomLabelActors()`, `syncBondLabelActors()` | function | id 기준으로 2D label actor를 추가, 갱신, 제거한다. |
| `bond_renderer.*` | `BondRenderer` | class | `VTKRenderer*`를 보관하고 bond group 초기화/갱신/삭제를 위임한다. |
| `bz_plot_layer.*` | `BZPlotLayer::ActorGroup` | struct | actor vector와 group visibility를 보관한다. |
| `bz_plot_layer.*` | `BZPlotLayer` | class | BZ 요소를 IBZ line, reciprocal vector, bandpath, kpoint, label로 구분해 관리한다. |
| `charge_density_renderer.h` | `ChargeDensityRenderer::SlicePlane` | enum class | `XY`, `XZ`, `YZ`, `Miller` slice plane을 구분한다. |
| `charge_density_renderer.h` | `IsosurfaceInfo` | private struct | 다중 isosurface value와 actor를 묶는다. |
| `charge_density_renderer.cpp` | `createVTKImageData()` | function | internal density order를 VTK scalar order로 복사하고 convention별 origin/spacing을 설정한다. |
| `charge_density_renderer.cpp` | `updateIsosurface()`, `addIsosurface()` | function | `vtkContourFilter` 결과를 lattice transform으로 world 좌표에 배치한다. |
| `charge_density_renderer.cpp` | `getSliceValues()`, `updateSlice()`, `captureRenderedSliceImage()` | function | axis-aligned/Miller slice 값을 추출하고 actor 또는 bitmap capture로 변환한다. |
| `magnetization_arrow_renderer.h` | `MagnetizationArrowSample` | struct | arrow 시작점, vector, magnitude, atom id, element, visibility, surrounding 정보를 보관한다. |
| `magnetization_arrow_renderer.cpp` | `rebuild()` | function | sample별 cylinder/cone geometry를 append해 actor 하나로 만든다. |
| `file_io_manager.h` | `AtomData`, `ParseResult` | struct | 구조 parser의 공통 atom/cell 결과이다. |
| `file_io_manager.h` | `Grid3DResult`, `Grid3DSet`, `Grid3DParseResult` | struct | XSF DATAGRID_3D의 high/medium/low grid 묶음과 cell/atom payload를 표현한다. |
| `file_io_manager.cpp` | `loadXSFFile()`, `loadPOSCARFile()`, `loadCIFFile()`, `loadMOLFile()`, `loadFDFFile()` | function | 파일별 public parser entry이다. |
| `file_io_manager.cpp` | `initializeStructure()` | function | parsed cell/atom data를 `cellInfo`와 `AtomsTemplate::createAtomSphere()`로 적용한다. |
| `chgcar_parser.h` | `VolumetricBlock`, `AugmentationBlock`, `ParseResult` | struct | CHGCAR 구조, density, spin/magnetization, augmentation data를 표현한다. |
| `chgcar_parser.cpp` | `parseStructureBlock()`, `parseDensityData()` | function | VASP 구조 block과 여러 volumetric block을 읽고 legacy field도 채운다. |
| `vasp_structure_parser.h` | `VaspStructure` | struct | POSCAR/CONTCAR/CHGCAR 구조 block 결과이다. |
| `vasp_structure_parser.cpp` | `VaspStructureParser` | static parser class | scale factor, lattice, element/count, coordinate type, positions를 파싱한다. |
| `poscar_parser.*` | `PoscarParser` | static wrapper class | file/string 입력을 `VaspStructureParser`로 전달한다. |
| `fdf_structure_parser.h` | `FdfStructure` | struct | FDF parser의 cell과 Cartesian atom 결과이다. |
| `fdf_structure_parser.cpp` | anonymous parser helpers | helper group | FDF label/block, unit, species, origin, SuperCell을 단계적으로 해석한다. |
| `grid_coordinate_convention.h` | `GridCoordinateConvention` | enum class | `PeriodicPoint`, `EndpointPoint`, `CellCentered` grid sampling convention을 표현한다. |
| `rho_file_parser.h`, `slice_renderer.h` | skeleton declarations | incomplete | 현재 활성 구현보다 향후 기능 초안에 가깝다. |

### 11.5 실행 흐름

Batch update는 atom/bond를 많이 만드는 파일 import 또는 주변 원자 생성에서 렌더링 호출을 줄이기 위해 사용된다.

```text
AtomsTemplate 또는 Domain manager
-> BatchUpdateSystem::BatchGuard guard(batchSystem)
   -> beginBatch()
   -> scheduleAtomGroupUpdate(symbol)
   -> scheduleBondGroupUpdate(bondKey)
   -> guard 소멸
      -> endBatch()
         -> updateUnifiedAtomGroupVTK(symbol)
         -> parent->updateBondGroupVTK(bondKey)
         -> VtkViewer::RequestRender()
```

Atom 렌더링은 Domain의 `atomGroups`가 가진 transform/color 배열을 하나의 VTK pipeline으로 합치는 방식이다.

```text
atoms::domain::addAtomToGroup()
-> BatchUpdateSystem::scheduleAtomGroupUpdate(symbol)
-> updateUnifiedAtomGroupVTK(symbol)
-> VTKRenderer::initializeAtomGroupVTK(symbol, radius)
   -> createSphereGeometry(0.5f)
   -> vtkAppendPolyData / vtkPolyDataMapper / vtkActor 생성
   -> VtkViewer::AddActor(actor, false)
-> VTKRenderer::updateAtomGroupVTK(symbol, transforms, colors)
   -> transform별 sphere polydata 생성
   -> cell color array 설정
   -> mapper/actor Modified()
```

Bond 렌더링은 `BondRenderer`를 거치더라도 최종 구현은 `VTKRenderer`가 수행한다. 각 bond는 원소 양쪽 색상을 살리기 위해 cylinder 두 조각으로 나뉜다.

```text
atoms::domain::createBond()
-> calculateBondTransforms2Color()
-> addBondToGroup2Color()
-> BondRenderer::updateBondGroup(key, BondGroupInfo)
-> VTKRenderer::updateBondGroup(key, transforms1, transforms2, colors1, colors2)
   -> appender1/appender2 초기화
   -> transform별 cylinder polydata 생성
   -> 색상별 cell data 설정
   -> actor1/actor2 Modified()
```

Unit cell 렌더링은 structure id를 기준으로 actor 목록을 따로 보관한다.

```text
AtomsTemplate::createUnitCell(matrix)
-> VTKRenderer::createUnitCell(structureId, matrix)
   -> cell edge line actor 생성
   -> m_cellEdgeActorsByStructure[structureId]에 저장
   -> VtkViewer::AddActor(actor, false)

ModelTree 또는 AtomsTemplate visibility 변경
-> VTKRenderer::setUnitCellVisible(structureId, visible)
```

BZ 렌더링은 10장의 `BZCalculator`와 `SpecialPointsDatabase` 결과를 받아 actor를 만든다. 현재 활성 경로는 `BZPlotLayer`보다 `VTKRenderer` 내부 actor vector를 중심으로 동작한다.

```text
BZPlotController::enterBZPlotMode()
-> VTKRenderer::createCompleteBZPlot(bzData, cell, icell, showVectors, showLabels, path, npoints)
   -> clearBZPlot()
   -> facet edge line actor 생성
   -> renderReciprocalVectors()
   -> PathParser::parse(path)
   -> SpecialPointsDatabase::detectLatticeType(cell)
   -> KpointsInterpolator::generateKpoints()
   -> renderBandpath()
   -> renderKpoints()
   -> renderSpecialPointLabels()
   -> m_bzPlotActors / m_bzPlotActors2D에 actor 저장
```

구조 파일 parser 흐름은 `FileLoader`의 background thread에서 `FileIOManager` 또는 포맷별 parser를 호출하고, apply 단계에서 `AtomsTemplate`가 domain/rendering 상태로 반영한다.

```text
FileLoader background task
-> FileIOManager::loadXSFFile()/loadPOSCARFile()/loadCIFFile()/loadMOLFile()/loadFDFFile()
   -> format별 parser
   -> FileIOManager::ParseResult
-> main runtime thread apply
   -> AtomsTemplate::LoadXSFParsedData() 또는 LoadPOSCARParsedData()
   -> cellInfo 갱신
   -> createUnitCell()
   -> createAtomSphere()
   -> createBondsForAtoms()
```

CHGCAR는 구조 block과 volumetric block이 함께 있으므로 일반 구조 파일보다 한 단계 더 길다.

```text
ChgcarParser::parse(filePath)
-> VaspStructureParser::parse(stream)
   -> lattice/elements/counts/positions
-> parseDensityData()
   -> grid shape 탐색
   -> density values 읽기
   -> file order를 internal order로 재배열
   -> cell volume과 grid point 수로 normalization
   -> volumetricBlocks label 부여
   -> spin/magnetization block 보조 필드 구성
-> AtomsTemplate::LoadChgcarParsedData()
-> ChargeDensityRenderer::loadFromParseResult(result)
   -> createVTKImageData(result.density)
```

Charge density renderer는 grid를 분수 좌표계의 `vtkImageData`로 만든 뒤 lattice transform을 적용해 world 좌표에 배치한다.

```text
ChargeDensityRenderer::loadFromParseResult(result)
-> m_gridShape / m_lattice / m_gridOrigin / m_coordinateConvention 저장
-> createVTKImageData(result.density)
   -> GridCoordinateConvention에 따라 origin/spacing 설정
   -> internal order(z fastest)를 VTK scalar order로 복사

setIsosurfaceVisible(true)
-> updateIsosurface()
   -> vtkContourFilter
   -> createGridToWorldTransform()
   -> VtkViewer::AddActor()

setSliceVisible(true)
-> updateSlice()
   -> XY/XZ/YZ 또는 Miller plane 계산
   -> vtkCutter/actor 생성
   -> color transfer function 적용
```

Magnetization arrow는 CHGCAR spin/magnetization 결과에서 만들어진 sample을 입력으로 받아 별도 actor를 재구성한다.

```text
ChargeDensityUI 또는 AtomsTemplate
-> MagnetizationArrowRenderer::setSamples(samples)
-> setArrowScaleFactor()/setColor()/setVisible()
-> rebuild()
   -> sample magnitude 기준 길이 정규화
   -> cylinder shaft + cone head 생성
   -> vtkAppendPolyData에 병합
   -> VtkViewer::AddActor(actor, false)
```

### 11.6 데이터 구조와 상태

Infrastructure 상태는 대부분 VTK smart pointer와 parser result container이다. Domain과 달리 actor lifecycle이 중요하므로 `AddActor()`와 `RemoveActor()`가 짝을 이루는지 확인해야 한다.

| 이름 | 위치 | 타입/크기 기준 | 역할 |
| --- | --- | --- | --- |
| `BatchUpdateSystem::batchMode` | `batch_update_system.h` | `bool` | 현재 batch 처리 중인지 표시한다. |
| `pendingAtomGroups`, `pendingBondGroups` | `batch_update_system.h` | `std::set<std::string>` | 중복 group update를 하나로 줄이기 위한 대기 목록이다. |
| `VTKRenderer::m_atomGroups` | `vtk_renderer.h` | `std::map<std::string, AtomGroupVTK>` | symbol별 atom actor pipeline이다. |
| `VTKRenderer::m_bondGroups` | `vtk_renderer.h` | `std::map<std::string, BondGroupVTK>` | bond type별 2-color actor pipeline이다. |
| `m_cellEdgeActorsByStructure` | `vtk_renderer.h` | `std::unordered_map<int32_t, std::vector<vtkSmartPointer<vtkActor>>>` | structure id별 unit cell edge actor 목록이다. |
| `m_unitCellVisibleByStructure` | `vtk_renderer.h` | `std::unordered_map<int32_t, bool>` | structure id별 unit cell visibility 상태이다. |
| `m_bzPlotActors`, `m_bzPlotActors2D` | `vtk_renderer.h` | `std::vector<vtkSmartPointer<vtkActor/Actor2D>>` | BZ plot actor와 2D label actor 목록이다. |
| `m_atomLabelActors2D`, `m_bondLabelActors2D` | `vtk_renderer.h` | `std::unordered_map<uint32_t, vtkSmartPointer<vtkActor2D>>` | atom/bond id별 2D label actor map이다. |
| `m_sphereResolution` | `vtk_renderer.h` | `int` | sphere source resolution 설정값이다. 현재 외부 호출 흔적이 없는 확장 설정에 가깝다. |
| `m_bondThickness`, `m_bondOpacity` | `vtk_renderer.h` | `float` | bond cylinder radius multiplier와 opacity이다. |
| `FileIOManager::ParseResult` | `file_io_manager.h` | cell `float[3][3]`, `std::vector<AtomData>` | XSF/POSCAR/CIF/MOL/FDF 구조 import 공통 결과이다. |
| `FileIOManager::Grid3DParseResult` | `file_io_manager.h` | `std::vector<Grid3DSet>` | XSF DATAGRID_3D high/medium/low grid 결과와 atom/cell payload이다. |
| `ChgcarParser::ParseResult` | `chgcar_parser.h` | lattice, elements, positions, density, volumetric blocks | CHGCAR 구조와 charge/magnetization field를 함께 담는다. |
| `VaspStructure` | `vasp_structure_parser.h` | lattice, coordinateScale, elements/counts, positions | POSCAR/CONTCAR/CHGCAR 구조 block 결과이다. |
| `FdfStructure` | `fdf_structure_parser.h` | cellVectors, `std::vector<Atom>` | FDF 구조를 Cartesian atom 배열로 정규화한 결과이다. |
| `ChargeDensityRenderer::m_imageData` | `charge_density_renderer.h` | `vtkSmartPointer<vtkImageData>` | scalar grid의 VTK 표현이다. |
| `ChargeDensityRenderer::m_isosurfaces` | `charge_density_renderer.h` | `std::vector<IsosurfaceInfo>` | 다중 isosurface actor 목록이다. |
| `ChargeDensityRenderer::m_sliceActor` | `charge_density_renderer.h` | `vtkSmartPointer<vtkActor>` | 현재 slice plane actor이다. |
| `MagnetizationArrowRenderer::m_samples` | `magnetization_arrow_renderer.h` | `std::vector<MagnetizationArrowSample>` | arrow geometry rebuild의 입력 sample 목록이다. |
| `MagnetizationArrowRenderer::m_actor` | `magnetization_arrow_renderer.h` | `vtkSmartPointer<vtkActor>` | 모든 arrow primitive를 append한 단일 actor이다. |

Grid convention은 renderer가 같은 grid 값을 다른 위치에 놓지 않도록 하는 작은 핵심 enum이다.

| 값 | 의미 | 대표 사용처 |
| --- | --- | --- |
| `PeriodicPoint` | `origin + i / n * vector` | CHGCAR 기본 convention |
| `EndpointPoint` | `origin + i / (n - 1) * vector` | endpoint가 포함된 grid |
| `CellCentered` | `origin + (i + 0.5) / n * vector` | XSF DATAGRID_3D 기본 convention |

### 11.7 오류 처리와 주의점

- 11장의 주요 `.cpp` 중 `batch_update_system.cpp`, `bond_renderer.cpp`, `vtk_renderer.cpp`, `file_io_manager.cpp`, `bz_plot_layer.cpp`, `chgcar_parser.cpp`, `charge_density_renderer.cpp`, `vasp_structure_parser.cpp`, `poscar_parser.cpp`, `fdf_structure_parser.cpp`, `magnetization_arrow_renderer.cpp`는 현재 `CMakeLists.txt` source 목록에 포함되어 있다.
- `CMakeLists.txt`에는 `bz_plot_layer.cpp`와 `bz_plot_layer.h`가 두 번 나열되어 있다. 즉시 빌드 오류라고 단정하기보다는 중복 등록 정리 후보로 기록한다.
- `grid_coordinate_convention.h`는 header-only enum이므로 별도 `.cpp`가 없어도 정상이다.
- `charge_density_renderer.h`, `chgcar_parser.h`, `poscar_parser.h`, `vasp_structure_parser.h`, `grid_coordinate_convention.h` 일부는 CMake source 목록에 직접 나열되어 있지 않아도 include로 사용되므로 미등록 `.cpp` 문제는 아니다.
- `rho_file_parser.h`는 `#pragma once`가 없고 `<string>` include도 없으며, `domain::ChargeDensityData` 타입도 현재 10장에서 확인한 `ChargeDensity` API와 맞지 않는다. `.cpp` 구현과 CMake 등록, 활성 호출 흔적도 없으므로 불완전 skeleton으로 본다.
- `slice_renderer.h`는 필요한 VTK header와 `ColorMapType` 정의가 없고 namespace도 다른 Infrastructure 파일과 맞지 않는다. 현재 CMake에 포함되어 있지 않으며 활성 호출 흔적도 없으므로 비활성 초안으로 본다.
- `FileIOManager::saveXSFFile()`은 public API처럼 보이지만 구현은 "not implemented yet" 로그 후 `false`를 반환한다. 호출부를 추가하면 항상 실패한다.
- `VTKRenderer::setSphereResolution()`와 `getSphereResolution()`은 inline 구현이 있지만 현재 `src/`에서 외부 호출 흔적이 확인되지 않는다. sphere resolution UI 또는 설정 파일과 연결하려면 실제 호출 경로를 추가해야 한다.
- `BZPlotLayer`는 구현과 CMake 등록이 있지만 현재 `VTKRenderer::createCompleteBZPlot()`은 자체 `m_bzPlotActors`/`m_bzPlotActors2D`로 actor를 관리한다. 두 BZ 관리 방식이 공존하므로 하나로 통합할지 결정해야 한다.
- `BatchUpdateSystem::endBatch()`는 pending group을 처리한 뒤 clear하고, 그 다음 로그와 `updatePerformanceStats()`에서 pending size를 참조한다. 실제 처리 개수 통계가 0으로 기록될 수 있으므로 성능 통계가 중요하면 확인해야 한다.
- `BatchUpdateSystem::updatePerformanceStats()`는 `parent` null 검사가 없다. 생성자에 null이 들어오지 않는 전제가 깨지면 crash 가능성이 있다.
- `VTKRenderer::updateAtomGroupVTK()`와 `updateBondGroup()`은 transform/color 배열 크기가 다르면 렌더링을 중단한다. Domain group 조작에서 배열 erase/push 순서가 어긋나면 actor가 stale 상태로 남을 수 있다.
- `ChargeDensityRenderer::createVTKImageData()`는 internal density order와 VTK scalar order를 재배열한다. CHGCAR parser 또는 XSF grid parser의 order를 바꾸면 slice/isosurface 방향이 뒤집힐 수 있다.
- `ChgcarParser`는 density 값을 `totalPoints * volume`으로 normalization한다. UI에서 기대하는 원시 CHGCAR 값과 다를 수 있으므로 표시 값/등치면 기본값을 함께 확인해야 한다.
- `FdfStructureParser`는 external file redirect, unsupported length unit, Z-matrix를 명시적으로 실패시킨다. 지원 범위를 넓히려면 parser와 import UI warning 문구를 함께 수정해야 한다.
- `MagnetizationArrowRenderer::rebuild()`는 기존 actor를 제거하고 전체 sample을 다시 append한다. sample 수가 큰 경우 UI slider 조작 중 rebuild 비용을 확인해야 한다.

### 11.8 변경 시 체크리스트

- atom rendering을 바꾸면 `AtomGroupInfo`의 transforms/colors/id 배열과 `VTKRenderer::updateAtomGroupVTK()`의 size 검증이 함께 맞는가?
- bond rendering을 바꾸면 `BondGroupInfo`의 `transforms1`, `transforms2`, `colors1`, `colors2`, `bondIds`가 같은 instance 기준을 유지하는가?
- batch update를 바꾸면 단일 item update와 explicit batch update가 같은 경로를 지나고, `VtkViewer::RequestRender()` 호출 횟수가 과도하게 늘지 않는가?
- unit cell actor를 바꾸면 structure id별 cell actor map, `cellInfo`, `ModelTree` visibility, structure 삭제 cleanup이 함께 맞는가?
- BZ plot을 바꾸면 `BZPlotController`, `VTKRenderer`, `BZPlotLayer` 중 어느 쪽이 actor lifecycle의 단일 소유자인지 먼저 결정했는가?
- label actor를 바꾸면 `LabelActorSpec::id`, atom/bond id, `RemoveActor2D()`, hover/selection label visibility가 함께 맞는가?
- XSF/POSCAR/CIF/MOL/FDF parser를 수정하면 `FileLoader` background task, `Apply...ParseResult()`, `AtomsTemplate::Load...ParsedData()`와 결과 구조가 맞는가?
- CHGCAR parser를 수정하면 `volumetricBlocks`, `density`, `spinDensity`, `gridShape`, `GridCoordinateConvention`, `ChargeDensityUI` grid entry가 함께 맞는가?
- charge density renderer를 수정하면 `createVTKImageData()`의 order 변환, lattice transform, isosurface, axis slice, Miller slice, capture 기능을 함께 확인했는가?
- FDF parser 지원 범위를 넓히면 redirect, Z-matrix, unit 변환, SuperCell safety limit, warning 메시지를 함께 정리했는가?
- 비활성 skeleton 파일을 활성화하려면 include guard, 필요한 type include, namespace, `.cpp` 구현, CMake 등록, 호출부, 테스트를 함께 추가했는가?

### 11.9 요약

```text
- 11장의 중심은 Domain 상태를 VTK actor와 parser result로 바꾸는 Infrastructure 계층이다.
- VTKRenderer가 atom, bond, unit cell, BZ, label actor 대부분을 담당하는 핵심 renderer이다.
- BondRenderer는 현재 VTKRenderer bond API를 감싸는 얇은 facade이다.
- BatchUpdateSystem은 atom/bond group 갱신을 모아 렌더 요청을 줄인다.
- FileIOManager는 XSF 및 여러 구조 포맷의 공통 결과를 만들고, 일부 경로에서는 AtomsTemplate를 통해 구조를 직접 초기화한다.
- VaspStructureParser는 POSCAR/CONTCAR/CHGCAR 구조 block의 공통 parser이고, ChgcarParser는 여기에 volumetric block을 추가한다.
- ChargeDensityRenderer는 CHGCAR/grid data를 vtkImageData, isosurface, slice, capture 이미지로 변환한다.
- MagnetizationArrowRenderer는 magnetization sample을 arrow actor 하나로 재구성한다.
- rho_file_parser.h, slice_renderer.h, saveXSFFile(), BZPlotLayer 활성 사용 여부, sphere resolution setter는 확장 또는 정리 후보로 구분해서 읽어야 한다.
```

## 12. atoms UI 계층 분석

**파일명:** `src/atoms/ui/atom_editor_ui.h`, `src/atoms/ui/atom_editor_ui.cpp`, `src/atoms/ui/bond_ui.h`, `src/atoms/ui/bond_ui.cpp`, `src/atoms/ui/bravais_lattice_ui.h`, `src/atoms/ui/bravais_lattice_ui.cpp`, `src/atoms/ui/bz_plot_ui.h`, `src/atoms/ui/bz_plot_ui.cpp`, `src/atoms/ui/cell_info_ui.h`, `src/atoms/ui/cell_info_ui.cpp`, `src/atoms/ui/charge_density_ui.h`, `src/atoms/ui/charge_density_ui.cpp`, `src/atoms/ui/periodic_table_ui.h`, `src/atoms/ui/periodic_table_ui.cpp`, `src/atoms/ui/ui_color_utils.h`, `src/atoms/ui/atoms_template_main_window_ui.h`, `src/atoms/ui/atoms_template_main_window_ui.cpp`

### 12.1 분석 주안점

atoms UI 계층은 ImGui window 내부에서 사용자의 명령을 받아 `AtomsTemplate`, Domain 전역 상태, Infrastructure renderer로 전달하는 조작 계층이다. 따라서 이 장의 분석 시작점은 "어떤 창이 어떤 UI class를 호출하는가"이고, 그 다음은 "UI class가 직접 Domain을 수정하는가, 아니면 `AtomsTemplate` wrapper를 통해 수정하는가"이다.

분석할 때는 다음 순서가 좋다.

- `App::renderImGuiWindows()`에서 atoms 관련 window flag가 어떤 `AtomsTemplate::Render...Window()`로 이어지는지 확인한다.
- `AtomsTemplate` 생성자에서 `AtomEditorUI`, `BondUI`, `CellInfoUI`, `BZPlotUI`, `PeriodicTableUI`, `BravaisLatticeUI`, `ChargeDensityUI`를 소유하는 지점을 확인한다.
- 각 UI class의 `render()`가 ImGui control을 그리고, 버튼/checkbox/slider 변경 시 어떤 parent API 또는 Domain 전역 데이터를 수정하는지 추적한다.
- `ChargeDensityUI`는 단순 UI class라기보다 grid data 선택, renderer visibility, slice preview texture, magnetization arrow 상태까지 포함하는 큰 조정자이므로 별도 하위 흐름으로 읽는다.
- `atoms_template_main_window_ui.*`는 구현은 있지만 현재 `CMakeLists.txt`에서 주석 처리되어 있으므로 활성 UI 흐름과 구분해서 읽는다.

### 12.2 직접 의존성

UI 파일의 직접 의존성은 `#include` 기준으로 보면 대체로 세 층으로 나뉜다. 첫째는 ImGui와 색상 helper, 둘째는 `AtomsTemplate` parent, 셋째는 atom/bond/cell/grid/BZ 관련 Domain 및 Infrastructure 모듈이다.

| 코드파일 | 직접 의존성 | 연결 의미 |
| --- | --- | --- |
| `atom_editor_ui.*` | `imgui.h`, `ui_color_utils.h`, `../atoms_template.h`, `../domain/atom_manager.h`, `../domain/bond_manager.h`, `../domain/cell_manager.h`, `log_config.h` | atom table UI가 `createdAtoms`, `surroundingAtoms`, `atomGroups`, `cellInfo`를 직접 읽고, 변경 적용은 주로 `AtomsTemplate` parent API로 넘긴다. |
| `bond_ui.*` | `imgui.h`, `../atoms_template.h`, `../domain/bond_manager.h`, `log_config.h` | bond 생성/삭제/스타일/거리 slider가 `AtomsTemplate`의 bond API와 `BondGroupInfo` 상태로 이어진다. |
| `cell_info_ui.*` | `imgui.h`, `../atoms_template.h`, `../domain/cell_manager.h`, `log_config.h` | cell matrix table이 `cellInfo.matrix`를 직접 편집하고 edit mode 종료 시 `AtomsTemplate::applyCellChanges()`를 호출한다. |
| `bravais_lattice_ui.*` | `imgui.h`, `../atoms_template.h`, `../domain/crystal_structure.h`, `../domain/crystal_system.h`, atom/cell domain, log | lattice parameter UI가 `CrystalStructureGenerator`와 overlap 예측을 거쳐 `AtomsTemplate::setBravaisLattice()`를 호출한다. |
| `periodic_table_ui.*` | `imgui.h`, `../atoms_template.h`, `../domain/element_database.h`, `../domain/element_info.h`, `../domain/cell_manager.h`, `ui_color_utils.h`, log | 원소 데이터베이스를 UI table로 표시하고 선택 원소/좌표를 `AtomsTemplate::createAtomSphere()` 호출로 연결한다. |
| `bz_plot_ui.*` | `imgui.h`, `../atoms_template.h`, `../domain/special_points.h`, `../domain/cell_manager.h`, `../../app.h`, log | band path 입력과 표시 옵션을 `AtomsTemplate::enterBZPlotMode()`/`exitBZPlotMode()`로 전달한다. |
| `charge_density_ui.*` | `../infrastructure/chgcar_parser.h`, `../infrastructure/charge_density_renderer.h`, `../infrastructure/magnetization_arrow_renderer.h`, `../infrastructure/grid_coordinate_convention.h`, `../../mesh_manager.h`, `../../mesh_detail.h`, `../../common/colormap.h`, VTK/OpenGL/Emscripten 관련 header | charge density parse result, XSF grid entry, isosurface, slice, magnetization arrow, volume mesh visibility를 한 UI class에서 조정한다. |
| `ui_color_utils.h` | `imgui.h`, `<algorithm>`, `../domain/color.h` | Domain 색상 타입을 ImGui 색상으로 변환하고 배경색 대비 text 색상을 계산하는 header-only helper이다. |
| `atoms_template_main_window_ui.*` | 하위 atoms UI header, `imgui.h`, `<memory>`, `AtomsTemplate` forward declaration | 여러 atoms UI를 하나의 ImGui 창에 묶으려는 facade 후보이다. 현재 활성 빌드 목록에서는 제외되어 있다. |

역방향 호출 흐름까지 같이 보면 `App`은 window flag만 보고 `AtomsTemplate::Render...Window()`를 호출하고, `AtomsTemplate`가 각 UI 객체를 실제 소유한다. `ModelTree`, `Toolbar`, `FileLoader`는 특히 `ChargeDensityUI`의 공개 API를 통해 grid visibility, animation, parse result load를 간접 조작한다.

### 12.3 책임 범위

| 파일 | 담당하는 것 | 담당하지 않는 것 | 분리/개선 후보 |
| --- | --- | --- | --- |
| `atom_editor_ui.*` | Created/Boundary atom 목록 표시, atom 선택/전체 선택/원소별 선택, 좌표/반경 편집, 삭제/복원, boundary atom 표시 toggle | atom ID 생성 정책, VTK actor 직접 생성, bond topology 계산의 최종 책임 | header의 `m_editMode`, `m_hasChanges`, `m_useFractionalCoords`와 구현부 static local 상태를 하나로 정리할 후보이다. |
| `bond_ui.*` | bond 일괄 생성/삭제, thickness/opacity slider, distance/tolerance factor, bond performance 표시 | bond 후보 탐색 알고리즘, cylinder geometry 생성, actor lifecycle | style 변경마다 전체 bond group update가 발생하므로 큰 구조에서 slider 조작 비용을 확인할 후보이다. |
| `cell_info_ui.*` | cell matrix 표시/편집, edit mode 종료 시 cell 변경 적용 | lattice vector 유효성 검증, fractional/cartesian 전체 변환 정책, unit cell actor 직접 생성 | `cellInfo.matrix`를 UI에서 직접 수정하므로 validation과 apply 시점을 명확히 분리할 후보이다. |
| `bravais_lattice_ui.*` | 14개 Bravais lattice 선택, category filter, parameter input, lattice 설명, 적용 전 atom overlap warning popup | 실제 atom/cell 생성, renderer 갱신, 기존 atom 보존 정책의 최종 실행 | overlap 예측과 UI popup이 한 class에 같이 있으므로 예측 로직을 Domain helper로 분리할 후보이다. |
| `periodic_table_ui.*` | 주기율표/lanthanide/actinide 표시, category filter, 원소 상세 정보, 선택 원소 좌표 입력, atom 추가 버튼 | 원소 데이터베이스 정의, atom group/renderer 갱신, cell matrix 소유권 | fractional 입력에 function static 배열을 사용하므로 instance 상태와 일관화할 후보이다. |
| `bz_plot_ui.*` | band path 문자열, point 수, vector/label option, BZ plot toggle/clear, special point table | reciprocal lattice 계산, BZ actor 생성/삭제, camera/view mode 전환 | `renderBZplot()`처럼 현재 `render()`에서 호출되지 않는 legacy 함수가 있어 정리 후보이다. |
| `charge_density_ui.*` | charge density 파일/parse result load, grid data 목록, isosurface/slice/magnetization arrow UI, grid visibility, histogram, slice preview texture, animation | CHGCAR 문법 자체, VTK filter 내부 구현, model tree 소유권, mesh volume actor의 최종 소유권 | 파일이 매우 크고 UI/rendering/texture/export/grid-tree 동기화가 섞여 있어 data model, renderer adapter, ImGui panel로 나눌 후보이다. |
| `ui_color_utils.h` | `Color4f`와 `ImVec4` 변환, 대비 text 색상 계산 | 색상 palette 정책, 원소 기본 색상 정의, renderer material 설정 | header-only로 유지 가능하지만 사용처가 늘면 공통 UI 색상 helper 범위를 별도 문서화할 후보이다. |
| `atoms_template_main_window_ui.*` | 여러 atoms UI를 하나의 "Atomistic model builder" 창에 배치하는 비활성 facade | 현재 개별 window 방식, charge density/slice/magnetization window 통합 | 다시 활성화하려면 현재 `AtomsTemplate::Render...Window()` 개별 창 구조와 charge density UI까지 포함할지 먼저 결정해야 한다. |

### 12.4 코드 구조

| 파일 | 구조 단위 | 설명 |
| --- | --- | --- |
| `atom_editor_ui.*` | `AtomEditorUI` | `AtomsTemplate* m_parent`를 가진 Created Atoms 편집 UI class이다. |
| `atom_editor_ui.cpp` | `render()` | edit mode, fractional coordinate, boundary atoms toggle, 총 atom/bond 수를 표시하고 table/selection panel을 호출한다. |
| `atom_editor_ui.cpp` | `renderAtomTable()` | original atom과 surrounding atom을 합쳐 table row로 표시하고, edit mode에서는 좌표/반경 입력을 처리한다. |
| `atom_editor_ui.cpp` | `renderSelectionPanel()` | 선택 전체/해제/반전, 원소별 선택, 삭제/복원, 변경 적용 관련 UI 명령을 처리한다. |
| `bond_ui.*` | `BondUI` | bond 조작 패널을 operations/style/distance/performance section으로 나눈다. |
| `bond_ui.cpp` | `renderBondOperationsSection()` | Add Bonds All, Clear Bonds All 버튼을 `AtomsTemplate::createAllBonds()`/`clearAllBonds()`로 연결한다. |
| `bond_ui.cpp` | `renderBondStyleSection()` | thickness와 opacity slider 값을 parent에 저장하고 전체 bond group style을 갱신한다. |
| `bond_ui.cpp` | `renderBondDistanceSection()` | distance scaling/tolerance factor를 바꾸고 bond를 재생성한다. |
| `bond_ui.cpp` | `renderPerformanceSection()` | parent가 제공하는 bond performance 통계를 표시한다. |
| `cell_info_ui.*` | `CellInfoUI` | cell matrix table과 edit mode 상태를 보관한다. |
| `cell_info_ui.cpp` | `render()` | `cellInfo.matrix[3][3]`를 table로 표시하고 edit mode에서는 `ImGui::InputFloat`로 직접 수정한다. |
| `cell_info_ui.cpp` | `applyCellChangesOnEditEnd()` | edit mode가 true에서 false로 바뀌는 순간 `AtomsTemplate::applyCellChanges()`를 호출한다. |
| `bravais_lattice_ui.*` | `BravaisLatticeUI` | lattice 선택 상태, 14개 parameter set, category filter, overlap popup 상태를 가진다. |
| `bravais_lattice_ui.cpp` | `initializeDefaultParameters()` | 각 Bravais lattice의 기본 `a`, `b`, `c`, `alpha`, `beta`, `gamma` 값을 초기화한다. |
| `bravais_lattice_ui.cpp` | `renderCategoryFilter()` | Cubic/Tetragonal/Orthorhombic/Monoclinic/Triclinic/Rhombohedral/Hexagonal filter checkbox를 표시한다. |
| `bravais_lattice_ui.cpp` | `renderLatticeTable()` | 14개 lattice 목록과 선택 버튼을 표시한다. |
| `bravais_lattice_ui.cpp` | `renderParameterInputs()` | 선택된 lattice의 허용 parameter만 입력받는다. |
| `bravais_lattice_ui.cpp` | `onLatticeSelected()` | overlap 예측 후 popup 또는 `setBravaisLattice()` 호출로 이어진다. |
| `bravais_lattice_ui.cpp` | `checkPredictedOverlap()` | 기존 atom을 새 lattice 기준 Cartesian 좌표로 재배치했을 때 covalent radius 기준 겹침 위험이 있는지 계산한다. |
| `periodic_table_ui.*` | `PeriodicTableUI` | 원소 선택 상태, category filter, atom 추가 좌표, fractional 좌표 사용 여부를 보관한다. |
| `periodic_table_ui.cpp` | `renderMainPeriodicTable()`, `renderLanthanides()`, `renderActinides()` | 원소 버튼 grid를 주기율표 영역별로 그린다. |
| `periodic_table_ui.cpp` | `renderElementButton()`, `renderElementTooltip()` | 원소 버튼 색상/tooltip/선택 처리를 담당한다. |
| `periodic_table_ui.cpp` | `renderSelectedElementDetails()` | 선택 원소의 세부 정보와 atom 추가 좌표 입력을 표시하고 `createAtomSphere()`를 호출한다. |
| `periodic_table_ui.cpp` | `shouldShowElement()`, `calculateHoveredColor()`, `calculateActiveColor()` | category filter와 버튼 hover/active 색상 계산 helper이다. |
| `bz_plot_ui.*` | `BZPlotUI` | band path 입력 buffer, point 수, vector/label option, BZ 표시 상태, 마지막 오류 메시지를 보관한다. |
| `bz_plot_ui.cpp` | `renderBandpathConfig()` | band path 문자열과 interpolation point 수를 입력받고 point 수를 10~500으로 제한한다. |
| `bz_plot_ui.cpp` | `renderOptions()` | vector/label 표시 옵션을 바꾸며, BZ가 이미 표시 중이면 parent를 통해 다시 생성한다. |
| `bz_plot_ui.cpp` | `renderToggleAndClearButtons()` | Show/Hide/Clear 동작을 `enterBZPlotMode()`와 `exitBZPlotMode()`로 연결한다. |
| `bz_plot_ui.cpp` | `renderStatus()` | 현재 BZ 표시 상태와 마지막 오류 메시지를 보여준다. |
| `bz_plot_ui.cpp` | `renderSpecialPointsTable()` | 현재 cell matrix로 lattice type을 판정하고 special point 목록을 table로 표시한다. |
| `charge_density_ui.h` | `GridDataEntry`, `SimpleGridEntry`, `SliceGridEntry` | XSF/CHGCAR grid 목록과 model tree/simple list 표시 상태를 표현한다. |
| `charge_density_ui.h` | `MagnetizationArrowEntry`, `MagnetizationArrowTreeEntry`, `MagnetizationArrowElementGroupEntry` | original/surrounding atom별 magnetization arrow 표시 상태를 tree/group 형태로 표현한다. |
| `charge_density_ui.h` | `HistogramCache`, `SlicePreviewCache`, `SliceDisplaySettings` | histogram 계산 결과, GL texture preview, grid별 slice 표시 설정을 캐시한다. |
| `charge_density_ui.cpp` | `loadFile()`, `loadFromParseResult()`, `loadFromParseResultInternal()` | CHGCAR parser result 또는 외부 parse result를 renderer와 UI 상태로 적재한다. |
| `charge_density_ui.cpp` | `setGridDataEntries()`, `loadFromGridEntryInternal()`, `buildParseResultFromGridEntry()` | XSF DATAGRID_3D entry를 `ChgcarParser::ParseResult` 형태로 변환해 renderer에 연결한다. |
| `charge_density_ui.cpp` | `renderFileSection()`, `renderInfoSection()`, `renderValueDistributionGraph()` | 파일/데이터 정보와 density histogram을 표시한다. |
| `charge_density_ui.cpp` | `renderIsosurfaceSection()`, `updateIsosurface()`, `rebuildMultipleIsosurfaces()` | 단일/다중 isosurface UI와 renderer visibility/color/value를 동기화한다. |
| `charge_density_ui.cpp` | `renderSliceControls()`, `renderSlicePreview()`, `updateSlice()`, `buildSliceImageForRenderer()` | axis/Miller slice 설정과 preview image/texture를 생성한다. |
| `charge_density_ui.cpp` | `rebuildMagnetizationArrowData()`, `buildMagnetizationArrowSamples()`, `updateMagnetizationArrowRenderer()`, `renderMagnetizationArrowSection()` | magnetization component grid를 atom 위치에 샘플링하고 arrow renderer를 갱신한다. |
| `charge_density_ui.cpp` | `startAnimation()`, `stopAnimation()`, `updateAnimation()`, `setLevelPercent()` | toolbar에서 사용하는 isosurface level animation 상태를 관리한다. |
| `ui_color_utils.h` | `Clamp01()`, `ToImVec4()`, `GetContrastTextColor()` | ImGui 색상 변환과 contrast text 색상 계산을 inline으로 제공한다. |
| `atoms_template_main_window_ui.*` | `AtomsTemplateMainWindowUI` | 여러 atoms UI class를 `unique_ptr`로 소유하고 `CollapsingHeader` 기반 단일 창을 그리는 비활성 facade이다. |

### 12.5 실행 흐름

atoms UI의 최상위 흐름은 `App` window flag에서 시작한다. `App::renderImGuiWindows()`는 `m_bShowPeriodicTableWindow`, `m_bShowCrystalTemplatesWindow`, `m_bShowBrillouinZonePlotWindow`, `m_bShowCreatedAtomsWindow`, `m_bShowBondsManagementWindow`, `m_bShowCellInformationWindow`, `m_bShowChargeDensityViewerWindow`, `m_bShowSliceViewerWindow`, `m_bShowMagnetizationArrowViewerWindow`를 확인하고 각각 `AtomsTemplate::Render...Window()`를 호출한다.

```text
main loop
-> App::Render()
-> App::renderImGuiWindows()
   -> AtomsTemplate::RenderPeriodicTableWindow()
      -> PeriodicTableUI::render()
   -> AtomsTemplate::RenderCrystalTemplatesWindow()
      -> BravaisLatticeUI::render()
   -> AtomsTemplate::RenderBrillouinZonePlotWindow()
      -> BZPlotUI::render()
   -> AtomsTemplate::RenderCreatedAtomsWindow()
      -> AtomEditorUI::render()
   -> AtomsTemplate::RenderBondsManagementWindow()
      -> BondUI::render()
   -> AtomsTemplate::RenderCellInformationWindow()
      -> CellInfoUI::render()
   -> AtomsTemplate::RenderChargeDensityViewerWindow()
      -> ChargeDensityUI::renderDataInformation()
      -> ChargeDensityUI::render()
   -> AtomsTemplate::RenderSliceViewerWindow()
      -> ChargeDensityUI::renderSliceViewer()
   -> AtomsTemplate::RenderMagnetizationArrowViewerWindow()
      -> ChargeDensityUI::renderMagnetizationArrowViewer()
```

`AtomsTemplate::Render...Window()`는 ImGui window의 위치/크기와 `Begin/End` 범위를 담당하고, 실제 내용은 개별 UI 객체의 `render()` 또는 charge density 전용 content 함수로 위임한다. 이 구조 때문에 window 표시 여부는 `App`, UI 객체 소유권은 `AtomsTemplate`, 세부 control 처리는 `atoms/ui/*`가 맡는다.

atom 생성 흐름은 `PeriodicTableUI`에서 시작한다. 사용자가 원소를 선택하고 Cartesian 또는 fractional 좌표를 입력한 뒤 Add Atom 버튼을 누르면, cell이 있는 fractional 입력은 `fractionalToCartesian()`으로 변환되고 최종적으로 `AtomsTemplate::createAtomSphere()`가 호출된다. 이후 atom group, renderer update, surrounding atom/bond 갱신은 parent 계층에서 이어진다.

```text
PeriodicTableUI::renderSelectedElementDetails()
-> element 선택 확인
-> 좌표 입력
   -> Cartesian: m_atomPosition 사용
   -> Fractional: fractionalToCartesian(..., cellInfo.matrix)
-> AtomsTemplate::createAtomSphere(symbol, color, radius, cartPosition)
-> atom group/domain 상태 갱신
-> VTKRenderer atom actor 갱신
-> 필요 시 surrounding atom/bond 갱신
```

atom 편집 흐름은 `AtomEditorUI`가 담당한다. table에서 original atom과 surrounding atom을 함께 보여주되 실제 편집 대상은 `createdAtoms` 중심이다. edit mode에서 좌표/반경이 변경되면 변경 표시를 남기고, edit mode 종료 또는 apply 동작에서 `AtomsTemplate::applyAtomChanges()`가 호출된다. 삭제/복원 작업은 `BatchGuard`로 묶이고, atom group index 보정, bond clear/recreate, surrounding atom 재생성이 함께 이어진다.

bond 조작 흐름은 `BondUI`의 버튼과 slider에서 시작한다. Add/Clear 버튼은 전체 bond 생성/삭제 API를 호출하고, thickness/opacity는 parent의 bond style 값과 전체 bond group VTK 상태를 갱신한다. distance scaling 또는 tolerance factor를 바꾸면 기존 bond 관계를 다시 계산해야 하므로 batch 범위 안에서 `createAllBonds()`가 다시 호출된다.

```text
AtomEditorUI::render()
-> renderAtomTable()
   -> createdAtoms/surroundingAtoms 표시
   -> edit mode에서 좌표/반경 입력
-> renderSelectionPanel()
   -> 선택/삭제/복원 명령 처리
   -> AtomsTemplate::BatchGuard
   -> atomGroups index 보정
   -> AtomsTemplate::clearAllBonds()
   -> AtomsTemplate::createAllBonds() 또는 surroundings 재생성
-> edit mode 종료 또는 apply
   -> AtomsTemplate::applyAtomChanges()

BondUI::render()
-> renderBondOperationsSection()
   -> createAllBonds() / clearAllBonds()
-> renderBondStyleSection()
   -> setBondThickness()/setBondOpacity()
   -> updateAllBondGroupThickness()/updateAllBondGroupOpacity()
-> renderBondDistanceSection()
   -> setBondScalingFactor()/setBondToleranceFactor()
   -> createAllBonds()
```

cell 편집 흐름은 `CellInfoUI`에서 `cellInfo.matrix`를 직접 수정하는 방식이다. edit mode가 켜진 동안 각 matrix 요소는 `ImGui::InputFloat`로 바뀌고 `cellInfo.modified`가 true가 된다. edit mode가 꺼지는 순간 `applyCellChangesOnEditEnd()`가 parent의 `applyCellChanges()`를 호출해 atom 좌표, unit cell actor, bond/surrounding 상태를 재동기화한다.

Bravais lattice 적용 흐름은 `BravaisLatticeUI`의 lattice 선택에서 시작한다. UI는 선택 lattice의 parameter를 가지고 새 cell matrix를 예측하고, 기존 atom과 새 lattice 간 겹침 위험을 검사한다. 위험이 있으면 popup에서 기존 atom을 지울지 유지할지 선택하게 하고, 최종 실행은 `AtomsTemplate::setBravaisLattice(type, params, keepExistingAtoms)`로 넘긴다.

BZ plot 흐름은 `BZPlotUI`가 band path, interpolation point 수, vector/label 표시 옵션을 모아 `AtomsTemplate::enterBZPlotMode()`에 전달하는 방식이다. 표시 중 옵션이 바뀌면 같은 path로 BZ plot을 다시 생성한다. 숨기기나 clear 동작은 `exitBZPlotMode()`로 이어지고, `AtomsTemplate`는 `BZPlotUI::SetShowingBZ(false)`를 통해 UI 상태를 맞추기도 한다.

```text
CellInfoUI::render()
-> cellInfo.matrix[3][3] 표시/편집
-> edit mode 종료 감지
-> AtomsTemplate::applyCellChanges()
   -> atom 좌표/cell actor/bond/surroundings 동기화

BravaisLatticeUI::onLatticeSelected()
-> CrystalStructureGenerator::generateLatticeVectors(...)
-> checkPredictedOverlap(...)
   -> overlap 위험: warning popup 대기
   -> overlap 없음: AtomsTemplate::setBravaisLattice(...)
-> popup 선택
   -> Clear Existing Atoms 또는 Keep Existing Atoms
   -> AtomsTemplate::setBravaisLattice(...)

BZPlotUI::render()
-> renderBandpathConfig()
-> renderOptions()
   -> 표시 중이면 enterBZPlotMode(...) 재호출
-> renderToggleAndClearButtons()
   -> enterBZPlotMode(...) 또는 exitBZPlotMode()
-> renderSpecialPointsTable()
```

charge density 흐름은 두 갈래로 읽어야 한다. CHGCAR 계열 파일은 `ChgcarParser::ParseResult`가 `ChargeDensityUI::loadFromParseResult()` 또는 `loadFile()`로 들어오고, XSF grid 계열은 `GridDataEntry` 목록이 `setGridDataEntries()`로 들어온 뒤 선택 grid가 `buildParseResultFromGridEntry()`를 거쳐 renderer에 연결된다. 이후 `render()`는 isosurface, `renderSliceViewer()`는 slice, `renderMagnetizationArrowViewer()`는 magnetization arrow UI를 각각 표시한다.

advanced charge density 흐름에서는 `AtomsTemplate::renderChargeDensityViewerContent()`가 XSF volume mesh를 찾아 `MeshDetail::RenderVolumeControls()`를 표시하고, 선택 mesh의 window/level/color 설정을 `ChargeDensityUI::syncSliceDisplayFromVolume()`로 넘긴다. 따라서 web/vscode 빌드 차이와 별개로 charge density UI는 mesh volume control, model tree visibility, renderer 내부 상태가 서로 맞아야 정상 표시된다.

```text
CHGCAR 계열
-> ChgcarParser::ParseResult
-> ChargeDensityUI::loadFromParseResult() 또는 loadFile()
-> loadFromParseResultInternal()
   -> ChargeDensityRenderer::loadFromParseResult()
   -> calculateDefaultIsoValue()
   -> updateIsosurface()
   -> updateSlice()
   -> rebuildMagnetizationArrowData()

XSF grid 계열
-> AtomsTemplate 또는 FileLoader가 GridDataEntry 목록 생성
-> ChargeDensityUI::setGridDataEntries()
-> selectSimpleGridByName() 또는 selectSliceGridByName()
-> loadFromGridEntryInternal()
-> buildParseResultFromGridEntry()
-> ChargeDensityRenderer 갱신

Advanced charge density viewer
-> AtomsTemplate::renderChargeDensityViewerContent()
-> MeshManager tree에서 volume mesh 탐색
-> MeshDetail::RenderVolumeControls(activeMeshId, ...)
-> ChargeDensityUI::syncSliceDisplayFromVolume(...)
-> ChargeDensityUI::renderSliceViewer()
```

### 12.6 데이터 구조와 상태

| 소유자 | 상태 | 타입/크기 기준 | 의미 |
| --- | --- | --- | --- |
| `AtomEditorUI` | `m_parent` | `AtomsTemplate*` | atom 편집 결과를 parent API로 전달하는 연결점이다. |
| `AtomEditorUI` | `m_editMode`, `m_hasChanges`, `m_useFractionalCoords`, `m_boundaryAtomsEnabled` | `bool` | header에 선언된 UI 상태이다. 현재 구현부에서는 일부가 static local로도 관리된다. |
| `BondUI` | `m_parent` | `AtomsTemplate*` | bond 생성/삭제/style/distance 명령을 parent로 전달한다. |
| `CellInfoUI` | `m_editMode`, `m_prevEditMode` | `bool` | edit mode 전환 edge를 감지해 cell 변경 적용 시점을 잡는다. |
| `BravaisLatticeUI` | `m_selectedLatticeType` | `int` | 선택된 Bravais lattice index이다. |
| `BravaisLatticeUI` | `m_latticeParams` | `std::array<BravaisParameters, 14>` | 14개 lattice의 parameter input 값을 보관한다. |
| `BravaisLatticeUI` | category filter flags | `bool` 7개 | crystal system category별 표시 여부이다. |
| `BravaisLatticeUI` | overlap popup 상태 | pending lattice index, min distance, threshold, symbol 문자열 | 겹침 warning popup에서 사용자가 clear/keep을 선택할 때까지 보류할 정보이다. |
| `PeriodicTableUI` | `m_selectedElementSymbol`, `m_category`, `m_atomPosition`, `m_useFractionalCoords` | `std::string`, enum/string, `float[3]`, `bool` | 선택 원소와 atom 추가 좌표 입력 상태이다. |
| `BZPlotUI` | `m_pathInput` | `char[128]` | band path 입력 buffer이다. 기본값은 `"All"`이다. |
| `BZPlotUI` | `m_npointsInput` | `int` | path segment 보간 point 수이며 UI에서 10~500 범위로 제한한다. |
| `BZPlotUI` | `m_showVectors`, `m_showLabels`, `m_showingBZ`, `m_lastErrorMessage` | `bool`, `std::string` | BZ 표시 옵션과 현재 표시 상태, 마지막 오류 메시지이다. |
| `ChargeDensityUI` | `m_renderer`, `m_auxRenderers` | `unique_ptr<ChargeDensityRenderer>`, `unordered_map<string, unique_ptr<...>>` | 기본 grid와 보조 grid의 VTK renderer 소유권이다. |
| `ChargeDensityUI` | `m_gridDataEntries` | `std::vector<GridDataEntry>` | XSF grid 목록이다. 각 entry의 `values` 크기는 보통 `nx * ny * nz`이다. |
| `ChargeDensityUI` | `m_simpleGridVisibility`, `m_sliceGridVisibility` | `unordered_map<string, bool>` | model tree와 UI가 공유하는 grid별 isosurface/slice 표시 상태이다. |
| `ChargeDensityUI` | `m_histogramCache` | 256 bin 기본 | density 값 분포 그래프를 다시 계산하지 않기 위한 cache이다. |
| `ChargeDensityUI` | isosurface 상태 | `m_showIsosurface`, `m_isoValue`, `m_isoColor[4]`, positive/negative iso 값/색 | 단일/다중 등치면 표시 상태와 색상이다. |
| `ChargeDensityUI` | slice 상태 | plane, Miller h/k/l, position, display min/max, color midpoint/sharpness | 2D slice 위치와 표시 범위를 결정한다. |
| `ChargeDensityUI` | `MagnetizationArrowData` | dims, lattice/inverse, `x/y/z` vector | magnetization component grid를 atom 위치에서 샘플링하기 위한 원본 field이다. |
| `ChargeDensityUI` | magnetization visibility map | `unordered_map<uint32_t, bool>` | atom id별 arrow 표시 여부이다. |
| `ChargeDensityUI` | animation 상태 | `m_isPlaying`, duration, start time, start level | toolbar에서 실행하는 isosurface level animation 상태이다. |
| `ChargeDensityUI` | slice preview cache | grid key별 `SlicePreviewCache` | RGBA pixel buffer와 OpenGL texture id를 보관한다. |
| `AtomsTemplateMainWindowUI` | child UI pointers | `unique_ptr<AtomEditorUI>` 등 6개 | 비활성 통합 창에서 하위 UI를 소유하기 위한 구조이다. 현재 `ChargeDensityUI`는 포함하지 않는다. |

### 12.7 오류 처리와 주의점

- 12장 대상 중 `atom_editor_ui.cpp`, `bond_ui.cpp`, `bravais_lattice_ui.cpp`, `bz_plot_ui.cpp`, `cell_info_ui.cpp`, `charge_density_ui.cpp`, `periodic_table_ui.cpp`는 현재 `CMakeLists.txt` source 목록에 포함되어 있다. `ui_color_utils.h`는 header-only helper이다.
- `atoms_template_main_window_ui.*`는 구현이 있지만 `CMakeLists.txt`에서 주석 처리되어 있으며 현재 `AtomsTemplate`도 이 facade를 사용하지 않는다. 활성 UI 파일로 착각하지 않아야 한다.
- `charge_density_ui.h`는 `CMakeLists.txt`에 header 항목으로 직접 나열되어 있지 않지만 `charge_density_ui.cpp`, `atoms_template.cpp`, `file_loader.cpp`, `model_tree.cpp`, `toolbar.cpp`에서 include되므로 header 누락 빌드 문제로 보지는 않는다.
- `AtomEditorUI` header에는 `m_editMode`, `m_hasChanges`, `m_useFractionalCoords`가 있지만 `render()` 구현은 `static bool editMode`, `static bool hasChanges`, `static bool useFractionalCoords`를 사용한다. instance 상태와 function static 상태가 갈라져 있으므로 여러 instance 또는 reset 흐름을 만들 때 문제가 될 수 있다.
- `PeriodicTableUI::renderSelectedElementDetails()`는 fractional 좌표 입력에 function static 배열을 사용한다. 현재 단일 instance 전제에서는 동작하지만 UI 상태를 class member로 모으는 편이 일관적이다.
- `BZPlotUI::renderBZplot()`은 선언과 구현이 있으나 현재 `render()` 흐름에서 호출되지 않는 것으로 확인된다. 과거 standalone BZ UI 코드인지, 재사용할 코드인지, 제거할 코드인지 분류해야 한다.
- `ChargeDensityUI::startAnimation()`은 실제 활성 정의 하나와 `#if 0` 안의 비활성 정의 하나가 공존한다. 컴파일 중복 오류는 아니지만 비활성 블록 내부 주석이 깨져 있어 정리 후보이다.
- `ChargeDensityUI`는 UI class이면서 `ChargeDensityRenderer`, 보조 renderer map, magnetization arrow renderer, GL texture preview cache를 직접 소유한다. UI 변경이 renderer lifecycle과 texture cleanup에 영향을 주므로 `clear()`, `clearSlicePreview()`, `updateAllRendererVisibility()`를 함께 확인해야 한다.
- `ChargeDensityUI`의 grid key는 문자열 기반 map으로 관리된다. 대소문자 차이만 있는 grid name, 같은 이름의 grid 재적재, model tree 이름 변경이 있을 때 visibility map과 renderer map이 어긋나지 않는지 확인해야 한다.
- magnetization arrow는 X/Y/Z component grid 이름과 동일한 grid dimension을 전제로 샘플을 만든다. CHGCAR parser 또는 XSF grid naming을 바꾸면 `isMagnetizationComponentName()`, `rebuildMagnetizationArrowData()`, `buildMagnetizationArrowSamples()`까지 함께 봐야 한다.
- `AtomsTemplate::~AtomsTemplate()` 내부에 `m_chargeDensityUI = std::make_unique<atoms::ui::ChargeDensityUI>(this);`가 남아 있다. destructor에서 UI를 새로 만드는 형태이므로 정리 또는 버그 후보로 우선 검토해야 한다.
- `AtomsTemplate` 생성자와 destructor 주변 주석 일부가 깨져 있다. 동작 자체와 별개로 가이드 문서나 유지보수 관점에서는 의도를 알기 어렵게 만들 수 있다.
- atoms UI는 여러 곳에서 Domain 전역 상태(`createdAtoms`, `surroundingAtoms`, `createdBonds`, `atomGroups`, `cellInfo`)를 직접 읽거나 수정한다. UI control 하나를 바꿀 때 renderer sync, bond 재생성, surrounding atom 재계산까지 이어지는지 반드시 확인해야 한다.

### 12.8 변경 시 체크리스트

- 새 atoms UI 파일을 추가하면 `src/atoms/ui` 파일, include 경로, `CMakeLists.txt`, `AtomsTemplate` 소유권, `App` window flag 또는 기존 window 배치가 함께 추가되었는가?
- UI class가 Domain 전역 상태를 직접 수정한다면 변경 직후 renderer 갱신, bond 재생성, surrounding atom 재계산, model tree visibility가 필요한지 확인했는가?
- `AtomsTemplate` parent API를 추가하면 호출하는 UI 파일, Domain/Infrastructure 실제 구현, batch update 필요 여부, render request까지 이어지는가?
- atom 편집 UI를 바꾸면 original atom과 surrounding atom이 table에서 섞이는 기준, 삭제/복원 시 atom id와 group index 보정이 맞는가?
- bond UI를 바꾸면 style slider와 distance factor 변경이 단순 style update인지 전체 bond topology 재계산인지 구분했는가?
- cell/lattice UI를 바꾸면 fractional/cartesian 변환, existing atom 보존 여부, overlap warning, unit cell actor 갱신을 함께 확인했는가?
- BZ UI를 바꾸면 `BZPlotUI` 상태와 `AtomsTemplate`의 BZ plot mode 상태가 서로 어긋나지 않는가?
- charge density UI를 바꾸면 CHGCAR path, XSF grid path, simple/advanced viewer path, model tree visibility path가 모두 같은 결과를 내는가?
- isosurface/slice 관련 UI를 바꾸면 grid order, display range, color map, preview texture cleanup, renderer visibility가 함께 맞는가?
- magnetization arrow UI를 바꾸면 original/surrounding atom tree, atom id별 visibility, component grid sampling, renderer rebuild 비용을 함께 확인했는가?
- `atoms_template_main_window_ui.*`를 활성화하려면 기존 개별 window와 중복되지 않도록 charge density, slice, magnetization window까지 포함할지 먼저 결정했는가?
- 불완전 요소를 검토할 때는 빌드에서 빠진 `.cpp`, header 선언만 있고 구현이 없는 함수, 구현은 있지만 호출 흔적이 없는 함수, `#if 0` 레거시 블록을 같은 기준으로 점검했는가?

### 12.9 요약

```text
- 12장의 중심은 atoms 기능을 ImGui 조작 패널로 노출하는 UI 계층이다.
- App은 window flag를 관리하고, AtomsTemplate는 UI 객체를 소유하며, atoms/ui 파일들이 세부 control을 그린다.
- AtomEditorUI, BondUI, CellInfoUI, BravaisLatticeUI, PeriodicTableUI, BZPlotUI는 기능별로 비교적 명확히 분리되어 있다.
- ChargeDensityUI는 grid data, renderer visibility, isosurface, slice, magnetization arrow, animation, texture preview까지 맡는 큰 조정자이다.
- atoms_template_main_window_ui.*는 현재 비활성 facade이며 활성 개별 window 흐름과 구분해서 읽어야 한다.
- UI 파일은 Domain 전역 상태와 AtomsTemplate parent API를 동시에 사용하므로 버튼 하나의 결과가 renderer, bond, model tree, slice preview까지 이어지는지 확인해야 한다.
- AtomEditorUI static 상태, BZPlotUI 미호출 함수, ChargeDensityUI #if 0 블록, destructor의 ChargeDensityUI 재생성 코드는 정리 후보로 기록한다.
```

## 13. Web/Next.js 통합 계층 분석

**파일명:** `app/layout.tsx`, `app/page.tsx`, `app/workbench/page.tsx`, `app/globals.css`, `app/api/fetch-file/route.ts`, `app/api/health/route.ts`, `app/api/integrate-xsf/route.ts`, `components/LiferayIntegrateButton.tsx`, `components/ui/button.tsx`, `components/ui/navigation-menu.tsx`, `lib/utils.ts`, `types/vtk.d.ts`, `package.json`, `next.config.ts`, `tsconfig.json`, `tailwind.config.ts`, `postcss.config.mjs`, `eslint.config.mjs`, `components.json`, `server.js`, `Dockerfile.deploy`, `.dockerignore`

### 13.1 분석 주안점

Web/Next.js 계층은 C++ 기능을 다시 구현하는 계층이 아니라, `build-wasm-output/web` 산출물을 브라우저에 올리고 WASM runtime과 외부 페이지를 연결하는 shell 계층이다. 따라서 분석의 중심은 React component 자체보다 다음 세 가지 계약이다.

- `/wasm/VTK-Workbench.js`, `/wasm/VTK-Workbench.wasm`, `/wasm/VTK-Workbench.data`가 같은 버전으로 제공되는가?
- `createViewer(moduleConfig)`로 생성되는 Emscripten module과 `window.VtkModule`의 공개 함수 목록이 C++ `bind_function.cpp`와 맞는가?
- SharedArrayBuffer/pthreads를 쓰는 web target이므로 COOP/COEP/CORP header가 실제 응답에 적용되는가?

이 장을 읽을 때는 `app/workbench/page.tsx`를 중심으로 보고, 그 다음 `next.config.ts`, API route, Docker 배포 파일을 따라가면 된다. `src/`의 핵심 로직은 앞 장들에서 분석했으므로 13장에서는 브라우저 진입, 파일 전달, WASM 초기화, 배포 산출물 경로만 추적한다.

### 13.2 직접 의존성

| 코드파일 | 직접 의존성 | 연결 의미 |
| --- | --- | --- |
| `app/layout.tsx` | `next`의 `Metadata`, `app/globals.css` | 모든 route의 HTML/body wrapper와 전역 CSS를 설정한다. |
| `app/page.tsx` | `next/navigation`의 `redirect` | `/` 요청을 `/workbench`로 보낸다. |
| `app/workbench/page.tsx` | `next/script`, React `useEffect/useRef/useState`, 브라우저 `window`, `WebGL`, `WebAssembly`, Emscripten `FS` API | WASM script를 로드하고 canvas, resize, 파일 import, postMessage bridge를 담당한다. |
| `app/globals.css` | Tailwind base/components/utilities, CSS custom properties | 전체 화면 canvas shell과 shadcn 계열 색상 token을 제공한다. |
| `app/api/fetch-file/route.ts` | Web Fetch API `Request`, `Response`, `URL` | cross-origin 파일을 서버가 대신 가져오는 proxy API이다. |
| `app/api/integrate-xsf/route.ts` | `next/server`의 `NextRequest`, `NextResponse` | XSF text를 받아 parent/opener에 `postMessage`하는 임시 HTML bridge를 반환한다. |
| `app/api/health/route.ts` | `next/server`의 `NextResponse`, Node `process.uptime()` | 컨테이너/서버 상태 확인용 JSON endpoint이다. |
| `components/LiferayIntegrateButton.tsx` | React client component, `window.VtkModule` | C++ 쪽 XSF integrate 함수를 호출하려는 버튼 후보이다. |
| `components/ui/button.tsx` | React, Radix `Slot`, `class-variance-authority`, `cn()` | shadcn 스타일 button primitive이다. |
| `components/ui/navigation-menu.tsx` | React, Radix NavigationMenu, `lucide-react`, `cva`, `cn()` | shadcn 스타일 navigation menu primitive이다. |
| `lib/utils.ts` | `clsx`, `tailwind-merge` | Tailwind class 병합 helper `cn()`을 제공한다. |
| `types/vtk.d.ts` | TypeScript global declaration | `createViewer()`와 `window.VtkModule`의 최소 타입을 선언한다. |
| `next.config.ts` | `NextConfig` | standalone output, ESLint build 무시, WASM용 cross-origin header와 cache header를 설정한다. |
| `package.json` | Next/React/Tailwind/Radix dependencies, npm scripts | 개발/빌드/실행/도커 이미지 생성 명령의 기준이다. |
| `Dockerfile.deploy` | Node 22 Alpine, Next standalone output, `build-wasm-output/web` | prebuilt WASM 산출물을 포함한 production image를 만든다. |
| `server.js` | Node `http`, `module.createRequire` | standalone server에 cross-origin header를 강제로 붙이려는 monkey patch wrapper이다. |

### 13.3 책임 범위

| 파일 | 담당하는 것 | 담당하지 않는 것 | 분리/개선 후보 |
| --- | --- | --- | --- |
| `app/layout.tsx` | HTML/body 기본 구조, metadata, 전역 CSS import | viewer 초기화, WASM file load, route별 UI 상태 | body style이 inline으로 고정되어 있으므로 layout 확장 시 전역 CSS와 역할을 나눌 후보이다. |
| `app/page.tsx` | `/`에서 `/workbench`로 redirect | landing page, viewer 상태 복원, 인증/권한 | 현재는 redirect 전용 파일이므로 정상이다. |
| `app/workbench/page.tsx` | canvas 생성, WASM script load, `createViewer()` 호출, `window.VtkModule` 저장, resize 전달, postMessage 수신, URL/proxy 파일 import, MemFS streaming | C++ parsing/렌더링, VTK actor lifecycle, Next API 보안 정책 | 파일이 bridge 책임을 많이 갖고 있어 WASM bootstrap, file import bridge, postMessage bridge로 분리할 후보이다. |
| `app/api/fetch-file/route.ts` | 외부 URL을 서버에서 fetch해 binary response로 반환 | URL allowlist, 인증, content length 제한, schema 검사 | SSRF 방지를 위해 허용 host/protocol/크기 제한을 추가할 후보이다. |
| `app/api/integrate-xsf/route.ts` | XSF text를 HTML bridge로 감싸 parent/opener에 전달 | 실제 Liferay 저장/업로드, origin 검증, 파일 format 검증 | `postMessage('*')`와 header 이름 불일치를 정리할 후보이다. |
| `app/api/health/route.ts` | 기본 health JSON 반환 | WASM 파일 존재 여부, dependency 상태, DB 상태 | `/wasm` 파일 존재와 header까지 확인하는 deep health로 확장할 후보이다. |
| `components/LiferayIntegrateButton.tsx` | `window.VtkModule.integrateXSF()` 호출 버튼 후보 | 버튼 표시 위치 결정, C++ 함수 export 보장 | 현재 import 흔적이 없어 비활성 후보이다. |
| `components/ui/button.tsx` | button variant/size primitive | viewer toolbar 버튼, ImGui 버튼, WASM canvas control | 현재 Web shell에서 직접 사용 흔적이 적어 shadcn template 자산으로 분류한다. |
| `components/ui/navigation-menu.tsx` | navigation menu primitive | workbench route navigation, ImGui menu | 현재 import 흔적이 없어 template 자산 또는 향후 shell UI 후보이다. |
| `lib/utils.ts` | Tailwind class merge helper | business logic, WASM runtime typing | shadcn component가 계속 늘면 유지한다. |
| `types/vtk.d.ts` | `createViewer`와 최소 `VtkModule` 타입 선언 | 실제 embind 함수 전체 반영, `HEAPU8`/`FS`/streaming helper 타입 | `app/workbench/page.tsx`의 local type과 통합할 후보이다. |
| `next.config.ts` | production standalone, compression, COOP/COEP/CORP/cache header | WASM 빌드 자체, Docker image tag, API route 보안 | `server.js` header patch와 중복/불일치가 없는지 확인할 후보이다. |
| `Dockerfile.deploy` | Next build, WASM 산출물 복사, standalone runtime image 생성 | WASM C++ 빌드, dependency cache 최적화, custom server wrapper 검증 | `npm install` 중복과 `server.js`/`original-server.js` 관계를 정리할 후보이다. |
| `.dockerignore` | Docker build context 제외 | 배포 산출물 버전 검증 | `build-wasm-output/vscode`는 제외하지만 `build-wasm-output/web`은 Docker context에 포함되도록 한다. |

### 13.4 코드 구조

| 파일 | 구조 단위 | 설명 |
| --- | --- | --- |
| `app/layout.tsx` | `metadata` | 브라우저 title과 description을 정의한다. |
| `app/layout.tsx` | `RootLayout()` | 전체 route를 감싸는 HTML/body layout이다. body를 full-height, overflow hidden으로 둔다. |
| `app/page.tsx` | `Home()` | `redirect("/workbench")`만 수행하는 route component이다. |
| `app/workbench/page.tsx` | `VtkWasmModule` type | Emscripten module에서 사용할 FS, loader, streaming, progress, resize 함수 목록을 local type으로 선언한다. |
| `app/workbench/page.tsx` | `Workbench()` | canvas와 WASM runtime bootstrap을 담당하는 client component이다. |
| `app/workbench/page.tsx` | `handleResize()` | canvas CSS 크기와 drawing buffer 크기를 설정하고 `vm.resize()`가 있으면 WASM에 전달한다. |
| `app/workbench/page.tsx` | `normalizeFileName()` | postMessage나 query parameter로 들어온 파일 이름에 기본 확장자를 보정한다. |
| `app/workbench/page.tsx` | `streamBytesToFile()` | 16MB 이상 파일을 `_malloc`, `HEAPU8`, `writeChunk`, `closeFile` 조합으로 MemFS 파일에 chunk 저장한다. |
| `app/workbench/page.tsx` | `fetchArrayBufferWithProxy()` | cross-origin URL은 `/api/fetch-file`을 우선 사용하고, same-origin fetch 실패 시 proxy로 fallback한다. |
| `app/workbench/page.tsx` | `importBytesIntoModule()` | byte payload를 WASM FS에 넣고 `handleStructureFile()` 또는 `loadArrayBuffer()`를 호출한다. |
| `app/workbench/page.tsx` | `useEffect()` message handler | parent/opener 메시지, `?file=` query parameter, 초기 `request_xsf` 송신, pending import 저장을 처리한다. |
| `app/workbench/page.tsx` | `handleLoad()` | `/wasm/VTK-Workbench.js`가 로드된 뒤 `moduleConfig`를 만들고 `createViewer()`를 호출한다. |
| `app/workbench/page.tsx` | `moduleConfig` | Emscripten `print`, `printErr`, `canvas`, `setStatus`, `onRuntimeInitialized`, `locateFile` callback 묶음이다. |
| `app/api/fetch-file/route.ts` | `GET()` | `url` query를 검증하고 upstream fetch 결과를 binary response로 반환한다. |
| `app/api/integrate-xsf/route.ts` | `POST()` | request body를 XSF text로 읽고, parent/opener에 payload를 보내는 HTML을 반환한다. |
| `app/api/health/route.ts` | `GET()` | `{ status, timestamp, uptime }` JSON을 반환한다. |
| `components/LiferayIntegrateButton.tsx` | `LiferayIntegrateButton()` | `window.VtkModule.integrateXSF("structure.xsf")`를 호출하는 client button이다. |
| `components/ui/button.tsx` | `buttonVariants`, `Button` | variant/size 기반 button primitive와 `asChild` 지원 wrapper이다. |
| `components/ui/navigation-menu.tsx` | `NavigationMenu*` exports | Radix navigation menu primitive를 Tailwind class와 함께 감싼다. |
| `lib/utils.ts` | `cn()` | `clsx`와 `twMerge`를 결합한 className merge helper이다. |
| `types/vtk.d.ts` | `VtkModuleConfig`, `VtkModuleInstance`, global declarations | `createViewer()`와 `window.VtkModule` 타입을 전역에 선언한다. |
| `next.config.ts` | `headers()` | 전체 route와 `/wasm/(.*)` route에 cross-origin/cache header를 지정한다. |
| `server.js` | `http.createServer` monkey patch | response마다 COOP/COEP/CORP header를 추가한 뒤 `original-server.js`를 require하려는 wrapper이다. |
| `Dockerfile.deploy` | `node-builder` stage | npm dependency 설치, app/config 복사, `build-wasm-output/web`을 `public/wasm`으로 복사, `npm run build`를 수행한다. |
| `Dockerfile.deploy` | `runtime` stage | `.next/standalone`, `.next/static`, `public`을 복사하고 `node server.js`로 실행한다. |

### 13.5 실행 흐름

Next route 진입은 매우 단순하다. `/`는 별도 화면을 만들지 않고 바로 workbench로 이동한다.

```text
browser request /
-> app/page.tsx
-> redirect("/workbench")
-> app/workbench/page.tsx
-> canvas + Script(/wasm/VTK-Workbench.js)
```

WASM 초기화 흐름은 `next/script`의 load event에서 시작한다. `VTK-Workbench.js`는 web target으로 빌드된 Emscripten modularized script여야 하며, 전역 `createViewer()`를 제공해야 한다.

```text
Workbench render
-> <canvas id="canvas" />
-> <Script src="/wasm/VTK-Workbench.js?...">
-> onLoad: handleLoad()
   -> moduleConfig 생성
      -> canvas callback에서 WebGL2 우선 생성, 실패 시 WebGL1 fallback
      -> locateFile(".wasm") -> /wasm/VTK-Workbench.wasm?... 
      -> print/printErr/setStatus/onRuntimeInitialized 연결
   -> createViewer(moduleConfig)
   -> window.VtkModule = module
   -> module.initIdbfs()
   -> handleResize()
   -> pendingImportRef가 있으면 importBytesIntoModule()
   -> parent/opener에 { type: "request_xsf" } 재요청
```

resize 흐름은 React 상태보다 DOM과 WASM module을 직접 갱신한다.

```text
window resize 또는 fullscreenchange
-> handleResize()
-> canvas.style.width/height = 100%
-> canvas.width/height = window size * devicePixelRatio
-> window.VtkModule.resize(width, height) 호출 가능 시 전달
-> C++/WASM viewer resize 경로로 연결
```

외부 구조 파일 import 흐름은 URL, XSF text, ArrayBuffer 세 가지 입력을 같은 byte import 경로로 합친다.

```text
parent/opener postMessage 또는 ?file= query
-> handleMessage()
   -> string: URL로 간주
   -> { url, fileName }: URL fetch
   -> { type: "integrate_xsf_text", text, fileName }: TextEncoder
   -> { data: ArrayBuffer } 또는 { arrayBuffer: ArrayBuffer }: Uint8Array
-> fetchArrayBufferWithProxy() 필요 시 /api/fetch-file 사용
-> VtkModule 준비됨?
   -> yes: importBytesIntoModule()
   -> no: pendingImportRef에 저장
-> importBytesIntoModule()
   -> 기존 FS 파일 unlink 시도
   -> 16MB 미만: FS.createDataFile("/", name, bytes, ...)
   -> 16MB 이상: _malloc + HEAPU8 + writeChunk + closeFile
   -> handleStructureFile(name) 우선 호출
   -> 없으면 loadArrayBuffer(name, true) 호출
```

Next API route는 Workbench와 외부 페이지 사이의 보조 bridge이다.

```text
외부 URL import
-> Workbench fetchArrayBufferWithProxy()
-> GET /api/fetch-file?url=...
-> route.ts upstream fetch
-> binary Response
-> Workbench Uint8Array
-> WASM FS import

XSF integrate bridge
-> C++ FileLoader::IntegrateXSF()
-> EM_JS post_xsf_to_api()
-> POST /api/integrate-xsf
-> HTML response 내부 script 실행
-> window.parent/window.opener.postMessage({ type: "integrate_xsf_text", ... }, "*")
```

Docker 배포 흐름은 WASM 빌드와 Next 빌드를 분리한다. 배포 이미지는 WASM을 새로 컴파일하지 않고 이미 만들어진 web 산출물을 포함한다.

```text
BUILD_TARGET=web ./build-wasm-...
-> build-wasm-output/web/
   -> VTK-Workbench.js
   -> VTK-Workbench.wasm
   -> VTK-Workbench.data
-> docker build -f Dockerfile.deploy .
   -> COPY build-wasm-output/web/ ./public/wasm/
   -> test -f public/wasm/VTK-Workbench.*
   -> npm run build
   -> copy .next/standalone + .next/static + public
-> docker run -p 3000:3000
-> http://localhost:3000/workbench
```

### 13.6 데이터 구조와 상태

| 소유자 | 상태/데이터 | 타입/크기 기준 | 의미 |
| --- | --- | --- | --- |
| `app/workbench/page.tsx` | `VtkWasmModule` | local TypeScript type | Emscripten module에서 기대하는 FS, loader, streaming, progress, resize 함수 목록이다. |
| `app/workbench/page.tsx` | `WindowWithVtk` | `{ VtkModule?: unknown }` | `window.VtkModule` 접근을 안전하게 cast하기 위한 local interface이다. |
| `Workbench` | `vtkCanvasRef` | `useRef<HTMLCanvasElement>` | WASM WebGL context가 붙는 canvas DOM reference이다. |
| `Workbench` | `pendingImportRef` | `{ bytes: Uint8Array; fileName: string }` 또는 `null` | module 초기화 전에 도착한 구조 파일 payload를 임시 보관한다. |
| `Workbench` | `ready` | `boolean` state | module 초기화 완료 표시용 상태이다. 현재 JSX 표시에는 직접 사용되지 않는다. |
| `streamBytesToFile()` | `chunkSize` | `4 * 1024 * 1024` bytes | 큰 파일을 WASM heap에 한 번에 올리지 않기 위한 chunk 크기이다. |
| `importBytesIntoModule()` | `streamThreshold` | `16 * 1024 * 1024` bytes | 이 크기 이상이면 `_malloc`/`writeChunk` streaming 경로를 사용한다. |
| postMessage payload | URL 전달 | `string` 또는 `{ url, fileName }` | 외부 파일 URL을 받아 proxy/direct fetch 후 WASM FS로 넣는다. |
| postMessage payload | XSF text 전달 | `{ type: "integrate_xsf_text", fileName, text }` | 문자열 구조 데이터를 `TextEncoder`로 byte 변환한다. |
| postMessage payload | binary 전달 | `{ data: ArrayBuffer }` 또는 `{ arrayBuffer: ArrayBuffer }` | 이미 읽은 binary payload를 그대로 WASM FS에 넣는다. |
| `types/vtk.d.ts` | `VtkModuleInstance` | `initIdbfs()`만 선언 | 전역 타입 선언은 최소 형태이며 실제 Workbench local type보다 작다. |
| `next.config.ts` | global headers | COOP `same-origin`, COEP `require-corp`, CORP `cross-origin`, cache no-store | pthreads/SharedArrayBuffer와 캐시 무효화에 영향을 준다. |
| `next.config.ts` | `/wasm/(.*)` headers | CORP `cross-origin`, cache `public, max-age=31536000, immutable` | WASM 산출물 장기 캐시와 cross-origin resource policy를 설정한다. |
| `build-wasm-output/web` | WASM 산출물 | `.js`, `.wasm`, `.data` | Next web 배포에 들어가는 runtime 파일이다. |
| `build-wasm-output/vscode` | VS Code webview 산출물 | `.js`, `.wasm`, `.data` | Next web shell이 기대하는 `createViewer()`/pthreads 조건과 다르므로 혼용하면 안 된다. |
| `Dockerfile.deploy` | runtime env | `PORT=3000`, `NODE_ENV=production`, `NEXT_TELEMETRY_DISABLED=1` | production standalone server 실행 환경이다. |

### 13.7 오류 처리와 주의점

- 13장 대상 App Router/API Route 파일은 Next.js 파일 시스템 routing 규칙에 의해 빌드에 포함된다. C++ `CMakeLists.txt`처럼 별도 source 목록에 추가하는 방식이 아니다.
- 로컬 workspace에는 `public/wasm` 폴더가 현재 없고, WASM 산출물은 `build-wasm-output/web`과 `build-wasm-output/vscode`에 있다. 로컬 `npm run dev`에서 `/wasm/VTK-Workbench.js`를 테스트하려면 README의 안내처럼 `build-wasm-output/web` 파일을 `public/wasm`으로 복사해야 한다.
- Next workbench는 `createViewer()`를 호출하므로 `BUILD_TARGET=web` 산출물이 필요하다. `BUILD_TARGET=vscode`는 pthreads OFF 및 export/runtime 설정이 다르므로 `/workbench`용 산출물로 혼용하면 초기화 실패 가능성이 크다.
- `next.config.ts`의 COOP/COEP/CORP header는 web pthreads 빌드의 SharedArrayBuffer 조건과 직접 연결된다. 배포 후 `/workbench`와 `/wasm/VTK-Workbench.*` 응답 header를 `curl -I` 또는 브라우저 Network panel에서 확인해야 한다.
- `server.js`는 `original-server.js`를 require하는 monkey patch wrapper이지만, `Dockerfile.deploy`에는 Next standalone server를 `original-server.js`로 rename하는 단계가 없다. 실제 runtime에서 custom `server.js`가 실행되는지, Next generated `server.js`가 실행되는지 확인해야 한다.
- `server.js`의 `Cross-Origin-Resource-Policy` 값은 `same-origin`이고, `next.config.ts`의 `/wasm` 값은 `cross-origin`이다. custom server wrapper를 실제로 쓸 경우 header 정책이 의도와 맞는지 확인해야 한다.
- `Dockerfile.deploy`는 `RUN npm install --verbose --foreground-scripts` 후 다시 `RUN npm install --verbose`를 실행한다. 기능 오류는 아니지만 build 시간과 layer cache 관점에서 중복 정리 후보이다.
- `package.json`의 `build:docker` tag는 `crystalviewer-nextjs:0.0.3`이고 README 예시는 `0.0.4`를 사용한다. 배포 tag 기준을 하나로 맞추는 것이 좋다.
- `eslint.config.mjs`는 있지만 `package.json`에는 `lint` script가 없다. `next.config.ts`도 production build에서 ESLint를 무시하므로 CI에서 lint를 별도로 돌릴 계획이 필요하다.
- `app/api/fetch-file/route.ts`는 `http:`/`https:`만 제한하고 host allowlist, private network 차단, response size 제한이 없다. 외부에 공개되는 환경에서는 SSRF와 대용량 fetch 위험을 먼저 줄여야 한다.
- `app/workbench/page.tsx`와 `app/api/integrate-xsf/route.ts`는 `postMessage(..., "*")`를 사용하고 origin 검증이 없다. Liferay 같은 신뢰된 container에 넣을 때도 허용 origin을 명시하는 방향이 안전하다.
- `app/api/integrate-xsf/route.ts`는 request header에서 `X-Filename`을 읽지만, C++ `post_xsf_to_api()`는 `X-File-Name`을 보낸다. 현재는 기본값 `atomic_structure.xsf`로 fallback될 수 있으므로 header 이름을 맞춰야 한다.
- `components/LiferayIntegrateButton.tsx`는 현재 `app/` 또는 다른 component에서 import되는 흔적이 없다. 또한 `integrateXSF`/`exportXSF`는 Workbench local type에는 있지만 `bind_function.cpp` embind 목록에는 직접 노출되어 있지 않다. 버튼을 활성화하려면 C++ binding, UI import, 호출 경로를 함께 맞춰야 한다.
- `types/vtk.d.ts`의 `VtkModuleInstance`는 `initIdbfs()`만 포함하지만 `app/workbench/page.tsx` local type은 `FS`, `writeChunk`, `handleStructureFile`, `_malloc`, `HEAPU8` 등을 기대한다. 타입 drift를 줄이려면 전역 선언을 실제 사용 API와 통합하는 편이 좋다.
- `Workbench`의 `ready` state는 `setReady(true)`로 갱신되지만 JSX에서 직접 사용되지 않는다. 또 Script의 `src`에 `/wasm/VTK-Workbench.js?v=...`처럼 render 시점의 timestamp가 들어가므로 re-render 시 script 중복 load 여부를 확인해야 한다.
- `app/workbench/page.tsx`의 메시지 handler는 string payload를 URL로 간주한다. 외부 메시지가 섞일 수 있는 배치에서는 payload schema와 origin을 더 엄격히 검증해야 한다.
- `app/api/health/route.ts`는 Node `process.uptime()`을 사용하므로 Edge runtime보다는 Node runtime 전제에 가깝다. 현재 명시 runtime은 없지만 배포 환경을 바꿀 때 확인해야 한다.

### 13.8 변경 시 체크리스트

- web viewer를 바꾸면 `build-wasm-output/web`의 `.js/.wasm/.data` 세 파일이 같은 빌드에서 나온 산출물인지 확인했는가?
- `/workbench` bootstrap을 바꾸면 `createViewer()`, `EXPORT_NAME`, `MODULARIZE`, `USE_PTHREADS`, `COOP/COEP` 조건이 함께 맞는가?
- WASM exposed API를 추가하면 `bind_function.cpp`, `app/workbench/page.tsx` local type, `types/vtk.d.ts`, 호출 component를 함께 수정했는가?
- 파일 import 경로를 바꾸면 URL payload, XSF text payload, ArrayBuffer payload, query parameter `?file=`, pending import 흐름을 모두 확인했는가?
- 큰 파일 로딩을 바꾸면 `streamThreshold`, `chunkSize`, `_malloc/_free`, `writeChunk`, `closeFile`, progress popup 업데이트가 함께 맞는가?
- postMessage 연동을 바꾸면 parent/opener 양쪽, `request_xsf` 요청, `integrate_xsf_text` 응답, origin 정책을 같이 검토했는가?
- `/api/fetch-file`을 공개 환경에서 사용하면 allowed host, private IP 차단, timeout, 최대 파일 크기, content-type 처리 정책을 추가했는가?
- `/api/integrate-xsf`를 수정하면 C++ `post_xsf_to_api()`의 header 이름과 payload schema가 route 구현과 일치하는가?
- Docker 배포를 바꾸면 `build-wasm-output/web` 복사, `public/wasm` 경로, Next standalone output, runtime `server.js` 실행 파일이 맞는가?
- header 설정을 바꾸면 `/workbench`, `/wasm/VTK-Workbench.js`, `/wasm/VTK-Workbench.wasm`, `/wasm/VTK-Workbench.data`의 실제 응답 header를 확인했는가?
- Tailwind/shadcn component를 추가하면 `tailwind.config.ts` content glob, `components.json` alias, `@/*` path alias가 모두 맞는가?
- 불완전 요소를 검토할 때는 import 흔적이 없는 component, 타입 선언과 실제 runtime API 불일치, route header 이름 불일치, Dockerfile에서 복사되지 않는 파일을 함께 확인했는가?

### 13.9 요약

```text
- 13장의 중심은 Next.js가 C++/WASM viewer를 브라우저에 싣는 통합 shell이라는 점이다.
- /workbench는 canvas를 만들고 /wasm/VTK-Workbench.js를 로드한 뒤 createViewer(moduleConfig)를 호출한다.
- web target WASM은 pthreads/SharedArrayBuffer 전제가 있으므로 COOP/COEP/CORP header가 핵심이다.
- 외부 구조 파일은 postMessage, query parameter, fetch proxy를 거쳐 Uint8Array로 정규화되고 WASM FS에 적재된다.
- 16MB 이상 파일은 _malloc, HEAPU8, writeChunk, closeFile 기반 streaming 경로를 사용한다.
- Docker 배포는 WASM을 새로 빌드하지 않고 build-wasm-output/web 산출물을 public/wasm에 복사한다.
- fetch-file open proxy, postMessage '*', integrate-xsf header 이름 불일치, VtkModule 타입 drift, server.js standalone 실행 관계는 우선 점검할 주의점이다.
```
