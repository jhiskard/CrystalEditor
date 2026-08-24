/**
 * @file atom_editor_ui.cpp
 * @brief AtomEditorUI의 Created Atoms table, 선택/이동/radius 편집 UI를 구현한다.
 *
 * @details 이 구현은 createdAtoms와 선택적으로 surroundingAtoms를 한 table에 표시한다.
 * ORIGINAL atom은 직접 선택/편집할 수 있고, SURROUNDING atom은 boundary 시각화 결과로만 표시한다.
 * 좌표 입력은 Cartesian/Fractional 양쪽 임시 좌표를 즉시 동기화하고, edit mode 종료 또는 bulk
 * 적용 버튼에서 AtomsTemplate를 통해 renderer와 bond 상태를 갱신한다.
 *
 * @warning 삭제/복원과 bulk 편집은 createdAtoms, atomGroups, surroundingAtoms, createdBonds를 함께
 * 바꾸므로 parent AtomsTemplate의 batch guard와 selection visual sync 경로를 유지해야 한다.
 */
#include "atom_editor_ui.h"
#include "../../atoms/ui/ui_color_utils.h"
#include "../../atoms/atoms_template.h"
#include "../../atoms/domain/atom_manager.h"
#include "../../atoms/domain/bond_manager.h"
#include "../../atoms/domain/cell_manager.h"
#include "../../edit/application/atom_edit_service.h"
#include "../../edit/infrastructure/legacy_atoms_template_edit_gateway.h"
#include "../../config/log_config.h"
#include <algorithm>
#include <unordered_map>

namespace ui::edit {

using atoms::domain::createdAtoms;
using atoms::domain::surroundingAtoms;
using atoms::domain::createdBonds;
using atoms::domain::surroundingBonds;
using atoms::domain::atomGroups;

AtomEditorUI::AtomEditorUI(AtomsTemplate* parent)
    : m_parent(parent) {
    SPDLOG_DEBUG("AtomEditorUI initialized");
}

void AtomEditorUI::render() {
    // 이 세 값은 기존 frame-local UI 상태 보존을 위해 static으로 유지한다.
    // class member 후보가 있지만 현재 동작은 이 static 상태가 실제 source of truth이다.
    static bool editMode = false;
    static bool hasChanges = false;
    static bool useFractionalCoords = false;

    // 현재 domain container 규모를 먼저 보여 사용자가 table 내용과 주변 원자 표시 상태를 해석하게 한다.
    ImGui::Text("Total atoms: %d", (int)createdAtoms.size());
    ImGui::Text("Total bonds: %d", (int)createdBonds.size());

    ImGui::Separator();

    // 좌표 표시 mode만 전환한다. 실제 좌표 mirror는 개별 cell 편집 시 동기화한다.
    if (ImGui::Checkbox("Fractional coordinates", &useFractionalCoords)) {
        SPDLOG_DEBUG("Fractional coordinates mode changed to: {}", useFractionalCoords ? "enabled" : "disabled");
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Show coordinates as fractional (a, b, c) instead of Cartesian (X, Y, Z)");
    }

    ImGui::SameLine();
        
    // Boundary atom checkbox는 parent의 surroundings 상태를 표시 직전에 다시 읽어 UI drift를 막는다.
    if (m_parent) {
        m_boundaryAtomsEnabled = m_parent->isSurroundingsVisible();
    }
    bool boundaryAtomsEnabled = m_boundaryAtomsEnabled;
    if (ImGui::Checkbox("Boundary atoms", &boundaryAtomsEnabled)) {
        m_boundaryAtomsEnabled = boundaryAtomsEnabled;
        if (m_parent) {
            SPDLOG_INFO(
                "{} boundary atoms visualization",
                boundaryAtomsEnabled ? "Enabling" : "Disabling");
            m_parent->SetBoundaryAtomsEnabled(boundaryAtomsEnabled);
        }
    }

    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Show/hide atoms at unit cell boundaries\nand their bonds with original atoms");
    }

    ImGui::SameLine();
    
