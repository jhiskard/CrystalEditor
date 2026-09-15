/**
 * @file vtk_viewer_runtime_adapter.h
 * @brief ImGui Viewer 창과 VTK/WebAssembly 렌더 surface를 관리하는 VtkViewer singleton을 선언한다.
 *
 * @details VtkViewer는 VTK renderer/render window/interactor와 ViewerWindow UI wrapper에 표시할
 * OpenGL color texture를 직접 소유한다. Mesh, Atoms infrastructure, Viewer UI, App은 이
 * 클래스의 actor/volume 등록 API, camera API, render 요청 API를 통해 화면 갱신을 연결한다.
 * 실제 mesh/atom 데이터 생성, 파일 파싱, viewer UI button 구성은 각 모듈에 위임한다.
 *
 * @warning 렌더링 흐름을 수정할 때는 RequestRender(), framebuffer resize, camera state,
 * MouseInteractorStyle의 interaction LOD, WebGL resource lifetime을 함께 확인해야 한다.
 */
#pragma once

#include "imgui.h"
#include "imgui_internal.h"
#include "macro/singleton_macro.h"
#include "viewer/infrastructure/mouse_interactor_style.h"
#include "enum/viewer_enums.h"
#include "viewer/infrastructure/vtk_scene_gateway.h"

// Standard library
#include <array>
#include <chrono>
#include <cstdint>
#include <unordered_map>
#include <vector>

// VTK
#include <vtkRenderer.h>
#include <vtkWebAssemblyOpenGLRenderWindow.h>
#include <vtkWebAssemblyRenderWindowInteractor.h>
#include <vtkCellPicker.h>

// class vtkAxesActor;
// class vtkOrientationMarkerWidget;
class vtkActor;
class vtkCamera;
class vtkCameraOrientationWidget;
class vtkVolume;


/**
 * @brief CrystalViewer의 VTK scene과 Viewer window를 총괄하는 singleton.
 *
 * @details App::renderImGuiWindows()에서 매 프레임 Render()가 호출되며, m_RenderDirty가
 * 설정된 경우에만 실제 VTK render window를 다시 렌더링한다. Mesh/Atoms 계층은 AddActor(),
 * AddActor2D(), AddVolume(), Remove...() 계열 함수로 VTK prop을 등록하고, property 변경
 * 뒤에는 RequestRender()로 다음 프레임 갱신을 예약한다.
 *
 * @note 구조 파일 파싱, domain 상태 계산, VTK geometry 생성은 VtkViewer의 책임이 아니다.
 * @warning 새 렌더링 prop 종류나 camera 조작을 추가하면 renderer layer 선택, render dirty flag,
 * viewer UI 호출 경로, viewer_enums.h의 camera/projection 계약을 함께 점검한다.
 */
class VtkViewer {
    DECLARE_SINGLETON(VtkViewer)

public:
    /**
     * @brief Viewer ImGui window를 그리고 필요한 경우 VTK scene을 갱신한다.
     *
     * @param[in,out] openWindow ImGui window 열림 상태 포인터. nullptr이면 닫기 버튼 상태를
     * 외부에서 추적하지 않는다.
     *
     * @details App frame 루프에서 호출되며, render dirty 또는 interaction LOD 상태일 때
     * m_RenderWindow->Render() 결과를 framebuffer color texture로 갱신한 뒤 ViewerWindow UI wrapper로
     * 표시한다. 같은 frame에서 Viewer UI, measurement overlay, picking, drag selection,
     * performance overlay도 처리한다.
     *
     * @pre ImGui::NewFrame() 이후이고 WebGL context와 VTK render window가 초기화되어 있어야 한다.
     * @post 필요 시 m_RenderDirty가 false가 되고, hover/selection/viewer UI 상호작용이 AtomsSceneRuntime
     * 또는 MeshManager 쪽 상태 변경으로 이어질 수 있다.
     */
    void Render(bool* openWindow = nullptr);

    /**
     * @brief Viewer background gradient 색상 변경 modal popup을 렌더링한다.
     *
     * @param[in,out] openWindow popup 표시 여부.
     * @post 색상이 변경되면 renderer background와 localStorage 값이 갱신되고 RequestRender()가 호출된다.
     */
    void RenderBgColorPopup(bool* openWindow = nullptr);

