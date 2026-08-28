/**
 * @file vtk_scene_gateway_factory.h
 * @brief 기본 VTK scene gateway provider를 선언한다.
 */
#pragma once

#include "vtk_scene_gateway.h"

namespace viewer::infrastructure {

/**
 * @brief 현재 runtime에서 사용할 VTK scene gateway를 반환한다.
 */
IVtkSceneGateway& DefaultVtkSceneGateway();

} // namespace viewer::infrastructure
