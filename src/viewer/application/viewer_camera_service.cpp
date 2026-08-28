/**
 * @file viewer_camera_service.cpp
 * @brief Viewer camera command service를 구현한다.
 */
#include "viewer_camera_service.h"

#include <algorithm>

namespace viewer::application {

void ViewerCameraService::SetProjectionMode(IViewerCameraGateway& gateway, ProjectionMode mode) {
    gateway.SetProjectionMode(mode);
}

void ViewerCameraService::ResetView(IViewerCameraGateway& gateway) {
    gateway.ResetView();
}

void ViewerCameraService::AlignCameraToAxis(
    IViewerCameraGateway& gateway,
    const viewer::domain::CameraAxisCommand& command) {
    viewer::domain::CameraAxisCommand sanitized = command;
    sanitized.axisIndex = std::clamp(sanitized.axisIndex, 0, 2);
    gateway.AlignCameraToAxis(sanitized);
}

float ViewerCameraService::GetArrowRotateStepDeg(IViewerCameraGateway& gateway) {
    return gateway.GetArrowRotateStepDeg();
}

void ViewerCameraService::SetArrowRotateStepDeg(IViewerCameraGateway& gateway, float stepDeg) {
    gateway.SetArrowRotateStepDeg(std::clamp(stepDeg, 1.0f, 180.0f));
}

} // namespace viewer::application