    // edit mode 종료 시에만 pending row edit를 한 번 적용한다.
    // bulk selection panel 작업은 button handler에서 즉시 apply한다.
    bool previousEditMode = editMode;
    if (ImGui::Checkbox("Edit mode##atomEdit", &editMode)) {
        if (!editMode && previousEditMode && hasChanges) {
            SPDLOG_INFO("Exiting edit mode - applying changes and updating rendering");

            if (m_parent) {
                ::edit::infrastructure::LegacyAtomsTemplateEditGateway editGateway(m_parent);
                ::edit::application::AtomEditService::Apply(editGateway);
            }
            hasChanges = false;
            
        } else if (editMode && !previousEditMode) {
            SPDLOG_DEBUG("Entering edit mode");
        }
    }
    if (ImGui::IsItemHovered()) {
        if (editMode) {
            ImGui::SetTooltip("Exit edit mode and apply changes\n(atoms and bonds will be updated)");
        } else {
            ImGui::SetTooltip("Enter edit mode to modify atom symbols and positions");
        }
    }
    
    ImGui::Separator();
    
    // parent가 batch mode이면 사용자가 지연/최적화된 renderer update 상태를 알 수 있도록 표시한다.
    if (m_parent && m_parent->isBatchMode()) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "⚡ Batch mode active - updates optimized");
        ImGui::Separator();
    }

    bool tableHasChanges = renderAtomTable(editMode, useFractionalCoords);
    if (tableHasChanges) {
        hasChanges = true;
    }
}

