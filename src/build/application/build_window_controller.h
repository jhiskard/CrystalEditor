/**
 * @file build_window_controller.h
 * @brief Build split window 렌더링 진입점을 선언한다.
 *
 * @details App은 이 controller를 통해 Build window 렌더링을 요청하고, 실제 legacy UI 연결은
 * BuildAtomsGateway 구현체가 담당한다. header에는 ImGui 타입을 노출하지 않는다.
 */
#pragma once

#include "build_atoms_gateway.h"

namespace build::application {

/**
 * @brief Build split window render facade.
 */
class BuildWindowController {
public:
    static void RenderPeriodicTable(BuildAtomsGateway& gateway, bool* openWindow);
    static void RenderCrystalTemplates(BuildAtomsGateway& gateway, bool* openWindow);
};

} // namespace build::application

