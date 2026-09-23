# Phase 2 세부 작업계획서 - 아키텍처 골격 추가

작성일: 2026-08-13

상위 계획서: `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`

기준 결과보고서: `docs/refactoring/phase1_detailed_work_result.md`

대상 범위: Phase 2. 아키텍처 골격 추가

## 0. 별도 대화창 실행 지시문

다음 대화창에서 Phase 2를 바로 실행할 때는 아래 문장을 사용한다.

```text
docs/refactoring/phase2_detailed_work_plan.md를 기준으로 Phase 2 작업을 실행한다.
Phase 1 결과 평가서를 기준선으로 삼고, 기존 사용자 변경을 되돌리지 말며,
먼저 P2-0과 P2-1 기준선 inventory를 작성한 뒤
목표 디렉터리 골격 생성, 작은 interface 추가, legacy singleton adapter 추가,
CMake source list 갱신, web/vscode build, VSCode extension 설치 검증,
phase2_detailed_work_result.md 작성까지 진행한다.
```

## 1. 목적

Phase 2의 목적은 이후 Phase 3 이후의 `main.cpp`, `App`, `FileLoader`, UI, File, Viewer 리팩터링이 한 번에 섞이지 않도록, 먼저 컴파일 가능한 아키텍처 골격을 준비하는 것이다.

Phase 2에서는 기존 기능 경로를 갈아끼우지 않는다. 새 interface와 legacy adapter는 추가하되, 기존 `App`, `FileLoader`, `AtomsTemplate`, `VtkViewer`의 실행 경로는 유지한다. 허용되는 사용자-visible 변경은 About popup의 Phase 표시를 Phase 2로 갱신하는 것뿐이다.

Phase 2 완료 후 기대 상태:

- 목표 디렉터리 구조가 파일시스템에 준비된다.
- 기능별 `application`, `domain`, `infrastructure` 경계가 최소 파일로 생긴다.
- `IRenderInvalidator`, `IProgressReporter`, `IWindowController`, `ISettingsStore`, `ISceneActorGateway`, `IFileDialog`, `IStructureImportService`, `IStructureExportService`가 생긴다.
- 기존 singleton 직접 호출을 감싸는 legacy adapter가 추가된다.
- 새 파일은 CMake source list에 누락 없이 추가된다.
- web/vscode WASM build와 VSCode extension packaging/install이 통과한다.
- Phase 2 결과 평가서가 Phase 1 결과 평가서와 같은 수준의 형식으로 작성된다.

## 2. 최신 기준선

Phase 2는 `docs/refactoring/phase1_detailed_work_result.md`의 최종 상태를 기준선으로 삼는다.

Phase 1 완료 상태:

- `src/platform/vscode_webview_bridge.h/cpp`가 VSCode/WebView resize callback 구현을 소유한다.
- `src/file/infrastructure/host_export_bridge.h/cpp`가 browser download fallback, VSCode `exportFile` postMessage, `/api/integrate-xsf` bridge를 소유한다.
- `src/file/infrastructure/host_import_bridge.h/cpp`가 통합 structure browser picker bridge를 소유한다.
- `src/main.cpp`는 GLFW window 생성 직후 `platform::RegisterVscodeResizeWindow(window)`만 호출한다.
- `src/file_loader.cpp`는 adapter API를 호출하고, 기존 public API와 embind 이름은 유지한다.
- `BUILD_TARGET=web`, `BUILD_TARGET=vscode`, Docker `/workbench`, VSIX package, VS Code extension 설치, web/vscode 수동 smoke가 완료되었다.
- 수행한 수동 검증 항목 기준 Phase 1 adapter 분리로 인한 신규 회귀는 발견되지 않았다.

Phase 1 이후 제외 기준:

- `Add atoms`와 `Bravais lattice template`으로 생성한 항목이 Model Tree에 등록되지 않는 현상은 `0.0.4` 기준본에서도 재현된 기존 오동작이다. Phase 2 회귀 체크리스트와 향후 Phase 체크리스트에서 제외한다.
- `window visibility 저장/복원 key가 기존 설정과 호환된다` 항목은 `/settings/window_visibility.ini`에 직접 접근하거나 legacy key를 주입해 확인해야 한다. 현재 수동 검증 환경에서는 접근 방법이 없으므로 Phase 2 회귀 체크리스트와 향후 Phase 체크리스트에서 제외한다.

보존 파일:

- `CMakeLists_0.0.4.txt`는 리팩터링 착수 전 `CMakeLists.txt` 보존본이다. Phase 2에서 수정하지 않는다.

## 3. 포함 범위

### 3.1 코드 포함 범위

Phase 2에서 새로 만들 수 있는 주요 디렉터리:

