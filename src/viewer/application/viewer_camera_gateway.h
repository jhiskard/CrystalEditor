/**
 * @file viewer_camera_gateway.h
 * @brief Viewer camera 조작을 위한 application port를 선언한다.
 *
 * @details Phase 10 책임 분리: application/UI public header에서 VTK camera type을
 * 노출하지 않는다. projection enum과 DTO만 전달하고, 실제 VtkViewer singleton 호출은
 * viewer infrastructure adapter가 담당한다.
 */
#pragma once

#include "../../enum/viewer_enums.h"
#include "../domain/camera_command.h"

namespace viewer::application {

/**
 * @brief camera command를 legacy viewer 구현으로 전달하는 port.
 */
class IViewerCameraGateway {
public:
    virtual ~IViewerCameraGateway() = default;

    virtual void SetProjectionMode(ProjectionMode mode) = 0;
    virtual void ResetView() = 0;
    virtual void AlignCameraToAxis(const viewer::domain::CameraAxisCommand& command) = 0;
    virtual float GetArrowRotateStepDeg() const = 0;
    virtual void SetArrowRotateStepDeg(float stepDeg) = 0;
};

} // namespace viewer::application
