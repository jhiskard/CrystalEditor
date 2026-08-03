/**
 * @file bz_plot_ui.h
 * @brief Brillouin Zone Plot section의 band path 설정과 BZ mode toggle UI를 선언한다.
 *
 * @details BZPlotUI는 band path 문자열, interpolation point 수, reciprocal vector/label 표시 옵션,
 * 현재 BZ 표시 여부, 마지막 오류 메시지를 보관한다. 실제 BZ 계산, crystal actor 숨김/복원,
 * BZ actor 생성/삭제는 parent AtomsTemplate와 domain BZPlotController에 위임한다.
 *
 * @warning m_showingBZ는 UI가 기억하는 mode 상태이다. lattice/cell 변경처럼 외부에서 BZ mode를
 * 종료하는 경로는 SetShowingBZ(false)를 호출해 UI 상태를 renderer/controller 상태와 맞춰야 한다.
 */
#pragma once

#include <imgui.h>
#include <string>

class AtomsTemplate;

namespace atoms {
namespace ui {

/**
 * @brief "Brillouin Zone Plot" 섹션 전용 UI class.
 *
 * @details render()는 band path 입력, 표시 option, mode toggle/clear button, 현재 mode status,
 * special k-point table을 순서대로 렌더링한다. 이 class는 ImGui 입력 상태만 직접 관리하고,
 * reciprocal cell 계산과 VTK actor 구성은 parent API로 위임한다.
 */
class BZPlotUI {
public:
    /**
     * @brief parent AtomsTemplate에 연결된 BZ plot UI를 생성한다.
     *
     * @param[in] parent BZPlotController 호출과 renderer 상태 전환을 제공하는 상위 객체.
     */
    explicit BZPlotUI(AtomsTemplate* parent);

    /**
     * @brief "Brillouin Zone Plot" 섹션 전체를 렌더링한다.
     *
     * @details parent가 없으면 오류 안내만 표시한다. 정상 연결 시 사용자의 show/clear/option 변경을
     * AtomsTemplate::enterBZPlotMode() 또는 exitBZPlotMode()로 전달한다.
     */
    void render();

    /**
     * @brief UI가 추적하는 BZ plot 표시 mode를 반환한다.
     *
     * @return BZ plot mode로 표시 중이면 true.
     */
    bool IsShowingBZ() const { return m_showingBZ; }

    /**
     * @brief 외부 mode 전환 결과를 UI 상태에 반영한다.
     *
     * @param[in] showing true이면 BZ mode, false이면 crystal mode.
     *
     * @post showing이 false이면 마지막 오류 메시지를 지운다.
     */
    void SetShowingBZ(bool showing);

private:
    /// @name Parent bridge
    /// @{
    AtomsTemplate* m_parent = nullptr;  ///< BZ 계산/렌더링 mode 전환을 위임할 parent AtomsTemplate.
    /// @}

    /// @name Band path and display state
    /// @{
    char  m_pathInput[128] = "All";  ///< band path 입력 buffer. "All"이면 lattice별 기본 path 자동 선택.
    int   m_npointsInput   = 50;     ///< segment당 interpolation point 수. UI에서 10~500 범위로 clamp한다.
    bool  m_showVectors    = true;   ///< reciprocal lattice vector actor 표시 여부.
    bool  m_showLabels     = true;   ///< special k-point label actor 표시 여부.
    bool  m_showingBZ      = false;  ///< UI가 추적하는 현재 BZ/crystal mode.
    std::string m_lastErrorMessage;  ///< 마지막 enter/update 실패 메시지. status section에 표시한다.
    /// @}

    /**
     * @brief band path 문자열과 interpolation point 입력 UI를 렌더링한다.
     */
    void renderBandpathConfig();

    /**
     * @brief reciprocal vector와 special point label 표시 option을 렌더링한다.
     *
     * @details BZ mode 중 option이 바뀌면 현재 path/npoints로 BZ plot을 즉시 재생성한다.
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
     * @brief 현재 cell matrix에서 감지한 lattice type의 special k-point table을 렌더링한다.
     */
    void renderSpecialPointsTable();

    /**
     * @brief 이전 inline BZ plot 구현을 보존한 legacy render helper.
     *
     * @details 현재 render() 경로에서는 호출되지 않는다. 새 동작은 section helper와
     * AtomsTemplate::enterBZPlotMode()/exitBZPlotMode()로 분리되어 있다.
     */
    void renderBZplot();
};

} // namespace ui
} // namespace atoms
