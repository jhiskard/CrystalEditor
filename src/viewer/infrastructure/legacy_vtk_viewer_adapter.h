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
#include "../application/viewer_camera_gateway.h"
#include "vtk_scene_gateway.h"

namespace viewer::infrastructure {

class LegacyVtkViewerAdapter final
    : public viewer::application::IRenderInvalidator
    , public viewer::infrastructure::IVtkSceneGateway
    , public viewer::application::IViewerCameraGateway {
public:
    void AddActor(vtkSmartPointer<vtkActor> actor, bool resetCamera = true) override;
    void AddActor(
        vtkSmartPointer<vtkActor> actor,
        VtkSceneLayer layer,
        bool resetCamera = true) override;
    void AddActor2D(
        vtkSmartPointer<vtkActor2D> actor2D,
        bool resetCamera = true) override;
    void AddActor2D(
        vtkSmartPointer<vtkActor2D> actor2D,
        VtkSceneLayer layer,
        bool resetCamera = true) override;
    void AddVolume(vtkSmartPointer<vtkVolume> volume, bool resetCamera = true) override;

    void RemoveActor(vtkSmartPointer<vtkActor> actor) override;
    void RemoveActor(vtkSmartPointer<vtkActor> actor, VtkSceneLayer layer) override;
    void RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D) override;
    void RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D, VtkSceneLayer layer) override;
    void RemoveVolume(vtkSmartPointer<vtkVolume> volume) override;

    bool CaptureActorImage(
        vtkActor* actor,
        std::vector<uint8_t>& pixels,
        int& width,
        int& height,
        bool transparentBackground = true,
        const double* viewDirection = nullptr,
        const double* viewUp = nullptr,
        const double* backgroundColor = nullptr) override;

    void RequestRender() override;

    void SetProjectionMode(ProjectionMode mode) override;
    void ResetView() override;
    void AlignCameraToAxis(const viewer::domain::CameraAxisCommand& command) override;
    float GetArrowRotateStepDeg() const override;
    void SetArrowRotateStepDeg(float stepDeg) override;
};

} // namespace viewer::infrastructure
