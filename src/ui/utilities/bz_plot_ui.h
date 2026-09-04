/**
 * @file bz_plot_ui.h
 * @brief Brillouin Zone Plot section의 입력과 mode 전환 UI를 선언한다.
 */
#pragma once

#include "../../utilities/brillouin_zone/brillouin_zone_mode_state.h"
#include "../../utilities/brillouin_zone/brillouin_zone_options.h"

#include <string>

namespace ui::utilities {

/**
 * @brief "Brillouin Zone Plot" section 전용 UI class.
 *
 * @details Phase 9 책임 분리: UI는 path, interpolation point, 표시 option, 마지막 오류만 보유하고,
 * BZ 계산/actor 생성/삭제 및 Data/Measurement suppression은 UtilitiesActions facade로 위임한다.
 */
class BZPlotUI {
public:
    /**
     * @brief Brillouin Zone Plot UI를 생성한다.
     */
    BZPlotUI();

    /**
     * @brief "Brillouin Zone Plot" section 전체를 렌더링한다.
     */
    void render();

    /**
     * @brief UI가 추적하는 현재 BZ 표시 상태를 반환한다.
     */
    bool IsShowingBZ() const { return m_state.showingBZ; }

    /**
     * @brief 외부 lifecycle에서 BZ mode 변경 결과를 UI state에 반영한다.
     */
    void SetShowingBZ(bool showing);

private:
    char m_pathInput[128] = "All"; ///< band path 입력 buffer. `All`은 lattice별 기본 path 자동 선택 계약이다.
    int m_npointsInput = 50;       ///< segment별 interpolation point 수. UI에서 10~500 범위로 clamp한다.
    bool m_showVectors = true;     ///< reciprocal lattice vector actor 표시 여부.
    bool m_showLabels = true;      ///< special k-point label actor 표시 여부.
    ::utilities::brillouin_zone::BrillouinZoneModeState m_state {}; ///< mode 표시와 마지막 오류 상태.

    /**
     * @brief facade가 보고하는 실제 BZ mode와 UI state를 동기화한다.
     */
    void syncModeState();

    /**
     * @brief 현재 UI 입력값을 application service option DTO로 변환한다.
     */
    ::utilities::brillouin_zone::BrillouinZoneOptions currentOptions() const;

    /**
     * @brief band path 문자열과 interpolation point 입력 UI를 렌더링한다.
     */
    void renderBandpathConfig();

    /**
     * @brief reciprocal vector와 special point label 표시 option을 렌더링한다.
     */
    void renderOptions();

    /**
     * @brief BZ/crystal mode toggle과 BZ clear button을 렌더링한다.
     */
    void renderToggleAndClearButtons();

    /**
     * @brief 현재 mode와 마지막 오류 메시지를 렌더링한다.
     */
    void renderStatus();

    /**
     * @brief 현재 cell matrix에서 감지한 special k-point table을 렌더링한다.
     */
    void renderSpecialPointsTable();
};

} // namespace ui::utilities
