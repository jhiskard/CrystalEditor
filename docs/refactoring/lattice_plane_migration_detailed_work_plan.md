# Lattice Plane 기능 이식 코드 수정 세부계획서

작성일: 2026-09-22

상태: 코드 수정 전 세부 실행 계획. 이 문서는 서비스 버전 `C:\Users\user\Downloads\CrystalViewer-0.0.4-doxygen\src`에 추가된 Lattice Plane 기능을 현재 리팩터링 후 버전 `C:\Users\user\Downloads\CrystalViewer-master\src`에 이식하기 위한 작업 기준이다.

## 1. 목적

서비스 버전의 `Utilities > Lattice Plane` 기능을 현재 기능별 리팩터링 구조에 맞춰 이식한다. 단순 파일 복사가 아니라, 현재 코드의 `domain/application/infrastructure/ui` 경계와 `WindowState`, `UtilitiesActions`, `AtomsSceneRuntime`, `IVtkSceneGateway` 계약을 보존하면서 기능을 추가한다.

이식 후 사용자는 다음 동작을 사용할 수 있어야 한다.

- `Utilities > Lattice Plane` 메뉴로 Lattice Plane window를 열고 focus할 수 있다.
- `Windows > Lattice Plane`에서 창 표시 여부를 toggle할 수 있다.
- unit cell이 없으면 plane 표시 UI가 disabled 또는 안내 상태가 된다.
- unit cell이 있으면 Miller index `h/k/l`, distance, plane type, color, transparency를 조정해 plane actor를 표시할 수 있다.
- `Show crystal vectors`를 켜면 a/b/c 방향 vector와 tick actor가 표시된다.
- Brillouin Zone mode 진입 중에는 Lattice Plane actor가 숨겨지고, BZ mode 종료 또는 진입 실패 시 복원된다.
- window visibility가 `lattice_plane_window` key로 저장 및 복원된다.

## 2. 기준 소스와 대상 구조

### 2.1 서비스 버전 기준 파일

다음 파일을 기능 기준으로 삼는다.

| 구분 | 서비스 버전 파일 | 이식 대상 |
|---|---|---|
| 순수 plane geometry | `C:\Users\user\Downloads\CrystalViewer-0.0.4-doxygen\src\atoms\domain\lattice_plane.h` | `src/utilities/lattice_plane/lattice_plane.h` |
| 순수 plane geometry 구현 | `C:\Users\user\Downloads\CrystalViewer-0.0.4-doxygen\src\atoms\domain\lattice_plane.cpp` | `src/utilities/lattice_plane/lattice_plane.cpp` |
| ImGui control | `C:\Users\user\Downloads\CrystalViewer-0.0.4-doxygen\src\atoms\ui\lattice_plane_ui.h` | `src/ui/utilities/lattice_plane_ui.h` |
| ImGui control 구현 | `C:\Users\user\Downloads\CrystalViewer-0.0.4-doxygen\src\atoms\ui\lattice_plane_ui.cpp` | `src/ui/utilities/lattice_plane_ui.cpp` |
| VTK actor renderer | `C:\Users\user\Downloads\CrystalViewer-0.0.4-doxygen\src\atoms\infrastructure\lattice_plane_renderer.h` | `src/utilities/lattice_plane/vtk_lattice_plane_session.h` |
| VTK actor renderer 구현 | `C:\Users\user\Downloads\CrystalViewer-0.0.4-doxygen\src\atoms\infrastructure\lattice_plane_renderer.cpp` | `src/utilities/lattice_plane/vtk_lattice_plane_session.cpp` |

### 2.2 현재 리팩터링 구조의 연결점

현재 코드에서 Lattice Plane 이식을 연결할 주요 파일은 다음과 같다.

