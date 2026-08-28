/**
 * @file viewer_gateway_factory.h
 * @brief Viewer application facade가 사용할 기본 gateway provider를 선언한다.
 *
 * @details 구현은 viewer infrastructure에 있으며, application header는 concrete
 * `VtkViewer`를 include하지 않는다.
 */
#pragma once

#include "render_invalidator.h"
#include "viewer_camera_gateway.h"

namespace viewer::application {

IRenderInvalidator& DefaultRenderInvalidator();
IViewerCameraGateway& DefaultViewerCameraGateway();

} // namespace viewer::application
