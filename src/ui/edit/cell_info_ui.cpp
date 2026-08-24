/**
 * @file cell_info_ui.cpp
 * @brief CellInfoUI의 edit mode toggle과 3x3 unit cell matrix table을 구현한다.
 *
 * @details UI는 cellInfo.matrix 값을 직접 table cell로 보여주고, edit mode에서 InputFloat를 통해
 * 수정한다. 입력 중에는 modified flag만 세우고, edit mode 종료 시 EditService와 legacy gateway로
 * inverse matrix, unit cell actor, atom fractional 좌표, surrounding atom 상태를 갱신한다.
 *
 * @warning cellInfo.matrix가 singular 또는 near-singular가 되면 domain layer의 inverse 계산이 identity
 * fallback을 사용할 수 있다. matrix validation 정책을 바꾸면 cell_manager와 함께 확인해야 한다.
 */
#include "cell_info_ui.h"
#include "../../atoms/atoms_template.h"
#include "../../atoms/domain/cell_manager.h"   // cellInfo, calculateInverseMatrix, cartesianToFractional
#include "../../edit/application/cell_edit_service.h"
#include "../../edit/infrastructure/legacy_atoms_template_edit_gateway.h"
#include "../../config/log_config.h"
#include <cstdio>  // snprintf


namespace ui::edit {

CellInfoUI::CellInfoUI(AtomsTemplate* parent)
    : m_parent(parent) {
    SPDLOG_DEBUG("CellInfoUI initialized");
}

void CellInfoUI::applyCellChangesOnEditEnd() {
    // parent가 없으면 BatchGuard와 domain apply 경로가 없으므로 변경 적용을 중단한다.
    if (!m_parent) {
        SPDLOG_ERROR("CellInfoUI::applyCellChangesOnEditEnd called with null parent");
        return;
    }

    // Phase 6 책임 분리: 실제 cell 적용은 EditService와 legacy gateway를 거쳐 기존 계약을 보존한다.
    ::edit::infrastructure::LegacyAtomsTemplateEditGateway editGateway(m_parent);
    ::edit::application::CellEditService::Apply(editGateway);
}

void CellInfoUI::render() {
    // parent가 없으면 cell 변경 적용이 불가능하므로 editable table을 노출하지 않는다.
    if (!m_parent) {
        ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f),
                           "CellInfoUI: AtomsTemplate is not available.");
        return;
    }

    // 1. matrix table은 3개 lattice vector row와 x/y/z component column으로 고정 렌더링한다.
    ImGuiTableFlags tableFlags =
        ImGuiTableFlags_SizingFixedFit | 
        ImGuiTableFlags_Borders |
        ImGuiTableFlags_RowBg;

    ImGuiTableFlags columnFlags = ImGuiTableColumnFlags_WidthStretch;
    
    // Edit mode 토글
    // edit mode는 matrix 값을 즉시 renderer에 적용하지 않고, 종료 frame에서 한 번에 apply한다.
    ImGui::Checkbox("Edit mode##cellEdit", &m_editMode);

    // Edit mode 종료( true → false ) 시 셀 변경 적용
    // previous/current state 비교로 checkbox가 꺼지는 순간을 감지한다.
    if (m_prevEditMode && !m_editMode) {
        applyCellChangesOnEditEnd();
    }
    m_prevEditMode = m_editMode;
    
    // Cell matrix 테이블 표시
    // cellInfo.matrix는 domain 전역 상태이며, table의 입력 cell이 이 값을 직접 수정한다.
    if (ImGui::BeginTable("CellMatrix", 4, tableFlags)) {
        // 헤더 설정
        ImGui::TableSetupColumn("",  columnFlags, 50.0f);
        ImGui::TableSetupColumn("x", columnFlags, 100.0f);
        ImGui::TableSetupColumn("y", columnFlags, 100.0f);
        ImGui::TableSetupColumn("z", columnFlags, 100.0f);
        ImGui::TableHeadersRow();
        
        // 행 라벨
        const char* rowLabels[] = { "v1", "v2", "v3" };
        
        for (int row = 0; row < 3; row++) {
            ImGui::TableNextRow();
            
            // 첫 번째 열: 행 라벨
            // row는 lattice vector index(v1/v2/v3), column은 x/y/z component를 의미한다.
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%s", rowLabels[row]);
            
            // 나머지 열: 매트릭스 값들
            for (int col = 0; col < 3; col++) {
                ImGui::TableSetColumnIndex(col + 1);

                // edit mode에서는 각 matrix element를 독립 input으로 편집한다.
                // 값이 바뀌면 modified flag만 세우고 apply는 edit mode 종료까지 지연한다.
                if (m_editMode) {
                    char id[32];
                    std::snprintf(id, sizeof(id), "##cell_%d_%d", row, col);
                    if (ImGui::InputFloat(
                            id,
                            &cellInfo.matrix[row][col],
                            0.0f,
                            0.0f,
                            "%.6f")) {
                        SPDLOG_DEBUG("Cell matrix[{}][{}] changed to: {:.6f}",
                                     row, col, cellInfo.matrix[row][col]);
                        cellInfo.modified = true;
                    }
                } else {
                    ImGui::Text("%.6f", cellInfo.matrix[row][col]);
                }
            }
        }
        
        ImGui::EndTable();
    }
    
    // Edit mode 안내 메시지
    // batch 적용 시점과 성능 최적화 의도를 사용자에게 명확히 알려준다.
    if (m_editMode) {
        ImGui::Separator();
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.0f, 1.0f), "[Edit Mode Active]");
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 1.0f, 1.0f),
                           "Uncheck 'Edit mode' to apply cell changes");
        ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f),
                           "⚡ Changes will be batched for optimal performance");
    }
}

} // namespace ui::edit
