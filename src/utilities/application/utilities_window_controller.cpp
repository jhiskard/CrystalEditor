/**
 * @file utilities_window_controller.cpp
 * @brief Utilities window rendering controller 구현.
 */
#include "utilities_window_controller.h"

#include "brillouin_zone_scene_gateway.h"

namespace utilities::application {

void UtilitiesWindowController::RenderBrillouinZonePlot(
    BrillouinZoneSceneGateway& sceneGateway,
    bool* openWindow) {
    sceneGateway.RenderBrillouinZonePlotWindow(openWindow);
}

} // namespace utilities::application
