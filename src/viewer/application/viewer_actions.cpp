/**
 * @file viewer_actions.cpp
 * @brief Viewer UI/feature command facade를 구현한다.
 */
#include "viewer_actions.h"

#include "viewer_camera_service.h"
#include "viewer_gateway_factory.h"
#include "../../atoms/atoms_template.h"

namespace viewer::application {
namespace {

IViewerCameraGateway& CameraGateway() {
    return DefaultViewerCameraGateway();
}

} // namespace

void ViewerActions::SetProjectionMode(ProjectionMode mode) {
    ViewerCameraService::SetProjectionMode(CameraGateway(), mode);
}

void ViewerActions::ResetView() {
    ViewerCameraService::ResetView(CameraGateway());
}

void ViewerActions::AlignCameraToCellAxis(int axisIndex) {
    ViewerCameraService::AlignCameraToAxis(
        CameraGateway(),
        viewer::domain::CameraAxisCommand{
            viewer::domain::CameraAxisSpace::Cell,
            axisIndex});
}

void ViewerActions::AlignCameraToIcellAxis(int axisIndex) {
    ViewerCameraService::AlignCameraToAxis(
        CameraGateway(),
        viewer::domain::CameraAxisCommand{
            viewer::domain::CameraAxisSpace::ReciprocalCell,
            axisIndex});
}

float ViewerActions::GetArrowRotateStepDeg() {
    return ViewerCameraService::GetArrowRotateStepDeg(CameraGateway());
}

void ViewerActions::SetArrowRotateStepDeg(float stepDeg) {
    ViewerCameraService::SetArrowRotateStepDeg(CameraGateway(), stepDeg);
}

bool ViewerActions::IsBoundaryAtomsEnabled() {
    return AtomsTemplate::Instance().isSurroundingsVisible();
}

void ViewerActions::SetBoundaryAtomsEnabled(bool enabled) {
    AtomsTemplate::Instance().SetBoundaryAtomsEnabled(enabled);
}

} // namespace viewer::application
