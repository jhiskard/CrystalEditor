/**
 * @file periodic_table_ui.h
 * @brief Periodic Table 섹션에서 원소 선택과 atom 생성 입력 UI를 선언한다.
 *
 * @details PeriodicTableUI는 ElementDatabase의 원소 metadata와 periodic table 위치 정보를 ImGui
 * button grid로 표시한다. 사용자가 원소와 좌표를 선택하면 BuildService와 legacy gateway를 통해
 * 기존 atom 생성 계약을 보존하며, fractional 좌표 입력은 unit cell이 있을 때만 허용한다.
 *
 * @warning fractional 좌표 입력은 Build facade의 cell 변환을 거쳐 Cartesian 좌표로 atom을 생성한다.
 * unit cell 생성/변경 경로, atom group 갱신, bond 재생성 정책과 함께 확인해야 한다.
 */
#pragma once

#include <imgui.h>
#include <string>
#include <vector>

// Forward declarations
class AtomsSceneRuntime;

namespace atoms {

namespace domain {
class ElementDatabase;
struct ElementInfo;
} // atoms
} // domain

namespace ui::build {

/**
 * @brief Periodic Table 기반 atom 생성 UI class.
 *
 * @details render()는 classification filter, main periodic table, lanthanide/actinide row, 선택
 * 원소 상세 정보와 atom 생성 form을 순서대로 렌더링한다. 이 class는 선택 원소와 입력 좌표만
 * 보관하며, atom 생성과 renderer/domain state 갱신은 Build application gateway에 위임한다.
 */
class PeriodicTableUI {
public:
    /**
     * @brief parent AtomsSceneRuntime에 연결된 Periodic Table UI를 생성한다.
     *
     * @param[in] parent atom 생성과 unit cell 상태 조회 API를 제공하는 상위 객체.
     *
     * @pre renderSelectedElementDetails()는 parent가 non-null이라고 가정한다.
     */
    explicit PeriodicTableUI(AtomsSceneRuntime* parent);
    
    /**
     * @brief 기본 소멸자.
     */
    ~PeriodicTableUI() = default;
    
    /**
     * @brief Periodic Table UI 전체를 렌더링한다.
     *
     * @details AtomsSceneRuntime의 Crystal Builder section 또는 main window UI에서 호출된다. 선택된 원소가
     * 있을 때만 atom position 입력과 Add button을 표시한다.
     */
    void render();
    
    /**
     * @brief 현재 선택된 원소 symbol을 반환한다.
     *
     * @return 선택된 원소 기호. 선택이 없으면 빈 문자열.
     */
    std::string getSelectedElementSymbol() const;
    
    /**
     * @brief 현재 원소 선택 상태를 초기화한다.
     *
     * @post m_selectedElementSymbol이 빈 문자열로 돌아가고 좌표 입력값은 유지된다.
     */
    void clearSelection();
    
private:
    // ========================================================================
    // 렌더링 메서드
    // ========================================================================
    
    /**
     * @brief 원소 classification filter ComboBox를 렌더링한다.
     */
    void renderCategoryFilter();
    
    /**
     * @brief main periodic table row를 렌더링한다.
     *
     * @details period 1~7, group 1~18 grid를 순회하고, ElementDatabase position 정보와 현재
     * classification filter를 기준으로 button 또는 빈 cell을 배치한다.
     */
    void renderMainPeriodicTable();
    
    /**
     * @brief lanthanide row(period 8)를 렌더링한다.
     */
    void renderLanthanides();
    
    /**
     * @brief actinide row(period 9)를 렌더링한다.
     */
    void renderActinides();
    
    /**
     * @brief 선택 원소의 좌표 입력과 Add button을 렌더링한다.
     *
     * @details Cartesian 입력은 항상 가능하고, fractional 입력은 parent가 unit cell을 가진 경우에만
     * 활성화된다. Add button은 선택 원소의 색상과 covalent radius를 사용해 atom 생성을 요청한다.
     */
    void renderSelectedElementDetails();
    
    /**
     * @brief 개별 원소 button을 렌더링한다.
     *
     * @param[in] element 표시할 원소 metadata.
     * @param[in] buttonSize 현재 창 폭에 맞춰 scale된 정사각 button 크기.
     */
    void renderElementButton(const atoms::domain::ElementInfo& element, 
                            float buttonSize);
    
    /**
     * @brief 원소 button hover tooltip을 렌더링한다.
     *
     * @param[in] element tooltip에 표시할 원소 metadata.
     */
    void renderElementTooltip(const atoms::domain::ElementInfo& element);
    
    // ========================================================================
    // 유틸리티 메서드
    // ========================================================================
    
    /**
     * @brief 현재 classification filter에서 원소를 표시해야 하는지 판단한다.
     *
     * @param[in] element 검사할 원소 metadata.
     * @return 표시 대상이면 true.
     */
    bool shouldShowElement(const atoms::domain::ElementInfo& element) const;
    
    /**
     * @brief hover 상태의 button 색상을 계산한다.
     *
     * @param[in] baseColor 원소 기본 button 색상.
     * @return 밝기를 높인 hover 색상.
     */
    ImVec4 calculateHoveredColor(const ImVec4& baseColor) const;
    
    /**
     * @brief active/click 상태의 button 색상을 계산한다.
     *
     * @param[in] baseColor 원소 기본 button 색상.
     * @return 밝기를 낮춘 active 색상.
     */
    ImVec4 calculateActiveColor(const ImVec4& baseColor) const;
    
    // ========================================================================
    // 멤버 변수
    // ========================================================================
    
    AtomsSceneRuntime* m_parent;                      ///< atom 생성과 unit cell 상태 조회를 위임할 parent.
    atoms::domain::ElementDatabase* m_elementDB;  ///< 원소 metadata와 table 위치 정보를 제공하는 singleton database.
    
    // UI 상태 변수
    std::string m_selectedElementSymbol;    ///< 선택된 원소 기호. 빈 문자열이면 선택 없음.
    int m_category;                         ///< 원소 classification filter index. 0은 All Elements.
    float m_atomPosition[3];                ///< Cartesian atom position 입력값.
    bool m_useFractionalCoords;             ///< true이면 unit cell 기준 fractional 좌표 입력을 사용한다.
    
    // 레이아웃 상수
    static constexpr float BUTTON_SIZE = 40.0f;     ///< scale 적용 전 기본 원소 button 크기.
    static constexpr float SPACING = 2.0f;          ///< scale 적용 전 원소 button 간격.
    static constexpr float TOTAL_WIDTH = (BUTTON_SIZE + SPACING) * 18 + SPACING;  ///< 18족 table 기준 폭.
};

} // namespace ui::build
