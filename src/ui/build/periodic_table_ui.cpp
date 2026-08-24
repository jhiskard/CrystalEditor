/**
 * @file periodic_table_ui.cpp
 * @brief PeriodicTableUI의 classification filter, periodic table button grid, atom 생성 form을 구현한다.
 *
 * @details ElementDatabase singleton에서 원소 metadata와 periodic table 위치를 읽어 button grid를
 * 구성한다. 원소 선택 후 Cartesian 좌표 또는 unit cell 기반 fractional 좌표를 입력받고,
 * BuildService와 legacy gateway로 atom 생성과 renderer/domain 갱신을 위임한다.
 *
 * @warning fractional 좌표 mode는 parent의 unit cell 존재 여부에 의존한다. cellInfo.matrix가 바뀌는
 * 경로와 atom 생성 좌표 변환 경로를 함께 확인해야 한다.
 */
#include "periodic_table_ui.h"
#include "../../atoms/ui/ui_color_utils.h"
#include "../../atoms/atoms_template.h"
#include "../../atoms/domain/element_database.h"
#include "../../atoms/domain/cell_manager.h"
#include "../../build/application/build_service.h"
#include "../../build/infrastructure/legacy_atoms_template_build_gateway.h"
#include "../../config/log_config.h"
#include <cstdio>

namespace ui::build {

// ============================================================================
// 생성자
// ============================================================================

PeriodicTableUI::PeriodicTableUI(AtomsTemplate* parent)
    : m_parent(parent)
    , m_elementDB(&atoms::domain::ElementDatabase::getInstance())
    , m_selectedElementSymbol("")
    , m_category(0)
    , m_atomPosition{0.0f, 0.0f, 0.0f}
    , m_useFractionalCoords(false) {
    
    SPDLOG_DEBUG("PeriodicTableUI initialized");
}

// ============================================================================
// 메인 렌더링
// ============================================================================

void PeriodicTableUI::render() {
    // 카테고리 필터
    // filter는 table에서 표시할 원소만 바꾸며, 선택된 원소와 입력 좌표는 유지한다.
    renderCategoryFilter();
    
    // 선택된 원소 표시
    ImGui::TextWrapped("Click on an element to select it. Selected element: %s", 
                      m_selectedElementSymbol.empty() ? "None" : m_selectedElementSymbol.c_str());
    ImGui::Separator();
    
    // 메인 주기율표
    // period 1~7, group 1~18 영역을 먼저 그리고, f-block은 별도 row로 처리한다.
    renderMainPeriodicTable();
    
    // 란타넘족/악티늄족
    // All 또는 해당 category가 선택된 경우에만 f-block row를 표시한다.
    if (m_category == 0 || m_category == 9) {
        ImGui::Dummy(ImVec2(1.0f, 10.0f));
        renderLanthanides();
    }
    
    if (m_category == 0 || m_category == 10) {
        ImGui::Dummy(ImVec2(1.0f, 10.0f));
        renderActinides();
    }
    
    // 선택된 원소 상세 정보
    // 원소가 선택된 뒤에만 atom position 입력과 Add button을 노출한다.
    if (!m_selectedElementSymbol.empty()) {
        renderSelectedElementDetails();
    }
}

// ============================================================================
// 카테고리 필터
// ============================================================================

void PeriodicTableUI::renderCategoryFilter() {
    // category index는 shouldShowElement()의 switch와 같은 순서를 사용한다.
    const char* categoryNames[] = {
        "All Elements",
        "Non-metals",
        "Alkali Metals",
        "Alkaline Earth Metals",
        "Transition Metals",
        "Post-transition Metals",
        "Metalloid",
        "Halogens",
        "Noble Gases",
        "Lanthanide",
        "Actinide"
    };
    
    // 선택 즉시 category만 갱신한다. table은 같은 frame의 다음 render step에서 새 filter로 그려진다.
    if (ImGui::BeginCombo("Classification", categoryNames[m_category])) {
        for (int i = 0; i < 11; i++) {
            if (ImGui::Selectable(categoryNames[i], m_category == i)) {
                m_category = i;
                SPDLOG_DEBUG("Category changed to: {}", categoryNames[i]);
            }
        }
        ImGui::EndCombo();
    }
}

// ============================================================================
// 메인 주기율표 렌더링
// ============================================================================

void PeriodicTableUI::renderMainPeriodicTable() {
    // 창 너비에 맞게 스케일 조정
    // TOTAL_WIDTH는 18족 전체 폭 기준이며, 창 폭에 맞춰 button과 spacing을 같이 scale한다.
    const float availWidth = ImGui::GetContentRegionAvail().x;
    const float scale = availWidth / TOTAL_WIDTH;
    const float scaledButtonSize = BUTTON_SIZE * scale;
    const float scaledSpacing = SPACING * scale;
    
    // 스타일 설정
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(scaledSpacing, scaledSpacing));
    