    /**
     * @brief 다음 Viewer 렌더링에서 기본 위치와 크기를 다시 적용하도록 요청한다.
     *
     * @post m_RequestInitialLayout이 true로 설정된다.
     */
    void RequestInitialLayout();

    /**
     * @brief App layout reset 경로에서 Viewer window 위치와 크기를 몇 frame 동안 강제 적용한다.
     *
     * @param[in] pos 적용할 ImGui window 위치.
     * @param[in] size 적용할 ImGui window 크기.
     * @param[in] frames 강제 배치를 유지할 frame 수.
     *
     * @post 기존 docking 연결을 해제하고 m_HasForcedWindowLayout 상태를 설정한다.
     */
    void RequestForcedWindowLayout(const ImVec2& pos, const ImVec2& size, int frames = 1);

    /**
     * @brief 현재 VTK scene camera를 기본 구도로 reset한다.
     *
     * @post camera clipping range와 m_CameraDirection이 갱신되고 RequestRender()가 호출된다.
     */
    void ResetView();

    /**
     * @brief 현재 visible prop bounds에 맞추어 camera를 fit한다.
     *
     * @post visible prop이 있으면 camera가 재배치되고 render가 예약된다.
     */
    void FitViewToVisibleProps();

    /**
     * @brief real-space unit cell의 a1/a2/a3 축 방향으로 camera를 정렬한다.
     *
     * @param[in] axisIndex 정렬할 cell axis index. 0=a1, 1=a2, 2=a3.
     *
     * @pre atoms::domain::hasUnitCell()이 true여야 한다.
     * @post 정렬에 성공하면 m_CameraDirection은 NOT_ALIGNED가 되고 render가 예약된다.
     */
    void AlignCameraToCellAxis(int axisIndex);

    /**
     * @brief reciprocal cell의 b1/b2/b3 축 방향으로 camera를 정렬한다.
     *
     * @param[in] axisIndex 정렬할 reciprocal cell axis index. 0=b1, 1=b2, 2=b3.
     *
     * @pre atoms::domain::hasUnitCell()이 true여야 한다.
     * @post 정렬에 성공하면 m_CameraDirection은 NOT_ALIGNED가 되고 render가 예약된다.
     */
    void AlignCameraToIcellAxis(int axisIndex);

    /**
     * @brief VTK scene render 수행 여부를 일시 정지하거나 재개한다.
     *
     * @param[in] paused true이면 실제 VTK render와 event 처리를 멈춘다.
     *
     * @details App progress popup은 파일 로딩 중 viewer가 불필요하게 렌더링되지 않도록 이 API를 사용한다.
     * @post 정지 상태에서 재개될 때 RequestRender()를 호출한다.
     */
    void SetRenderPaused(bool paused);

    /**
     * @brief 현재 VTK render pause 상태를 반환한다.
     *
     * @return true이면 Render()가 VTK render와 input event 처리를 건너뛴다.
     */
    bool IsRenderPaused() const { return m_RenderPaused; }

    /**
     * @brief 다음 Render() 호출에서 VTK scene을 다시 렌더링하도록 dirty flag를 세운다.
     *
     * @post m_RenderDirty가 true가 된다.
     */
    void RequestRender();

    /**
     * @brief Viewer FPS/render time overlay 표시 여부를 변경한다.
     *
     * @param[in] enabled true이면 Viewer 좌상단에 performance overlay를 그린다.
     * @post overlay 상태가 바뀌면 render가 예약된다.
     */
    void SetPerformanceOverlayEnabled(bool enabled);

    /**
     * @brief performance overlay 표시 상태를 반환한다.
     *
     * @return true이면 Render()에서 renderPerformanceOverlay()를 호출한다.
     */
    bool IsPerformanceOverlayEnabled() const { return m_ShowPerformanceOverlay; }

    /**
     * @brief volume interaction 중 임시 저품질 LOD 설정을 적용한다.
     *
     * @details MouseInteractorStyle의 interaction event에서 호출되며, visible volume mesh의 품질과
     * sample distance 설정을 m_InteractionLodStates에 저장한 뒤 낮은 품질로 전환한다.
     *
     * @post 적용 대상 volume이 있으면 m_InteractionLodActive가 true가 된다.
     */
    void BeginInteractionLod();

