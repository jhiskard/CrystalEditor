/**
 * @file bz_plot_ui.cpp
 * @brief BZPlotUI의 band path 입력, option 변경, BZ/crystal mode 전환, special point table을 구현한다.
 *
 * @details 현재 활성 render 경로는 작은 section helper들로 나뉘며, BZ 계산과 VTK actor 구성은
 * AtomsTemplate::enterBZPlotMode()와 exitBZPlotMode()에 위임한다. UI는 입력값과 마지막 오류,
 * 표시 mode만 추적하고, 현재 cell matrix의 lattice type을 감지해 special k-point table을 표시한다.
 *
 * @warning option 변경은 BZ mode 중 즉시 enterBZPlotMode()를 다시 호출해 plot을 재생성한다.
 * path/npoints validation과 renderer 상태 복구는 parent/domain controller 경로와 함께 확인해야 한다.
 */
#include "bz_plot_ui.h"
#include "../atoms_template.h"
#include "../domain/special_points.h"
#include "../domain/cell_manager.h"
#include "../../app.h"
#include "../../config/log_config.h"

#include <algorithm>
#include <cstdio>

namespace atoms {
namespace ui {

BZPlotUI::BZPlotUI(AtomsTemplate* parent)
    : m_parent(parent)
{
    SPDLOG_DEBUG("BZPlotUI initialized");
}

void BZPlotUI::SetShowingBZ(bool showing) {
    // 외부에서 BZ mode를 종료한 경우 UI status와 오래된 error message가 남지 않게 동기화한다.
    m_showingBZ = showing;
    if (!m_showingBZ) {
        m_lastErrorMessage.clear();
    }
}

void BZPlotUI::render() {
    // parent가 없으면 BZ controller와 renderer 전환 API를 사용할 수 없으므로 action UI를 막는다.
    if (!m_parent) {
        ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f),
                           "BZPlotUI: AtomsTemplate is not available.");
        return;
    }

    // 1. 입력값 -> 2. 표시 option -> 3. mode action -> 4. 상태 -> 5. lattice special point 정보 순서로 배치한다.
    // renderBZplot()은 legacy helper로 남아 있으며 현재 활성 UI path에서는 호출하지 않는다.
    renderBandpathConfig();
    ImGui::Spacing();
    renderOptions();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    renderToggleAndClearButtons();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    renderStatus();
    ImGui::Spacing();
    renderSpecialPointsTable();
    // renderBZplot();
}

void BZPlotUI::renderBandpathConfig() {
    ImGui::Text("Bandpath Configuration:");
    ImGui::Spacing();

    // Path 입력
    // "All"은 SpecialPointsDatabase가 현재 lattice type의 기본 path를 선택하도록 하는 예약어이다.
    ImGui::AlignTextToFramePadding();
    ImGui::Text("Path:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(250.0f);
    ImGui::InputText("##path", m_pathInput, IM_ARRAYSIZE(m_pathInput));
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Enter k-point path using special point symbols\n"
            "Examples:\n"
            "  - All (automatic path selection based on lattice)\n"
            "  - GXMGRX (cubic)\n"
            "  - GXMGRX,MR (with branch)\n"
            "  - GKLUWLK (hexagonal)"
        );
    }

    // Npoints 입력
    // 입력 직후 10~500 범위로 clamp해 domain controller로 과도한 보간 수가 넘어가지 않게 한다.
    ImGui::AlignTextToFramePadding();
    ImGui::Text("Npoints:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(240.0f);
    if (ImGui::InputInt("##npoints", &m_npointsInput)) {
        if (m_npointsInput < 10)  m_npointsInput = 10;
        if (m_npointsInput > 500) m_npointsInput = 500;
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Number of interpolation points along each path segment.\n"
            "Typical range: 10 - 200."
        );
    }
}

