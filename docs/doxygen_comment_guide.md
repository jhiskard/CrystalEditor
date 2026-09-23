# CrystalViewer Doxygen 주석 작성 가이드

이 문서는 CrystalViewer 코드에 Doxygen 스타일 주석을 작성할 때의 공통 양식과 원칙을 정리한다. 기준은 현재 `src/vtk_viewer.h`, `src/vtk_viewer.cpp`에 적용한 주석 작성 방식이다. `App` 계층 예시는 UI orchestration 문맥에서 참고하되, 기본 원칙은 `VtkViewer`처럼 header가 API 계약을 소유하고 cpp는 구현 전용 설명만 보강하는 방식이다.

## 1. 기본 방향

- 주석은 "코드가 무엇을 하는가"보다 "왜 이 위치, 순서, 책임을 갖는가"를 우선 설명한다.
- 실행 코드는 변경하지 않고 문서화만 수행한다.
- header 파일은 API 계약과 상태 의미를 설명하는 기준 위치로 둔다.
- cpp 파일은 구현 파일에만 존재하는 helper, anonymous namespace 요소, 조건부 compile block, 구현상 주의점만 설명한다.
- header에 선언된 멤버 함수는 header 선언부에서 문서화하고, cpp 구현부에는 같은 `@brief`, `@param`, `@return`, `@details`를 반복하지 않는다.
- header에 이미 충분한 Doxygen 주석이 있으면 cpp 구현부에 단순 `/** @copydoc ... */` 한 줄을 추가하지 않는다.
- IDE hover에서 header 선언부의 Doxygen 내용이 자연스럽게 보이도록 중복 주석을 피한다.
- cpp 함수 본문 안의 일반 `//` 주석은 복잡한 분기, 좌표계 변환, VTK/OpenGL/WebAssembly 제약, 임시 상태 저장/복원처럼 구현을 읽는 데 필요한 경우에만 유지한다.
- 새 창, 새 상태, 새 메뉴를 추가할 때는 flag, menu item, save/load key, render 분기, focus, layout preset을 함께 추적하도록 주석에 남긴다.

## 2. 파일별 역할 분담

### 2.1 Header 파일

Header 파일에는 클래스, enum, public/private 함수, 주요 상태 변수의 의미를 Doxygen으로 작성한다.

권장 작성 대상:

- `@file` 파일 주석
- class/struct/enum 주석
- public API 주석
- private helper 선언 주석
- 주요 member variable 주석
- 상태 변수 그룹 주석

Header 주석은 다음 질문에 답해야 한다.

```text
1. 이 API가 어떤 책임을 갖는가?
2. 호출 전제와 호출 후 상태 변화는 무엇인가?
3. 어떤 모듈로 제어권을 위임하는가?
4. 변경 시 함께 수정해야 할 상태나 파일은 무엇인가?
```

`VtkViewer`처럼 상태가 많은 singleton header에서는 public API뿐 아니라 private helper 선언도 문서화한다. 구현 함수가 private이더라도 호출 순서, 좌표계, renderer layer, dirty flag처럼 class 내부 계약을 표현한다면 header 쪽에 둔다. 멤버 변수는 `/// @name ...` 그룹과 `///<` trailing 주석으로 묶어, 상태가 어떤 render 경로와 연결되는지 한 줄로 설명한다.

### 2.2 Cpp 파일

Cpp 파일에는 header에 없는 구현 전용 정보만 작성한다.

권장 작성 대상:

- `@file` 파일 주석
- anonymous namespace의 상수, helper 함수, helper struct
- 조건부 compile block
- 특정 구현 순서가 중요한 부분
- header에 드러나지 않는 저장/복원 format 또는 fallback 규칙

`VtkViewer` 계층에서는 cpp 파일에 다음 정도만 Doxygen으로 남긴다.

- `@file` 주석: 이 구현 파일이 WebGL framebuffer, VTK render window, ImGui Viewer window를 어떻게 잇는지 설명한다.
- anonymous namespace helper: `isWheelInteractionLodHoldActive()`, `flipRgbaRows()`, `normalize3()`처럼 header에 선언되지 않은 local 함수.
- 구현 전용 helper: `AlignCameraToAxisImpl()`처럼 header API가 아니면서 camera 정렬의 핵심 규칙을 담는 함수.

반대로 `VtkViewer::Render()`, `VtkViewer::RequestRender()`, `VtkViewer::CaptureActorImage()`처럼 header에 선언과 Doxygen이 있는 멤버 함수 구현부에는 별도의 Doxygen block을 붙이지 않는다. 구현상 꼭 필요한 설명은 함수 내부의 짧은 `//` 주석으로 둔다.