    /**
     * @brief interaction LOD로 변경한 volume rendering 설정을 원래 값으로 복원한다.
     *
     * @details mouse button이 눌려 있거나 wheel hold 시간이 남아 있으면 복원을 지연한다.
     * @post 복원 완료 시 m_InteractionLodStates가 비워지고 render가 예약된다.
     */
    void EndInteractionLod();

    /**
     * @brief 현재 interaction LOD 적용 여부를 반환한다.
     *
     * @return true이면 Render()가 dirty flag와 무관하게 interaction frame render를 수행한다.
     */
    bool IsInteractionLodActive() const { return m_InteractionLodActive; }

    /**
     * @brief 3D actor를 기본 renderer에 추가한다.
     *
     * @param[in] actor 추가할 VTK actor.
     * @param[in] resetCamera true이면 추가 직후 camera를 reset한다.
     *
     * @post actor가 기본 scene renderer에 등록되고 RequestRender()가 호출된다.
     * @warning actor 소유권과 제거 시점은 호출한 Mesh/Atoms 계층에서 관리해야 한다.
     */
    void AddActor(vtkSmartPointer<vtkActor> actor, bool resetCamera = true);

    /**
     * @brief 3D actor를 지정한 renderer layer에 추가한다.
     *
     * @param[in] actor 추가할 VTK actor.
     * @param[in] layer 추가 대상 scene layer.
     * @param[in] resetCamera true이면 기본 renderer camera를 reset한다.
     *
     * @post actor가 선택된 renderer layer에 등록되고 render가 예약된다.
     */
    void AddActor(
        vtkSmartPointer<vtkActor> actor,
        viewer::infrastructure::VtkSceneLayer layer,
        bool resetCamera = true);

    /**
     * @brief 2D actor를 기본 renderer에 추가한다.
     *
     * @param[in] actor2D 추가할 VTK 2D actor.
     * @param[in] resetCamera true이면 기본 renderer camera를 reset한다.
     *
     * @post actor2D가 기본 renderer에 등록되고 render가 예약된다.
     */
    void AddActor2D(vtkSmartPointer<vtkActor2D> actor2D, bool resetCamera = true);

    /**
     * @brief 2D actor를 지정한 renderer layer에 추가한다.
     *
     * @param[in] actor2D 추가할 VTK 2D actor.
     * @param[in] layer 추가 대상 scene layer.
     * @param[in] resetCamera true이면 기본 renderer camera를 reset한다.
     *
     * @details Phase 10-1 계약 보존: 기존 2D label 동작은 기본 renderer 경로를 유지하고,
     * overlay가 필요한 caller만 일반 layer 선택자를 명시한다.
     */
    void AddActor2D(
        vtkSmartPointer<vtkActor2D> actor2D,
        viewer::infrastructure::VtkSceneLayer layer,
        bool resetCamera = true);

    /**
     * @brief volume rendering prop을 기본 renderer에 추가한다.
     *
     * @param[in] volume 추가할 VTK volume.
     * @param[in] resetCamera true이면 추가 직후 camera를 reset한다.
     *
     * @post volume이 renderer에 등록되고 RequestRender()가 호출된다.
     */
    void AddVolume(vtkSmartPointer<vtkVolume> volume, bool resetCamera = true);

