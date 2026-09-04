/**
 * @file utilities_gateway_factory.cpp
 * @brief Utilities application 기본 gateway factory 구현.
 */
#include "../application/utilities_gateway_factory.h"

#include "legacy_atoms_template_utilities_gateway.h"

namespace utilities::application {
namespace {

utilities::infrastructure::LegacyAtomsTemplateUtilitiesGateway& DefaultLegacyGateway() {
    static utilities::infrastructure::LegacyAtomsTemplateUtilitiesGateway gateway;
    return gateway;
}

} // namespace

BrillouinZoneSceneGateway& DefaultBrillouinZoneSceneGateway() {
    return DefaultLegacyGateway();
}

BrillouinZoneVisibilityGateway& DefaultBrillouinZoneVisibilityGateway() {
    return DefaultLegacyGateway();
}

} // namespace utilities::application