| 책임 | 대상 파일 |
|---|---|
| window id 및 visibility state | `src/windows/domain/window_id.h`, `src/windows/domain/window_state.h` |
| window visibility 저장/복원 | `src/windows/application/window_visibility_store.*` |
| focus target 및 window title | `src/windows/application/focus_service.*` |
| main menu와 windows menu | `src/ui/menu/main_menu_bar.*`, `src/ui/utilities/utilities_menu_mapper.*` |
| App shell render routing | `src/ui/app_shell/app_runtime.*`, `src/ui/app_shell/layout_preset_shell.cpp` |
| Utilities action facade | `src/utilities/application/utilities_actions.*` |
| Utilities menu request | `src/utilities/application/utilities_menu_request.h` |
| Utilities window controller | `src/utilities/application/utilities_window_controller.*` |
| Utilities gateway factory | `src/utilities/application/utilities_gateway_factory.h`, `src/utilities/brillouin_zone/utilities_gateway_factory.cpp` |
| Atom scene adapter | `src/utilities/brillouin_zone/atoms_scene_utilities_gateway.*` |
| BZ suppression service | `src/utilities/application/brillouin_zone_visibility_gateway.h`, `src/utilities/application/brillouin_zone_service.cpp` |
| Scene runtime owner | `src/atoms/infrastructure/atoms_scene_runtime.*` |
| VTK scene gateway | `src/viewer/infrastructure/vtk_scene_gateway.h`, `src/viewer/infrastructure/vtk_scene_gateway_factory.*` |
| Build source list | `CMakeLists.txt` |

## 3. 설계 원칙

1. 서비스 버전의 사용자-visible 동작을 보존한다.
2. 신규 geometry 계산은 VTK, ImGui, `AtomsSceneRuntime`에 의존하지 않는 순수 utilities domain 코드로 둔다.
3. VTK actor lifecycle은 `VtkViewer::Instance()` 직접 호출 대신 `viewer::infrastructure::IVtkSceneGateway`를 통해 수행한다.
4. App shell에 임시 bool을 추가하지 않고, `WindowState`를 단일 visibility source로 유지한다.
5. `Utilities` 메뉴 entry로 추가한다. `Data > Plane`은 charge density 2D slice workflow이므로 Lattice Plane과 분리한다.
6. BZ mode와의 상호작용은 기존 Data/Measurement suppression 흐름에 Lattice Plane suppression을 추가하는 방식으로 처리한다.
7. 기존 source snapshot 디렉터리(`src_260617_0.0.3`, `src_260706_0.0.4`, `src_260803_0.0.4_doxygen`)는 수정하지 않는다.
8. 실제 source file은 `src/...` 아래에 만들고, `CMakeLists.txt`에는 기존 관례대로 `webassembly/src/...` 경로로 등록한다.

## 4. 작업 패키지

### LP-0. 기준선 확인

수정 전 다음 사항을 확인한다.

- `git status --short`로 기존 사용자 변경을 확인한다.
- 서비스 버전의 Lattice Plane 관련 파일 6개 내용을 다시 읽는다.
- 현재 `src/utilities`, `src/ui/utilities`, `src/windows`, `src/atoms/infrastructure/atoms_scene_runtime.*` 구조를 확인한다.
- `CMakeLists.txt`의 source list 위치를 확인한다.

완료 기준:

- 이식 대상 파일과 연결 지점이 문서의 2장과 다른 경우, 코드를 수정하기 전에 이 문서를 먼저 보정한다.

### LP-1. 순수 geometry 모듈 추가

새 파일:

- `src/utilities/lattice_plane/lattice_plane.h`
- `src/utilities/lattice_plane/lattice_plane.cpp`

주요 내용:

- `LatticePlaneType`
- `LatticePlaneSettings`
- `LatticePlanePoint`
- `LatticePlaneGeometry`
- `isValidMillerIndices`
- `countNonZeroMillerIndices`
- `isAbcPlaneTypeAllowed`
- `getLatticePlaneDistanceMin`
- `getLatticePlaneDistanceMax`
- `sanitizeLatticePlaneSettings`
- `buildLatticePlaneGeometry`

서비스 버전과 유지할 계약:

- `h/k/l`은 0 이상 6 이하로 clamp한다.
- `h=k=l=0`이면 invalid로 보고 visible을 끈다.
- `{100}` 계열처럼 non-zero index가 하나뿐이면 `a-b-c` type은 허용하지 않는다.
- opacity는 0.1에서 1.0 범위로 clamp한다.
- `InCell` geometry는 fractional unit cube와 Miller plane의 교차 polygon을 만든다.
- `a-b-c` geometry는 axis intercept 기반 삼각형 또는 사각형을 만든다.

수정 기준:

- namespace는 `utilities::lattice_plane` 또는 `utilities::lattice_plane::domain` 중 하나를 선택한다.
- 다른 utilities 하위 모듈과 충돌을 피하기 위해 `atoms::domain`에는 새 type을 추가하지 않는다.
- geometry 모듈에는 VTK, ImGui, `AtomsSceneRuntime` include를 두지 않는다.

완료 기준:

- geometry 파일만 단독으로 읽어도 plane 계산 규칙을 이해할 수 있다.
- VTK actor 생성 코드가 geometry 모듈에 섞이지 않는다.

### LP-2. VTK Lattice Plane session 추가

새 파일:

- `src/utilities/lattice_plane/vtk_lattice_plane_session.h`
- `src/utilities/lattice_plane/vtk_lattice_plane_session.cpp`

서비스 버전 대응:

- 기존 `atoms::infrastructure::LatticePlaneRenderer`를 `utilities::lattice_plane::VtkLatticePlaneSession`으로 이식한다.

주요 public API:

```cpp
class VtkLatticePlaneSession {
public:
    explicit VtkLatticePlaneSession(viewer::infrastructure::IVtkSceneGateway& sceneGateway);
    ~VtkLatticePlaneSession();

    void SetCellMatrix(const float matrix[3][3]);
    void ClearCell();
    void SetSettings(const LatticePlaneSettings& settings);
    void SetVisible(bool visible);
    void SetSuppressed(bool suppressed);
    void Clear();

    const LatticePlaneSettings& Settings() const;
    bool HasCell() const;
    bool IsSuppressed() const;
};
```

구현 지침:

- actor 추가는 `m_sceneGateway.AddActor(actor, false)`를 사용한다.
- actor 제거는 `m_sceneGateway.RemoveActor(actor)`를 사용한다.
- render 요청은 `m_sceneGateway.RequestRender()`를 사용한다.
- `VtkViewer::Instance()` include를 넣지 않는다.
- plane actor는 pickable false로 유지한다.
- crystal vector arrow와 tick actor도 pickable false로 유지한다.
- actor를 만들기 전에 기존 actor를 제거해 stale actor가 남지 않게 한다.
- `SetSuppressed(true)`는 actor를 scene에서 제거하지만 settings는 보존한다.

완료 기준:

- session destructor 또는 `Clear()`에서 plane/vector/tick actor가 모두 제거된다.
- unit cell matrix가 바뀌면 geometry가 새 cell에 맞춰 재생성된다.
- BZ suppression 후 restore 시 마지막 settings로 다시 표시된다.

### LP-3. Lattice Plane UI 추가

새 파일:

- `src/ui/utilities/lattice_plane_ui.h`
- `src/ui/utilities/lattice_plane_ui.cpp`

서비스 버전 대응:

- 기존 `atoms::ui::LatticePlaneUI`를 `ui::utilities::LatticePlaneUI`로 이식한다.

권장 생성자:

```cpp
class LatticePlaneUI {
public:
    explicit LatticePlaneUI(AtomsSceneRuntime* parent);
    void render();
};
```

UI 동작:

- parent가 없으면 disabled/error text를 표시한다.
- unit cell이 없으면 `Show Plane`을 false로 만들고 session cell을 clear한다.
- BZ mode 중이면 hidden 안내 text를 표시한다.
- `Show Plane` checkbox를 제공한다.
- `Show crystal vectors` checkbox를 제공한다.
- `In-Cell`과 `a-b-c` type toggle button을 제공한다.
- `a-b-c`가 허용되지 않는 Miller index에서는 type toggle을 disabled 처리한다.
- `h`, `k`, `l` slider는 0에서 6 범위를 사용한다.
- `h=k=l=0`은 마지막 valid index로 되돌린다.
- distance slider는 현재 Miller index에 따른 min/max를 사용한다.
- distance input은 Enter로 직접 입력 모드에 들어갈 수 있게 기존 동작을 보존한다.
- color와 transparency control을 제공한다.
- reset button은 default settings로 되돌리고 session에 반영한다.

완료 기준:

- UI는 VTK actor를 직접 만들지 않고 session 또는 runtime API를 통해 settings만 반영한다.
- `Data > Plane` slice UI와 label, window title이 충돌하지 않는다.

### LP-4. AtomsSceneRuntime에 session과 UI 연결

수정 파일:

- `src/atoms/infrastructure/atoms_scene_runtime.h`
- `src/atoms/infrastructure/atoms_scene_runtime.cpp`

추가 forward declaration:

- `namespace ui::utilities { class LatticePlaneUI; }`
- `namespace utilities::lattice_plane { class VtkLatticePlaneSession; }`

추가 멤버:

```cpp
std::unique_ptr<utilities::lattice_plane::VtkLatticePlaneSession> m_latticePlaneSession;
std::unique_ptr<ui::utilities::LatticePlaneUI> m_latticePlaneUI;
```

추가 public 또는 gateway용 API:

```cpp
void RenderLatticePlaneWindow(bool* openWindow = nullptr);
bool HasLatticePlaneCell() const;
utilities::lattice_plane::VtkLatticePlaneSession* latticePlaneSession() noexcept;
const utilities::lattice_plane::VtkLatticePlaneSession* latticePlaneSession() const noexcept;
void setLatticePlaneSuppressedByBZ(bool suppressed);
void syncLatticePlaneCellState();
```

생성자:

- `viewer::infrastructure::DefaultVtkSceneGateway()`를 사용해 `m_latticePlaneSession`을 생성한다.
- `m_latticePlaneUI`를 생성한다.

소멸자:

- measurement/selection overlay cleanup 흐름 근처에서 `m_latticePlaneSession->Clear()`를 호출한다.

window render:

- title은 정확히 `Lattice Plane`으로 한다.
- 최초 크기는 서비스 버전과 같은 `420 x 320` 또는 현재 utilities window 관례에 맞춘 유사 크기로 둔다.

cell sync:

- `createUnitCell()` 마지막에 `syncLatticePlaneCellState()`를 호출한다.
- `clearUnitCell()` 마지막에 session cell을 clear한다.
- `cellInfo.hasCell = false`를 직접 설정하는 경로는 가능하면 `clearUnitCell()`로 통합한다.
- 통합이 위험한 경로는 최소 변경으로 `m_latticePlaneSession->ClearCell()`만 추가한다.

직접 확인할 clear 경로:

- `AtomsSceneRuntime::~AtomsSceneRuntime()`
- 전체 structure reset 경로
- `clearUnitCell()`
- structure 삭제로 current structure가 사라지는 경로
- unassigned unit cell clear 경로
- import 실패 또는 replace rollback 중 unit cell이 제거되는 경로

완료 기준:

- unit cell 생성, 변경, 삭제가 plane session에 누락 없이 반영된다.
- current structure가 없는 상태에서 stale plane actor가 남지 않는다.

### LP-5. WindowState, Focus, persistence 연결

수정 파일:

- `src/windows/domain/window_id.h`
- `src/windows/domain/window_state.h`
- `src/windows/application/focus_service.h`
- `src/windows/application/focus_service.cpp`
- `src/windows/application/window_visibility_store.cpp`

추가 사항:

- `WindowId::LatticePlane`
- `WindowState::latticePlane`
- `ResetToDefaultVisibility()`에서 `latticePlane = false`
- `IsVisible()`과 `SetVisible()` switch case 추가
- `FocusTarget::LatticePlane`
- `FocusService::WindowTitle(WindowId::LatticePlane)`은 `Lattice Plane`
- `FocusService::WindowTitle(FocusTarget::LatticePlane)` 추가
- `FocusService::IsTargetVisible()` 추가
- `WindowVisibilityStore::Save()`에 `lattice_plane_window`
- `WindowVisibilityStore::Load()`에 `lattice_plane_window`

legacy group 정책:

- `latticePlane`은 `AnyBuilderWindowVisible()`에 포함하지 않는다.
- `latticePlane`은 `AnyDataWindowVisible()`에 포함하지 않는다.
- 서비스 버전에서도 별도 `lattice_plane_window` key였으므로 독립 window로 유지한다.

완료 기준:

- 앱 재시작 후 `lattice_plane_window=1`이면 Lattice Plane window가 복원된다.
- legacy `crystal_builder`, `advanced_view` key만 켰을 때 Lattice Plane이 덩달아 열리지 않는다.

### LP-6. Main menu와 App shell 연결

수정 파일:

- `src/utilities/application/utilities_menu_request.h`
- `src/ui/utilities/utilities_menu_mapper.cpp`
- `src/ui/utilities/utilities_menu_mapper.h`
- `src/ui/menu/main_menu_bar.cpp`
- `src/ui/menu/main_menu_bar.h`
- `src/ui/app_shell/app_runtime.h`
- `src/ui/app_shell/app_runtime.cpp`
- `src/ui/app_shell/layout_preset_shell.cpp`

작업:

- `UtilitiesMenuRequest::LatticePlane` 추가
- `UtilitiesMenuLabel(LatticePlane)`은 `Lattice Plane`
- `RenderUtilitiesMenu()`에서 Brillouin Zone과 Lattice Plane을 모두 표시한다.
- `RenderWindowsMenu()`에 `Lattice Plane` toggle을 추가한다.
- `App::renderImGuiWindows()`에서 `m_WindowState.latticePlane`이면 `UtilitiesActions::RenderLatticePlaneWindow()`를 호출한다.
- 필요하면 `App::FocusLatticePlaneWindow()` static wrapper를 추가한다.
- `LayoutPresetShell::ApplyDefaultFloating`, `ApplyDockRight`, `ApplyDockBottom`, `ApplyResetDocking`에서 `latticePlane` 기본값을 명시한다.
- `DockLeftPanelWindows()`에는 선택 사항으로 추가한다. 기본 권장안은 Brillouin Zone Plot과 같은 Utilities 계열이므로 left panel dock 후보에 포함한다.

완료 기준:

- `Utilities > Lattice Plane` 메뉴 클릭 시 window open 및 focus가 동작한다.
- `Windows > Lattice Plane` toggle만으로도 창을 열고 닫을 수 있다.
- layout reset 후 visibility 기본값이 예측 가능하다.

### LP-7. Utilities action, controller, gateway 연결

수정 파일:

- `src/utilities/application/utilities_actions.h`
- `src/utilities/application/utilities_actions.cpp`
- `src/utilities/application/utilities_window_controller.h`
- `src/utilities/application/utilities_window_controller.cpp`
- `src/utilities/application/utilities_gateway_factory.h`
- `src/utilities/brillouin_zone/utilities_gateway_factory.cpp`
- `src/utilities/brillouin_zone/atoms_scene_utilities_gateway.h`
- `src/utilities/brillouin_zone/atoms_scene_utilities_gateway.cpp`

작업:

- `UtilitiesActions::OpenUtilitiesMenu()`에 `LatticePlane` case 추가
- `UtilitiesActions::RenderLatticePlaneWindow(bool* openWindow)` 추가
- `UtilitiesWindowController::RenderLatticePlane(...)` 추가
- Lattice Plane window render용 application port를 추가할지 결정한다.
  - 최소 변경안: 기존 `BrillouinZoneSceneGateway`에 Lattice Plane render를 섞지 않고 `UtilitiesSceneGateway` 같은 별도 port를 만든다.
  - 실용 변경안: `AtomsSceneUtilitiesGateway`에 직접 `RenderLatticePlaneWindow()`를 추가하고 `UtilitiesWindowController`가 그 port를 받는다.
