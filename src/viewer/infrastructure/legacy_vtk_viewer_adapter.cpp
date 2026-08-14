/**
 * @file legacy_vtk_viewer_adapter.cpp
 * @brief viewer port 구현을 VtkViewer::Instance() 호출로 위임한다.
 */

#include "legacy_vtk_viewer_adapter.h"

#include "../../vtk_viewer.h"

namespace viewer::infrastructure {

void LegacyVtkViewerAdapter::AddActor(vtkSmartPointer<vtkActor> actor, bool resetCamera) {
    VtkViewer::Instance().AddActor(actor, resetCamera);
}

void LegacyVtkViewerAdapter::AddMeasurementOverlayActor(
    vtkSmartPointer<vtkActor> actor,
    bool resetCamera) {
    VtkViewer::Instance().AddMeasurementOverlayActor(actor, resetCamera);
}

void LegacyVtkViewerAdapter::AddActor2D(
    vtkSmartPointer<vtkActor2D> actor2D,
    bool resetCamera,
    bool measurementOverlay) {
    VtkViewer::Instance().AddActor2D(actor2D, resetCamera, measurementOverlay);
}

void LegacyVtkViewerAdapter::AddVolume(vtkSmartPointer<vtkVolume> volume, bool resetCamera) {
    VtkViewer::Instance().AddVolume(volume, resetCamera);
}

void LegacyVtkViewerAdapter::RemoveActor(vtkSmartPointer<vtkActor> actor) {
    VtkViewer::Instance().RemoveActor(actor);
}

void LegacyVtkViewerAdapter::RemoveMeasurementOverlayActor(vtkSmartPointer<vtkActor> actor) {
    VtkViewer::Instance().RemoveMeasurementOverlayActor(actor);
}

void LegacyVtkViewerAdapter::RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D) {
    VtkViewer::Instance().RemoveActor2D(actor2D);
}

void LegacyVtkViewerAdapter::RemoveVolume(vtkSmartPointer<vtkVolume> volume) {
    VtkViewer::Instance().RemoveVolume(volume);
}

void LegacyVtkViewerAdapter::RequestRender() {
    VtkViewer::Instance().RequestRender();
}

} // namespace viewer::infrastructure