피해야 할 작성 방식:

```cpp
/** @copydoc VtkViewer::Render */
void VtkViewer::Render(bool* openWindow) {
    ...
}
```

위처럼 header에 이미 주석이 있는 함수 구현부에 `@copydoc`만 붙이는 방식은 사용하지 않는다. 별도로 언급해야 할 구현상 주의점이 없다면 cpp에는 주석을 추가하지 않는다.

### 2.3 진입점 파일

`main.cpp`처럼 Doxygen API 문서보다 실행 흐름 이해가 중요한 파일은 일반 `//` 라인/블록 주석을 사용할 수 있다.

권장 설명 대상:

- 런타임 부트스트랩 순서
- singleton 초기화 순서
- GLFW/ImGui/Emscripten 초기화 순서
- main loop에서 제어권을 위임하는 대상
- build target별 조건부 동작

## 3. Doxygen 기본 양식

가장 일반적인 함수 주석 양식은 다음과 같다.

```cpp
/**
 * @brief 한 줄 요약.
 *
 * @details 역할, 실행 흐름, 위임 대상, 상태 변경을 설명한다.
 *
 * @param[in] name 입력 의미.
 * @param[out] name 출력 의미.
 * @return 반환값 의미.
 *
 * @pre 호출 전제.
 * @post 호출 후 상태.
 *
 * @note 보존해야 할 설계 의도나 호환성.
 * @warning 변경 시 같이 봐야 할 파일, 상태, 실행 경로.
 * @see 관련 함수 또는 위임 대상.
 */
```

항상 모든 tag를 채울 필요는 없다. 의미가 있는 tag만 사용한다.

## 4. 파일 주석 양식

```cpp
/**
 * @file vtk_viewer.h
 * @brief ImGui Viewer 창과 VTK/WebAssembly 렌더 surface를 관리하는 VtkViewer singleton을 선언한다.
 *
 * @details VtkViewer는 VTK renderer/render window/interactor와 ImGui::Image에 표시할
 * framebuffer color texture를 함께 관리한다. Mesh, Atoms, measurement, charge density 계층은
 * actor/volume을 생성해 VtkViewer에 등록하고, VtkViewer는 camera, framebuffer resize,
 * interaction LOD, render scheduling을 담당한다.
 *
 * @warning 렌더링 흐름을 수정할 때는 RequestRender(), framebuffer resize, camera state,
 * interaction LOD, VTK/ImGui 좌표 변환을 함께 확인해야 한다.
 */
```

Cpp 파일의 `@file` 주석은 API 계약을 다시 쓰지 않고 구현 파일의 연결 역할을 설명한다.

```cpp
/**
 * @file vtk_viewer.cpp
 * @brief VtkViewer singleton의 VTK/WebGL framebuffer, ImGui Viewer window, camera/input 처리를 구현한다.
 *
 * @details App frame loop에서 호출되는 Viewer 렌더링의 실제 구현부이다. VTK render window를
 * WebGL framebuffer와 color texture에 연결하고, ImGui::Image로 표시할 texture를 갱신한다.
 * 헤더에는 public/private API 계약을 기록하고, 이 파일에는 anonymous namespace helper와 구현상
 * 주의가 필요한 내부 흐름만 별도로 설명한다.
 */
```

파일 주석에는 다음을 적는다.

- 파일의 프로젝트 내 위치와 책임
- 직접 관리하는 상태
- 다른 모듈로 위임하는 책임
- 분석 또는 변경 시 먼저 봐야 할 흐름

## 5. 클래스 주석 양식

```cpp
/**
 * @brief CrystalViewer의 VTK scene과 Viewer window를 총괄하는 singleton.
 *
 * @details App::renderImGuiWindows()에서 매 프레임 Render()가 호출되며, m_RenderDirty가
 * 설정되었거나 interaction LOD가 활성화되어 있을 때만 실제 VTK render를 수행한다.
 * renderer layer 0은 기본 3D scene, layer 1은 measurement overlay actor에 사용한다.
 *
 * @note 구조 파일 파싱, domain 상태 계산, VTK geometry 생성은 VtkViewer의 책임이 아니다.
 * @warning 새 렌더링 prop 종류나 camera 조작을 추가하면 renderer layer 선택, render dirty flag,
 * actor 제거 경로, camera clipping range 갱신을 함께 점검한다.
 */
class VtkViewer {
```

클래스 주석에는 다음을 포함한다.