```text
src/ui/app_shell/
src/ui/dialogs/
src/ui/windows/
src/ui/widgets/
src/ui/file/
src/ui/edit/
src/ui/build/
src/ui/measurement/
src/ui/data/
src/ui/utilities/
src/ui/settings/
src/ui/viewer/
src/ui/fonts/
src/ui/icons/

src/file/application/
src/file/domain/

src/edit/application/
src/edit/domain/
src/edit/infrastructure/

src/build/application/
src/build/domain/
src/build/infrastructure/

src/measurement/application/
src/measurement/domain/
src/measurement/infrastructure/

src/data/application/
src/data/domain/
src/data/infrastructure/

src/utilities/application/
src/utilities/brillouin_zone/
src/utilities/infrastructure/

src/settings/application/
src/settings/domain/
src/settings/infrastructure/

src/windows/application/
src/windows/domain/
src/windows/infrastructure/

src/viewer/application/
src/viewer/infrastructure/

src/mesh/application/
src/mesh/domain/
src/mesh/infrastructure/
```

Phase 2에서 추가할 권장 interface 파일:

```text
src/viewer/application/render_invalidator.h
src/viewer/application/scene_actor_gateway.h
src/windows/application/progress_reporter.h
src/windows/application/window_controller.h
src/windows/domain/window_id.h
src/settings/application/settings_store.h
src/file/domain/structure_export_format.h
src/file/application/file_dialog.h
src/file/application/structure_import_service.h
src/file/application/structure_export_service.h
```

Phase 2에서 추가할 권장 legacy adapter 파일:

```text
src/viewer/infrastructure/legacy_vtk_viewer_adapter.h
src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp
src/windows/infrastructure/legacy_app_window_controller.h
src/windows/infrastructure/legacy_app_window_controller.cpp
src/file/infrastructure/legacy_file_loader_adapter.h
src/file/infrastructure/legacy_file_loader_adapter.cpp
```

수정 가능 파일:

```text
CMakeLists.txt
src/app.cpp
```

`src/app.cpp`는 About popup의 Phase 정보 갱신만 허용한다. Phase 2에서 `renderDockSpaceAndMenu()`, `renderImGuiWindows()`, `SaveImGuiIniFile()`, `LoadImGuiIniFile()` 구조 분해를 시작하지 않는다. 해당 작업은 Phase 4 범위이다.

### 3.2 문서 포함 범위

Phase 2 실행 중 생성할 산출물:

```text
docs/refactoring/phase2/
  README.md
  inventories/
    src_file_inventory_before_phase2.txt
    target_directory_inventory_before_phase2.md
    architecture_boundary_inventory_before_phase2.md
    singleton_usage_before_phase2.txt
    host_bridge_touchpoints_before_phase2.md
    cmake_source_list_before_phase2.txt
    interface_inventory_after_phase2.md
    legacy_adapter_inventory_after_phase2.md
    singleton_usage_after_phase2.txt
    cmake_source_list_after_phase2.txt
  logs/
    static_scan_before_phase2.log
    static_scan_after_phase2.log
    dependency_boundary_scan_after_phase2.log
    build_web_phase2.log
    docker_workbench_phase2.log
    build_vscode_phase2.log
    vscode_extension_package_phase2.log
  smoke_tests/
    manual_checklist_phase2.md
```

Phase 2 완료 후 별도 결과 평가서:

```text
docs/refactoring/phase2_detailed_work_result.md
```

## 4. 제외 범위

Phase 2에서는 다음 작업을 하지 않는다.

- 기존 root 파일을 새 디렉터리로 이동하지 않는다.
- `src/main.cpp` bootstrap 순서를 변경하지 않는다. 이는 Phase 3 범위이다.
- `App::renderDockSpaceAndMenu()` 메뉴 렌더링 분리를 시작하지 않는다. 이는 Phase 4 범위이다.
- `FileLoader` import/export service 본격 분리를 시작하지 않는다. 이는 File feature 분리 Phase 범위이다.
- `AtomsTemplate`, `VtkViewer`, `MeshManager`, `ModelTree` 구현을 분해하지 않는다.
- `bind_function.cpp`의 embind 등록 이름을 바꾸지 않는다.
- `BUILD_TARGET=web`의 `createViewer` bootstrap 방식을 바꾸지 않는다.
- `BUILD_TARGET=vscode`의 `callMain`, `_onBrowserResize` 계약을 바꾸지 않는다.
- `CMakeLists_0.0.4.txt`를 수정하지 않는다.
- 기존 사용자 변경, 기존 삭제 상태 파일, untracked 파일을 되돌리지 않는다.

## 5. 설계 원칙

Phase 2의 핵심 원칙은 "추가하되 연결하지 않는다"이다.

- 새 application/domain header는 ImGui, Emscripten, browser API, VSCode API, legacy singleton concrete header를 include하지 않는다.
- `scene_actor_gateway.h`는 필요 시 VTK type을 forward declaration으로만 노출하고 VTK header를 include하지 않는다.
- Legacy adapter만 `App`, `FileLoader`, `VtkViewer` concrete header와 singleton 호출을 알 수 있다.
- Domain 파일은 표준 라이브러리와 같은 feature domain 파일에만 의존한다.
- Application interface는 작은 operation 단위로 정의한다.
- Infrastructure adapter는 application/domain contract를 구현하거나 concrete legacy 호출을 감싼다.
- Phase 2에서 추가한 adapter는 기존 실행 경로에 wiring하지 않는다.
- 새 source file을 CMake에 추가할 때는 `webassembly/src/...` prefix를 유지한다.
- CMake build option, exported functions, exported runtime methods는 변경하지 않는다.

