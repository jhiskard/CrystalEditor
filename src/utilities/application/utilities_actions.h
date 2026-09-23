/**
 * @file utilities_actions.h
 * @brief App/Menu/Toolbar/UI가 호출하는 Utilities feature facade를 선언한다.
 */
#pragma once

#include "../brillouin_zone/brillouin_zone_options.h"
#include "utilities_menu_request.h"
#include "../../windows/application/focus_service.h"
#include "../../windows/domain/window_state.h"

#include <functional>
#include <string>

namespace utilities::application {

/**
 * @brief Utilities menu, window, BZ mode action facade.
 *
 * @details Phase 9 책임 분리: App/Menu/Toolbar/BZ UI는 legacy AtomsSceneRuntime section,
 * BZ controller, renderer concrete API를 직접 호출하지 않고 이 facade만 사용한다.
 */
class UtilitiesActions {
public:
    using FocusRequester = std::function<void(windows::application::FocusTarget)>;

    /**
     * @brief Utilities menu request를 window open/focus와 feature section request로 변환한다.
     */
    static void OpenUtilitiesMenu(
        windows::domain::WindowState& windows,
        const FocusRequester& requestFocus,
        utilities::domain::UtilitiesMenuRequest request);

    /**
     * @brief Brillouin Zone Plot 단독 window를 렌더링한다.
     */
    static void RenderBrillouinZonePlotWindow(bool* openWindow);

    /**
     * @brief Lattice Plane standalone window를 렌더링한다.
     */
    static void RenderLatticePlaneWindow(bool* openWindow);

    /**
     * @brief BZ mode 진입과 Data/Measurement suppression을 요청한다.
     */
    static bool EnterBrillouinZoneMode(
        const brillouin_zone::BrillouinZoneOptions& options,
        std::string& outErrorMessage);

    /**
     * @brief BZ mode 종료와 Data/Measurement restore를 요청한다.
     */
    static void ExitBrillouinZoneMode();

    /**
     * @brief 현재 BZ Plot mode 여부를 조회한다.
     */
    static bool IsBrillouinZoneModeActive();

    /**
     * @brief 현재 cell에 맞는 special k-point table을 조회한다.
     */
    static brillouin_zone::SpecialPointTable GetSpecialPointTable();
};

} // namespace utilities::application