- 클래스의 계층상 책임
- 직접 소유하는 상태의 종류
- 직접 하지 않고 위임하는 기능
- 새 기능 추가 시 주의할 경계

## 6. Enum 주석 양식

```cpp
/**
 * @brief UI font scale preset.
 *
 * @details localStorage의 App-FontSize 값과 연결되며, setFontSizePreset()에서
 * 실제 ImGui font scale로 변환된다.
 */
enum class FontSizePreset {
    Small = 0,   ///< 작은 UI scale.
    Medium = 1, ///< 기본 UI scale.
    Large = 2   ///< 큰 UI scale.
};
```

Enum 주석에는 저장값, UI 선택값, switch 분기와 연결되는 계약을 설명한다.

## 7. 함수 주석 양식

### 7.1 Public API

```cpp
/**
 * @brief Viewer ImGui window를 그리고 필요한 경우 VTK scene을 갱신한다.
 *
 * @param[in,out] openWindow ImGui window 열림 상태 포인터. nullptr이면 닫기 버튼 상태를
 * 외부로 전달하지 않는다.
 *
 * @details App frame 루프에서 호출되며, render dirty 또는 interaction LOD 상태일 때
 * VTK render window를 갱신하고 color texture를 ImGui::Image로 표시한다.
 *
 * @pre ImGui::NewFrame() 이후이고 WebGL context와 VTK render window가 초기화되어 있어야 한다.
 * @post 필요 시 m_RenderDirty가 false가 되고, hover/selection/toolbar 상호작용이 AtomsTemplate
 * 또는 Toolbar로 위임된다.
 */
void Render(bool* openWindow);
```

Public API는 호출자가 알아야 하는 계약을 우선한다.

### 7.2 Static wrapper

```cpp
/**
 * @brief 전역 App singleton의 color style을 변경한다.
 *
 * @param[in] style 적용할 색상 preset.
 * @post m_ColorStyle이 갱신되고 브라우저 localStorage에 저장된다.
 * @see setColorStyle()
 */
static void SetColorStyle(ColorStyle style) { Instance().setColorStyle(style); }
```

Static wrapper는 실제 구현 함수와 어떤 singleton 상태를 바꾸는지 연결한다. `VtkViewer`처럼 static wrapper가 없는 class에는 이 양식을 억지로 추가하지 않는다.

### 7.3 Private helper

```cpp
/**
 * @brief Viewer content 크기 변화에 맞추어 framebuffer와 VTK interactor size를 재설정한다.
 *
 * @param[in] width 새 framebuffer width.
 * @param[in] height 새 framebuffer height.
 *
 * @post framebuffer가 재생성되고 render가 예약된다.
 */
void resizeFramebuffer(int32_t width, int32_t height);
```

Private helper는 내부 상태 변화, 호출 순서, 변경 시 같이 봐야 할 경로를 설명한다.

### 7.4 Anonymous namespace helper

```cpp
/**
 * @brief glReadPixels로 읽은 RGBA buffer를 top-left origin image로 뒤집는다.
 */
void flipRgbaRows(std::vector<uint8_t>& pixels, int width, int height);
```

Anonymous namespace helper는 header에 선언되지 않으므로 cpp에서 직접 문서화한다. `VtkViewer`처럼 helper 이름과 인자가 충분히 자명하면 `@brief`만 남기고 `@param`을 생략해도 된다. 호출 계약이 외부 API가 아니기 때문이다.

## 8. 변수와 상태 그룹 양식

상태 변수가 많으면 Doxygen group을 사용한다.

```cpp
/// @name Viewer window layout state
/// @{
bool m_FirstRender = true;           ///< 첫 Render()에서 기본 Viewer window 위치/크기를 적용할지 여부.
bool m_RequestInitialLayout = false; ///< 다음 Render()에서 기본 Viewer layout을 강제 적용할지 여부.
bool m_RenderDirty = true;           ///< true이면 다음 Render()에서 VTK scene을 다시 렌더링한다.
/// @}
```

권장 그룹 예시:

- `Viewer window layout state`
- `VTK scene and WebGL resources`
- `Camera and input state`
- `Interaction LOD state`
- `Performance overlay state`
- `Drag selection state`

변수 주석에는 다음을 적는다.

- 값의 의미
- 수명 또는 소유권
- 어떤 render 호출, renderer layer, framebuffer, camera, 입력 처리, 저장/복원 경로와 연결되는지

## 9. 조건부 Compile Block 주석

build target별로 동작이 달라지는 블록에는 반드시 이유를 적는다.

