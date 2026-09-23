/**
 * @file utilities_gateway_factory.h
 * @brief Utilities application service가 사용할 기본 gateway 접근자를 선언한다.
 */
#pragma once

namespace utilities::application {

class BrillouinZoneSceneGateway;
class BrillouinZoneVisibilityGateway;
class UtilitiesSceneGateway;

/**
 * @brief Brillouin Zone scene/window gateway singleton을 반환한다.
 */
BrillouinZoneSceneGateway& DefaultBrillouinZoneSceneGateway();

/**
 * @brief Brillouin Zone Data/Measurement visibility gateway singleton을 반환한다.
 */
BrillouinZoneVisibilityGateway& DefaultBrillouinZoneVisibilityGateway();

/**
 * @brief General Utilities scene/window gateway singleton을 반환한다.
 */
UtilitiesSceneGateway& DefaultUtilitiesSceneGateway();

} // namespace utilities::application