    /**
     * @brief 특정 actor를 현재 framebuffer 기준 RGBA pixel buffer로 캡처한다.
     *
     * @param[in] actor 캡처 대상 actor.
     * @param[out] rgbaPixels bottom-left origin readback을 top-left origin으로 뒤집은 RGBA pixel buffer.
     * @param[out] width 캡처된 image width.
     * @param[out] height 캡처된 image height.
     * @param[in] isolateActor true이면 대상 actor만 보이도록 다른 prop visibility를 임시 변경한다.
     * @param[in] viewDirection 선택적 camera view direction. nullptr이면 현재 camera를 사용한다.
     * @param[in] viewUpHint 선택적 camera up vector 후보.
     * @param[in] backgroundColorRgb 선택적 단색 배경. nullptr이면 현재 renderer background를 사용한다.
     * @return 캡처에 성공하면 true, 필수 renderer/framebuffer/actor 상태가 없으면 false.
     *
     * @warning actor visibility, camera, background를 임시 변경하므로 중간 return을 추가할 때는
     * 복원 누락이 없는지 반드시 확인해야 한다.
     */
    bool CaptureActorImage(vtkActor* actor,
                           std::vector<uint8_t>& rgbaPixels,
                           int& width,
                           int& height,
                           bool isolateActor = true,
                           const double* viewDirection = nullptr,
                           const double* viewUpHint = nullptr,
                           const double* backgroundColorRgb = nullptr);

    /**
     * @brief 기본 renderer의 active camera를 반환한다.
     *
     * @return active camera pointer. renderer가 없으면 nullptr.
     */
    vtkCamera* GetActiveCamera();

    /**
     * @brief 기본 renderer에서 3D actor를 제거하고 render를 예약한다.
     *
     * @param[in] actor 제거할 actor.
     */
    void RemoveActor(vtkSmartPointer<vtkActor> actor);

    /**
     * @brief 지정한 renderer layer에서 3D actor를 제거하고 render를 예약한다.
     *
     * @param[in] actor 제거할 actor.
     * @param[in] layer 제거 대상 scene layer.
     */
    void RemoveActor(vtkSmartPointer<vtkActor> actor, viewer::infrastructure::VtkSceneLayer layer);

    /**
     * @brief 기본 renderer와 overlay renderer 양쪽에서 2D actor 제거를 시도한다.
     *
     * @param[in] actor2D 제거할 2D actor.
     */
    void RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D);

    /**
     * @brief 지정한 renderer layer에서 2D actor를 제거하고 render를 예약한다.
     *
     * @param[in] actor2D 제거할 2D actor.
     * @param[in] layer 제거 대상 scene layer.
     */
    void RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D, viewer::infrastructure::VtkSceneLayer layer);

    /**
     * @brief 기본 renderer에서 volume prop을 제거하고 render를 예약한다.
     *
     * @param[in] volume 제거할 VTK volume.
     */
    void RemoveVolume(vtkSmartPointer<vtkVolume> volume);

    /**
     * @brief active camera의 projection mode를 perspective 또는 parallel로 전환한다.
     *
     * @param[in] mode 적용할 ProjectionMode.
     *
     * @details 전환 전후 apparent zoom이 크게 튀지 않도록 view angle과 parallel scale을 환산한다.
     * @post camera projection mode가 갱신되고 RequestRender()가 호출된다.
     */
    void SetProjectionMode(ProjectionMode mode);

    /**
     * @brief keyboard arrow 회전에 사용할 각도 step을 설정한다.
     *
     * @param[in] stepDeg degree 단위 회전 step. 1도에서 180도 사이 정수값으로 반올림/제한된다.
     */
    void SetArrowRotateStepDeg(float stepDeg);

    /**
     * @brief keyboard arrow 회전에 사용할 현재 각도 step을 반환한다.
     *
     * @return degree 단위 회전 step.
     */
    float GetArrowRotateStepDeg() const { return m_ArrowRotateStepDeg; }
    
