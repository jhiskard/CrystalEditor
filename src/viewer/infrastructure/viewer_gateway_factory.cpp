/**
 * @file viewer_gateway_factory.cpp
 * @brief 기본 Viewer gateway를 legacy VtkViewer adapter에 연결한다.
 */
#include "../application/viewer_gateway_factory.h"

#include "legacy_vtk_viewer_adapter.h"

namespace viewer::application {

namespace {

viewer::infrastructure::LegacyVtkViewerAdapter& LegacyViewerGateway() {
    static viewer::infrastructure::LegacyVtkViewerAdapter gateway;
    return gateway;
}

} // namespace

IRenderInvalidator& DefaultRenderInvalidator() {
    return LegacyViewerGateway();
}

IViewerCameraGateway& DefaultViewerCameraGateway() {
    return LegacyViewerGateway();
}

} // namespace viewer::application