- 현재 gateway가 이미 Utilities 집합 adapter 역할을 하므로, 새 별도 interface 이름은 `UtilitiesSceneGateway`를 권장한다.

권장 port:

```cpp
class UtilitiesSceneGateway {
public:
    virtual ~UtilitiesSceneGateway() = default;
    virtual void RenderLatticePlaneWindow(bool* openWindow) = 0;
};
```

factory:

- `DefaultUtilitiesSceneGateway()`를 추가하고 `AtomsSceneUtilitiesGateway` singleton을 반환한다.

완료 기준:

- application layer는 `AtomsSceneRuntime` concrete header를 직접 알지 않는다.
- App shell은 `UtilitiesActions`만 호출한다.

### LP-8. BZ mode suppression에 Lattice Plane 포함

수정 파일:

- `src/utilities/application/brillouin_zone_visibility_gateway.h`
- `src/utilities/application/brillouin_zone_service.cpp`
- `src/utilities/brillouin_zone/atoms_scene_utilities_gateway.h`
- `src/utilities/brillouin_zone/atoms_scene_utilities_gateway.cpp`
- `src/atoms/infrastructure/atoms_scene_runtime.*`

작업:

- `BrillouinZoneVisibilityGateway`에 다음 메서드 추가:

```cpp
virtual void SetLatticePlaneSuppressedForBZ(bool suppressed) = 0;
```

- `BrillouinZoneService::EnterMode()`에서 Data/Measurement suppress와 함께 Lattice Plane suppress를 수행한다.
- BZ 진입 실패 시 Lattice Plane suppress를 false로 복원한다.
- `BrillouinZoneService::ExitMode()`에서 Lattice Plane suppress를 false로 복원한다.
- `AtomsSceneUtilitiesGateway::SetLatticePlaneSuppressedForBZ()`는 `atomsSceneRuntime().setLatticePlaneSuppressedByBZ(suppressed)`로 위임한다.

권장 순서:

1. Measurement suppress
2. ChargeDensity grid suppress
3. LatticePlane suppress
4. BZ scene mode enter
5. 실패 시 3, 2, 1 역순 복원

완료 기준:

- BZ 진입 전에 보이던 Lattice Plane actor가 BZ mode 중에는 보이지 않는다.
- BZ 진입 실패 후 actor visibility가 복원된다.
- BZ 종료 후 actor visibility가 복원된다.

### LP-9. CMake source list 갱신

수정 파일:

- `CMakeLists.txt`

추가할 항목 예시:

```cmake
  webassembly/src/utilities/lattice_plane/lattice_plane.cpp
  webassembly/src/utilities/lattice_plane/lattice_plane.h
  webassembly/src/utilities/lattice_plane/vtk_lattice_plane_session.cpp
  webassembly/src/utilities/lattice_plane/vtk_lattice_plane_session.h
  webassembly/src/ui/utilities/lattice_plane_ui.cpp
  webassembly/src/ui/utilities/lattice_plane_ui.h
```

위치:

- Utilities/BZ source list 근처에 `utilities/lattice_plane` 항목을 추가한다.
- `ui/utilities` 항목 근처에 `lattice_plane_ui.*`를 추가한다.

완료 기준:

- 새 `.cpp`가 빌드 대상에 포함된다.
- 로컬 실제 파일 경로는 `src/...`이지만 CMake 경로는 기존 관례대로 `webassembly/src/...`이다.

### LP-10. 문서 갱신

수정 후보:

- `docs/project_code_guide_refactored.md`
- `docs/refactoring/transitional_residuals_tracking.md`

필수 여부:

- 기능 코드 이식 PR 또는 작업 묶음 안에서 `project_code_guide_refactored.md`의 Utilities 장을 갱신하는 것을 권장한다.
- 단, 기능 구현과 빌드 안정화가 먼저이며, guide 갱신은 기능 동작 확인 후 수행한다.

