/**
 * @file vtk_scene_gateway_factory.cpp
 * @brief 기본 VTK scene gateway를 legacy VtkViewer adapter에 연결한다.
 */
#include "vtk_scene_gateway_factory.h"

#include "legacy_vtk_viewer_adapter.h"

namespace viewer::infrastructure {

IVtkSceneGateway& DefaultVtkSceneGateway() {
    static LegacyVtkViewerAdapter gateway;
    return gateway;
}

} // namespace viewer::infrastructure