```cpp
// VSCode/WebView는 일반 브라우저 workbench보다 canvas 영역이 좁게 쓰이는 경우가 많다.
// 따라서 extension 빌드에서는 기본 UI scale을 Small로 시작하고,
// 일반 web 빌드에서는 기존 workbench 가독성을 위해 Large를 기본값으로 둔다.
#if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
```

조건부 block 주석에는 다음을 포함한다.

- 어떤 build target을 위한 분기인가?
- 일반 web 빌드와 어떤 차이가 있는가?
- export, file import, resize, localStorage, API bridge처럼 외부 환경과 연결되는 부분은 무엇인가?

## 10. 순서와 배치 원칙

- Header 파일은 public/private API 구조와 기존 접근 수준을 우선한다.
- Cpp 파일의 구현 순서는 호출 흐름을 우선할 수 있다.
- 호출 흐름 중심 정렬 예시:

```text
VtkViewer::Render()
-> resizeFramebuffer()
-> processEvents()
-> VTK render window 갱신
-> Toolbar::Render()
-> renderPerformanceOverlay()
```

- 단, 순서 변경은 함수 본문을 수정하지 않는 블록 이동으로 제한한다.
- 접근 수준을 바꾸기 위해 header 구조를 과도하게 쪼개지 않는다.

## 11. 계층별 주석 작성 체크리스트

### 11.1 App 계층

`App`에 새 UI 기능을 추가할 때는 다음 항목을 함께 확인한다.

- `app.h`에 `m_bShow...` flag를 추가했는가?
- `renderDockSpaceAndMenu()`에 menu item과 flag 변경을 추가했는가?
- `renderImGuiWindows()`에 실제 Render 호출을 연결했는가?
- window visibility 저장/복원이 필요하면 `SaveImGuiIniFile()`과 `LoadImGuiIniFile()`에 key를 추가했는가?
- focus 이동이 필요하면 `FocusTarget`과 `requestFocus()` 처리에 추가했는가?
- layout preset에 포함되어야 하면 DockBuilder dock window 목록과 초기 표시 상태를 함께 수정했는가?
- 실제 도메인 계산이나 파일 파싱 로직을 App에 넣지 않고 담당 모듈로 위임했는가?

### 11.2 VtkViewer 계층

`VtkViewer` 또는 유사한 렌더링 infrastructure를 수정할 때는 다음 항목을 함께 확인한다.

- 새 public API는 header 선언부에 `@brief`, 필요한 `@param`, `@return`, `@pre`, `@post`, `@warning`을 작성했는가?
- cpp 구현부에는 header와 같은 함수 설명을 반복하지 않고, anonymous namespace helper나 구현 전용 helper만 Doxygen으로 설명했는가?
- actor, actor2D, volume 추가/제거 API는 기본 renderer와 measurement overlay renderer 중 어느 layer를 쓰는지 드러나는가?
- scene, camera, projection, visibility, framebuffer 상태를 바꾸는 경로에서 `RequestRender()` 필요 여부를 설명했는가?
- framebuffer resize나 capture 흐름은 WebGL framebuffer, VTK render window size, ImGui texture, canvas/CSS size, interactor size의 관계를 함께 추적하는가?
- camera 정렬, keyboard 회전, orientation widget callback은 `m_CameraDirection`, view-up, clipping range 갱신을 함께 언급하는가?
- interaction LOD는 원본 volume 품질 저장, wheel hold 시간, restore 지연 조건, `m_InteractionLodActive` 상태를 함께 설명하는가?
- image capture처럼 visibility, camera, background를 임시 변경하는 함수는 모든 상태가 복원되어야 한다는 `@warning`을 header에 남겼는가?
- 좌표계 변환처럼 함수 내부 흐름을 이해해야 하는 부분은 짧은 `//` 주석을 유지하고, Doxygen 함수 주석으로 중복 승격하지 않았는가?

## 12. 피해야 할 주석

다음 유형의 주석은 피한다.

```cpp
// 값을 설정한다.
value = newValue;
```

코드만 봐도 알 수 있는 설명은 남기지 않는다.

```cpp
/** @copydoc VtkViewer::Render */
void VtkViewer::Render(bool* openWindow) {
    ...
}
```

Header에 이미 설명이 있고 cpp에서 별도 구현상 주의점이 없다면 단순 `@copydoc`만 추가하지 않는다.

```cpp
// TODO: 나중에 수정
```

막연한 TODO 대신 무엇을 바꾸어야 하는지, 어떤 상태나 파일을 함께 봐야 하는지 적는다.