## 6. 권장 interface 계약

### 6.1 `IRenderInvalidator`

위치: `src/viewer/application/render_invalidator.h`

목적: UI/application/domain 코드가 `VtkViewer::Instance().RequestRender()`를 직접 호출하지 않도록 감싸는 최소 render invalidation port.

권장 형태:

```cpp
namespace viewer::application {

class IRenderInvalidator {
public:
    virtual ~IRenderInvalidator() = default;
    virtual void RequestRender() = 0;
};

}
```

### 6.2 `IProgressReporter`

위치: `src/windows/application/progress_reporter.h`

목적: import/export/loading use case가 `App::ShowProgressPopup()`, `App::SetProgressPopupText()`, `App::SetProgress()`에 직접 의존하지 않게 하는 port.

권장 operation:

- `SetProgressText(const std::string& title, const std::string& text)`
- `SetProgress(float progress)`
- `ShowProgress(bool show)`

### 6.3 `IWindowController`

위치:

- `src/windows/application/window_controller.h`
- `src/windows/domain/window_id.h`

목적: 특정 창 표시와 focus 요청을 `App` singleton에서 분리하기 위한 port.

권장 `WindowId`:

- `Viewer`
- `ModelTree`
- `PeriodicTable`
- `CrystalTemplates`
- `BrillouinZonePlot`
- `CreatedAtoms`
- `BondsManagement`
- `CellInformation`
- `ChargeDensityViewer`
- `SliceViewer`
- `MagnetizationArrowViewer`

권장 operation:

- `bool Show(WindowId id, bool show)`
- `bool Focus(WindowId id)`

Phase 2 adapter는 현재 `App`에 public wrapper가 있는 창만 구현하고, 아직 직접 접근이 필요한 항목은 `false` 반환 또는 no-op으로 남겨도 된다. 단, 그 제한은 Doxygen과 `legacy_adapter_inventory_after_phase2.md`에 기록한다.

### 6.4 `ISettingsStore`

위치: `src/settings/application/settings_store.h`

목적: 이후 Phase 4에서 localStorage/IDBFS 설정 접근을 `App`에서 분리하기 위한 port.

권장 operation:

- `GetString(const std::string& key) -> std::optional<std::string>`
- `SetString(const std::string& key, const std::string& value)`
- `Remove(const std::string& key)`

Phase 2에서는 interface만 추가한다. `/settings/window_visibility.ini` 접근이나 localStorage bridge 이동은 Phase 4 범위이다.

### 6.5 `ISceneActorGateway`

위치: `src/viewer/application/scene_actor_gateway.h`

목적: scene actor/volume 등록 작업이 `VtkViewer` concrete singleton에 직접 묶이지 않게 하는 port.

권장 사항:

- VTK header를 include하지 말고 forward declaration만 사용한다.
- Phase 2에서는 `RequestRender()`와 actor 등록/삭제 중 compile에 안전한 최소 operation만 정의한다.
- `vtkSmartPointer`를 interface에 직접 노출해야 한다면 application header가 VTK header를 include하지 않도록 type alias 또는 pointer 형태를 신중하게 선택한다.

### 6.6 `IFileDialog`

위치: `src/file/application/file_dialog.h`

목적: browser/host file dialog 호출을 `FileLoader`에서 분리하기 위한 port.

권장 operation:

- `OpenStructureFileDialog()`

Phase 2 legacy adapter는 `file::infrastructure::OpenBrowserStructureFileDialog()` 또는 `FileLoader::OpenStructureFileBrowser()`를 호출할 수 있다. 기존 실행 경로에는 아직 연결하지 않는다.

### 6.7 `IStructureImportService`

위치: `src/file/application/structure_import_service.h`

목적: 구조 파일 import 요청을 작은 application contract로 표현한다.

권장 operation:

- `RequestOpenStructureImport()`
- `HandleStructureFile(const std::string& fileName)`

Phase 2 legacy adapter는 `FileLoader::Instance().RequestOpenStructureImport()`와 `FileLoader::HandleStructureFile(fileName)`을 감싼다.

### 6.8 `IStructureExportService`

위치:

- `src/file/application/structure_export_service.h`
- `src/file/domain/structure_export_format.h`

목적: 구조 export 요청을 `FileLoader::ExportFormat`에 직접 의존하지 않는 domain enum으로 표현한다.

권장 domain enum:

```cpp
namespace file::domain {

enum class StructureExportFormat {
    Xsf,
    Cif,
    Mol
};

}
```

권장 operation:

- `ExportStructure(file::domain::StructureExportFormat format)`

Phase 2 legacy adapter는 `StructureExportFormat`을 `FileLoader::ExportFormat`으로 변환한다.