    // 주기율표 순회 (1-7주기, 1-18족)
    for (int period = 1; period <= 7; period++) {
        for (int group = 1; group <= 18; group++) {
            // 해당 위치에 원소 찾기
            // ElementDatabase의 position metadata를 조회해 현재 grid cell에 놓일 원소를 찾는다.
            const atoms::domain::ElementInfo* element = nullptr;
            
            auto allSymbols = m_elementDB->getAllSymbols();
            for (const auto& symbol : allSymbols) {
                auto pos = m_elementDB->getElementPosition(symbol);
                if (pos.period == period && pos.group == group) {
                    element = m_elementDB->getElementInfo(symbol);
                    break;
                }
            }
            
            // 같은 줄에 배치
            if (group > 1) {
                ImGui::SameLine();
            }
            
            if (element && shouldShowElement(*element)) {
                // 원소 버튼 렌더링
                // filter를 통과한 원소만 button을 그리고, 나머지는 grid 정렬을 위해 빈 cell을 둔다.
                renderElementButton(*element, scaledButtonSize);
            } else {
                // 빈 공간 또는 필터링된 원소
                ImGui::Dummy(ImVec2(scaledButtonSize, scaledButtonSize));
            }
        }
    }
    
    ImGui::PopStyleVar(); // ItemSpacing
}

// ============================================================================
// 란타넘족 렌더링
// ============================================================================

void PeriodicTableUI::renderLanthanides() {
    ImGui::Text("Lanthanides:");
    
    // 창 너비에 맞게 스케일 조정
    // main table과 같은 TOTAL_WIDTH 기준을 사용해 f-block row도 같은 scale로 맞춘다.
    const float availWidth = ImGui::GetContentRegionAvail().x;
    const float scale = availWidth / TOTAL_WIDTH;
    const float scaledButtonSize = BUTTON_SIZE * scale;
    const float scaledSpacing = SPACING * scale;
    
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(scaledSpacing, scaledSpacing));
    
    // Period 8, Group 3-17
    // ElementDatabase에서는 f-block을 별도 period 값으로 배치해 main table과 분리한다.
    for (int group = 3; group <= 17; group++) {
        const atoms::domain::ElementInfo* element = nullptr;
        
        auto allSymbols = m_elementDB->getAllSymbols();
        for (const auto& symbol : allSymbols) {
            auto pos = m_elementDB->getElementPosition(symbol);
            if (pos.period == 8 && pos.group == group) {
                element = m_elementDB->getElementInfo(symbol);
                break;
            }
        }
        
        if (group > 3) {
            ImGui::SameLine();
        }
        
        if (element) {
            renderElementButton(*element, scaledButtonSize);
        } else {
            ImGui::Dummy(ImVec2(scaledButtonSize, scaledButtonSize));
        }
    }
    
    ImGui::PopStyleVar();
}

// ============================================================================
// 악티늄족 렌더링
// ============================================================================

void PeriodicTableUI::renderActinides() {
    ImGui::Text("Actinides:");
    
    // 창 너비에 맞게 스케일 조정
    // lanthanide row와 동일한 scale/spacing 계산을 사용한다.
    const float availWidth = ImGui::GetContentRegionAvail().x;
    const float scale = availWidth / TOTAL_WIDTH;
    const float scaledButtonSize = BUTTON_SIZE * scale;
    const float scaledSpacing = SPACING * scale;
    
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(scaledSpacing, scaledSpacing));
    
    // Period 9, Group 3-17
    // actinide row도 ElementDatabase의 위치 metadata를 기준으로 button을 채운다.
    for (int group = 3; group <= 17; group++) {
        const atoms::domain::ElementInfo* element = nullptr;
        
        auto allSymbols = m_elementDB->getAllSymbols();
        for (const auto& symbol : allSymbols) {
            auto pos = m_elementDB->getElementPosition(symbol);
            if (pos.period == 9 && pos.group == group) {
                element = m_elementDB->getElementInfo(symbol);
                break;
            }
        }
        
        if (group > 3) {
            ImGui::SameLine();
        }
        
        if (element) {
            renderElementButton(*element, scaledButtonSize);
        } else {
            ImGui::Dummy(ImVec2(scaledButtonSize, scaledButtonSize));
        }
    }
    
    ImGui::PopStyleVar();
}

// ============================================================================
// 개별 원소 버튼 렌더링
// ============================================================================

