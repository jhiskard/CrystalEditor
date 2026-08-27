/**
 * @file brillouin_zone_scene_gateway.h
 * @brief Brillouin Zone application service가 scene/window 동작에 접근하기 위한 port를 선언한다.
 */
#pragma once

#include "../brillouin_zone/brillouin_zone_options.h"

#include <string>

namespace utilities::application {

/**
 * @brief BZ window, controller, renderer, camera 동작을 감싸는 scene gateway.
 *
 * @details Phase 9 책임 분리: application layer는 AtomsTemplate, VTKRenderer, VtkViewer concrete
 * header를 직접 포함하지 않고 이 port를 통해 기존 scene 동작을 보존한다.
 */
class BrillouinZoneSceneGateway {
public:
    virtual ~BrillouinZoneSceneGateway() = default;

    /**
     * @brief Builder 내부 Brillouin Zone section open request를 legacy scene에 전달한다.
     */
    virtual void RequestBrillouinZoneSection() = 0;

    /**
     * @brief Brillouin Zone Plot 단독 window body rendering을 legacy UI host에 위임한다.
     */
    virtual void RenderBrillouinZonePlotWindow(bool* openWindow) = 0;

    /**
     * @brief BZ scene mode에 진입하고 BZ actor 생성/camera 저장을 수행한다.
     *
     * @param[in] options BZ path와 표시 option.
     * @param[out] outErrorMessage 실패 시 UI에 표시할 오류 메시지.
     * @return 진입이 성공하면 true.
     */
    virtual bool EnterBrillouinZoneSceneMode(
        const brillouin_zone::BrillouinZoneOptions& options,
        std::string& outErrorMessage) = 0;

    /**
     * @brief BZ actor를 제거하고 crystal scene/camera 상태를 복원한다.
     */
    virtual void ExitBrillouinZoneSceneMode() = 0;

    /**
     * @brief 현재 BZ Plot mode 여부를 반환한다.
     */
    virtual bool IsBrillouinZoneModeActive() const = 0;

    /**
     * @brief 현재 real-space cell matrix를 special point table 계산용으로 복사한다.
     *
     * @return cell matrix가 유효하면 true.
     */
    virtual bool GetCurrentCellMatrix(double outCell[3][3]) const = 0;

    /**
     * @brief BZ 진입 후 Data grid가 보였던 경우 기존 camera reset 계약을 보존한다.
     */
    virtual void ResetViewAfterVisibleDataSuppression() = 0;
};

} // namespace utilities::application