## 7. 권장 legacy adapter

### 7.1 `LegacyVtkViewerAdapter`

위치:

```text
src/viewer/infrastructure/legacy_vtk_viewer_adapter.h
src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp
```

구현 interface:

- `viewer::application::IRenderInvalidator`
- 필요 시 `viewer::application::ISceneActorGateway`

허용 concrete 의존성:

- `src/vtk_viewer.h`

주의:

- `VtkViewer::Instance().RequestRender()` 호출은 adapter 안에만 둔다.
- Phase 2에서는 기존 caller를 이 adapter로 바꾸지 않는다.

### 7.2 `LegacyAppWindowController`

위치:

```text
src/windows/infrastructure/legacy_app_window_controller.h
src/windows/infrastructure/legacy_app_window_controller.cpp
```

구현 interface:

- `windows::application::IWindowController`
- `windows::application::IProgressReporter`

허용 concrete 의존성:

- `src/app.h`

주의:

- 현재 `App` public wrapper로 가능한 창만 구현한다.
- 구현 불가 항목은 no-op 또는 `false` 반환으로 남기고 inventory에 기록한다.
- Phase 2에서는 기존 menu/window 호출을 adapter로 바꾸지 않는다.

### 7.3 `LegacyFileLoaderAdapter`

위치:

```text
src/file/infrastructure/legacy_file_loader_adapter.h
src/file/infrastructure/legacy_file_loader_adapter.cpp
```

구현 interface:

- `file::application::IFileDialog`
- `file::application::IStructureImportService`
- `file::application::IStructureExportService`

허용 concrete 의존성:

- `src/file_loader.h`
- 필요 시 `src/file/infrastructure/host_import_bridge.h`

주의:

- `FileLoader::ExportFormat`은 adapter 내부에서만 사용한다.
- `StructureExportFormat` 변환 함수는 adapter `.cpp`에 숨긴다.
- Phase 2에서는 기존 `FileLoader` public API를 바꾸지 않는다.

## 8. 작업 패키지

### P2-0. 기준선 준비 및 보호 규칙 확인

수행:

- `git status --short --untracked-files=all`로 dirty worktree를 기록한다.
- `docs/refactoring/phase1_detailed_work_result.md`를 읽고 Phase 1 완료, 제외 항목, 회귀 없음 판정을 확인한다.
- `docs/refactoring/feature_based_solid_refactoring_plan_integrated.md`의 Phase 2, 디렉터리 구조, 의존성 규칙, 11.6 체크리스트를 확인한다.
- `CMakeLists_0.0.4.txt`는 보존본이므로 수정하지 않는다고 기록한다.

산출물:

- `docs/refactoring/phase2/README.md`
- `docs/refactoring/phase2/logs/static_scan_before_phase2.log`

### P2-1. Phase 2 시작 기준선 inventory 작성

수행 예시:

```powershell
New-Item -ItemType Directory -Force docs/refactoring/phase2/inventories, docs/refactoring/phase2/logs, docs/refactoring/phase2/smoke_tests
rg --files src | Sort-Object > docs/refactoring/phase2/inventories/src_file_inventory_before_phase2.txt
rg -n "DECLARE_SINGLETON|::Instance\\(" src > docs/refactoring/phase2/inventories/singleton_usage_before_phase2.txt
rg -n "EM_JS|EM_ASM|EMSCRIPTEN_KEEPALIVE|WB_VSCODE_EXTENSION|acquireVsCodeApi|vscodeApi|postMessage|localStorage|IDBFS" src app components lib > docs/refactoring/phase2/inventories/host_bridge_touchpoints_before_phase2.md
rg -n "add_executable|webassembly/src/" CMakeLists.txt > docs/refactoring/phase2/inventories/cmake_source_list_before_phase2.txt
rg -n "#include .*imgui|#include <vtk|#include .*vtk|#include .*emscripten|::Instance\\(" src/file src/viewer src/windows src/settings src/edit src/build src/measurement src/data src/utilities src/mesh > docs/refactoring/phase2/inventories/architecture_boundary_inventory_before_phase2.md
```

주의:

- `rg` 결과가 없어서 exit code 1이 나는 경우에도 "검색 결과 없음"으로 기록하고 진행한다.
- 출력 redirection이 환경에서 실패하면 동일 내용을 PowerShell 변수와 `Set-Content -Encoding UTF8`로 저장해도 된다.

### P2-2. 목표 디렉터리 골격 생성

수행:

- 3.1절의 목표 디렉터리를 생성한다.
- 빈 디렉터리는 git에 추적되지 않을 수 있으므로, 실제 필요한 interface/adapter 파일이 들어가는 디렉터리부터 우선 생성한다.
- 완전히 빈 디렉터리를 추적해야 한다면 `.gitkeep` 대신 `README.md`에 해당 계층의 책임을 한 줄로 기록한다. 단, 무의미한 placeholder 남발은 피한다.

금지:

- 기존 root 파일을 새 디렉터리로 이동하지 않는다.
- 기존 include 경로를 대량 수정하지 않는다.

