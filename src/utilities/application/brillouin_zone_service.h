/**
 * @file brillouin_zone_service.h
 * @brief Brillouin Zone Plot application service를 선언한다.
 */
#pragma once

#include "brillouin_zone_scene_gateway.h"
#include "brillouin_zone_visibility_gateway.h"
#include "../brillouin_zone/brillouin_zone_options.h"

#include <string>

namespace utilities::application {

/**
 * @brief BZ Plot window 요청과 BZ/crystal mode 전환을 조정하는 application service.
 *
 * @details Phase 9 책임 분리: UI는 이 service/facade를 통해 option과 action만 전달하고,
 * legacy scene, Data suppression, Measurement suppression은 gateway 뒤에서 수행한다.
 */
class BrillouinZoneService {
public:
    /**
     * @brief Utilities menu 진입 시 BZ section open request를 전달한다.
     */
    static void RequestPanel(BrillouinZoneSceneGateway& sceneGateway);

    /**
     * @brief BZ mode에 진입하고 Data/Measurement suppression 계약을 함께 적용한다.
     *
     * @return scene mode 진입과 actor 생성이 성공하면 true.
     */
    static bool EnterMode(
        BrillouinZoneSceneGateway& sceneGateway,
        BrillouinZoneVisibilityGateway& visibilityGateway,
        const brillouin_zone::BrillouinZoneOptions& options,
        std::string& outErrorMessage);

    /**
     * @brief BZ mode를 종료하고 Data/Measurement visibility를 복원한다.
     */
    static void ExitMode(
        BrillouinZoneSceneGateway& sceneGateway,
        BrillouinZoneVisibilityGateway& visibilityGateway);

    /**
     * @brief 현재 BZ mode 여부를 조회한다.
     */
    static bool IsModeActive(const BrillouinZoneSceneGateway& sceneGateway);

    /**
     * @brief 현재 cell 기준 special k-point table을 만든다.
     */
    static brillouin_zone::SpecialPointTable BuildSpecialPointTable(
        const BrillouinZoneSceneGateway& sceneGateway);
};

} // namespace utilities::application