bool AtomEditorUI::renderAtomTable(bool editMode, bool useFractionalCoords) {
    static std::vector<atoms::domain::AtomInfo> lastDeletedAtoms;

    // 1. table에 표시할 atom 목록을 만든다.
    // bool 값은 ORIGINAL 여부이며, SURROUNDING atom은 parent에서 boundary 표시가 켜졌을 때만 포함한다.
    std::vector<std::pair<atoms::domain::AtomInfo*, bool>> allAtoms;

    for (auto& atom : createdAtoms) {
        allAtoms.push_back({&atom, true});
    }

    if (m_parent && m_parent->isSurroundingsVisible()) {
        for (auto& atom : surroundingAtoms) {
            allAtoms.push_back({&atom, false});
        }
    }
    
    if (allAtoms.empty()) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "No atoms created yet.");
        return false;
    }

    // 2. SURROUNDING row의 label과 tooltip에서 원본 atom 번호를 보여주기 위한 lookup을 만든다.
    std::map<uint32_t, size_t> originalIdToIndex;
    for (size_t i = 0; i < createdAtoms.size(); ++i) {
        if (createdAtoms[i].id != 0) {
            originalIdToIndex[createdAtoms[i].id] = i + 1;
        }
    }
    
    bool hasChanges = false;

    ImGuiTableFlags tableFlags =
        ImGuiTableFlags_SizingFixedFit | 
        ImGuiTableFlags_Reorderable | 
        ImGuiTableFlags_Borders |
        ImGuiTableFlags_RowBg;

    ImGuiTableFlags columnFlags = ImGuiTableColumnFlags_WidthStretch;
    
    // 3. atom 수가 많을 때만 table 내부 scroll을 사용해 surrounding atom까지 한 화면에 압축한다.
    ImVec2 tableSize = ImVec2(0.0f, 0.0f);
    if (allAtoms.size() > 20) {
        tableSize = ImVec2(0.0f, 1000.0f);
        tableFlags |= ImGuiTableFlags_ScrollY;  
    }

    // edit mode에서는 변경 표시용 Edit column이 추가된다. Select와 Radius는 두 mode 모두 표시한다.
    int columnCount = editMode ? 9 : 8;
    
    if (ImGui::BeginTable("AtomsTable", columnCount, tableFlags, tableSize)) {

        // 4. table header를 현재 좌표 표시 mode에 맞춰 구성한다.
        ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("Select", ImGuiTableColumnFlags_WidthFixed);
        
        if (editMode) {
            ImGui::TableSetupColumn("Edit", ImGuiTableColumnFlags_WidthFixed);
        }
        
        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("Symbol", ImGuiTableColumnFlags_WidthFixed);
        
        if (useFractionalCoords) {
            ImGui::TableSetupColumn("a", columnFlags);
            ImGui::TableSetupColumn("b", columnFlags);
            ImGui::TableSetupColumn("c", columnFlags);
        } else {
            ImGui::TableSetupColumn("X", columnFlags);
            ImGui::TableSetupColumn("Y", columnFlags);
            ImGui::TableSetupColumn("Z", columnFlags);
        }
        ImGui::TableSetupColumn("Radius", columnFlags);
        
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        // 5. atom row 렌더링. ORIGINAL row는 선택/편집 가능하고, SURROUNDING row는 읽기 전용이다.
        for (size_t i = 0; i < allAtoms.size(); ++i) {
            atoms::domain::AtomInfo* atom = allAtoms[i].first;
            bool isOriginal = allAtoms[i].second;
            
            ImGui::TableNextRow();
            
            // Row identity와 선택 상태. SURROUNDING atom은 원본 atom과 같이 표시되지만 선택 대상은 아니다.
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%zu", i + 1);

            ImGui::TableSetColumnIndex(1);
            ImGui::PushID(static_cast<int>(i * 2));

            if (isOriginal) {
                bool selected = atom->selected;
                if (ImGui::Checkbox("##select", &selected)) {
                    atom->selected = selected;
                    if (m_parent) {
                        m_parent->SyncCreatedAtomSelectionVisualsFromState();
                    }
                    SPDLOG_DEBUG("Atom {} ({}) selection changed to: {}", 
                               i + 1, atom->symbol, selected ? "selected" : "deselected");
                }
            } else {
                ImGui::BeginDisabled();
                bool dummySelected = false;
                ImGui::Checkbox("##select_disabled", &dummySelected);
                ImGui::EndDisabled();
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("Surrounding atoms cannot be selected");
                }
            }
            ImGui::PopID();

            // Edit column은 row가 ORIGINAL이고 임시 값이 변경되었는지 표시한다.
            int nextColumnIndex = 2;
            if (editMode) {
                ImGui::TableSetColumnIndex(2);
                ImGui::PushID(static_cast<int>(i * 2 + 1));
                
                if (isOriginal && atom->modified) {
                    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.0f, 1.0f), "MOD");
                } else if (isOriginal) {
                    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "---");
                } else {
                    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "N/A");
                }
                ImGui::PopID();
                nextColumnIndex = 3;
            }

            // Type과 symbol cell. SURROUNDING symbol은 원본 atom 번호를 함께 표시해 복제 출처를 드러낸다.
            ImGui::TableSetColumnIndex(nextColumnIndex);
            if (atom->atomType == atoms::domain::AtomType::ORIGINAL) {
                ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "ORIG");
            } else {
                ImGui::TextColored(ImVec4(0.8f, 0.6f, 0.2f, 1.0f), "SURR");
            }
            
            if (ImGui::IsItemHovered()) {
                std::string tooltipText = "Atom ID: " + std::to_string(atom->id) + 
                                        "\nInstance Index: " + std::to_string(atom->instanceIndex) + 
                                        "\nInstanced: " + (atom->isInstanced ? "Yes" : "No") +
                                        "\nEditable: " + (isOriginal ? "Yes" : "No");

                if (!isOriginal && atom->originalAtomId != 0) {
                    auto it = originalIdToIndex.find(atom->originalAtomId);
                    if (it != originalIdToIndex.end()) {
                        tooltipText += "\nDerived from: Original Atom #" + std::to_string(it->second) + 
                                      " (ID: " + std::to_string(atom->originalAtomId) + ")";
                    } else {
                        tooltipText += "\nDerived from: Original Atom ID " + std::to_string(atom->originalAtomId) + 
                                      " (not found in current list)";
                    }
                }
                
                ImGui::SetTooltip("%s", tooltipText.c_str());
            }

            ImGui::TableSetColumnIndex(nextColumnIndex + 1);

            ImVec4 bgColor = atoms::ui::ToImVec4(atom->color);
            if (!isOriginal) {
                bgColor.x *= 0.7f;
                bgColor.y *= 0.7f;
                bgColor.z *= 0.7f;
            }
            bgColor.w = 0.3f;
            ImVec4 textColor = atoms::ui::GetContrastTextColor(bgColor);
            
            ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::ColorConvertFloat4ToU32(bgColor));
            
            if (!editMode || !isOriginal) {
                if (isOriginal) {
                    ImGui::TextColored(textColor, "%s", atom->symbol.c_str());
                } else {
                    std::string displayText;
                    if (atom->originalAtomId != 0) {
                        auto it = originalIdToIndex.find(atom->originalAtomId);
                        if (it != originalIdToIndex.end()) {
                            displayText = atom->symbol + "(#" + std::to_string(it->second) + ")";
                        } else {
                            displayText = atom->symbol + "(ID:" + std::to_string(atom->originalAtomId) + ")";
                        }
                    } else {
                        displayText = atom->symbol + "(?)";
                    }
                    
                    ImGui::TextColored(textColor, "%s", displayText.c_str());

                    if (ImGui::IsItemHovered()) {
                        if (atom->originalAtomId != 0) {
                            auto it = originalIdToIndex.find(atom->originalAtomId);
                            if (it != originalIdToIndex.end()) {
                                ImGui::SetTooltip("Surrounding atom derived from:\nOriginal Atom #%zu (ID: %u)", 
                                                it->second, atom->originalAtomId);
                            } else {
                                ImGui::SetTooltip("Surrounding atom derived from:\nOriginal Atom ID %u (not in current list)", 
                                                atom->originalAtomId);
                            }
                        } else {
                            ImGui::SetTooltip("Surrounding atom with unknown origin\n(originalAtomId not set)");
                        }
                    }
                }
            } else {
                // ORIGINAL symbol edit는 tempSymbol에만 기록하고 edit mode 종료 시 apply한다.
                char symbolBuffer[16];
                strncpy(symbolBuffer, atom->tempSymbol.c_str(), sizeof(symbolBuffer) - 1);
                symbolBuffer[sizeof(symbolBuffer) - 1] = '\0';
                
                ImGui::SetNextItemWidth(-1);
                ImGui::PushID(static_cast<int>(i * 10 + 5));
                if (ImGui::InputText("##symbol", symbolBuffer, sizeof(symbolBuffer))) {
                    atom->tempSymbol = std::string(symbolBuffer);
                    atom->modified = true;
                    hasChanges = true;
                    SPDLOG_DEBUG("Atom {} symbol changed to: {}", i + 1, atom->tempSymbol);
                }
                ImGui::PopID();
            }

            // Coordinate/radius cells. 편집 mode에서는 temp 좌표를 수정하고 반대 좌표계를 즉시 갱신한다.
            float* coords;
            float* tempCoords;
            
            if (useFractionalCoords) {
                coords = const_cast<float*>(atom->fracPosition);
                tempCoords = atom->tempFracPosition;
            } else {
                coords = const_cast<float*>(atom->position);
                tempCoords = atom->tempPosition;
            }
            
            ImGui::TableSetColumnIndex(nextColumnIndex + 2);
            if (!editMode || !isOriginal) {
                ImGui::Text("%.4f", coords[0]);
            } else {
                ImGui::SetNextItemWidth(-1);
                ImGui::PushID(static_cast<int>(i * 10 + 6));
                if (ImGui::InputFloat("##coord0", &tempCoords[0], 0.01f, 0.1f, "%.4f")) {
                    atom->modified = true;
                    hasChanges = true;
                    SPDLOG_DEBUG("Atom {} coordinate[0] changed to: {:.4f}", i + 1, tempCoords[0]);
                    
                    if (useFractionalCoords) {
                        atoms::domain::fractionalToCartesian(
                            atom->tempFracPosition,
                            atom->tempPosition,
                            cellInfo.matrix);
                    } else {
                        atoms::domain::cartesianToFractional(
                            atom->tempPosition,
                            atom->tempFracPosition,
                            cellInfo.invmatrix);
                    }
                }
                ImGui::PopID();
            }

            ImGui::TableSetColumnIndex(nextColumnIndex + 3);
            if (!editMode || !isOriginal) {
                ImGui::Text("%.4f", coords[1]);
            } else {
                ImGui::SetNextItemWidth(-1);
                ImGui::PushID(static_cast<int>(i * 10 + 7));
                if (ImGui::InputFloat("##coord1", &tempCoords[1], 0.01f, 0.1f, "%.4f")) {
                    atom->modified = true;
                    hasChanges = true;
                    SPDLOG_DEBUG("Atom {} coordinate[1] changed to: {:.4f}", i + 1, tempCoords[1]);
                    
                    if (useFractionalCoords) {
                        atoms::domain::fractionalToCartesian(
                            atom->tempFracPosition,
                            atom->tempPosition,
                            cellInfo.matrix);
                    } else {
                        atoms::domain::cartesianToFractional(
                            atom->tempPosition,
                            atom->tempFracPosition,
                            cellInfo.invmatrix);
                    }
                }
                ImGui::PopID();
            }

            ImGui::TableSetColumnIndex(nextColumnIndex + 4);
            if (!editMode || !isOriginal) {
                ImGui::Text("%.4f", coords[2]);
            } else {
                ImGui::SetNextItemWidth(-1);
                ImGui::PushID(static_cast<int>(i * 10 + 8));
                if (ImGui::InputFloat("##coord2", &tempCoords[2], 0.01f, 0.1f, "%.4f")) {
                    atom->modified = true;
                    hasChanges = true;
                    SPDLOG_DEBUG("Atom {} coordinate[2] changed to: {:.4f}", i + 1, tempCoords[2]);
                    
                    if (useFractionalCoords) {
                        atoms::domain::fractionalToCartesian(
                            atom->tempFracPosition,
                            atom->tempPosition,
                            cellInfo.matrix);
                    } else {
                        atoms::domain::cartesianToFractional(
                            atom->tempPosition,
                            atom->tempFracPosition,
                            cellInfo.invmatrix);
                    }
                }
                ImGui::PopID();
            }

            ImGui::TableSetColumnIndex(nextColumnIndex + 5);
            if (!editMode || !isOriginal) {
                ImGui::Text("%.4f", atom->radius);
            } else {
                ImGui::SetNextItemWidth(-1);
                ImGui::PushID(static_cast<int>(i * 10 + 9));
                float tempRadius = atom->tempRadius;
                if (ImGui::InputFloat("##radius", &tempRadius, 0.01f, 0.1f, "%.4f")) {
                    const float clampedRadius = std::max(tempRadius, 0.001f);
                    if (clampedRadius != atom->tempRadius) {
                        atom->tempRadius = clampedRadius;
                        atom->modified = true;
                        hasChanges = true;
                        SPDLOG_DEBUG("Atom {} radius changed to: {:.4f}", i + 1, atom->tempRadius);
                    }
                }
                ImGui::PopID();
            }
        }
        
        ImGui::EndTable();
    }

    // 6. table 아래에서 ORIGINAL atom selection을 일괄 조작하고 선택 atom bulk edit를 처리한다.
    renderSelectionPanel(editMode, useFractionalCoords, &hasChanges);

    // 7. 현재 표시 목록에 대한 통계와 mode badge를 출력한다.
    ImGui::Text("Showing %zu atoms", allAtoms.size());

    int originalCount = 0, surroundingCount = 0;
    int trackedSurrounding = 0, untrackedSurrounding = 0;
    
    for (const auto& [atom, isOriginal] : allAtoms) {
        if (atom->atomType == atoms::domain::AtomType::ORIGINAL) {
            originalCount++;
        } else {
            surroundingCount++;
            if (atom->originalAtomId != 0) {
                auto it = originalIdToIndex.find(atom->originalAtomId);
                if (it != originalIdToIndex.end()) {
                    trackedSurrounding++;
                } else {
                    untrackedSurrounding++;
                }
            } else {
                untrackedSurrounding++;
            }
        }
    }
    
    if (surroundingCount > 0) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "(%d ORIG", originalCount);
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.8f, 0.6f, 0.2f, 1.0f), "+ %d SURR)", surroundingCount);

        if (trackedSurrounding > 0 || untrackedSurrounding > 0) {
            ImGui::SameLine();
            if (trackedSurrounding > 0) {
                ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "[%d tracked", trackedSurrounding);
                if (untrackedSurrounding > 0) {
                    ImGui::SameLine();
                    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), ", %d untracked]", untrackedSurrounding);
                } else {
                    ImGui::SameLine();
                    ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "]");
                }
            } else {
                ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "[%d untracked]", untrackedSurrounding);
            }
        }
    }
    
    if (allAtoms.size() > 20) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 1.0f, 1.0f), "(Scrollable)");
    }

    ImGui::SameLine();
    if (editMode) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.0f, 1.0f), "[Edit + Select Mode]");
        if (hasChanges) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), "*");
        }
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 1.0f, 1.0f), "(ORIG only)");
    } else {
        if (useFractionalCoords) {
            ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "[Fractional]");
        } else {
            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f), "[Cartesian]");
        }
    }

    // 8. 선택된 ORIGINAL atom 요약을 만든다. SURROUNDING atom은 선택 불가이므로 통계에서 제외한다.
    ImGui::Separator();
    
    std::vector<size_t> selectedAtomIndices;
    std::map<std::string, int> selectedElementCounts;
    
    for (size_t i = 0; i < allAtoms.size(); ++i) {
        atoms::domain::AtomInfo* atom = allAtoms[i].first;
        bool isOriginal = allAtoms[i].second;
        
        if (isOriginal && atom->selected) {
            selectedAtomIndices.push_back(i + 1);
            selectedElementCounts[atom->symbol]++;
        }
    }

    if (!selectedAtomIndices.empty()) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "Selected atoms: %zu (ORIG only)", selectedAtomIndices.size());
        
        if (selectedAtomIndices.size() < 20) {
            ImGui::TextWrapped("Atom indices: ");
            ImGui::SameLine();
            
            std::string indicesText = "";
            for (size_t i = 0; i < selectedAtomIndices.size(); ++i) {
                if (i > 0) indicesText += ", ";
                indicesText += std::to_string(selectedAtomIndices[i]);
            }
            
            ImGui::TextWrapped("%s", indicesText.c_str());
        } else {
            ImGui::TextWrapped("Selected by element: ");
            
            std::string elementCountsText = "";
            bool first = true;
            for (const auto& pair : selectedElementCounts) {
                if (!first) elementCountsText += ", ";
                elementCountsText += pair.first + "(" + std::to_string(pair.second) + ")";
                first = false;
            }
            
            ImGui::TextWrapped("%s", elementCountsText.c_str());
        }
    }


    // 9. 선택 삭제/복원. 삭제 전 surrounding 표시를 끄고, createdAtoms/atomGroups/bonds를 정리한 뒤
    // 이전 boundary 상태에 맞춰 surrounding atom 또는 bond를 재생성한다.
    bool hasSelectedAtoms = !selectedAtomIndices.empty();
    ImGui::BeginDisabled(!hasSelectedAtoms);
    if (ImGui::Button("Delete Selected")) {
        if (m_parent) {
            lastDeletedAtoms.clear();
            for (const auto& atom : createdAtoms) {
                if (atom.selected) {
                    lastDeletedAtoms.push_back(atom);
                }
            }

            bool wasSurroundingsVisible = m_parent->isSurroundingsVisible();
            if (wasSurroundingsVisible) {
                m_parent->hideSurroundingAtoms();
            }

            AtomsTemplate::BatchGuard guard = m_parent->createBatchGuard();

            for (const auto& atom : createdAtoms) {
                if (atom.selected && atom.id != 0) {
                    removeAtomFromGroup(atom.symbol, atom.id);
                }
            }

            createdAtoms.erase(
                std::remove_if(createdAtoms.begin(), createdAtoms.end(),
                               [](const atoms::domain::AtomInfo& atom) { return atom.selected; }),
                createdAtoms.end());

            std::unordered_map<uint32_t, size_t> idToIndex;
            idToIndex.reserve(createdAtoms.size());
            for (size_t i = 0; i < createdAtoms.size(); ++i) {
                idToIndex[createdAtoms[i].id] = i;
            }

            for (auto& [symbol, group] : atomGroups) {
                for (size_t i = 0; i < group.atomIds.size(); ++i) {
                    if (group.atomTypes[i] != atoms::domain::AtomType::ORIGINAL) {
                        continue;
                    }
                    auto it = idToIndex.find(group.atomIds[i]);
                    if (it != idToIndex.end()) {
                        group.originalIndices[i] = it->second;
                    }
                }
            }

            m_parent->clearAllBonds();
            if (wasSurroundingsVisible) {
                m_parent->createSurroundingAtoms();
            } else if (!createdAtoms.empty()) {
                m_parent->createAllBonds();
            }
        }
    }
    ImGui::EndDisabled();

    ImGui::SameLine();

    // 마지막 삭제 목록은 원본 AtomInfo snapshot이다. 복원은 새 actor/group을 생성하므로 기존 id를 재사용하지 않는다.
    bool hasRestoreData = !lastDeletedAtoms.empty();
    ImGui::BeginDisabled(!hasRestoreData);
    if (ImGui::Button("Restore Deleted")) {
        if (m_parent) {
            bool wasSurroundingsVisible = m_parent->isSurroundingsVisible();
            if (wasSurroundingsVisible) {
                m_parent->hideSurroundingAtoms();
            }

            AtomsTemplate::BatchGuard guard = m_parent->createBatchGuard();

            for (const auto& atom : lastDeletedAtoms) {
                m_parent->createAtomSphere(
                    atom.symbol.c_str(),
                    atom.color,
                    atom.radius,
                    atom.position,
                    atoms::domain::AtomType::ORIGINAL
                );
            }
            lastDeletedAtoms.clear();

            m_parent->clearAllBonds();
            if (wasSurroundingsVisible) {
                m_parent->createSurroundingAtoms();
            } else if (!createdAtoms.empty()) {
                m_parent->createAllBonds();
            }
        }
    }
    ImGui::EndDisabled();

    if (!hasSelectedAtoms) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "No atoms selected");
    }

    // 10. boundary atom 표시가 켜진 경우 read-only 상태와 원본 추적 품질을 사용자에게 알려준다.
    if (surroundingCount > 0) {
        ImGui::TextColored(ImVec4(0.8f, 0.6f, 0.2f, 1.0f), "Surrounding atoms: %d (view only)", surroundingCount);
        if (trackedSurrounding > 0) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "- %d with origin tracking", trackedSurrounding);
        }
        if (untrackedSurrounding > 0) {
            if (trackedSurrounding > 0) {
                ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "- %d without origin tracking", untrackedSurrounding);
            } else {
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "- %d without origin tracking", untrackedSurrounding);
            }
        }
    }

    // 11. edit mode에서는 pending 수정 개수와 apply 방법을 별도로 표시한다.
    if (editMode) {
        ImGui::Separator();
        
        int modifiedCount = 0;
        for (const auto& [atom, isOriginal] : allAtoms) {
            if (isOriginal && atom->modified) {
                modifiedCount++;
            }
        }
        
        if (modifiedCount > 0) {
            ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.0f, 1.0f), "Modified atoms: %d (ORIG only)", modifiedCount);
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 1.0f, 1.0f), "Uncheck 'Edit mode' to apply changes");
        } else {
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "No modifications made");
        }
        
        if (surroundingCount > 0) {
            ImGui::TextColored(ImVec4(0.8f, 0.6f, 0.2f, 1.0f), "Note: %d surrounding atoms are read-only", surroundingCount);
            if (untrackedSurrounding > 0) {
                ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Warning: %d surrounding atoms have unknown origin", untrackedSurrounding);
            }
        }
    }
    
    return hasChanges;
}