void BZPlotUI::renderOptions() {
    ImGui::Text("Options:");
    ImGui::Spacing();

    // option 변경 여부를 감지해 BZ mode 중에만 plot을 즉시 재생성한다.
    bool prevShowVectors = m_showVectors;
    bool prevShowLabels  = m_showLabels;

    // reciprocal vector 표시 toggle.
    ImGui::Checkbox("Show reciprocal vectors", &m_showVectors);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Toggle visibility of reciprocal lattice vectors.");
    }

    // special k-point label 표시 toggle.
    ImGui::Checkbox("Show special point labels", &m_showLabels);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Toggle labels for special k-points.");
    }

    bool vectorsChanged = (prevShowVectors != m_showVectors);
    bool labelsChanged  = (prevShowLabels  != m_showLabels);
    bool optionsChanged = vectorsChanged || labelsChanged;

    // 이미 BZ Plot 모드일 때만 즉시 업데이트
    // crystal mode에서는 다음 "Show BZ Plot" 클릭 시 현재 option이 적용된다.
    if (optionsChanged && m_showingBZ && m_parent) {
        m_lastErrorMessage.clear();

        std::string pathStr(m_pathInput);
        int npoints = m_npointsInput;

        // 현재 option 값을 그대로 넘겨 전체 BZ plot을 다시 생성한다.
        // controller는 기존 BZ actor 정리와 crystal/BZ visibility 전환을 함께 처리한다.
        bool success = m_parent->enterBZPlotMode(
            pathStr,
            npoints,
            m_showVectors,
            m_showLabels,
            m_lastErrorMessage
        );

        // 실패하면 status section에서 같은 message를 표시하고, log에는 원인 추적용으로 남긴다.
        if (!success && !m_lastErrorMessage.empty()) {
            SPDLOG_ERROR("Failed to update BZ options: {}", m_lastErrorMessage);
        }
    }
}

void BZPlotUI::renderToggleAndClearButtons() {
    // 두 버튼 label 중 긴 쪽을 기준으로 폭을 맞춰 mode 전환 시 layout shift를 줄인다.
    const char* buttonText = m_showingBZ ? "Show Crystal" : "Show BZ Plot";
    const ImGuiStyle& style = ImGui::GetStyle();
    const float maxLabelWidth = std::max(
        std::max(ImGui::CalcTextSize("Show BZ Plot").x, ImGui::CalcTextSize("Show Crystal").x),
        ImGui::CalcTextSize("Clear BZ").x);
    const float minButtonWidth =
        maxLabelWidth + style.FramePadding.x * 2.0f + (App::UiScale() * 12.0f);
    const float availableWidth = ImGui::GetContentRegionAvail().x;
    const bool sameLineButtons =
        availableWidth >= (minButtonWidth * 2.0f + style.ItemSpacing.x);
    const float buttonWidth = sameLineButtons
        ? std::max(minButtonWidth, (availableWidth - style.ItemSpacing.x) * 0.5f)
        : availableWidth;
    const ImVec2 buttonSize(buttonWidth, 0.0f);

    // Show BZ Plot / Show Crystal 토글 버튼
    if (ImGui::Button(buttonText, buttonSize)) {
        m_lastErrorMessage.clear();

        if (!m_showingBZ) {
            // BZ Plot 모드 진입
            // 입력 buffer를 std::string으로 넘기고, parent가 path 해석과 renderer 전환을 담당한다.
            std::string pathStr(m_pathInput);
            int npoints = m_npointsInput;

            bool success = false;
            if (m_parent) {
                success = m_parent->enterBZPlotMode(
                    pathStr,
                    npoints,
                    m_showVectors,
                    m_showLabels,
                    m_lastErrorMessage
                );
            }

            if (success) {
                m_showingBZ = true;
            }
        } else {
            // Crystal 모드로 복귀
            // controller가 BZ actor를 숨기고 crystal actor visibility를 복원한다.
            if (m_parent) {
                m_parent->exitBZPlotMode();
            }
            m_showingBZ = false;
        }
    }

    if (sameLineButtons) {
        ImGui::SameLine();
    }

    // Clear BZ 버튼
    if (ImGui::Button("Clear BZ", buttonSize)) {
        m_lastErrorMessage.clear();
        if (m_parent) {
            // BZ Plot을 제거하고 crystal 모드로 복귀
            // already crystal mode인 경우에도 clear request를 parent에 위임해 stale BZ actor를 정리한다.
            m_parent->exitBZPlotMode();
        }
        m_showingBZ = false;
    }
}

void BZPlotUI::renderStatus() {
    ImGui::Spacing();

    // UI가 알고 있는 현재 mode와 option 상태를 짧게 표시한다.
    if (m_showingBZ) {
        ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f),
                           "● BZ Plot Mode");
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f),
                           "(vectors: %s, labels: %s)",
                           m_showVectors ? "ON" : "OFF",
                           m_showLabels ? "ON" : "OFF");
    } else {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f),
                           "● Crystal Mode");
    }

    // enter/update 실패 message는 action button 근처가 아니라 status section에 모아 보여준다.
    if (!m_lastErrorMessage.empty()) {
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
        ImGui::TextWrapped("Error: %s", m_lastErrorMessage.c_str());
        ImGui::PopStyleColor();
    }
}