void PeriodicTableUI::renderElementButton(const atoms::domain::ElementInfo& element, 
                                          float buttonSize) {
    // 색상 정보를 스택에 푸시할 개수 추적
    // 선택 border까지 조건부로 push하므로 count 기반 pop으로 style stack 균형을 유지한다.
    int pushedColors = 0;
    int pushedVars = 0;
    
    // 호버 및 액티브 색상 계산
    // domain Color4f를 ImGui 색상으로 변환한 뒤 hover/active/contrast 색상을 계산한다.
    ImVec4 baseColor = atoms::ui::ToImVec4(element.defaultColor);
    ImVec4 hoveredColor = calculateHoveredColor(baseColor);
    ImVec4 activeColor = calculateActiveColor(baseColor);
    ImVec4 textColor = atoms::ui::GetContrastTextColor(baseColor);

    // 원소 버튼 스타일 설정
    ImGui::PushStyleColor(ImGuiCol_Button, baseColor);
    pushedColors++;
    
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hoveredColor);
    pushedColors++;
    
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeColor);
    pushedColors++;
    
    ImGui::PushStyleColor(ImGuiCol_Text, textColor);
    pushedColors++;
    
    // 선택된 원소는 테두리로 표시
    // 선택 상태는 symbol 문자열 비교로 판단한다.
    if (element.symbol == m_selectedElementSymbol) {
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        pushedColors++;
        
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 2.0f);
        pushedVars++;
    }
    
    // 버튼 생성
    // label은 symbol과 atomic number를 함께 보여 작은 button에서도 원소를 구분하게 한다.
    char buttonLabel[16];
    snprintf(buttonLabel, sizeof(buttonLabel), "%s\n%d", 
             element.symbol.c_str(), element.atomicNumber);
    
    if (ImGui::Button(buttonLabel, ImVec2(buttonSize, buttonSize))) {
        m_selectedElementSymbol = element.symbol;
        SPDLOG_DEBUG("Selected element: {}", element.symbol);
    }
    
    // 마우스 호버 시 툴팁 표시
    // 상세 metadata는 table cell을 크게 만들지 않고 tooltip에 모은다.
    if (ImGui::IsItemHovered()) {
        renderElementTooltip(element);
    }
    
    // 스타일 스택 정리
    if (pushedColors > 0) {
        ImGui::PopStyleColor(pushedColors);
    }
    if (pushedVars > 0) {
        ImGui::PopStyleVar(pushedVars);
    }
}

// ============================================================================
// 원소 툴팁 렌더링
// ============================================================================

void PeriodicTableUI::renderElementTooltip(const atoms::domain::ElementInfo& element) {
    // 툴팁용 별도 스타일 관리
    // button에서 push한 text color와 독립적으로 tooltip 가독성을 보장한다.
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    
    ImGui::BeginTooltip();
    ImGui::Text("%s (%s)", element.name.c_str(), element.symbol.c_str());
    ImGui::Text("Atomic Number: %d", element.atomicNumber);
    ImGui::Text("Atomic Mass: %.4f", element.atomicMass);
    ImGui::Text("Covalent Radius: %.2f Å", element.covalentRadius);
    ImGui::Text("Group: %d, Period: %d", element.groupNumber, element.period);
    ImGui::Text("Classification: %s", element.classification.c_str());
    ImGui::EndTooltip();
    
    ImGui::PopStyleColor(); // 툴팁용 색상만 Pop
}

// ============================================================================
// 선택된 원소 상세 정보
// ============================================================================

