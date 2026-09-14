/**
 * @file legacy_vtk_viewer_adapter.cpp
 * @brief viewer port 구현을 VtkViewer::Instance() 호출로 위임한다.
 */

#include "legacy_vtk_viewer_adapter.h"

#include "vtk_viewer_runtime_adapter.h"

namespace viewer::infrastructure {

void LegacyVtkViewerAdapter::AddActor(vtkSmartPointer<vtkActor> actor, bool resetCamera) {
    VtkViewer::Instance().AddActor(actor, resetCamera);
}

void LegacyVtkViewerAdapter::AddActor(
    vtkSmartPointer<vtkActor> actor,
    VtkSceneLayer layer,
    bool resetCamera) {
    VtkViewer::Instance().AddActor(actor, layer, resetCamera);
}

void LegacyVtkViewerAdapter::AddActor2D(
    vtkSmartPointer<vtkActor2D> actor2D,
    bool resetCamera) {
    VtkViewer::Instance().AddActor2D(actor2D, resetCamera);
}

void LegacyVtkViewerAdapter::AddActor2D(
    vtkSmartPointer<vtkActor2D> actor2D,
    VtkSceneLayer layer,
    bool resetCamera) {
    VtkViewer::Instance().AddActor2D(actor2D, layer, resetCamera);
}

void LegacyVtkViewerAdapter::AddVolume(vtkSmartPointer<vtkVolume> volume, bool resetCamera) {
    VtkViewer::Instance().AddVolume(volume, resetCamera);
}

void LegacyVtkViewerAdapter::RemoveActor(vtkSmartPointer<vtkActor> actor) {
    VtkViewer::Instance().RemoveActor(actor);
}

void LegacyVtkViewerAdapter::RemoveActor(vtkSmartPointer<vtkActor> actor, VtkSceneLayer layer) {
    VtkViewer::Instance().RemoveActor(actor, layer);
}

void LegacyVtkViewerAdapter::RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D) {
    VtkViewer::Instance().RemoveActor2D(actor2D);
}

void LegacyVtkViewerAdapter::RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D, VtkSceneLayer layer) {
    VtkViewer::Instance().RemoveActor2D(actor2D, layer);
}

void LegacyVtkViewerAdapter::RemoveVolume(vtkSmartPointer<vtkVolume> volume) {
    VtkViewer::Instance().RemoveVolume(volume);
}

bool LegacyVtkViewerAdapter::CaptureActorImage(
    vtkActor* actor,
    std::vector<uint8_t>& pixels,
    int& width,
    int& height,
    bool transparentBackground,
    const double* viewDirection,
    const double* viewUp,
    const double* backgroundColor) {
    return VtkViewer::Instance().CaptureActorImage(
        actor,
        pixels,
        width,
        height,
        transparentBackground,
        viewDirection,
        viewUp,
        backgroundColor);
}

void LegacyVtkViewerAdapter::RequestRender() {
    VtkViewer::Instance().RequestRender();
}

void LegacyVtkViewerAdapter::SetProjectionMode(ProjectionMode mode) {
    VtkViewer::Instance().SetProjectionMode(mode);
}

void LegacyVtkViewerAdapter::ResetView() {
    VtkViewer::Instance().ResetView();
}

void LegacyVtkViewerAdapter::AlignCameraToAxis(
    const viewer::domain::CameraAxisCommand& command) {
    // Phase 10 계약 보존: cell/reciprocal 분기는 기존 VtkViewer public API 순서를 그대로 따른다.
    if (command.space == viewer::domain::CameraAxisSpace::ReciprocalCell) {
        VtkViewer::Instance().AlignCameraToIcellAxis(command.axisIndex);
        return;
    }
    VtkViewer::Instance().AlignCameraToCellAxis(command.axisIndex);
}

float LegacyVtkViewerAdapter::GetArrowRotateStepDeg() const {
    return VtkViewer::Instance().GetArrowRotateStepDeg();
}

void LegacyVtkViewerAdapter::SetArrowRotateStepDeg(float stepDeg) {
    VtkViewer::Instance().SetArrowRotateStepDeg(stepDeg);
}

} // namespace viewer::infrastructure
