/**
 * @file legacy_vtk_viewer_adapter.h
 * @brief viewer application port를 legacy VtkViewer singleton에 연결하는 adapter를 선언한다.
 *
 * @details Phase 2에서는 adapter를 compile 가능한 상태로 추가하되 기존 caller를
 * 아직 이 adapter로 재연결하지 않는다. concrete VtkViewer 접근은 .cpp 파일로
 * 제한한다.
 */
#pragma once

#include "../application/render_invalidator.h"
#include "../application/scene_actor_gateway.h"

namespace viewer::infrastructure {

class LegacyVtkViewerAdapter final
    : public viewer::application::IRenderInvalidator
    , public viewer::application::ISceneActorGateway {
public:
    void AddActor(vtkSmartPointer<vtkActor> actor, bool resetCamera = true) override;
    void AddMeasurementOverlayActor(vtkSmartPointer<vtkActor> actor, bool resetCamera = true) override;
    void AddActor2D(
        vtkSmartPointer<vtkActor2D> actor2D,
        bool resetCamera = true,
        bool measurementOverlay = false) override;
    void AddVolume(vtkSmartPointer<vtkVolume> volume, bool resetCamera = true) override;

    void RemoveActor(vtkSmartPointer<vtkActor> actor) override;
    void RemoveMeasurementOverlayActor(vtkSmartPointer<vtkActor> actor) override;
    void RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D) override;
    void RemoveVolume(vtkSmartPointer<vtkVolume> volume) override;

    void RequestRender() override;
};

} // namespace viewer::infrastructure