private:
    /// @name Viewer window layout state
    /// @{
    bool m_FirstRender = true;              ///< 첫 Render()에서 기본 Viewer window 위치/크기를 적용할지 여부.
    bool m_RequestInitialLayout = false;    ///< 다음 Render()에서 기본 Viewer layout을 강제 적용할지 여부.
    bool m_RenderPaused = false;            ///< progress popup 등에서 VTK render와 event 처리를 멈추는 flag.
    bool m_RenderDirty = true;              ///< true이면 다음 Render()에서 VTK scene을 다시 렌더링한다.
    ImVec2 m_PreferredSize = ImVec2(1280, 960); ///< 초기 Viewer window 선호 크기.
    ImVec2 m_PreferredPos = ImVec2(300, 50);    ///< 초기 Viewer window 선호 위치 후보.
    bool m_HasForcedWindowLayout = false;       ///< App reset layout에서 강제 배치 요청이 대기 중인지 여부.
    ImVec2 m_ForcedWindowPos = ImVec2(0.0f, 0.0f);  ///< 강제 적용할 Viewer window 위치.
    ImVec2 m_ForcedWindowSize = ImVec2(0.0f, 0.0f); ///< 강제 적용할 Viewer window 크기.
    int m_ForcedWindowLayoutFramesRemaining = 0;    ///< 강제 배치를 유지할 남은 frame 수.
    /// @}

    /// @name VTK scene and WebGL resources
    /// @{
    vtkSmartPointer<vtkCellPicker> m_Picker; ///< hover picking과 atom tooltip 갱신에 사용하는 VTK cell picker.
    const char* IMGUI_BGCOLOR_KEY { "VtkViewer-BgColor" };

    vtkSmartPointer<vtkRenderer> m_Renderer; ///< 기본 3D scene renderer.
    vtkSmartPointer<vtkRenderer> m_OverlayRenderer; ///< screen/world overlay용 2번째 layer renderer.
    vtkSmartPointer<vtkWebAssemblyOpenGLRenderWindow> m_RenderWindow; ///< WASM/WebGL 기반 VTK render window.
    vtkSmartPointer<vtkWebAssemblyRenderWindowInteractor> m_Interactor; ///< ImGui mouse/keyboard 입력을 VTK event로 전달하는 interactor.
    vtkSmartPointer<MouseInteractorStyle> m_InteractorStyle; ///< trackball camera와 interaction LOD를 연결하는 interactor style.

    // vtkSmartPointer<vtkAxesActor> m_AxesActor;
    // vtkSmartPointer<vtkOrientationMarkerWidget> m_OrientationMarkerWidget;
    vtkSmartPointer<vtkCameraOrientationWidget> m_CameraOrientationWidget; ///< Viewer 우측 camera orientation widget.

    uint32_t m_Framebuffer { 0 };  ///< VTK render 결과를 받을 OpenGL framebuffer id.
    uint32_t m_ColorTexture { 0 }; ///< ViewerWindow UI wrapper에 전달하는 framebuffer color texture id.
    // uint32_t m_DepthTexture { 0 };
    int32_t m_Width { 960 };  ///< Viewer content region과 framebuffer width.
    int32_t m_Height { 640 }; ///< Viewer content region과 framebuffer height.
    /// @}

    /// @name Camera and input state
    /// @{
    std::array<int32_t, 2> m_MousePosition { 0, 0 }; ///< camera widget click 시작 위치 또는 VTK event 좌표 저장소.
    CameraDirection m_CameraDirection { CameraDirection::ZPLUS_YPLUS }; ///< camera widget/keyboard 회전이 추적하는 현재 축 방향.
    /// @}

    /**
     * @brief 마지막으로 저장한 mouse position을 반환한다.
     *
     * @return m_MousePosition reference.
     */
    const std::array<int32_t, 2>& getMousePosition() const;

    /**
     * @brief 현재 camera direction 상태를 반환한다.
     *
     * @return m_CameraDirection.
     */
    CameraDirection getCameraDirection() const { return m_CameraDirection; }

    /**
     * @brief VTK renderer layer, render window, interactor, picker, background, viewer UI를 초기화한다.
     *
     * @pre WebGL context가 준비된 뒤 VtkViewer singleton이 생성되어야 한다.
     */
    void init();

    /**
     * @brief VTK render window의 display framebuffer에 연결할 OpenGL color texture를 생성한다.
     *
     * @warning VTK SetSize()가 canvas 실제 크기를 바꾸므로 호출 전후 canvas/CSS size 복원이 필요하다.
     */
    void initFramebuffer();

    /**
     * @brief Viewer content 크기 변화에 맞추어 framebuffer와 VTK interactor size를 재설정한다.
     *
     * @param[in] width 새 framebuffer width.
     * @param[in] height 새 framebuffer height.
     *
     * @post framebuffer가 재생성되고 render가 예약된다.
     */
    void resizeFramebuffer(int32_t width, int32_t height);

    /**
     * @brief 현재 framebuffer color buffer를 clear한다.
     *
     * @note 현재 활성 호출 흔적이 낮은 유지보수 후보이다.
     */
    void clearFramebuffer();

    /**
     * @brief VTK interactor style의 interaction event를 LOD 시작/종료로 연결한다.
     */
    void setInteractionCallbacks();

    /**
     * @brief ImGui mouse/keyboard 입력을 VTK interactor event, Atoms selection, drag selection으로 변환한다.
     *
     * @warning 좌표계는 ImGui top-left origin과 VTK bottom-left origin을 오가므로 y 좌표 변환을 함께 확인한다.
     */
    void processEvents();

    /**
     * @brief drag selection 상태를 초기값으로 되돌린다.
     */
    void resetDragSelection();

    /**
     * @brief Viewer local drag selection 사각형을 ImGui draw list에 그린다.
     *
     * @param[in] windowPos Viewer ImGui window 위치.
     * @param[in] viewportPos window 내부 VTK image 시작 위치.
     */
    void renderDragSelectionOverlay(const ImVec2& windowPos, const ImVec2& viewportPos) const;

    /**
     * @brief keyboard arrow 입력으로 active camera를 azimuth/elevation 회전한다.
     *
     * @param[in] azimuthDeg horizontal camera 회전량.
     * @param[in] elevationDeg vertical camera 회전량.
     * @return camera가 있으면 true, renderer/camera가 없으면 false.
     */
    bool RotateCameraByKeyboard(float azimuthDeg, float elevationDeg);

    /**
     * @brief camera orientation widget click/release callback을 설정한다.
     *
     * @details widget handle click을 CameraDirection state와 camera position/up vector 갱신으로 연결한다.
     */
    void setCameraWidgetCallback();

    /**
     * @brief VTK interactor에서 받은 mouse position을 저장한다.
     *
     * @param[in] pos int[2] mouse position pointer.
     */
    void setMousePosition(const int32_t* pos);

    /**
     * @brief 현재 camera direction state를 갱신한다.
     *
     * @param[in] dir 새 camera direction.
     */
    void setCameraDirection(CameraDirection dir) { m_CameraDirection = dir; }

    /**
     * @brief UI/VTK/interaction FPS와 render time 통계를 갱신한다.
     *
     * @param[in] now 현재 steady clock 시각.
     * @param[in] didRender 이번 frame에서 실제 VTK render가 수행되었는지 여부.
     * @param[in] renderMs 이번 VTK render 소요 시간(ms).
     * @param[in] interactionRender interaction LOD frame 여부.
     */
    void updatePerformanceStats(const std::chrono::steady_clock::time_point& now,
        bool didRender,
        float renderMs,
        bool interactionRender);

    /**
     * @brief 고정 길이 circular buffer에 duration sample을 추가한다.
     *
     * @param[in,out] history sample 저장 배열.
     * @param[in,out] head 다음 기록 index.
     * @param[in,out] count 유효 sample 수.
     * @param[in] value 추가할 duration 값.
     */
    void pushDurationSample(std::array<float, 120>& history, int& head, int& count, float value);

    /**
     * @brief duration history에서 avg, p95, max 값을 계산한다.
     *
     * @param[in] history sample 저장 배열.
     * @param[in] count 유효 sample 수.
     * @param[out] avg 평균 duration.
     * @param[out] p95 95 percentile duration.
     * @param[out] maxValue 최대 duration.
     */
    void computeDurationStats(const std::array<float, 120>& history,
        int count,
        float& avg,
        float& p95,
        float& maxValue) const;

    /**
     * @brief Viewer window 위에 performance overlay를 렌더링한다.
     *
     * @param[in] windowPos Viewer ImGui window 위치.
     * @param[in] viewportPos window 내부 VTK image 시작 위치.
     */
    void renderPerformanceOverlay(const ImVec2& windowPos, const ImVec2& viewportPos) const;

    /**
     * @brief background gradient 색상 배열을 browser localStorage에 저장한다.
     *
     * @param[in] colorTop top RGB color.
     * @param[in] colorBottom bottom RGB color.
     */
    void saveBgColorToLocalStorage(const float* colorTop, const float* colorBottom);

    /**
     * @brief browser localStorage에서 background gradient 색상 배열을 읽는다.
     *
     * @param[out] colorTop top RGB color destination.
     * @param[out] colorBottom bottom RGB color destination.
     */
    void loadBgColorFromLocalStorage(float* colorTop, float* colorBottom);

    /**
     * @brief interaction LOD 적용 전에 저장하는 volume rendering 원본 설정.
     */
    struct InteractionLodState {
        int volumeQualityIndex { 0 };                  ///< Mesh::VolumeQuality enum 값을 int로 저장한 값.
        int sampleDistanceIndex { 0 };                 ///< 기존 volume sample distance index.
        bool autoAdjustSampleDistances { false };      ///< 기존 auto sample distance 설정.
        bool interactiveAdjustSampleDistances { false }; ///< 기존 interactive auto sample distance 설정.
    };

    /// @name Interaction LOD state
    /// @{
    bool m_InteractionLodActive { false }; ///< volume interaction LOD가 현재 적용 중인지 여부.
    std::unordered_map<int32_t, InteractionLodState> m_InteractionLodStates; ///< mesh id별 LOD 적용 전 원본 volume 설정.
    std::chrono::steady_clock::time_point m_LastWheelInteractionTime {}; ///< wheel zoom 이후 LOD hold 시간을 계산하기 위한 마지막 wheel 시각.
    /// @}

    /// @name Performance overlay state
    /// @{
    bool m_ShowPerformanceOverlay { false }; ///< Viewer FPS/render time overlay 표시 여부.
    std::chrono::steady_clock::time_point m_LastUiFrameTime {}; ///< UI FPS 계산용 마지막 frame 시각.
    std::chrono::steady_clock::time_point m_LastRenderTime {}; ///< 실제 VTK render FPS 계산용 마지막 render 시각.
    std::chrono::steady_clock::time_point m_LastInteractionRenderTime {}; ///< interaction render FPS 계산용 마지막 render 시각.
    float m_UiFps { 0.0f }; ///< smoothing된 ImGui frame rate.
    float m_RenderFps { 0.0f }; ///< smoothing된 실제 VTK render frame rate.
    float m_InteractionRenderFps { 0.0f }; ///< smoothing된 interaction render frame rate.
    float m_LastRenderMs { 0.0f }; ///< 직전 VTK render 소요 시간(ms).
    float m_ArrowRotateStepDeg { 10.0f }; ///< keyboard arrow camera 회전 step(degree).
    std::array<float, 120> m_RenderMsHistory {}; ///< performance overlay용 일반 render time history.
    std::array<float, 120> m_InteractionRenderMsHistory {}; ///< performance overlay용 interaction render time history.
    int m_RenderMsHistoryHead { 0 }; ///< m_RenderMsHistory circular buffer write index.
    int m_RenderMsHistoryCount { 0 }; ///< m_RenderMsHistory 유효 sample 수.
    int m_InteractionRenderMsHistoryHead { 0 }; ///< m_InteractionRenderMsHistory circular buffer write index.
    int m_InteractionRenderMsHistoryCount { 0 }; ///< m_InteractionRenderMsHistory 유효 sample 수.
    /// @}

    /**
     * @brief Viewer local 좌표계 기준 drag selection 상태.
     *
     * @details startPos/currentPos는 ImGui window 내부 VTK image 좌상단을 원점으로 사용한다.
     */
    struct DragSelectionState {
        bool tracking { false }; ///< mouse down 이후 drag/click 판정을 추적 중인지 여부.
        bool active { false }; ///< threshold를 넘겨 selection rectangle을 표시 중인지 여부.
        bool featurePickModeAtStart { false }; ///< drag 시작 당시 feature pick mode 활성 여부.
        bool sameElementSelectAtStart { false }; ///< drag 시작 당시 same element double-click selection 여부.
        ImVec2 startPos = ImVec2(0.0f, 0.0f);   ///< Viewer local 시작 좌표(top-left origin).
        ImVec2 currentPos = ImVec2(0.0f, 0.0f); ///< Viewer local 현재 좌표(top-left origin).
    };
    DragSelectionState m_DragSelection {}; ///< 현재 drag selection 진행 상태.
};