산출물:

- `docs/refactoring/phase2/inventories/target_directory_inventory_before_phase2.md`
- Phase 2 후에는 동일 파일 또는 별도 after inventory에 생성된 디렉터리 목록을 추가 기록한다.

### P2-3. 작은 application/domain interface 추가

수행:

- 6절의 권장 interface header를 추가한다.
- header에는 Doxygen `@file`, `@brief`, interface 목적, 전환기 주의사항을 짧게 적는다.
- `#pragma once`를 사용한다.
- namespace는 기능 경로와 일치시킨다.

권장 namespace:

```text
file::application
file::domain
viewer::application
windows::application
windows::domain
settings::application
```

검토:

- interface header가 ImGui, Emscripten, browser, VSCode concrete API를 include하지 않는지 확인한다.
- VTK type이 필요한 경우 forward declaration만 사용하는지 확인한다.

### P2-4. Legacy singleton adapter 추가

수행:

- 7절의 legacy adapter를 추가한다.
- adapter `.cpp` 안에서만 `App`, `FileLoader`, `VtkViewer` concrete header와 singleton/static wrapper를 호출한다.
- adapter는 compile 대상이지만 기존 실행 경로에 wiring하지 않는다.

검토:

- `::Instance()` 신규 호출은 legacy adapter 안에만 생기는지 확인한다.
- `FileLoader::ExportFormat`은 `legacy_file_loader_adapter.cpp` 안에서만 사용되는지 확인한다.
- `App` public wrapper로 구현 불가능한 window control은 제한 사항을 기록한다.

산출물:

- `docs/refactoring/phase2/inventories/interface_inventory_after_phase2.md`
- `docs/refactoring/phase2/inventories/legacy_adapter_inventory_after_phase2.md`

### P2-5. CMake source list 갱신

수행:

- `CMakeLists.txt`의 `add_executable()`에 Phase 2 header/source를 추가한다.
- 새 source path는 기존 형식처럼 `webassembly/src/...`를 사용한다.
- 새 `.cpp` adapter는 반드시 추가한다.
- header-only interface도 현재 CMake 관례에 맞춰 source list에 추가해 누락 inventory를 쉽게 확인할 수 있게 한다.

금지:

- `WB_USE_PTHREADS`, `WB_VSCODE_EXTENSION` 설정을 변경하지 않는다.
- `EMSCRIPTEN_LINK_OPTIONS`의 `createViewer`, `callMain`, `_onBrowserResize`, `FS`, `WORKERFS` 계약을 변경하지 않는다.
- `CMakeLists_0.0.4.txt`를 수정하지 않는다.

산출물:

- `docs/refactoring/phase2/inventories/cmake_source_list_after_phase2.txt`

### P2-6. About Phase 정보 갱신

수행:

- `src/app.cpp`의 About popup 표시를 Phase 2, completed, Architecture Skeleton Introduction 또는 동등한 문구로 갱신한다.
- `platform::BuildProfileName()` 기반 build target 표시를 유지한다.

검증:

- web/vscode WASM 산출물에서 `Phase 2`, `completed`, `Architecture Skeleton` 또는 계획서에서 사용한 고정 문구가 검색되는지 확인한다.

금지:

- About 외 UI menu/window 구조를 리팩터링하지 않는다.

### P2-7. 정적 scan 및 의존성 경계 확인

수행 예시:

```powershell
rg -n "DECLARE_SINGLETON|::Instance\\(" src > docs/refactoring/phase2/inventories/singleton_usage_after_phase2.txt
rg -n "EM_JS|EM_ASM|EMSCRIPTEN_KEEPALIVE|WB_VSCODE_EXTENSION|acquireVsCodeApi|vscodeApi|postMessage|localStorage|IDBFS" src app components lib > docs/refactoring/phase2/logs/static_scan_after_phase2.log
rg -n "#include .*imgui|#include <vtk|#include .*vtk|#include .*emscripten|::Instance\\(" src/file/application src/file/domain src/viewer/application src/windows/application src/windows/domain src/settings/application src/edit/application src/edit/domain src/build/application src/build/domain src/measurement/application src/measurement/domain src/data/application src/data/domain src/utilities/application src/mesh/application src/mesh/domain > docs/refactoring/phase2/logs/dependency_boundary_scan_after_phase2.log
```

판정:

- application/domain header에서 ImGui, Emscripten, browser, VSCode concrete API include가 없어야 한다.
- `viewer/application/scene_actor_gateway.h`는 VTK forward declaration이 있을 수 있지만 VTK header include는 없어야 한다.
- 신규 `::Instance()` 호출은 `legacy_*_adapter.cpp`에만 있어야 한다.
- Phase 1 host bridge touchpoint는 위치가 유지되어야 한다.

### P2-8. web build smoke

수행:

```powershell
$env:BUILD_TARGET = "web"
.\build-wasm-windows.bat
docker build --network host -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
docker run --rm -d -p 3001:3000 --name crystalviewer-test-phase2 crystalviewer-nextjs:0.0.4
Invoke-WebRequest -UseBasicParsing http://localhost:3001/workbench
docker stop crystalviewer-test-phase2
```

로그:

- `docs/refactoring/phase2/logs/build_web_phase2.log`
- `docs/refactoring/phase2/logs/docker_workbench_phase2.log`

확인:

- `build-wasm-output/web/VTK-Workbench.js`
- `build-wasm-output/web/VTK-Workbench.wasm`
- `build-wasm-output/web/VTK-Workbench.data`
- `VTK-Workbench.js`에 `createViewer` 문자열 존재
- `VTK-Workbench.wasm`에 About Phase 2 문자열 존재
- Docker `/workbench` HTTP 200

### P2-9. vscode build 및 extension smoke

수행:

```powershell
$env:BUILD_TARGET = "vscode"
.\build-wasm-windows.bat

$extensionRoot = "C:\Users\user\Downloads\CrystalViewer_VSCodeExtension-main"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.js   "$extensionRoot\media\VTK-Workbench.js"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.wasm "$extensionRoot\media\VTK-Workbench.wasm"
Copy-Item -Force .\build-wasm-output\vscode\VTK-Workbench.data "$extensionRoot\media\VTK-Workbench.data"

Push-Location $extensionRoot
vsce.cmd package
$vsix = Get-ChildItem -Filter *.vsix | Sort-Object LastWriteTime -Descending | Select-Object -First 1
code.cmd --install-extension $vsix.FullName --force
code.cmd --list-extensions --show-versions | Select-String "crystal-viewer"
Pop-Location
```

`vsce.cmd`가 없으면 extension root에서 다음 명령을 사용한다.

```powershell
npx @vscode/vsce package
```

로그:

- `docs/refactoring/phase2/logs/build_vscode_phase2.log`
- `docs/refactoring/phase2/logs/vscode_extension_package_phase2.log`

확인:

- `build-wasm-output/vscode/VTK-Workbench.js`
- `build-wasm-output/vscode/VTK-Workbench.wasm`
- `build-wasm-output/vscode/VTK-Workbench.data`
- `VTK-Workbench.js`에 `callMain` 문자열 존재
- `VTK-Workbench.js`에 `onBrowserResize` 문자열 존재
- `VTK-Workbench.wasm`에 About Phase 2 문자열 존재
- VSIX package 생성
- VS Code extension 설치 목록에서 `kisti-edison.crystal-viewer@0.0.4` 또는 현재 package id/version 확인

### P2-10. 수동 확인 체크리스트 작성

수행:

- `docs/refactoring/phase2/smoke_tests/manual_checklist_phase2.md`를 작성한다.
- 통합 계획서 11.6절의 최신 체크리스트를 기준으로 하되, Phase 1에서 확정한 제외 항목 2개는 제외한다.
- 수행 결과는 `통과`, `실패`, `미수행`, `해당 없음`, `제외`, `기존 오동작` 중 하나로 기록한다.

Phase 2와 직접 관련이 높은 필수 수동 확인:

- About popup에 Phase 2, completed, Build target이 표시된다.
- web build에서 File 메뉴 `Open Structure File` 표시가 유지된다.
- vscode build에서 File 메뉴 `Open Structure File` 숨김이 유지된다.
- web build 기본 font preset Large가 유지된다.
- vscode build 기본 font preset Small이 유지된다.
- Viewer resize와 VSCode WebView resize가 유지된다.
- VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드된다.
- VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

### P2-11. Phase 2 결과 평가서 작성

`docs/refactoring/phase2_detailed_work_result.md`를 작성한다.

양식은 Phase 1 결과 평가서와 동등하게 유지한다.

필수 절:

1. 종합 평가
2. 주요 산출물 평가
3. 작업 패키지별 평가
4. 코드 변경 평가
5. 빌드 및 계약 검증 결과
6. 완료 정의 충족 여부
7. 수동 확인 완료 및 참고 사항
8. Phase 2 이후 전체 기능 수동 확인 체크리스트
9. Phase 3 진입 조건 확인
10. 최종 판정

결과서에 반드시 기록할 기준선 항목:

- Phase 1 완료 및 신규 회귀 없음
- `Add atoms`/`Bravais lattice template` Model Tree 미등록은 기존 오동작으로 제외
- `window_visibility.ini` key 호환성은 접근 불가로 제외
- 새 interface와 adapter는 compile 대상이지만 기존 실행 경로에 wiring하지 않았음
- `bind_function.cpp` embind 이름 변경 없음
- CMake build/export 계약 변경 없음

## 9. CMake 갱신 기준

`CMakeLists.txt`에는 새 파일을 "Phase 2 architecture skeleton" 주석 아래 추가한다.

권장 추가 목록:

