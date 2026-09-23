/**
 * @file utilities_scene_gateway.h
 * @brief Utilities feature window rendering port.
 */
#pragma once

namespace utilities::application {

class UtilitiesSceneGateway {
public:
    virtual ~UtilitiesSceneGateway() = default;

    virtual void RenderLatticePlaneWindow(bool* openWindow) = 0;
};

} // namespace utilities::application