void AtomEditorUI::renderSelectionPanel(bool editMode, bool useFractionalCoords, bool* hasChanges) {
    if (createdAtoms.empty()) {
        return;
    }

    // 1. element별 전체/선택 개수를 모아 checkbox 상태와 tooltip에 사용한다.
    std::map<std::string, std::pair<int, int>> elementStats;
    int selectedCount = 0;
    for (const auto& atom : createdAtoms) {
        auto& stats = elementStats[atom.symbol];
        stats.first += 1;
        if (atom.selected) {
            stats.second += 1;
            selectedCount += 1;
        }
    }

    if (elementStats.empty()) {
        return;
    }

    ImGui::Separator();
    ImGui::Text("Select by element");
    ImGui::Spacing();

    // 2. 전체 선택/해제/반전은 domain selection flag를 바꾼 뒤 renderer selection visual을 동기화한다.
    if (ImGui::Button("Select all")) {
        for (auto& atom : createdAtoms) {
            atom.selected = true;
        }
        if (m_parent) {
            m_parent->SyncCreatedAtomSelectionVisualsFromState();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Select none")) {
        for (auto& atom : createdAtoms) {
            atom.selected = false;
        }
        if (m_parent) {
            m_parent->SyncCreatedAtomSelectionVisualsFromState();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Invert selection")) {
        for (auto& atom : createdAtoms) {
            atom.selected = !atom.selected;
        }
        if (m_parent) {
            m_parent->SyncCreatedAtomSelectionVisualsFromState();
        }
    }
    ImGui::Spacing();

    // 3. element별 checkbox는 해당 symbol의 ORIGINAL atom만 일괄 선택/해제한다.
    int index = 0;
    for (const auto& [symbol, counts] : elementStats) {
        if (index > 0) {
            ImGui::SameLine();
        }

        bool checked = counts.second == counts.first;

        ImGui::PushID(symbol.c_str());
        if (ImGui::Checkbox(symbol.c_str(), &checked)) {
            for (auto& atom : createdAtoms) {
                if (atom.symbol == symbol) {
                    atom.selected = checked;
                }
            }
            if (m_parent) {
                m_parent->SyncCreatedAtomSelectionVisualsFromState();
            }
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Total: %d, Selected: %d", counts.first, counts.second);
        }
        ImGui::PopID();

        index += 1;
    }

    ImGui::Separator();
    ImGui::Text("Translate selected");
    ImGui::Spacing();

    // 4. 선택 atom translation은 현재 좌표 mode의 delta를 temp 좌표에 더하고 반대 좌표계를 즉시 갱신한다.
    // 이 bulk action은 버튼 즉시 applyAtomChanges()를 호출하므로 caller의 pending flag는 false로 되돌린다.
    bool canTranslate = selectedCount > 0;
    ImGui::BeginDisabled(!canTranslate);

    static float translateDelta[3] = {0.0f, 0.0f, 0.0f};
    const char* label = useFractionalCoords ? "Delta (a,b,c)" : "Delta (X,Y,Z)";
    ImGui::InputFloat3(label, translateDelta, "%.4f");

    if (ImGui::Button("Apply translation")) {
        for (auto& atom : createdAtoms) {
            if (!atom.selected) {
                continue;
            }

            if (useFractionalCoords) {
                atom.tempFracPosition[0] += translateDelta[0];
                atom.tempFracPosition[1] += translateDelta[1];
                atom.tempFracPosition[2] += translateDelta[2];
                atoms::domain::fractionalToCartesian(atom.tempFracPosition,
                                                     atom.tempPosition,
                                                     cellInfo.matrix);
            } else {
                atom.tempPosition[0] += translateDelta[0];
                atom.tempPosition[1] += translateDelta[1];
                atom.tempPosition[2] += translateDelta[2];
                atoms::domain::cartesianToFractional(atom.tempPosition,
                                                     atom.tempFracPosition,
                                                     cellInfo.invmatrix);
            }

            atom.modified = true;
        }
        if (m_parent) {
            ::edit::infrastructure::LegacyAtomsTemplateEditGateway editGateway(m_parent);
            ::edit::application::AtomEditService::Apply(editGateway);
        }
        if (hasChanges) {
            *hasChanges = false;
        }
    }

    ImGui::EndDisabled();

    ImGui::Separator();
    ImGui::Text("Set radius (selected) as");
    ImGui::Spacing();

    // 5. 선택 atom radius bulk set. 입력값은 UI에서 허용 범위를 제한하고, 적용 시 tempRadius를 통해
    // parent의 applyAtomChanges() 경로로 renderer를 갱신한다.
    static float selectedRadiusValue = 1.000f;
    constexpr float kMinSelectedRadius = 0.300f;
    constexpr float kMaxSelectedRadius = 5.000f;
    const bool hasSelectedForRadius = selectedCount > 0;

    ImGui::BeginDisabled(!hasSelectedForRadius);
    const ImGuiStyle& style = ImGui::GetStyle();
    const float applyRadiusButtonWidth =
        ImGui::CalcTextSize("Apply radius").x + style.FramePadding.x * 2.0f;
    float radiusInputWidth =
        ImGui::GetContentRegionAvail().x - applyRadiusButtonWidth - style.ItemSpacing.x;
    radiusInputWidth = std::max(radiusInputWidth, 120.0f);
    ImGui::SetNextItemWidth(radiusInputWidth);
    ImGui::InputFloat("##selectedRadiusValue", &selectedRadiusValue, 0.01f, 0.1f, "%.3f");
    ImGui::SameLine();

    const bool radiusInValidRange =
        selectedRadiusValue >= kMinSelectedRadius &&
        selectedRadiusValue <= kMaxSelectedRadius;

    ImGui::BeginDisabled(!radiusInValidRange);
    if (ImGui::Button("Apply radius")) {
        bool anySelected = false;
        for (auto& atom : createdAtoms) {
            if (!atom.selected) {
                continue;
            }
            atom.tempRadius = selectedRadiusValue;
            atom.modified = true;
            anySelected = true;
        }

        if (anySelected && m_parent) {
            ::edit::infrastructure::LegacyAtomsTemplateEditGateway editGateway(m_parent);
            ::edit::application::AtomEditService::Apply(editGateway);
        }
        if (anySelected && hasChanges) {
            *hasChanges = false;
        }
    }
    ImGui::EndDisabled();
    ImGui::EndDisabled();

    if (!radiusInValidRange) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Valid range: 0.3 ~ 5.0");
    }
}

} // namespace ui::edit
