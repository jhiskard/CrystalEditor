/**
 * @file mouse_interactor_style.h
 * @brief VTK mouse interaction을 Viewer 정책에 맞게 확장하는 interactor style을 선언한다.
 *
 * @details MouseInteractorStyle은 vtkInteractorStyleTrackballCamera를 상속해 기본 camera 회전/이동
 * 동작은 유지하면서, 마우스 wheel 입력에 VtkViewer의 interaction LOD와 render 요청을 연결한다.
 * VtkViewer::init()에서 render window interactor에 등록되고 default renderer를 주입받는다.
 *
 * @warning interaction event를 추가하거나 override할 때는 VTK base class callback 호출 여부,
 * VtkViewer::BeginInteractionLod()/EndInteractionLod() 중복 적용 여부, RequestRender() 호출 경로를
 * 함께 확인해야 한다.
 */
#pragma once

// VTK
#include <vtkInteractorStyleTrackballCamera.h>


/**
 * @brief Viewer 전용 mouse event 처리 class.
 *
 * @details 왼쪽 클릭은 현재 vtkInteractorStyleTrackballCamera 기본 동작으로 위임하고,
 * mouse wheel은 project의 render scheduling과 interaction LOD 정책을 적용한 뒤 camera Dolly를 수행한다.
 *
 * @note VTK object factory 규칙에 맞춰 New()와 vtkTypeMacro()를 제공한다.
 */
class MouseInteractorStyle : public vtkInteractorStyleTrackballCamera {
public:
    /**
     * @brief VTK object factory용 생성 함수.
     *
     * @return VTK reference counting 규칙을 따르는 MouseInteractorStyle pointer.
     */
    static MouseInteractorStyle* New();
    vtkTypeMacro(MouseInteractorStyle, vtkInteractorStyleTrackballCamera);

    /**
     * @brief 왼쪽 mouse button press event를 처리한다.
     *
     * @details 현재 구현은 선택 동작을 수행하지 않고 parent trackball camera style에 event를 위임한다.
     * cpp에는 cell picking 기반 face selection 실험 코드가 비활성 주석으로 남아 있다.
     */
    virtual void OnLeftButtonDown() override;
    /**
     * @brief mouse wheel forward event에서 camera Dolly와 interaction LOD를 적용한다.
     */
    virtual void OnMouseWheelForward() override;
    /**
     * @brief mouse wheel backward event에서 camera Dolly와 interaction LOD를 적용한다.
     */
    virtual void OnMouseWheelBackward() override;
};
