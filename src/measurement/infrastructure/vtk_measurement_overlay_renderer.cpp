/**
 * @file vtk_measurement_overlay_renderer.cpp
 * @brief Measurement VTK actor adapter 구현.
 */
#include "vtk_measurement_overlay_renderer.h"

#include "../../viewer/infrastructure/legacy_vtk_viewer_adapter.h"

#include <vtkSmartPointer.h>

namespace measurement::infrastructure {
namespace {

viewer::infrastructure::LegacyVtkViewerAdapter MakeViewerGateway() {
    return viewer::infrastructure::LegacyVtkViewerAdapter {};
}

} // namespace

void VtkMeasurementOverlayRenderer::AddSceneActor(vtkSmartPointer<vtkActor> actor, bool resetCamera) {
    auto gateway = MakeViewerGateway();
    gateway.AddActor(actor, resetCamera);
}

void VtkMeasurementOverlayRenderer::AddOverlayActor(vtkSmartPointer<vtkActor> actor, bool resetCamera) {
    auto gateway = MakeViewerGateway();
    gateway.AddMeasurementOverlayActor(actor, resetCamera);
}

void VtkMeasurementOverlayRenderer::AddScreenActor(
    vtkSmartPointer<vtkActor2D> actor,
    bool resetCamera,
    bool measurementOverlay) {
    auto gateway = MakeViewerGateway();
    gateway.AddActor2D(actor, resetCamera, measurementOverlay);
}

void VtkMeasurementOverlayRenderer::RemoveSceneActor(vtkSmartPointer<vtkActor> actor) {
    auto gateway = MakeViewerGateway();
    gateway.RemoveActor(actor);
}

void VtkMeasurementOverlayRenderer::RemoveOverlayActor(vtkSmartPointer<vtkActor> actor) {
    auto gateway = MakeViewerGateway();
    gateway.RemoveMeasurementOverlayActor(actor);
}

void VtkMeasurementOverlayRenderer::RemoveScreenActor(vtkSmartPointer<vtkActor2D> actor) {
    auto gateway = MakeViewerGateway();
    gateway.RemoveActor2D(actor);
}

void VtkMeasurementOverlayRenderer::RequestRender() {
    auto gateway = MakeViewerGateway();
    gateway.RequestRender();
}

} // namespace measurement::infrastructure