void PeriodicTableUI::renderSelectedElementDetails() {
    // 선택 symbol이 ElementDatabase에 없으면 stale selection으로 보고 상세 UI를 건너뛴다.
    const atoms::domain::ElementInfo* element = m_elementDB->getElementInfo(m_selectedElementSymbol);
    if (!element) {
        return;
    }
    
    ImGui::Separator();
    ImGui::Text("Atom Position");
    
    // Cell이 없는 경우 체크박스 비활성화
    // fractional 좌표는 unit cell matrix가 있어야 Cartesian 좌표로 변환할 수 있다.
    ::build::infrastructure::LegacyAtomsTemplateBuildGateway buildGateway(m_parent);
    bool hasCellInfo = buildGateway.HasUnitCell();
    
    if (!hasCellInfo) {
        ImGui::BeginDisabled();
    }
    
    // 분율 좌표 사용 여부 체크박스
    ImGui::Checkbox("Use Fractional Coordinates##PeriodicTable", &m_useFractionalCoords);
    
    // 체크박스 툴팁
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && !hasCellInfo) {
        ImGui::BeginTooltip();
        ImGui::Text("Fractional coordinates require a unit cell.");
        ImGui::Text("Please create or import a cell first.");
        ImGui::EndTooltip();
    } else if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Fractional coordinates are relative to the unit cell axes");
        ImGui::Text("(values from 0 to 1)");
        ImGui::EndTooltip();
    }
    
    if (!hasCellInfo) {
        ImGui::EndDisabled();
    }
    
    // 좌표 입력 및 추가 버튼
    // fractional 입력은 static buffer를 사용해 mode 전환이나 frame 갱신 중에도 마지막 값을 보존한다.
    if (m_useFractionalCoords && hasCellInfo) {
        static float fracPosition[3] = {0.0f, 0.0f, 0.0f};
        
        ImGui::DragFloat3("Fractional (a,b,c)", fracPosition, 0.01f, 0.0f, 1.0f);
        
        if (ImGui::Button("Add to Structure")) {
            // Fractional 좌표를 Cartesian 좌표로 변환
            // createAtomSphere()는 Cartesian 좌표를 받으므로 cellInfo.matrix로 먼저 변환한다.
            float cartPosition[3];
            atoms::domain::fractionalToCartesian(
                fracPosition,
                cartPosition,
                cellInfo.matrix);
            
            // Phase 6 책임 분리: atom 생성 side effect는 BuildService와 legacy gateway를 거쳐 보존한다.
            ::build::application::BuildService::CreateAtom(
                buildGateway,
                element->symbol.c_str(),
                element->defaultColor,
                element->covalentRadius,
                cartPosition
            );
            
            SPDLOG_INFO("Added {} atom at fractional position ({:.3f}, {:.3f}, {:.3f})",
                       element->symbol, fracPosition[0], fracPosition[1], fracPosition[2]);
        }
    } else {
        // 직교 좌표 입력
        // Cartesian mode는 unit cell이 없어도 바로 atom 생성에 사용할 수 있다.
        ImGui::DragFloat3("Position (X,Y,Z)", m_atomPosition, 0.1f);
        
        if (ImGui::Button("Add to Structure")) {
            // Phase 6 책임 분리: 입력값은 이미 Cartesian 좌표이므로 변환 없이 gateway에 전달한다.
            ::build::application::BuildService::CreateAtom(
                buildGateway,
                element->symbol.c_str(),
                element->defaultColor,
                element->covalentRadius,
                m_atomPosition
            );
            
            SPDLOG_INFO("Added {} atom at cartesian position ({:.3f}, {:.3f}, {:.3f})",
                       element->symbol, m_atomPosition[0], m_atomPosition[1], m_atomPosition[2]);
        }
    }
}

// ============================================================================
// 유틸리티 메서드
// ============================================================================

bool PeriodicTableUI::shouldShowElement(const atoms::domain::ElementInfo& element) const {
    if (m_category == 0) {
        return true; // All Elements
    }
    
    // category index를 ElementDatabase의 classification 문자열과 매핑한다.
    const char* targetClassification = nullptr;
    
    switch (m_category) {
        case 1: targetClassification = "Non-metals"; break;
        case 2: targetClassification = "Alkali Metals"; break;
        case 3: targetClassification = "Alkaline Earth Metals"; break;
        case 4: targetClassification = "Transition Metals"; break;
        case 5: targetClassification = "Post-transition Metals"; break;
        case 6: targetClassification = "Metalloid"; break;
        case 7: targetClassification = "Halogens"; break;
        case 8: targetClassification = "Noble Gases"; break;
        case 9: targetClassification = "Lanthanide"; break;
        case 10: targetClassification = "Actinide"; break;
        default: return true;
    }
    
    return element.classification == targetClassification;
}

ImVec4 PeriodicTableUI::calculateHoveredColor(const ImVec4& baseColor) const {
    // base color를 약간 밝게 만들어 hover feedback을 준다.
    return ImVec4(
        baseColor.x * 1.2f,
        baseColor.y * 1.2f,
        baseColor.z * 1.2f,
        baseColor.w
    );
}

ImVec4 PeriodicTableUI::calculateActiveColor(const ImVec4& baseColor) const {
    // active/click 상태에서는 base color를 어둡게 만들어 눌림감을 준다.
    return ImVec4(
        baseColor.x * 0.8f,
        baseColor.y * 0.8f,
        baseColor.z * 0.8f,
        baseColor.w
    );
}

// ============================================================================
// Getter 메서드
// ============================================================================

std::string PeriodicTableUI::getSelectedElementSymbol() const {
    return m_selectedElementSymbol;
}

void PeriodicTableUI::clearSelection() {
    m_selectedElementSymbol = "";
    SPDLOG_DEBUG("Cleared element selection");
}

} // namespace ui::build
