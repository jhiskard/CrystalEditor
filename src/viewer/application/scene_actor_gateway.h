/**
 * @file scene_actor_gateway.h
 * @brief scene actor와 volume 등록을 위한 좁은 gateway interface를 선언한다.
 *
 * @details application 경계가 VTK header를 끌어오지 않도록 VTK type은 forward
 * declaration으로만 노출한다. Phase 2에서는 legacy adapter가 구현하는 호환 계약으로
 * 유지하고 기존 caller는 아직 재연결하지 않는다.
 */
#pragma once

template <typename T>
class vtkSmartPointer;

class vtkActor;
class vtkActor2D;
class vtkVolume;

namespace viewer::application {

class ISceneActorGateway {
public:
    virtual ~ISceneActorGateway() = default;

    virtual void AddActor(vtkSmartPointer<vtkActor> actor, bool resetCamera = true) = 0;
    virtual void AddMeasurementOverlayActor(vtkSmartPointer<vtkActor> actor, bool resetCamera = true) = 0;
    virtual void AddActor2D(
        vtkSmartPointer<vtkActor2D> actor2D,
        bool resetCamera = true,
        bool measurementOverlay = false) = 0;
    virtual void AddVolume(vtkSmartPointer<vtkVolume> volume, bool resetCamera = true) = 0;

    virtual void RemoveActor(vtkSmartPointer<vtkActor> actor) = 0;
    virtual void RemoveMeasurementOverlayActor(vtkSmartPointer<vtkActor> actor) = 0;
    virtual void RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D) = 0;
    virtual void RemoveVolume(vtkSmartPointer<vtkVolume> volume) = 0;

    /**
     * @brief 다음 frame에서 Viewer scene을 다시 렌더링하도록 요청한다.
     */
    virtual void RequestRender() = 0;
};

} // namespace viewer::application