```cmake
  # Phase 2 refactoring: architecture skeleton interfaces and legacy adapters.
  webassembly/src/file/domain/structure_export_format.h
  webassembly/src/file/application/file_dialog.h
  webassembly/src/file/application/structure_import_service.h
  webassembly/src/file/application/structure_export_service.h
  webassembly/src/file/infrastructure/legacy_file_loader_adapter.cpp
  webassembly/src/file/infrastructure/legacy_file_loader_adapter.h
  webassembly/src/viewer/application/render_invalidator.h
  webassembly/src/viewer/application/scene_actor_gateway.h
  webassembly/src/viewer/infrastructure/legacy_vtk_viewer_adapter.cpp
  webassembly/src/viewer/infrastructure/legacy_vtk_viewer_adapter.h
  webassembly/src/windows/domain/window_id.h
  webassembly/src/windows/application/window_controller.h
  webassembly/src/windows/application/progress_reporter.h
  webassembly/src/windows/infrastructure/legacy_app_window_controller.cpp
  webassembly/src/windows/infrastructure/legacy_app_window_controller.h
  webassembly/src/settings/application/settings_store.h
```

주의:

- CMake에서 `.h` 파일을 나열하는 것은 기존 관례를 따른 것이다.
- `.cpp` adapter를 누락하면 vscode/web build 중 link 또는 compile inventory가 어긋난다.
- `webassembly/src/...` prefix를 `src/...`로 바꾸지 않는다.

## 10. 완료 정의

Phase 2는 다음 조건을 모두 만족해야 완료로 판정한다.

- Phase 2 기준선 inventory가 `docs/refactoring/phase2/inventories/`에 작성되어 있다.
- 목표 디렉터리 골격이 생성되어 있다.
- 8개 interface가 추가되어 있다.
- 권장 legacy adapter 또는 동등한 목적의 adapter가 추가되어 있다.
- 신규 application/domain header가 ImGui, Emscripten, browser, VSCode concrete API를 include하지 않는다.
- 신규 `::Instance()` 직접 호출은 legacy adapter 내부로 제한된다.
- 기존 runtime wiring은 변경하지 않았다.
- `src/app.cpp` About popup에 Phase 2 정보가 반영되어 있다.
- `bind_function.cpp` embind 이름이 변경되지 않았다.
- `CMakeLists.txt`는 신규 파일 추가만 포함하고 build option/export 계약은 변경하지 않았다.
- `BUILD_TARGET=web` build가 성공한다.
- Docker `/workbench` HTTP smoke가 성공한다.
- `BUILD_TARGET=vscode` build가 성공한다.
- VSIX package 생성과 VS Code extension 설치가 성공한다.
- 통합 계획서 11.6 기준 수동 체크리스트가 Phase 2 결과서에 반영되어 있다.
- `phase2_detailed_work_result.md`가 작성되어 있다.

## 11. Phase 2 이후 전체 기능 수동 확인 체크리스트 기준

Phase 2 결과 평가서에는 아래 기준을 반영한다. 실제 결과값은 실행자가 `통과`, `실패`, `미수행`, `해당 없음`, `제외`, `기존 오동작` 중 하나로 기록한다.

제외:

- `Add atoms`/`Bravais lattice template` 생성 항목의 Model Tree 미등록은 기존 오동작으로 제외한다.
- `window visibility 저장/복원 key가 기존 설정과 호환된다`는 `/settings/window_visibility.ini` 접근 불가로 제외한다.

### 11.1 공통 준비

- [ ] `BUILD_TARGET=web` 산출물을 최신 상태로 준비한다.
- [ ] Docker 테스트 서버를 실행하고 `/workbench` HTTP 200을 확인한다.
- [ ] 브라우저에서 `http://localhost:3000/workbench` 또는 테스트 서버 주소에 접속해 실제 UI를 연다.
- [ ] 테스트에 사용할 대표 파일을 준비한다: XSF, CIF, MOL, POSCAR 또는 CONTCAR, CHGCAR, FDF.
- [ ] 브라우저 개발자 도구 Console에 치명적인 JavaScript error가 없는지 확인한다.

### 11.2 공통 UI 및 Viewer

- [ ] 앱이 기동되고 Viewer canvas가 표시된다.
- [ ] `About Crystal Viewer` 창이 열리고 `Phase 2`, `completed`, `Build target: web`이 표시된다.
- [ ] Viewer가 빈 scene 상태에서도 렌더링 오류 없이 유지된다.
- [ ] 구조 파일 로드 후 pan, rotate, zoom이 동작한다.
- [ ] Viewer resize 후 canvas, ImGui layout, viewport가 깨지지 않는다.
- [ ] toolbar의 display mode, projection mode, orientation 관련 조작이 기존처럼 동작한다.

### 11.3 File 메뉴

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

### 11.4 Build 메뉴

- [ ] Periodic Table 또는 Add atoms 관련 창이 열린다.
- [ ] 원자 추가, 선택, 삭제가 동작한다.
- [ ] Crystal Templates 창이 열린다.
- [ ] Bravais lattice template 생성이 동작한다.

### 11.5 Edit 메뉴

