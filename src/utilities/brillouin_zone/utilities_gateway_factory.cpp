/**
 * @file utilities_gateway_factory.cpp
 * @brief Utilities application 기본 gateway factory 구현.
 */
#include "../application/utilities_gateway_factory.h"

#include "atoms_scene_utilities_gateway.h"

namespace utilities::application {
namespace {

utilities::infrastructure::AtomsSceneUtilitiesGateway& DefaultLegacyGateway() {
    static utilities::infrastructure::AtomsSceneUtilitiesGateway gateway;
    return gateway;
}

} // namespace

BrillouinZoneSceneGateway& DefaultBrillouinZoneSceneGateway() {
    return DefaultLegacyGateway();
}

BrillouinZoneVisibilityGateway& DefaultBrillouinZoneVisibilityGateway() {
    return DefaultLegacyGateway();
}

UtilitiesSceneGateway& DefaultUtilitiesSceneGateway() {
    return DefaultLegacyGateway();
}

} // namespace utilities::application