void BZPlotUI::renderSpecialPointsTable() {
    // 격자 타입 감지 및 특수점 데이터 조회
    // cellInfo.matrix는 현재 unit cell 상태이며, SpecialPointsDatabase가 lattice family를 추정한다.
    std::string latticeType =
        atoms::domain::SpecialPointsDatabase::detectLatticeType(cellInfo.matrix);
    auto special_points =
        atoms::domain::SpecialPointsDatabase::getSpecialPoints(latticeType);

    ImGui::Spacing();
    ImGui::Text("Special k-points for lattice: %s", latticeType.c_str());
    ImGui::Spacing();

    if (special_points.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.0f, 1.0f),
                           "No special points to display");
        return;
    }

    // special point map을 label + fractional reciprocal coordinates(a,b,c) table로 표시한다.
    ImGui::Text("Total points: %zu", special_points.size());
    ImGui::Separator();
    ImGui::Spacing();

    ImGuiTableFlags tableFlags =
        ImGuiTableFlags_Borders |
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_SizingFixedFit;

    if (ImGui::BeginTable("SpecialPointsTable", 4, tableFlags)) {
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableSetupColumn("a", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("b", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("c", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableHeadersRow();

        auto labelColor = ImVec4(0.8f, 0.9f, 1.0f, 1.0f);

        // special point map은 label과 좌표 pair 단위로 순회한다.
        for (const auto& kv : special_points) {
            const std::string& label = kv.first;
            const auto& coords = kv.second;

            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(labelColor, "%s", label.c_str());

            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%.6f", coords[0]);

            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%.6f", coords[1]);

            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%.6f", coords[2]);
        }

        ImGui::EndTable();
    }
}

/*
// 기존 static 지역 변수들을 멤버로 이동한 뒤 남겨 둔 참고 block.
char  m_pathInput[128] = "All";
int   m_npointsInput   = 50;
bool  m_showVectors    = true;
bool  m_showLabels     = true;
bool  m_showingBZ      = false;
*/
void BZPlotUI::renderBZplot() {
    // Legacy path: 현재 render()에서는 호출하지 않는다.
    // 과거 구현 비교용으로 static state 기반 full UI/render 흐름을 보존한다.
    static char pathInput[128] = "All";
    static int npointsInput = 50;
    static bool showVectors = true;
    static bool showLabels = true;
    static bool showingBZ = false;  // BZ 표시 상태
    static std::string lastErrorMessage;
    
    // ========================================================================
    // 1. 입력 UI
    // ========================================================================
    
    ImGui::Text("Bandpath Configuration:");
    ImGui::Spacing();
    
    // Path 입력
    ImGui::AlignTextToFramePadding();
    ImGui::Text("Path:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(200);
    ImGui::InputText("##path", pathInput, IM_ARRAYSIZE(pathInput));
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Enter k-point path using special point symbols\n"
            "Examples:\n"
            "  - All (automatic path selection based on lattice)\n"
            "  - GXMGRX (cubic)\n"
            "  - GXMGRX,MR (with branch)\n"
            "  - GKLUWLK (hexagonal)"
        );
    }
    
    // Npoints 입력
    ImGui::AlignTextToFramePadding();
    ImGui::Text("Npoints:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(200);
    ImGui::InputInt("##npoints", &npointsInput);
    if (npointsInput < 10) npointsInput = 10;
    if (npointsInput > 500) npointsInput = 500;
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Number of interpolation points along the path (10-500)");
    }
    
    ImGui::Spacing();
    
    // 옵션 체크박스
    ImGui::Checkbox("Show reciprocal vectors", &showVectors);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Display the reciprocal lattice vectors (b1, b2, b3)");
    }
    
    ImGui::Checkbox("Show special point labels", &showLabels);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Display labels at high-symmetry points (Γ, X, M, etc.)");
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // ========================================================================
    // 2. 토글 버튼 (Show BZ Plot ↔ Show Crystal)
    // ========================================================================
    
    const char* buttonText = showingBZ ? "Show Crystal" : "Show BZ Plot";
    const ImGuiStyle& style = ImGui::GetStyle();
    const float maxLabelWidth = std::max(
        std::max(ImGui::CalcTextSize("Show BZ Plot").x, ImGui::CalcTextSize("Show Crystal").x),
        ImGui::CalcTextSize("Clear BZ").x);
    const float minButtonWidth =
        maxLabelWidth + style.FramePadding.x * 2.0f + (App::UiScale() * 12.0f);
    const float availableWidth = ImGui::GetContentRegionAvail().x;
    const bool sameLineButtons =
        availableWidth >= (minButtonWidth * 2.0f + style.ItemSpacing.x);
    const float buttonWidth = sameLineButtons
        ? std::max(minButtonWidth, (availableWidth - style.ItemSpacing.x) * 0.5f)
        : availableWidth;
    const ImVec2 buttonSize(buttonWidth, 0.0f);
    
    if (ImGui::Button(buttonText, buttonSize)) {
        if (!showingBZ) {
            // ============================================================
            // BZ Plot 표시 모드로 전환
            // ============================================================
            SPDLOG_INFO("=== Switching to BZ Plot mode ===");
            SPDLOG_INFO("Path: '{}', npoints: {}, vectors: {}, labels: {}", 
                       pathInput, npointsInput, showVectors, showLabels);
            
            lastErrorMessage.clear();
            
            try {
                // 1. 역격자 행렬 준비
                double cell[3][3];
                for (int i = 0; i < 3; i++) {
                    for (int j = 0; j < 3; j++) {
                        cell[i][j] = cellInfo.matrix[i][j];
                    }
                }
                double icell[3][3];
                for (int i = 0; i < 3; i++) {
                    for (int j = 0; j < 3; j++) {
                        // icell[i][j] = cellInfo.invmatrix[i][j];
                        // cellInfo.invmatrix is TRANSPOSED reciprocal lattice vectors...
                        icell[i][j] = cellInfo.invmatrix[j][i];
                    }
                }
                
                SPDLOG_DEBUG("Inverse cell matrix:");
                SPDLOG_DEBUG("  [{}, {}, {}]", icell[0][0], icell[0][1], icell[0][2]);
                SPDLOG_DEBUG("  [{}, {}, {}]", icell[1][0], icell[1][1], icell[1][2]);
                SPDLOG_DEBUG("  [{}, {}, {}]", icell[2][0], icell[2][1], icell[2][2]);
                
                // 2. BZ vertices 계산
                SPDLOG_INFO("Calculating BZ vertices...");
                auto bzData = atoms::domain::BZCalculator::calculateBZVertices(icell);
                
                if (!bzData.success) {
                    lastErrorMessage = "BZ calculation failed: " + bzData.errorMessage;
                    SPDLOG_ERROR("{}", lastErrorMessage);
                    return;
                }
                
                SPDLOG_INFO("BZ calculation successful. Facets: {}, Vertices in first facet: {}", 
                           bzData.facets.size(), 
                           bzData.facets.empty() ? 0 : bzData.facets[0].vertices.size());
                
                // 3. 기존 객체 숨기기 (원자, 결합, Unit Cell)
                SPDLOG_INFO("Hiding crystal structure...");
                
                if (m_parent->m_vtkRenderer) {
                    m_parent->m_vtkRenderer->setAllAtomGroupsVisible(false);
                    m_parent->m_vtkRenderer->setAllBondGroupsVisible(false);
                    
                    if (m_parent->isCellVisible()) {
                        m_parent->m_vtkRenderer->setUnitCellVisible(false);
                    }
                }
                
                // 4. "All" keyword 처리 - 현재 lattice type에 맞는 기본 path를 자동 선택한다.
                std::string pathStr(pathInput);
                
                if (pathStr == "All" || pathStr == "all" || pathStr == "ALL") {
                    SPDLOG_INFO("'All' keyword detected - determining lattice type automatically");

                    // 현재 cell matrix에서 lattice type을 감지한다.
                    std::string latticeType = atoms::domain::SpecialPointsDatabase::detectLatticeType(cellInfo.matrix);
                    
                    SPDLOG_INFO("Detected lattice type: {}", latticeType);
                    
                    // SpecialPointsDatabase에서 기본 경로 가져오기
                    pathStr = atoms::domain::SpecialPointsDatabase::getDefaultPath(latticeType);
                    
                    SPDLOG_INFO("Auto-selected path: '{}'", pathStr);
                }

                // 5. 완전한 BZ Plot 생성 (모든 요소 포함)
                if (m_parent->m_vtkRenderer) {
                    SPDLOG_INFO("Creating complete BZ Plot with path: '{}'", pathStr);
                    
                    m_parent->m_vtkRenderer->createCompleteBZPlot(
                        bzData,
                        cell, 
                        icell, 
                        showVectors,    // 역격자 벡터 표시
                        showLabels,     // 특수점 라벨 표시
                        pathStr,        // 밴드 경로
                        npointsInput    // 보간 점 개수
                    );
                    
                    SPDLOG_INFO("Complete BZ Plot created successfully");
                    
                    showingBZ = true;
                } 
                
                else {
                    lastErrorMessage = "VTKRenderer not initialized";
                    SPDLOG_ERROR("{}", lastErrorMessage);
                }
                
            } catch (const std::exception& e) {
                lastErrorMessage = std::string("Exception: ") + e.what();
                SPDLOG_ERROR("BZ Plot rendering failed: {}", lastErrorMessage);
            }
            
        } else {
            // ============================================================
            // Crystal 표시 모드로 전환
            // ============================================================
            SPDLOG_INFO("=== Switching to Crystal mode ===");
            
            // 1. BZ Plot 숨기기
            if (m_parent->m_vtkRenderer) {
                SPDLOG_INFO("Hiding BZ Plot...");
                m_parent->m_vtkRenderer->setBZPlotVisible(false);
            }
            
            // 2. 기존 객체 다시 표시 (원자, 결합, Unit Cell)
            SPDLOG_INFO("Showing crystal structure...");
            
            if (m_parent->m_vtkRenderer) {
                m_parent->m_vtkRenderer->setAllAtomGroupsVisible(true);
                m_parent->m_vtkRenderer->setAllBondGroupsVisible(true);
                
                if (m_parent->isCellVisible()) {
                    m_parent->m_vtkRenderer->setUnitCellVisible(true);
                }
            }
            
            showingBZ = false;
        }
        
        // 렌더링 업데이트
        VtkViewer::Instance().RequestRender();
    }
    
    if (sameLineButtons) {
        ImGui::SameLine();
    }
    
    // Clear 버튼
    if (ImGui::Button("Clear BZ", buttonSize)) {
        if (m_parent->m_vtkRenderer) {
            m_parent->m_vtkRenderer->clearBZPlot();
            
            // Crystal 모드로 돌아가기
            if (showingBZ) {
                if (m_parent->m_vtkRenderer) {
                    m_parent->m_vtkRenderer->setAllAtomGroupsVisible(true);
                    m_parent->m_vtkRenderer->setAllBondGroupsVisible(true);
                    
                    if (m_parent->isCellVisible()) {
                        m_parent->m_vtkRenderer->setUnitCellVisible(true);
                    }
                }
                showingBZ = false;
            }
            
            lastErrorMessage.clear();
            SPDLOG_INFO("BZ Plot cleared");
            VtkViewer::Instance().RequestRender();
        }
    }
    
    // ========================================================================
    // 3. 상태 표시
    // ========================================================================
    
    ImGui::Spacing();
    
    // 현재 모드 표시
    if (showingBZ) {
        ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), 
                         "● BZ Plot Mode");
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), 
                         "(vectors: %s, labels: %s)", 
                         showVectors ? "ON" : "OFF",
                         showLabels ? "ON" : "OFF");
    } else {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), 
                         "● Crystal Mode");
    }
    
    // 에러 메시지 표시
    if (!lastErrorMessage.empty()) {
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
        ImGui::TextWrapped("Error: %s", lastErrorMessage.c_str());
        ImGui::PopStyleColor();
    }
    
    // ========================================================================
    // 4. 추가 정보
    // ========================================================================
    
    ImGui::Spacing();
    
    // 격자 타입
    std::string latticeType;
    latticeType = atoms::domain::SpecialPointsDatabase::detectLatticeType(cellInfo.matrix);

    // special points 가져오기
    auto special_points = atoms::domain::SpecialPointsDatabase::getSpecialPoints(latticeType);

    // special points 출력
    // atoms::domain::SpecialPointsDatabase::printSpecialPointsTable(special_points);
    
    if (special_points.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.0f, 1.0f), "No special points to display");
    }
    
    else {
        ImGui::Text("Total points: %zu", special_points.size());
        ImGui::Separator();
        ImGui::Spacing();
        
        // ImGui 테이블 생성
        ImGuiTableFlags tableFlags = 
            ImGuiTableFlags_Borders | 
            ImGuiTableFlags_RowBg | 
            ImGuiTableFlags_SizingFixedFit;
        
        ImGui::BeginTable("SpecialPointsTable", 4, tableFlags);
        // 헤더 설정
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableSetupColumn("a", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("b", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("c", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableHeadersRow();
        
        // 데이터 행
        for (const auto& [label, coords] : special_points) {
            ImGui::TableNextRow();
            
            // Label 열
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%s", label.c_str());
            
            // a 열
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%.6f", coords[0]);
            
            // b 열
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%.6f", coords[1]);
            
            // c 열
            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%.6f", coords[2]);
        }
        ImGui::EndTable();
    }
}

} // namespace ui
} // namespace atoms