갱신 내용:

- Utilities 모듈에 Lattice Plane submodule이 추가되었음을 기록한다.
- `Utilities > Brillouin Zone` 외에 `Utilities > Lattice Plane` 진입 흐름을 추가한다.
- BZ suppression 대상에 Lattice Plane이 포함되었음을 기록한다.

완료 기준:

- 새 기능 위치와 진입 흐름을 문서만 보고도 찾을 수 있다.

## 5. 예상 파일별 변경 목록

### 5.1 신규 파일

- `src/utilities/lattice_plane/lattice_plane.h`
- `src/utilities/lattice_plane/lattice_plane.cpp`
- `src/utilities/lattice_plane/vtk_lattice_plane_session.h`
- `src/utilities/lattice_plane/vtk_lattice_plane_session.cpp`
- `src/ui/utilities/lattice_plane_ui.h`
- `src/ui/utilities/lattice_plane_ui.cpp`

### 5.2 수정 파일

- `CMakeLists.txt`
- `src/atoms/infrastructure/atoms_scene_runtime.h`
- `src/atoms/infrastructure/atoms_scene_runtime.cpp`
- `src/windows/domain/window_id.h`
- `src/windows/domain/window_state.h`
- `src/windows/application/focus_service.h`
- `src/windows/application/focus_service.cpp`
- `src/windows/application/window_visibility_store.cpp`
- `src/utilities/application/utilities_menu_request.h`
- `src/utilities/application/utilities_actions.h`
- `src/utilities/application/utilities_actions.cpp`
- `src/utilities/application/utilities_window_controller.h`
- `src/utilities/application/utilities_window_controller.cpp`
- `src/utilities/application/utilities_gateway_factory.h`
- `src/utilities/application/brillouin_zone_visibility_gateway.h`
- `src/utilities/application/brillouin_zone_service.cpp`
- `src/utilities/brillouin_zone/atoms_scene_utilities_gateway.h`
- `src/utilities/brillouin_zone/atoms_scene_utilities_gateway.cpp`
- `src/utilities/brillouin_zone/utilities_gateway_factory.cpp`
- `src/ui/utilities/utilities_menu_mapper.h`
- `src/ui/utilities/utilities_menu_mapper.cpp`
- `src/ui/menu/main_menu_bar.h`
- `src/ui/menu/main_menu_bar.cpp`
- `src/ui/app_shell/app_runtime.h`
- `src/ui/app_shell/app_runtime.cpp`
- `src/ui/app_shell/layout_preset_shell.cpp`

## 6. 주요 회귀 위험과 대응

| 위험 | 원인 | 대응 |
|---|---|---|
| stale plane actor가 남음 | unit cell clear 경로 누락 | `clearUnitCell()`과 직접 `cellInfo.hasCell=false` 경로를 모두 점검 |
| BZ mode 종료 후 plane이 복원되지 않음 | suppression restore 누락 | `BrillouinZoneService` 실패/종료 branch에서 restore |
| Data `Plane`과 Lattice Plane 혼동 | 메뉴 label이 비슷함 | Data menu label은 그대로 `Plane`, Utilities label은 `Lattice Plane`으로 유지 |
| application layer가 VTK concrete에 다시 결합 | session이 `VtkViewer::Instance()` 직접 호출 | `IVtkSceneGateway` 주입으로 제한 |
| window visibility group 오염 | legacy group key에 포함 | `lattice_plane_window` 독립 key로 저장 |
| CMake 누락 | source list 수동 관리 | LP-9에서 `.cpp/.h` 모두 등록 |
| non-current structure cell 표시 오류 | global cell state와 per-structure cell state 차이 | 기존 `createUnitCell()` 기준 current structure cell만 session에 sync |

## 7. 검증 계획

### 7.1 정적 확인

수정 후 다음 scan을 수행한다.

