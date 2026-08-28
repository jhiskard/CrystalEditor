/**
 * @file viewer_camera_service.h
 * @brief Viewer camera command service를 선언한다.
 */
#pragma once

#include "viewer_camera_gateway.h"

namespace viewer::application {

/**
 * @brief Toolbar 등 UI에서 들어온 camera command를 검증해 gateway로 전달한다.
 */
class ViewerCameraService {
public:
    static void SetProjectionMode(IViewerCameraGateway& gateway, ProjectionMode mode);
    static void ResetView(IViewerCameraGateway& gateway);
    static void AlignCameraToAxis(
        IViewerCameraGateway& gateway,
        const viewer::domain::CameraAxisCommand& command);
    static float GetArrowRotateStepDeg(IViewerCameraGateway& gateway);
    static void SetArrowRotateStepDeg(IViewerCameraGateway& gateway, float stepDeg);
};

} // namespace viewer::application
