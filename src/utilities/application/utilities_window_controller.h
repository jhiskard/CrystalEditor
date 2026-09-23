/**
 * @file utilities_window_controller.h
 * @brief Utilities feature window rendering controller를 선언한다.
 */
#pragma once

namespace utilities::application {

class BrillouinZoneSceneGateway;
class UtilitiesSceneGateway;

/**
 * @brief Utilities window body rendering을 application port 뒤로 모은다.
 */
class UtilitiesWindowController {
public:
    /**
     * @brief Brillouin Zone Plot window rendering을 gateway에 위임한다.
     */
    static void RenderBrillouinZonePlot(
        BrillouinZoneSceneGateway& sceneGateway,
        bool* openWindow);

    /**
     * @brief Lattice Plane window rendering을 gateway에 위임한다.
     */
    static void RenderLatticePlane(
        UtilitiesSceneGateway& sceneGateway,
        bool* openWindow);
};

} // namespace utilities::application