- [ ] Created Atoms 창이 열린다.
- [ ] Atom 편집 값 변경이 Viewer와 Model Tree에 반영된다.
- [ ] Bonds Management 창이 열린다.
- [ ] bond 생성, 갱신, 삭제 또는 visibility 조작이 동작한다.
- [ ] Cell Information 창이 열린다.
- [ ] cell parameter 변경 또는 표시값 갱신이 기존처럼 동작한다.

### 11.6 Measurement 메뉴

- [ ] Distance mode 진입과 측정 결과 표시가 동작한다.
- [ ] Angle mode 진입과 측정 결과 표시가 동작한다.
- [ ] Dihedral mode 진입과 측정 결과 표시가 동작한다.
- [ ] Geometric Center 측정이 동작한다.
- [ ] Center of Mass 측정이 동작한다.
- [ ] 측정 label, overlay actor, visibility toggle, clear 동작이 유지된다.
- [ ] 측정 mode 해제 후 Viewer 일반 interaction이 정상으로 돌아온다.

### 11.7 Data 메뉴

- [ ] Charge Density Viewer가 열린다.
- [ ] CHGCAR grid load 후 Isosurface 표시가 동작한다.
- [ ] Surface, Volumetric, Plane 표시 mode가 동작한다.
- [ ] 2D Slice Viewer가 열린다.
- [ ] Magnetization Arrow Viewer가 열린다.
- [ ] volume window/level 또는 iso value 조작이 Viewer에 반영된다.

### 11.8 Utilities 메뉴

- [ ] Brillouin Zone Plot 창이 열린다.
- [ ] special point 선택 또는 path 입력 UI가 동작한다.
- [ ] BZ actor 생성, 갱신, 삭제가 Viewer에 반영된다.

### 11.9 Settings 메뉴

- [ ] Color style 변경이 즉시 적용된다.
- [ ] Font Size 변경이 적용되고 localStorage 저장/복원 흐름이 유지된다.
- [ ] web build의 초기 font preset이 Large인지 확인한다.
- [ ] node tooltip, FPS overlay, background color, full screen 관련 설정이 기존처럼 동작한다.

### 11.10 Windows 메뉴와 Layout

- [ ] Viewer, Model Tree, Mesh Detail, Mesh Group, Build/Edit/Data 계열 window visibility toggle이 동작한다.
- [ ] layout preset 적용 후 주요 창 위치가 깨지지 않는다.
- [ ] reset docking 또는 reset window geometry가 동작한다.
- [ ] menu에서 창을 다시 열 때 focus 이동이 동작한다.

### 11.11 VSCode Extension 수동 확인

- [ ] `BUILD_TARGET=vscode` 산출물을 extension `media/`에 복사한다.
- [ ] VSIX package를 생성하고 VS Code에 설치한다.
- [ ] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 연다.
- [ ] `About Crystal Viewer` 창에 `Phase 2`, `completed`, `Build target: vscode`가 표시된다.
- [ ] VSCode/WebView build에서 File 메뉴의 `Open Structure File` 항목이 숨겨진다.
- [ ] 기본 font preset이 Small인지 확인한다.
- [ ] WebView resize 시 canvas, ImGui display size, OpenGL viewport가 갱신된다.
- [ ] VS Code에서 지원 구조 파일을 `Open in Crystal Viewer`로 열면 파일 선택 dialog 없이 해당 구조가 Viewer와 Model Tree에 로드된다.
- [ ] VSCode WebView에서 `Export XSF/CIF/MOL`을 실행하면 VS Code Save Dialog가 열리고 저장한 파일이 생성된다.

### 11.12 수동 확인 결과 기록란

| 항목                                  | 결과 | 비고 |
| ------------------------------------- | ---- | ---- |
| 수행일                                | 미기록 |      |
| 수행자                                | 미기록 |      |
| web`/workbench` HTTP smoke            | 미수행 |      |
| web`/workbench` 전체 기능 UI 확인     | 미수행 |      |
| VSCode Extension package/install 확인 | 미수행 |      |
| VSCode Extension 전체 기능 UI 확인    | 미수행 |      |
| 제외 항목                             | 제외 | 기존 오동작 및 접근 불가 항목 |
| 발견 이슈                             | 없음으로 판정 불가 | 수동 확인 후 갱신 |
| Phase 2 회귀 판정                     | 없음으로 판정 불가 | 수동 확인 후 갱신 |

## 12. Phase 3 진입 조건

Phase 3는 `main.cpp` bootstrap 보호 단계이다. Phase 3 진입 전에는 다음 조건을 확인한다.

- Phase 2 새 interface와 legacy adapter가 compile되고 기존 runtime wiring이 바뀌지 않았다.
- web/vscode build 계약이 Phase 1과 동일하다.
- `_onBrowserResize`, `callMain`, `createViewer` 문자열 계약이 유지된다.
- About popup은 Phase 2 completed를 표시한다.
- Phase 2 결과 평가서에 제외 항목과 기존 오동작이 분리 기록되어 있다.
- 신규 회귀가 있으면 Phase 3 착수 전 해결하거나 known issue로 명시한다.