```powershell
rg -n "LatticePlane|latticePlane|Lattice Plane|lattice_plane" src CMakeLists.txt docs
rg -n "VtkViewer::Instance\\(\\)" src\\utilities\\lattice_plane src\\ui\\utilities\\lattice_plane_ui.cpp
git diff --check
```

기대:

- Lattice Plane 관련 연결점이 의도한 파일에만 나타난다.
- `src/utilities/lattice_plane` session은 `VtkViewer::Instance()`를 직접 호출하지 않는다.
- whitespace error가 없다.

### 7.2 빌드 확인

가능하면 기존 WASM build 경로를 사용한다.

```powershell
cmd /c "build-wasm-windows.bat"
```

또는 프로젝트에서 사용 중인 Docker 기반 build 명령을 사용한다.

완료 기준:

- 신규 include path와 CMake source list 누락 없이 C++ build가 통과한다.

### 7.3 수동 UI smoke

| 시나리오 | 기대 결과 |
|---|---|
| 앱 시작 후 `Utilities > Lattice Plane` 클릭 | Lattice Plane window open 및 focus |
| unit cell 없음 | `No unit cell available` 안내, plane actor 없음 |
| POSCAR 또는 Bravais Lattice로 unit cell 생성 | Show Plane toggle 가능 |
| `Show Plane` ON | plane actor 표시 |
| `h/k/l` 변경 | plane geometry 즉시 갱신 |
| `h=k=l=0` 시도 | 마지막 valid Miller index 유지 또는 invalid 경고 |
| `{100}` 계열 선택 | `a-b-c` type disabled |
| color, transparency 변경 | actor property 갱신 |
| `Show crystal vectors` ON | a/b/c vector와 tick 표시 |
| Reset 클릭 | default settings로 복귀 |
| `Utilities > Brillouin Zone`에서 BZ mode 진입 | Lattice Plane actor 숨김 |
| BZ mode 종료 | Lattice Plane actor 복원 |
| Windows menu toggle | 창 표시 상태 toggle |
| 앱 종료 후 window visibility 저장, 재시작 | `lattice_plane_window` key에 따라 복원 |

### 7.4 회귀 확인

Lattice Plane 이식 후 다음 기존 기능을 간단히 확인한다.

- `Utilities > Brillouin Zone` window open/focus
- BZ `Show BZ Plot`, `Show Crystal`, `Clear BZ`
- Data `Plane` slice viewer open/focus
- Charge Density Viewer open/focus
- Measurement overlay가 BZ mode에서 기존처럼 suppress/restore되는지
- Model Tree visibility와 Layout 1/2/3 reset

## 8. 작업 순서 권장안

1. LP-1 geometry 모듈 추가
2. LP-2 VTK session 추가
3. LP-4 runtime 소유권과 cell sync 연결
4. LP-3 UI 추가
5. LP-5 window/focus/persistence 연결
6. LP-6 menu/app shell 연결
7. LP-7 Utilities facade/gateway 연결
8. LP-8 BZ suppression 연결
9. LP-9 CMake 갱신
10. 정적 scan 및 빌드
11. 수동 UI smoke
12. LP-10 guide 문서 갱신

중간 빌드 권장 지점:

- LP-2 완료 후 compile check
- LP-6 완료 후 compile check
- LP-9 완료 후 full build

## 9. 완료 기준

이식 작업은 다음 조건을 모두 만족할 때 완료로 판단한다.

- `Utilities > Lattice Plane` 메뉴와 `Windows > Lattice Plane` toggle이 동작한다.
- Lattice Plane settings UI가 서비스 버전과 동등한 입력 흐름을 제공한다.
- unit cell 생성, 변경, 삭제에 따라 plane actor가 정확히 생성 또는 제거된다.
- BZ mode 진입/실패/종료에서 Lattice Plane actor visibility가 올바르게 복원된다.
- `lattice_plane_window` visibility persistence가 동작한다.
- CMake source list에 신규 파일이 모두 반영되어 build가 통과한다.
- 기존 Data Plane, BZ Plot, Measurement suppression에 회귀가 없다.
