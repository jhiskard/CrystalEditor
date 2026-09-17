/**
 * @file model_tree.cpp
 * @brief ModelTree singleton의 ImGui table 렌더링과 mesh/structure 선택 UI를 구현한다.
 *
 * @details App frame loop에서 호출되는 Model Tree 창의 구현부이다. 일반 Mesh 영역은
 * application snapshot tree를 표시하고, Crystal Structure 영역은 facade가 제공하는
 * structure, atom, bond, measurement, grid 상태를 table row로 재구성한다. 이 파일은
 * Mesh/Atoms/VTK 리소스를 소유하지 않고, 사용자 입력을 action facade로 위임한다.
 *
 * @warning renderXsfStructureTable()은 여러 domain 전역 컨테이너와 charge density UI 상태를
 * 같은 frame에서 읽고 쓴다. row 종류나 visibility 흐름을 바꿀 때는 structure, data, mesh
 * action facade가 같은 structure id를 기준으로 동기화되는지 함께 확인해야 한다.
 */
#include "ui/windows/model_tree_window.h"
#include "ui/app_shell/app_runtime.h"
#include "ui/fonts/font_manager.h"
#include "atoms/application/model_tree_structure_actions.h"
#include "mesh/application/mesh_ui_actions.h"
#include "ui/windows/mesh_detail_window.h"
#include "data/application/data_actions.h"
#include "data/domain/data_menu_request.h"
#include "measurement/application/measurement_actions.h"
#include "measurement/domain/measurement_item.h"
#include "measurement/domain/measurement_type.h"

// ImGui
#include <imgui.h>

#include <map>
#include <string>
#include <vector>

using AtomTreeItem = atoms::application::ModelTreeAtomInfo;
using AtomTreeType = atoms::application::ModelTreeAtomType;
using BondTreeItem = atoms::application::ModelTreeBondInfo;
using BondTreeType = atoms::application::ModelTreeBondType;
using ModelTreeStructureActions = atoms::application::ModelTreeStructureActions;
using MeshUiActions = mesh::application::MeshUiActions;
using MeshTreeNodeSnapshot = mesh::application::MeshTreeNodeSnapshot;
using MeshTreeVisibilityState = mesh::application::MeshTreeVisibilityState;
using MeshUiSnapshot = mesh::application::MeshUiSnapshot;
using MeasurementListItem = measurement::domain::MeasurementListItem;
using MeasurementType = measurement::domain::MeasurementType;
using DataActions = data::application::DataActions;
using DataMenuRequest = data::domain::DataMenuRequest;
using GridVisibilityEntry = data::domain::GridVisibilityEntry;
using MagnetizationArrowEntry = data::domain::MagnetizationArrowEntry;
using MagnetizationArrowElementGroupEntry = data::domain::MagnetizationArrowElementGroupEntry;

int32_t ModelTree::s_DeleteMeshId = -1;
int32_t ModelTree::s_SelectedMeshId = -1;
int32_t ModelTree::s_PendingDeleteMeshId = -1;
bool ModelTree::s_ShowDeleteConfirmPopup = false;
int32_t ModelTree::s_PendingClearMeasurementsStructureId = -1;
bool ModelTree::s_ShowClearMeasurementsConfirmPopup = false;

ModelTree::ModelTree() {
}

ModelTree::~ModelTree() {
}

/**
 * @brief 현재 table column 안에서 colored text를 가운데 정렬해 그린다.
 *
 * @details eye/trash icon처럼 같은 열 폭 안에서 반복 표시되는 짧은 glyph용 helper이다.
 * 클릭 판정은 caller가 이 함수 호출 직후의 ImGui item 상태를 읽어 처리한다.
 */
void TextColoredCentered(const ImVec4& color, const char* text) {
    float columnWidth = ImGui::GetColumnWidth();
    float textWidth = ImGui::CalcTextSize(text).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (columnWidth - textWidth) * 0.5f);
    ImGui::TextColored(color, "%s", text);
}

/**
 * @brief 현재 table column 안에서 text를 가운데 정렬해 그린다.
 */
void TextCentered(const char* text) {
    float columnWidth = ImGui::GetColumnWidth();
    float textWidth = ImGui::CalcTextSize(text).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (columnWidth - textWidth) * 0.5f);
    ImGui::Text("%s", text);
}

/**
 * @brief integer 값을 table column 중앙에 표시한다.
 */
void TextCenteredInt(int value) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", value);
    float columnWidth = ImGui::GetColumnWidth();
    float textWidth = ImGui::CalcTextSize(buf).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (columnWidth - textWidth) * 0.5f);
    ImGui::Text("%s", buf);
}

/**
 * @brief size_t 값을 table column 중앙에 표시한다.
 */
void TextCenteredSizeT(size_t value) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%zu", value);
    float columnWidth = ImGui::GetColumnWidth();
    float textWidth = ImGui::CalcTextSize(buf).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (columnWidth - textWidth) * 0.5f);
    ImGui::Text("%s", buf);
}

void ModelTree::Render(bool* openWindow) {
    ImGui::Begin(ICON_FA6_FOLDER_TREE"  Model Tree", openWindow, ImGuiWindowFlags_NoScrollbar);
    
    static ImGuiTableFlags tableFlags =
        ImGuiTableFlags_Resizable |
        ImGuiTableFlags_NoBordersInBodyUntilResize |
        ImGuiTableFlags_Reorderable |
        ImGuiTableFlags_PadOuterX |
        ImGuiTableFlags_BordersOuter;

    // Mesh Tree 렌더링
    renderMeshTable(tableFlags);
    
    // Crystal Structure 섹션
    renderXsfStructureTable(tableFlags);
    
    // 삭제 확인 팝업 렌더링
    renderDeleteConfirmPopup();
    renderClearMeasurementsConfirmPopup();

    ImGui::End();
}

void ModelTree::renderDeleteConfirmPopup() {
    if (s_ShowDeleteConfirmPopup) {
        ImGui::OpenPopup("Delete Confirmation");
    }
    
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    
    if (ImGui::BeginPopupModal("Delete Confirmation", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        std::string meshName = "Unknown";
        bool isXsfStructure = false;
        if (s_PendingDeleteMeshId != -1) {
            const MeshUiSnapshot mesh = MeshUiActions::GetMeshSnapshot(s_PendingDeleteMeshId);
            if (mesh.exists) {
                meshName = mesh.name;
                isXsfStructure = mesh.isXsfStructure;
            }
        }
        
        ImGui::Text("%s will be removed.", meshName.c_str());
        ImGui::Text("Are you sure?");
        ImGui::Separator();
        
        float buttonWidth = 120.0f;
        float spacing = ImGui::GetStyle().ItemSpacing.x;
        float totalWidth = buttonWidth * 2 + spacing;
        float startX = (ImGui::GetWindowSize().x - totalWidth) * 0.5f;
        
        ImGui::SetCursorPosX(startX);

        if (ImGui::Button("Yes", ImVec2(buttonWidth, 0))) {
            if (s_PendingDeleteMeshId != -1) {
                if (isXsfStructure) {
                    if (s_SelectedMeshId == s_PendingDeleteMeshId) {
                        s_SelectedMeshId = -1;
                    }
                    ModelTreeStructureActions::RemoveStructure(s_PendingDeleteMeshId);
                    MeshUiActions::DeleteXsfStructure(s_PendingDeleteMeshId);
                } else {
                    if (s_SelectedMeshId == s_PendingDeleteMeshId) {
                        s_SelectedMeshId = -1;
                    }
                    MeshUiActions::DeleteMesh(s_PendingDeleteMeshId);
                }
                s_PendingDeleteMeshId = -1;
            }
            
            s_ShowDeleteConfirmPopup = false;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::SameLine();
        
        if (ImGui::Button("No", ImVec2(buttonWidth, 0))) {
            s_PendingDeleteMeshId = -1;
            s_ShowDeleteConfirmPopup = false;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
}

void ModelTree::renderClearMeasurementsConfirmPopup() {
    if (s_ShowClearMeasurementsConfirmPopup) {
        ImGui::OpenPopup("Clear Measurements Confirmation");
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Clear Measurements Confirmation", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("All Measurement entries will be removed.");
        ImGui::Text("Are you sure?");
        ImGui::Separator();

        float buttonWidth = 120.0f;
        float spacing = ImGui::GetStyle().ItemSpacing.x;
        float totalWidth = buttonWidth * 2 + spacing;
        float startX = (ImGui::GetWindowSize().x - totalWidth) * 0.5f;

        ImGui::SetCursorPosX(startX);
        if (ImGui::Button("Yes", ImVec2(buttonWidth, 0))) {
            if (s_PendingClearMeasurementsStructureId != -1) {
                measurement::application::MeasurementActions::RemoveMeasurementsByStructure(
                    s_PendingClearMeasurementsStructureId);
            }
            s_PendingClearMeasurementsStructureId = -1;
            s_ShowClearMeasurementsConfirmPopup = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();
        if (ImGui::Button("No", ImVec2(buttonWidth, 0))) {
            s_PendingClearMeasurementsStructureId = -1;
            s_ShowClearMeasurementsConfirmPopup = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void ModelTree::renderXsfStructureTable(ImGuiTableFlags tableFlags) {
    auto structures = ModelTreeStructureActions::GetStructures();
    const auto createdAtoms = ModelTreeStructureActions::GetCreatedAtoms();
    const auto surroundingAtoms = ModelTreeStructureActions::GetSurroundingAtoms();
    const auto createdBonds = ModelTreeStructureActions::GetCreatedBonds();
    const auto surroundingBonds = ModelTreeStructureActions::GetSurroundingBonds();

    if (structures.empty() && !DataActions::HasChargeDensity()) {
        return;
    }
    
    constexpr int32_t TABLE_COLUMN_COUNT = 5;
    static const char* tableHeaders[TABLE_COLUMN_COUNT] = { "Name", "Show", "Label", "Count", "Remove" };
    static ImGuiTableColumnFlags tableColumnFlags[TABLE_COLUMN_COUNT] = {
        ImGuiTableColumnFlags_WidthStretch,
        ImGuiTableColumnFlags_WidthFixed,
        ImGuiTableColumnFlags_WidthFixed,
        ImGuiTableColumnFlags_WidthFixed,
        ImGuiTableColumnFlags_WidthFixed
    };
    const ImGuiTableFlags xsfTableFlags = tableFlags | ImGuiTableFlags_SizingFixedFit;
    bool hasChargeDensityVisibilityChange = false;

    // Charge density 관련 row는 viewer window를 열고 현재 structure context를 먼저 맞춘 뒤
    // 세부 grid 상태를 변경한다. frame 끝에서 한 번만 view type state를 동기화한다.
    auto setChargeDensityContext = [&](int32_t structureId) {
        DataActions::SetStructureContext(structureId);
    };
    auto openChargeDensityViewer = [&](int32_t structureId, DataMenuRequest request) {
        App::ShowAdvancedViewWindow(true);
        App::FocusChargeDensityViewerWindow();
        DataActions::RequestDataMenuForStructure(structureId, request);
        hasChargeDensityVisibilityChange = true;
    };
    auto openSliceViewer = [&](int32_t structureId) {
        App::ShowSliceViewerWindow(true);
        App::FocusSliceViewerWindow();
        DataActions::RequestDataMenuForStructure(structureId, DataMenuRequest::Plane);
        hasChargeDensityVisibilityChange = true;
    };
    auto openMagnetizationArrowViewer = [&](int32_t structureId) {
        App::ShowMagnetizationArrowViewerWindow(true);
        App::FocusMagnetizationArrowViewerWindow();
        DataActions::RequestDataMenuForStructure(structureId, DataMenuRequest::MagnetizationArrow);
        hasChargeDensityVisibilityChange = true;
    };
    auto activateIsosurfaceGridFromTree = [&](int32_t structureId, const std::string& gridName) {
        App::ShowAdvancedViewWindow(true);
        App::FocusChargeDensityViewerWindow();
        DataActions::ActivateIsosurfaceGridFromTree(structureId, gridName);
        hasChargeDensityVisibilityChange = true;
    };
    auto activateSliceGridFromTree = [&](int32_t structureId, const std::string& gridName) {
        App::ShowSliceViewerWindow(true);
        App::FocusSliceViewerWindow();
        DataActions::ActivateSliceGridFromTree(structureId, gridName);
        hasChargeDensityVisibilityChange = true;
    };
    auto renderLabelState = [&](bool allVisible, bool anyVisible, auto&& onToggle) {
        ImVec4 curColor = ImGui::GetStyleColorVec4(ImGuiCol_Text);
        if (allVisible) {
            TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
            if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                onToggle(false);
            }
        } else if (anyVisible) {
            TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
            if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                onToggle(true);
            }
        } else {
            TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
            if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                onToggle(true);
            }
        }
    };

    bool isOpen = ImGui::CollapsingHeader("Crystal Structure", ImGuiTreeNodeFlags_DefaultOpen);
    if (isOpen && ImGui::BeginTable("XsfStructure_Table", TABLE_COLUMN_COUNT, xsfTableFlags)) {
        for (int iCol = 0; iCol < TABLE_COLUMN_COUNT; iCol++) {
            ImGui::TableSetupColumn(tableHeaders[iCol], tableColumnFlags[iCol], 0.0f);
        }
        
        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
        for (int iCol = 0; iCol < TABLE_COLUMN_COUNT; iCol++) {
            ImGui::TableSetColumnIndex(iCol);
            ImGui::PushID(iCol + 100);
            ImGui::TableHeader(tableHeaders[iCol]);
            ImGui::PopID();
        }

        for (const auto& entry : structures) {
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            bool structureVisible = ModelTreeStructureActions::IsStructureVisible(entry.id);
            ImGuiTreeNodeFlags rootFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                           ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                           ImGuiTreeNodeFlags_DefaultOpen |
                                           ImGuiTreeNodeFlags_SpanFullWidth;
            std::string treeId = "##XsfRoot" + std::to_string(entry.id);
            bool isTreeOpen = ImGui::TreeNodeEx(treeId.c_str(), rootFlags,
                                                ICON_FA6_ATOM"  %s", entry.name.c_str());

            ImGui::TableSetColumnIndex(1);
            ImVec4 curColor = ImGui::GetStyleColorVec4(ImGuiCol_Text);
            if (structureVisible) {
                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    ModelTreeStructureActions::SetStructureVisible(entry.id, false);
                    MeshUiActions::HideMesh(entry.id);
                    if (DataActions::HasChargeDensityForStructure(entry.id)) {
                        hasChargeDensityVisibilityChange = true;
                    }
                }
            } else {
                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    ModelTreeStructureActions::SetStructureVisible(entry.id, true);
                    MeshUiActions::SetUiVolumeMeshVisibility(true);
                    MeshUiActions::ShowMesh(entry.id);
                    DataActions::HideGridDataForStructure(entry.id);
                    if (DataActions::HasChargeDensityForStructure(entry.id)) {
                        hasChargeDensityVisibilityChange = true;
                    }
                }
            }

            ImGui::TableSetColumnIndex(2);
            ImGui::TextDisabled("--");

            ImGui::TableSetColumnIndex(3);
            size_t totalAtoms = ModelTreeStructureActions::GetAtomCountForStructure(entry.id);
            TextCenteredSizeT(totalAtoms);

            ImGui::TableSetColumnIndex(4);
            ImGui::TextDisabled("--");

            if (isTreeOpen) {
                ImGui::BeginDisabled(!structureVisible);

                /**
                 * @brief original atom row와 그 아래에 붙일 surrounding atom row를 묶어 둔다.
                 *
                 * @details createdAtoms의 원래 serial을 보존하면서 surroundingAtoms를 originalAtomId로
                 * 연결해 tree label, count, group visibility 계산이 같은 자료를 보게 한다.
                 */
                struct AtomRowEntry {
                    const AtomTreeItem* atom = nullptr;
                    size_t serial = 0;
                    std::vector<const AtomTreeItem*> surroundingChildren;
                };

                std::map<std::string, std::vector<AtomRowEntry>> atomsBySymbol;
                std::map<uint32_t, size_t> originalSerialByAtomId;
                std::map<uint32_t, std::vector<const AtomTreeItem*>> surroundingByOriginalAtomId;
                std::vector<uint32_t> structureAtomIds;
                for (size_t atomIndex = 0; atomIndex < createdAtoms.size(); ++atomIndex) {
                    const auto& atom = createdAtoms[atomIndex];
                    if (atom.structureId != entry.id) {
                        continue;
                    }
                    atomsBySymbol[atom.symbol].push_back(AtomRowEntry{ &atom, atomIndex + 1, {} });
                    if (atom.id != 0) {
                        originalSerialByAtomId[atom.id] = atomIndex + 1;
                        structureAtomIds.push_back(atom.id);
                    }
                }
                for (const auto& surroundingAtom : surroundingAtoms) {
                    if (surroundingAtom.structureId != entry.id) {
                        continue;
                    }
                    if (surroundingAtom.id != 0) {
                        structureAtomIds.push_back(surroundingAtom.id);
                    }
                    if (surroundingAtom.originalAtomId != 0) {
                        surroundingByOriginalAtomId[surroundingAtom.originalAtomId].push_back(&surroundingAtom);
                    }
                }

                for (auto& [symbol, atomEntries] : atomsBySymbol) {
                    (void)symbol;
                    for (auto& atomEntry : atomEntries) {
                        if (!atomEntry.atom || atomEntry.atom->id == 0) {
                            continue;
                        }
                        auto it = surroundingByOriginalAtomId.find(atomEntry.atom->id);
                        if (it != surroundingByOriginalAtomId.end()) {
                            atomEntry.surroundingChildren = it->second;
                        }
                    }
                }

                if (!structureAtomIds.empty()) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGuiTreeNodeFlags atomsRootFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                        ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                        ImGuiTreeNodeFlags_DefaultOpen |
                                                        ImGuiTreeNodeFlags_SpanFullWidth;
                    const std::string atomsRootId = "##AtomsRoot_" + std::to_string(entry.id);
                    const bool atomsRootOpen = ImGui::TreeNodeEx(
                        atomsRootId.c_str(), atomsRootFlags, ICON_FA6_ATOM"  Atoms");

                    bool anyAtomVisible = false;
                    bool allAtomVisible = true;
                    for (uint32_t atomId : structureAtomIds) {
                        const bool visible = ModelTreeStructureActions::IsAtomVisibleById(atomId);
                        anyAtomVisible = anyAtomVisible || visible;
                        allAtomVisible = allAtomVisible && visible;
                    }

                    ImGui::TableSetColumnIndex(1);
                    if (allAtomVisible) {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            ModelTreeStructureActions::SetAtomVisibilityForIds(structureAtomIds, false);
                        }
                    } else if (anyAtomVisible) {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            ModelTreeStructureActions::SetAtomVisibilityForIds(structureAtomIds, true);
                        }
                    } else {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            ModelTreeStructureActions::SetAtomVisibilityForIds(structureAtomIds, true);
                        }
                    }

                    ImGui::TableSetColumnIndex(2);
                    bool anyAtomLabelVisible = false;
                    bool allAtomLabelVisible = !structureAtomIds.empty();
                    for (uint32_t atomId : structureAtomIds) {
                        const bool labelVisible = ModelTreeStructureActions::IsAtomLabelVisibleById(atomId);
                        anyAtomLabelVisible = anyAtomLabelVisible || labelVisible;
                        allAtomLabelVisible = allAtomLabelVisible && labelVisible;
                    }
                    renderLabelState(allAtomLabelVisible, anyAtomLabelVisible, [&](bool visible) {
                        ModelTreeStructureActions::SetAtomLabelVisibilityForIds(structureAtomIds, visible);
                    });

                    ImGui::TableSetColumnIndex(3);
                    TextCenteredSizeT(structureAtomIds.size());

                    if (atomsRootOpen) {
                        for (const auto& [symbol, atomEntries] : atomsBySymbol) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            ImGuiTreeNodeFlags atomGroupFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                                ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                                ImGuiTreeNodeFlags_SpanFullWidth;
                            const std::string atomGroupId = "##Atom_" + symbol + std::to_string(entry.id);
                            const bool atomGroupOpen = ImGui::TreeNodeEx(
                                atomGroupId.c_str(), atomGroupFlags, ICON_FA6_CIRCLE"  %s", symbol.c_str());

                            std::vector<uint32_t> symbolAtomIds;
                            size_t symbolDisplayCount = 0;
                            for (const auto& atomEntry : atomEntries) {
                                symbolDisplayCount += 1;
                                symbolDisplayCount += atomEntry.surroundingChildren.size();
                            }
                            symbolAtomIds.reserve(symbolDisplayCount);
                            bool anySymbolVisible = false;
                            bool allSymbolVisible = symbolDisplayCount > 0;
                            for (const auto& atomEntry : atomEntries) {
                                if (!atomEntry.atom || atomEntry.atom->id == 0) {
                                    continue;
                                }
                                symbolAtomIds.push_back(atomEntry.atom->id);
                                const bool visible = ModelTreeStructureActions::IsAtomVisibleById(atomEntry.atom->id);
                                anySymbolVisible = anySymbolVisible || visible;
                                allSymbolVisible = allSymbolVisible && visible;

                                for (const auto* surroundingChild : atomEntry.surroundingChildren) {
                                    if (!surroundingChild || surroundingChild->id == 0) {
                                        continue;
                                    }
                                    symbolAtomIds.push_back(surroundingChild->id);
                                    const bool childVisible = ModelTreeStructureActions::IsAtomVisibleById(surroundingChild->id);
                                    anySymbolVisible = anySymbolVisible || childVisible;
                                    allSymbolVisible = allSymbolVisible && childVisible;
                                }
                            }

                            ImGui::TableSetColumnIndex(1);
                            if (allSymbolVisible) {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    ModelTreeStructureActions::SetAtomVisibilityForIds(symbolAtomIds, false);
                                }
                            } else if (anySymbolVisible) {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    ModelTreeStructureActions::SetAtomVisibilityForIds(symbolAtomIds, true);
                                }
                            } else {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    ModelTreeStructureActions::SetAtomVisibilityForIds(symbolAtomIds, true);
                                }
                            }

                            ImGui::TableSetColumnIndex(2);
                            bool anySymbolLabelVisible = false;
                            bool allSymbolLabelVisible = !symbolAtomIds.empty();
                            for (uint32_t atomId : symbolAtomIds) {
                                const bool labelVisible = ModelTreeStructureActions::IsAtomLabelVisibleById(atomId);
                                anySymbolLabelVisible = anySymbolLabelVisible || labelVisible;
                                allSymbolLabelVisible = allSymbolLabelVisible && labelVisible;
                            }
                            renderLabelState(allSymbolLabelVisible, anySymbolLabelVisible, [&](bool visible) {
                                ModelTreeStructureActions::SetAtomLabelVisibilityForIds(symbolAtomIds, visible);
                            });

                            ImGui::TableSetColumnIndex(3);
                            TextCenteredSizeT(symbolDisplayCount);

                            if (atomGroupOpen) {
                                for (const auto& atomEntry : atomEntries) {
                                    if (!atomEntry.atom) {
                                        continue;
                                    }
                                    ImGui::TableNextRow();
                                    ImGui::TableSetColumnIndex(0);
                                    const bool hasSurroundingChildren = !atomEntry.surroundingChildren.empty();
                                    ImGuiTreeNodeFlags atomLeafFlags = ImGuiTreeNodeFlags_SpanFullWidth |
                                                                       ImGuiTreeNodeFlags_OpenOnArrow |
                                                                       ImGuiTreeNodeFlags_OpenOnDoubleClick;
                                    if (!hasSurroundingChildren) {
                                        atomLeafFlags |= ImGuiTreeNodeFlags_Leaf |
                                                         ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                         ImGuiTreeNodeFlags_Bullet;
                                    }
                                    const std::string atomNodeId = "##AtomInstance_" + symbol + "_" +
                                                                   std::to_string(atomEntry.serial) + "_" +
                                                                   std::to_string(entry.id);
                                    const std::string atomLabel =
                                        symbol + "#" + std::to_string(atomEntry.serial);
                                    const bool atomNodeOpen = ImGui::TreeNodeEx(
                                        atomNodeId.c_str(),
                                        atomLeafFlags,
                                        ICON_FA6_CIRCLE"  %s",
                                        atomLabel.c_str());

                                    ImGui::TableSetColumnIndex(1);
                                    const bool atomVisible = ModelTreeStructureActions::IsAtomVisibleById(atomEntry.atom->id);
                                    if (atomVisible) {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f),
                                                            ICON_FA6_EYE);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            ModelTreeStructureActions::SetAtomVisibleById(atomEntry.atom->id, false);
                                        }
                                    } else {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                                            ICON_FA6_EYE_SLASH);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            ModelTreeStructureActions::SetAtomVisibleById(atomEntry.atom->id, true);
                                        }
                                    }

                                    ImGui::TableSetColumnIndex(2);
                                    const bool atomLabelVisible = ModelTreeStructureActions::IsAtomLabelVisibleById(atomEntry.atom->id);
                                    if (atomLabelVisible) {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f),
                                                            ICON_FA6_EYE);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            ModelTreeStructureActions::SetAtomLabelVisibleById(atomEntry.atom->id, false);
                                        }
                                    } else {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                                            ICON_FA6_EYE_SLASH);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            ModelTreeStructureActions::SetAtomLabelVisibleById(atomEntry.atom->id, true);
                                        }
                                    }

                                    ImGui::TableSetColumnIndex(3);
                                    if (hasSurroundingChildren) {
                                        TextCenteredSizeT(atomEntry.surroundingChildren.size());
                                    } else {
                                        ImGui::TextDisabled("--");
                                    }

                                    if (hasSurroundingChildren && atomNodeOpen) {
                                        for (const auto* surroundingChild : atomEntry.surroundingChildren) {
                                            if (!surroundingChild) {
                                                continue;
                                            }

                                            ImGui::TableNextRow();
                                            ImGui::TableSetColumnIndex(0);
                                            ImGuiTreeNodeFlags surroundingLeafFlags = ImGuiTreeNodeFlags_Leaf |
                                                                                     ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                                                     ImGuiTreeNodeFlags_Bullet |
                                                                                     ImGuiTreeNodeFlags_SpanFullWidth;

                                            size_t originSerial = atomEntry.serial;
                                            bool hasOriginSerial = true;
                                            if (surroundingChild->originalAtomId != 0) {
                                                auto itSerial = originalSerialByAtomId.find(surroundingChild->originalAtomId);
                                                if (itSerial != originalSerialByAtomId.end()) {
                                                    originSerial = itSerial->second;
                                                } else {
                                                    hasOriginSerial = false;
                                                }
                                            }

                                            const std::string surroundingNodeId =
                                                "##SurroundingAtom_" + symbol + "_" +
                                                std::to_string(atomEntry.serial) + "_" +
                                                std::to_string(entry.id) + "_" +
                                                std::to_string(surroundingChild->id);
                                            const std::string surroundingLabel = hasOriginSerial
                                                ? (surroundingChild->symbol + "(#" + std::to_string(originSerial) + ")")
                                                : (surroundingChild->symbol + "(#?)");
                                            ImGui::TreeNodeEx(surroundingNodeId.c_str(),
                                                              surroundingLeafFlags,
                                                              ICON_FA6_CIRCLE"  %s",
                                                              surroundingLabel.c_str());

                                            ImGui::TableSetColumnIndex(1);
                                            const bool surroundingVisible =
                                                ModelTreeStructureActions::IsAtomVisibleById(surroundingChild->id);
                                            if (surroundingVisible) {
                                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f),
                                                                    ICON_FA6_EYE);
                                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                                    ModelTreeStructureActions::SetAtomVisibleById(surroundingChild->id, false);
                                                }
                                            } else {
                                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                                                    ICON_FA6_EYE_SLASH);
                                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                                    ModelTreeStructureActions::SetAtomVisibleById(surroundingChild->id, true);
                                                }
                                            }

                                            ImGui::TableSetColumnIndex(2);
                                            const bool surroundingLabelVisible =
                                                ModelTreeStructureActions::IsAtomLabelVisibleById(surroundingChild->id);
                                            if (surroundingLabelVisible) {
                                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f),
                                                                    ICON_FA6_EYE);
                                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                                    ModelTreeStructureActions::SetAtomLabelVisibleById(surroundingChild->id, false);
                                                }
                                            } else {
                                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                                                    ICON_FA6_EYE_SLASH);
                                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                                    ModelTreeStructureActions::SetAtomLabelVisibleById(surroundingChild->id, true);
                                                }
                                            }

                                            ImGui::TableSetColumnIndex(3);
                                            ImGui::TextDisabled("--");
                                        }
                                        ImGui::TreePop();
                                    }
                                }
                                ImGui::TreePop();
                            }
                        }
                        ImGui::TreePop();
                    }
                }

                // Bond 정보에는 과거 index 기반 참조와 현재 id 기반 참조가 함께 남아 있으므로
                // id를 우선 사용하고, 없을 때만 bond type에 맞는 vector index fallback을 사용한다.
                auto resolveBondAtomByIndex = [&](const BondTreeItem& bond, int atomIndex, uint32_t atomId)
                    -> const AtomTreeItem* {
                    if (atomId != 0) {
                        for (const auto& atom : createdAtoms) {
                            if (atom.id == atomId) {
                                return &atom;
                            }
                        }
                        for (const auto& atom : surroundingAtoms) {
                            if (atom.id == atomId) {
                                return &atom;
                            }
                        }
                    }
                    if (atomIndex >= 0) {
                        if (bond.bondType == BondTreeType::Surrounding) {
                            if (atomIndex < static_cast<int>(surroundingAtoms.size())) {
                                return &surroundingAtoms[atomIndex];
                            }
                            if (atomIndex < static_cast<int>(createdAtoms.size())) {
                                return &createdAtoms[atomIndex];
                            }
                        } else {
                            if (atomIndex < static_cast<int>(createdAtoms.size())) {
                                return &createdAtoms[atomIndex];
                            }
                            if (atomIndex < static_cast<int>(surroundingAtoms.size())) {
                                return &surroundingAtoms[atomIndex];
                            }
                        }
                    } else {
                        const int surroundingIndex = -atomIndex - 1;
                        if (surroundingIndex >= 0 &&
                            surroundingIndex < static_cast<int>(surroundingAtoms.size())) {
                            return &surroundingAtoms[surroundingIndex];
                        }
                    }
                    return nullptr;
                };

                // original atom은 "Symbol#serial", surrounding atom은 "Symbol(#originSerial)"로 표시한다.
                // 원본 serial을 찾지 못한 경우에는 ? label을 유지해 domain data 누락을 UI에서 숨기지 않는다.
                auto buildAtomDisplayLabel = [&](const AtomTreeItem* atom) {
                    if (!atom) {
                        return std::string("?(#?)");
                    }
                    auto originalIt = originalSerialByAtomId.find(atom->id);
                    if (originalIt != originalSerialByAtomId.end()) {
                        return atom->symbol + "#" + std::to_string(originalIt->second);
                    }
                    if (atom->originalAtomId != 0) {
                        auto itSerial = originalSerialByAtomId.find(atom->originalAtomId);
                        if (itSerial != originalSerialByAtomId.end()) {
                            return atom->symbol + "(#" + std::to_string(itSerial->second) + ")";
                        }
                    }
                    if (atom->atomType == AtomTreeType::Original) {
                        return atom->symbol + "#?";
                    }
                    return atom->symbol + "(#?)";
                };

                // Structure row 아래의 bond section은 original/surrounding bond를 같은 group key로 합쳐
                // 사용자가 element별 atom tree와 같은 방식으로 visibility를 조작할 수 있게 한다.
                std::map<std::string, std::vector<const BondTreeItem*>> bondsByType;
                std::vector<uint32_t> structureBondIds;
                for (const auto& bond : createdBonds) {
                    if (bond.structureId != entry.id) {
                        continue;
                    }
                    const std::string bondType = bond.bondGroupKey.empty() ? "Bond" : bond.bondGroupKey;
                    bondsByType[bondType].push_back(&bond);
                    if (bond.id != 0) {
                        structureBondIds.push_back(bond.id);
                    }
                }
                for (const auto& bond : surroundingBonds) {
                    if (bond.structureId != entry.id) {
                        continue;
                    }
                    const std::string bondType = bond.bondGroupKey.empty() ? "Bond" : bond.bondGroupKey;
                    bondsByType[bondType].push_back(&bond);
                    if (bond.id != 0) {
                        structureBondIds.push_back(bond.id);
                    }
                }
                if (!structureBondIds.empty()) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGuiTreeNodeFlags bondFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                   ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                   ImGuiTreeNodeFlags_DefaultOpen |
                                                   ImGuiTreeNodeFlags_SpanFullWidth;
                    const std::string bondsRootId = "##Bonds" + std::to_string(entry.id);
                    const bool bondsOpen = ImGui::TreeNodeEx(
                        bondsRootId.c_str(), bondFlags, ICON_FA6_LINK"  Bonds");

                    const bool bondsStructureEnabled = ModelTreeStructureActions::IsBondsVisible(entry.id);
                    bool anyBondVisible = false;
                    bool allBondVisible = true;
                    for (uint32_t bondId : structureBondIds) {
                        const bool visible = bondsStructureEnabled && ModelTreeStructureActions::IsBondVisibleById(bondId);
                        anyBondVisible = anyBondVisible || visible;
                        allBondVisible = allBondVisible && visible;
                    }

                    ImGui::TableSetColumnIndex(1);
                    if (allBondVisible) {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            ModelTreeStructureActions::SetBondVisibilityForIds(structureBondIds, false);
                        }
                    } else if (anyBondVisible) {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            ModelTreeStructureActions::SetBondsVisible(entry.id, true);
                            ModelTreeStructureActions::SetBondVisibilityForIds(structureBondIds, true);
                        }
                    } else {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            ModelTreeStructureActions::SetBondsVisible(entry.id, true);
                            ModelTreeStructureActions::SetBondVisibilityForIds(structureBondIds, true);
                        }
                    }

                    ImGui::TableSetColumnIndex(2);
                    bool anyBondLabelVisible = false;
                    bool allBondLabelVisible = !structureBondIds.empty();
                    for (uint32_t bondId : structureBondIds) {
                        const bool labelVisible = ModelTreeStructureActions::IsBondLabelVisibleById(bondId);
                        anyBondLabelVisible = anyBondLabelVisible || labelVisible;
                        allBondLabelVisible = allBondLabelVisible && labelVisible;
                    }
                    renderLabelState(allBondLabelVisible, anyBondLabelVisible, [&](bool visible) {
                        ModelTreeStructureActions::SetBondLabelVisibilityForIds(structureBondIds, visible);
                    });

                    ImGui::TableSetColumnIndex(3);
                    TextCenteredSizeT(structureBondIds.size());

                    if (bondsOpen) {
                        for (const auto& [bondType, bonds] : bondsByType) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            ImGuiTreeNodeFlags bondTypeFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                               ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                               ImGuiTreeNodeFlags_SpanFullWidth;
                            const std::string bondTypeNodeId =
                                "##BondType_" + std::to_string(entry.id) + "_" + bondType;
                            const bool bondTypeOpen = ImGui::TreeNodeEx(
                                bondTypeNodeId.c_str(), bondTypeFlags, ICON_FA6_LINK"  %s", bondType.c_str());

                            std::vector<uint32_t> bondIdsByType;
                            bondIdsByType.reserve(bonds.size());
                            bool anyTypeVisible = false;
                            bool allTypeVisible = !bonds.empty();
                            for (const auto* bond : bonds) {
                                if (!bond || bond->id == 0) {
                                    continue;
                                }
                                bondIdsByType.push_back(bond->id);
                                const bool visible = ModelTreeStructureActions::IsBondsVisible(entry.id) &&
                                                     ModelTreeStructureActions::IsBondVisibleById(bond->id);
                                anyTypeVisible = anyTypeVisible || visible;
                                allTypeVisible = allTypeVisible && visible;
                            }

                            ImGui::TableSetColumnIndex(1);
                            if (allTypeVisible) {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    ModelTreeStructureActions::SetBondVisibilityForIds(bondIdsByType, false);
                                }
                            } else if (anyTypeVisible) {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    ModelTreeStructureActions::SetBondsVisible(entry.id, true);
                                    ModelTreeStructureActions::SetBondVisibilityForIds(bondIdsByType, true);
                                }
                            } else {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    ModelTreeStructureActions::SetBondsVisible(entry.id, true);
                                    ModelTreeStructureActions::SetBondVisibilityForIds(bondIdsByType, true);
                                }
                            }

                            ImGui::TableSetColumnIndex(2);
                            bool anyTypeLabelVisible = false;
                            bool allTypeLabelVisible = !bondIdsByType.empty();
                            for (uint32_t bondId : bondIdsByType) {
                                const bool labelVisible = ModelTreeStructureActions::IsBondLabelVisibleById(bondId);
                                anyTypeLabelVisible = anyTypeLabelVisible || labelVisible;
                                allTypeLabelVisible = allTypeLabelVisible && labelVisible;
                            }
                            renderLabelState(allTypeLabelVisible, anyTypeLabelVisible, [&](bool visible) {
                                ModelTreeStructureActions::SetBondLabelVisibilityForIds(bondIdsByType, visible);
                            });

                            ImGui::TableSetColumnIndex(3);
                            TextCenteredSizeT(bonds.size());

                            if (bondTypeOpen) {
                                for (const auto* bond : bonds) {
                                    if (!bond) {
                                        continue;
                                    }
                                    ImGui::TableNextRow();
                                    ImGui::TableSetColumnIndex(0);
                                    ImGuiTreeNodeFlags bondLeafFlags = ImGuiTreeNodeFlags_Leaf |
                                                                       ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                                       ImGuiTreeNodeFlags_Bullet |
                                                                       ImGuiTreeNodeFlags_SpanFullWidth;
                                    const AtomTreeItem* atom1 =
                                        resolveBondAtomByIndex(*bond, bond->atom1Index, bond->atom1Id);
                                    const AtomTreeItem* atom2 =
                                        resolveBondAtomByIndex(*bond, bond->atom2Index, bond->atom2Id);

                                    std::string atomLabel1 = buildAtomDisplayLabel(atom1);
                                    std::string atomLabel2 = buildAtomDisplayLabel(atom2);

                                    auto endpointRank = [&](const AtomTreeItem* atom) {
                                        if (!atom) {
                                            return 2;
                                        }
                                        auto itOriginal = originalSerialByAtomId.find(atom->id);
                                        if (itOriginal != originalSerialByAtomId.end()) {
                                            return 0;
                                        }
                                        return 1;
                                    };

                                    auto endpointSerial = [&](const AtomTreeItem* atom) {
                                        if (!atom) {
                                            return static_cast<size_t>(-1);
                                        }
                                        auto itOriginal = originalSerialByAtomId.find(atom->id);
                                        if (itOriginal != originalSerialByAtomId.end()) {
                                            return itOriginal->second;
                                        }
                                        if (atom->originalAtomId != 0) {
                                            auto itOrigin = originalSerialByAtomId.find(atom->originalAtomId);
                                            if (itOrigin != originalSerialByAtomId.end()) {
                                                return itOrigin->second;
                                            }
                                        }
                                        return static_cast<size_t>(-1);
                                    };

                                    const int rank1 = endpointRank(atom1);
                                    const int rank2 = endpointRank(atom2);
                                    const size_t serial1 = endpointSerial(atom1);
                                    const size_t serial2 = endpointSerial(atom2);
                                    if (rank1 > rank2 ||
                                        (rank1 == rank2 && serial1 > serial2) ||
                                        (rank1 == rank2 && serial1 == serial2 && atomLabel1 > atomLabel2)) {
                                        std::string temp = atomLabel1;
                                        atomLabel1 = atomLabel2;
                                        atomLabel2 = temp;
                                    }

                                    const std::string bondLabel =
                                        atomLabel1 + "-" + atomLabel2 + "/#" + std::to_string(bond->id);
                                    const std::string bondNodeId = "##BondInstance_" +
                                                                   std::to_string(entry.id) + "_" +
                                                                   std::to_string(bond->id);
                                    ImGui::TreeNodeEx(bondNodeId.c_str(), bondLeafFlags, ICON_FA6_LINK"  %s",
                                                      bondLabel.c_str());

                                    ImGui::TableSetColumnIndex(1);
                                    const bool bondVisible = ModelTreeStructureActions::IsBondsVisible(entry.id) &&
                                                             ModelTreeStructureActions::IsBondVisibleById(bond->id);
                                    if (bondVisible) {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f),
                                                            ICON_FA6_EYE);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            ModelTreeStructureActions::SetBondVisibleById(bond->id, false);
                                        }
                                    } else {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                                            ICON_FA6_EYE_SLASH);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            ModelTreeStructureActions::SetBondsVisible(entry.id, true);
                                            ModelTreeStructureActions::SetBondVisibleById(bond->id, true);
                                        }
                                    }

                                    ImGui::TableSetColumnIndex(2);
                                    const bool bondLabelVisible = ModelTreeStructureActions::IsBondLabelVisibleById(bond->id);
                                    if (bondLabelVisible) {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f),
                                                            ICON_FA6_EYE);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            ModelTreeStructureActions::SetBondLabelVisibleById(bond->id, false);
                                        }
                                    } else {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                                            ICON_FA6_EYE_SLASH);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            ModelTreeStructureActions::SetBondLabelVisibleById(bond->id, true);
                                        }
                                    }

                                    ImGui::TableSetColumnIndex(3);
                                    ImGui::TextDisabled("--");
                                }
                                ImGui::TreePop();
                            }
                        }
                        ImGui::TreePop();
                    }
                }

                if (ModelTreeStructureActions::HasUnitCell(entry.id)) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGuiTreeNodeFlags cellFlags = ImGuiTreeNodeFlags_Leaf |
                                                   ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                   ImGuiTreeNodeFlags_Bullet |
                                                   ImGuiTreeNodeFlags_SpanFullWidth;
                    ImGui::TreeNodeEx(("##UnitCell" + std::to_string(entry.id)).c_str(), cellFlags, ICON_FA6_CUBE"  Unit Cell");
                    
                    ImGui::TableSetColumnIndex(1);
                    bool cellVisible = ModelTreeStructureActions::IsUnitCellVisible(entry.id);
                    if (cellVisible) {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            ModelTreeStructureActions::SetUnitCellVisible(entry.id, false);
                        }
                    } else {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            ModelTreeStructureActions::SetUnitCellVisible(entry.id, true);
                        }
                    }
                    
                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextDisabled("--");

                    ImGui::TableSetColumnIndex(3);
                    ImGui::TextDisabled("--");
                }

                auto measurementEntries =
                    measurement::application::MeasurementActions::GetMeasurementsForStructure(entry.id);
                if (!measurementEntries.empty()) {
                    // Measurement는 enum 표시 순서를 고정해 frame마다 row 위치가 흔들리지 않게 한다.// Phase 7 책임 분리: 표시 순서는 domain enum으로 고정하고 legacy owner에는 의존하지 않는다.
                    const MeasurementType measurementTypeOrder[] = {
                        MeasurementType::Distance,
                        MeasurementType::Angle,
                        MeasurementType::Dihedral,
                        MeasurementType::GeometricCenter,
                        MeasurementType::CenterOfMass
                    };

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGuiTreeNodeFlags measurementFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                          ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                          ImGuiTreeNodeFlags_DefaultOpen |
                                                          ImGuiTreeNodeFlags_SpanFullWidth;
                    const std::string measurementRootId = "##MeasurementRoot_" + std::to_string(entry.id);
                    const bool measurementOpen = ImGui::TreeNodeEx(
                        measurementRootId.c_str(), measurementFlags, ICON_FA6_RULER"  Measurement");

                    bool anyMeasurementVisible = false;
                    bool allMeasurementVisible = !measurementEntries.empty();
                    for (const auto& measurement : measurementEntries) {
                        anyMeasurementVisible = anyMeasurementVisible || measurement.visible;
                        allMeasurementVisible = allMeasurementVisible && measurement.visible;
                    }

                    ImGui::TableSetColumnIndex(1);
                    if (allMeasurementVisible) {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            for (const auto& measurement : measurementEntries) {
                                measurement::application::MeasurementActions::SetMeasurementVisible(measurement.id, false);
                            }
                        }
                    } else if (anyMeasurementVisible) {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            for (const auto& measurement : measurementEntries) {
                                measurement::application::MeasurementActions::SetMeasurementVisible(measurement.id, true);
                            }
                        }
                    } else {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            for (const auto& measurement : measurementEntries) {
                                measurement::application::MeasurementActions::SetMeasurementVisible(measurement.id, true);
                            }
                        }
                    }

                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextDisabled("--");

                    ImGui::TableSetColumnIndex(3);
                    TextCenteredSizeT(measurementEntries.size());

                    ImGui::TableSetColumnIndex(4);
                    TextColoredCentered(ImVec4(0.7f, 0.0f, 0.0f, 1.0f), ICON_FA6_TRASH_CAN);
                    if (ImGui::IsItemHovered()) {
                        ImGui::SetTooltip("Remove all Measurement entries");
                    }
                    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                        s_PendingClearMeasurementsStructureId = entry.id;
                        s_ShowClearMeasurementsConfirmPopup = true;
                    }

                    if (measurementOpen) {
                        for (const auto measurementType : measurementTypeOrder) {
                            std::vector<const MeasurementListItem*> typedMeasurements;
                            typedMeasurements.reserve(measurementEntries.size());
                            for (const auto& measurement : measurementEntries) {
                                if (measurement.type == measurementType) {
                                    typedMeasurements.push_back(&measurement);
                                }
                            }
                            if (typedMeasurements.empty()) {
                                continue;
                            }

                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            ImGuiTreeNodeFlags typeFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                           ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                           ImGuiTreeNodeFlags_DefaultOpen |
                                                           ImGuiTreeNodeFlags_SpanFullWidth;
                            const std::string measurementTypeNodeId = "##MeasurementType_" +
                                                                      std::to_string(entry.id) + "_" +
                                                                      std::to_string(static_cast<int>(measurementType));
                            const bool typeOpen = ImGui::TreeNodeEx(
                                measurementTypeNodeId.c_str(),
                                typeFlags,
                                ICON_FA6_RULER"  %s",
                                measurement::domain::MeasurementTypeLabel(measurementType));

                            bool anyTypeVisible = false;
                            bool allTypeVisible = true;
                            for (const auto* measurement : typedMeasurements) {
                                anyTypeVisible = anyTypeVisible || measurement->visible;
                                allTypeVisible = allTypeVisible && measurement->visible;
                            }

                            ImGui::TableSetColumnIndex(1);
                            if (allTypeVisible) {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    for (const auto* measurement : typedMeasurements) {
                                        measurement::application::MeasurementActions::SetMeasurementVisible(measurement->id, false);
                                    }
                                }
                            } else if (anyTypeVisible) {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    for (const auto* measurement : typedMeasurements) {
                                        measurement::application::MeasurementActions::SetMeasurementVisible(measurement->id, true);
                                    }
                                }
                            } else {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    for (const auto* measurement : typedMeasurements) {
                                        measurement::application::MeasurementActions::SetMeasurementVisible(measurement->id, true);
                                    }
                                }
                            }

                            ImGui::TableSetColumnIndex(2);
                            ImGui::TextDisabled("--");

                            ImGui::TableSetColumnIndex(3);
                            TextCenteredInt(static_cast<int>(typedMeasurements.size()));

                            ImGui::TableSetColumnIndex(4);
                            ImGui::TextDisabled("--");

                            if (!typeOpen) {
                                continue;
                            }

                            for (const auto* measurement : typedMeasurements) {
                                ImGui::TableNextRow();
                                ImGui::TableSetColumnIndex(0);
                                ImGuiTreeNodeFlags measurementItemFlags = ImGuiTreeNodeFlags_Leaf |
                                                                          ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                                          ImGuiTreeNodeFlags_Bullet |
                                                                          ImGuiTreeNodeFlags_SpanFullWidth;
                                const std::string measurementNodeId =
                                    "##MeasurementItem_" + std::to_string(entry.id) + "_" +
                                    std::to_string(measurement->id);
                                ImGui::TreeNodeEx(
                                    measurementNodeId.c_str(),
                                    measurementItemFlags,
                                    ICON_FA6_RULER"  %s",
                                    measurement->displayName.c_str());

                                ImGui::TableSetColumnIndex(1);
                                if (measurement->visible) {
                                    TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                                    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                        measurement::application::MeasurementActions::SetMeasurementVisible(measurement->id, false);
                                    }
                                } else {
                                    TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                                    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                        measurement::application::MeasurementActions::SetMeasurementVisible(measurement->id, true);
                                    }
                                }

                                ImGui::TableSetColumnIndex(2);
                                ImGui::TextDisabled("--");

                                ImGui::TableSetColumnIndex(3);
                                ImGui::TextDisabled("--");

                                ImGui::TableSetColumnIndex(4);
                                TextColoredCentered(ImVec4(0.7f, 0.0f, 0.0f, 1.0f), ICON_FA6_TRASH_CAN);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    measurement::application::MeasurementActions::RemoveMeasurement(measurement->id);
                                }
                            }
                            ImGui::TreePop();
                        }
                        ImGui::TreePop();
                    }
                }

                const bool hasChargeDensityForEntry =
                    DataActions::HasChargeDensityForStructure(entry.id);
                const auto simpleGridEntries = hasChargeDensityForEntry
                    ? DataActions::GetSimpleGridEntries()
                    : std::vector<GridVisibilityEntry>{};
                const auto sliceGridEntries = hasChargeDensityForEntry
                    ? DataActions::GetSliceGridEntries()
                    : std::vector<GridVisibilityEntry>{};
                const bool magnetizationArrowAvailable =
                    hasChargeDensityForEntry &&
                    DataActions::HasMagnetizationArrowData();
                const auto magnetizationArrowEntries = magnetizationArrowAvailable
                    ? DataActions::GetMagnetizationArrowEntries()
                    : std::vector<MagnetizationArrowEntry>{};
                const auto magnetizationArrowElementGroups = magnetizationArrowAvailable
                    ? DataActions::GetMagnetizationArrowElementGroups()
                    : std::vector<MagnetizationArrowElementGroupEntry>{};
                bool anyMagnetizationArrowEntryVisible = false;
                bool allMagnetizationArrowEntriesVisible = !magnetizationArrowEntries.empty();
                for (const auto& arrowEntry : magnetizationArrowEntries) {
                    anyMagnetizationArrowEntryVisible =
                        anyMagnetizationArrowEntryVisible || arrowEntry.visible;
                    allMagnetizationArrowEntriesVisible =
                        allMagnetizationArrowEntriesVisible && arrowEntry.visible;
                }
                const bool anyMagnetizationArrowVisible =
                    anyMagnetizationArrowEntryVisible;
                const bool allMagnetizationArrowVisible =
                    allMagnetizationArrowEntriesVisible;

                const std::vector<mesh::application::MeshTreeGridNode> gridNodes =
                    MeshUiActions::GetChildGridNodes(entry.id);

                // XSF structure의 하위 Mesh node는 charge density advanced grid(surface/volume)로 취급한다.
                // 일반 Mesh Tree에서는 중복 표시를 피하고, 이 section에서 grid data로 다시 노출한다.
                const bool hasGridDataForEntry = hasChargeDensityForEntry || !gridNodes.empty();
                if (hasGridDataForEntry) {
                    bool anySimpleGridVisible = false;
                    bool allSimpleGridVisible = true;
                    if (hasChargeDensityForEntry) {
                        if (simpleGridEntries.empty()) {
                            anySimpleGridVisible = DataActions::IsChargeDensityVisible();
                            allSimpleGridVisible = anySimpleGridVisible;
                        } else {
                            allSimpleGridVisible = true;
                            for (const auto& simpleEntry : simpleGridEntries) {
                                anySimpleGridVisible = anySimpleGridVisible || simpleEntry.visible;
                                allSimpleGridVisible = allSimpleGridVisible && simpleEntry.visible;
                            }
                        }
                    }

                    bool anySurfaceVisible = false;
                    bool allSurfaceVisible = !gridNodes.empty();
                    bool anyVolumeVisible = false;
                    bool allVolumeVisible = !gridNodes.empty();
                    for (const auto& gridNode : gridNodes) {
                        const bool surfaceVisible = DataActions::IsAdvancedGridVisible(
                            gridNode.id, false);
                        anySurfaceVisible = anySurfaceVisible || surfaceVisible;
                        allSurfaceVisible = allSurfaceVisible && surfaceVisible;

                        const bool volumeVisible = DataActions::IsAdvancedGridVisible(
                            gridNode.id, true);
                        anyVolumeVisible = anyVolumeVisible || volumeVisible;
                        allVolumeVisible = allVolumeVisible && volumeVisible;
                    }

                    bool anyPlaneVisible = false;
                    bool allPlaneVisible = true;
                    if (hasChargeDensityForEntry) {
                        if (sliceGridEntries.empty()) {
                            anyPlaneVisible = DataActions::IsSliceVisible();
                            allPlaneVisible = anyPlaneVisible;
                        } else {
                            allPlaneVisible = true;
                            for (const auto& sliceEntry : sliceGridEntries) {
                                anyPlaneVisible = anyPlaneVisible || sliceEntry.visible;
                                allPlaneVisible = allPlaneVisible && sliceEntry.visible;
                            }
                        }
                    }

                    bool anyGridDataVisible = false;
                    bool allGridDataVisible = true;
                    bool hasGridVisibilitySource = false;
                    if (hasChargeDensityForEntry) {
                        anyGridDataVisible = anyGridDataVisible ||
                                             anySimpleGridVisible ||
                                             anyPlaneVisible ||
                                             anyMagnetizationArrowVisible;
                        allGridDataVisible = allGridDataVisible &&
                                             allSimpleGridVisible &&
                                             allPlaneVisible &&
                                             (!magnetizationArrowAvailable || allMagnetizationArrowVisible);
                        hasGridVisibilitySource = true;
                    }
                    if (!gridNodes.empty()) {
                        anyGridDataVisible = anyGridDataVisible || anySurfaceVisible || anyVolumeVisible;
                        allGridDataVisible = allGridDataVisible && allSurfaceVisible && allVolumeVisible;
                        hasGridVisibilitySource = true;
                    }
                    if (!hasGridVisibilitySource) {
                        allGridDataVisible = false;
                    }

                    size_t gridDataCount = 0;
                    if (hasChargeDensityForEntry) {
                        gridDataCount += simpleGridEntries.empty() ? 1 : simpleGridEntries.size();
                        gridDataCount += sliceGridEntries.empty() ? 1 : sliceGridEntries.size();
                        if (magnetizationArrowAvailable) {
                            ++gridDataCount;
                        }
                    }
                    if (!gridNodes.empty()) {
                        gridDataCount += gridNodes.size() * 2;
                    }

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGuiTreeNodeFlags gridDataFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                       ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                       ImGuiTreeNodeFlags_DefaultOpen |
                                                       ImGuiTreeNodeFlags_SpanFullWidth;
                    const std::string gridDataRootId = "##GridDataRoot_" + std::to_string(entry.id);
                    const bool gridDataOpen = ImGui::TreeNodeEx(
                        gridDataRootId.c_str(), gridDataFlags, ICON_FA6_LAYER_GROUP"  Grid data");

                    ImGui::TableSetColumnIndex(1);
                    if (allGridDataVisible) {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            setChargeDensityContext(entry.id);
                            if (hasChargeDensityForEntry) {
                                if (!simpleGridEntries.empty()) {
                                    DataActions::SetAllSimpleGridVisible(false);
                                } else {
                                    DataActions::SetChargeDensityVisible(false);
                                }
                                if (hasChargeDensityForEntry) {
                                    DataActions::SetAllSliceGridVisible(false);
                                    if (magnetizationArrowAvailable) {
                                        DataActions::SetMagnetizationArrowGroupVisible(false);
                                    }
                                }
                            }
                            if (!gridNodes.empty()) {
                                DataActions::SetAllAdvancedGridVisible(entry.id, false, false);
                                DataActions::SetAllAdvancedGridVisible(entry.id, true, false);
                            }
                            hasChargeDensityVisibilityChange = true;
                        }
                    } else if (anyGridDataVisible) {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            setChargeDensityContext(entry.id);
                            if (hasChargeDensityForEntry) {
                                if (!simpleGridEntries.empty()) {
                                    DataActions::SetAllSimpleGridVisible(true);
                                } else {
                                    DataActions::SetChargeDensityVisible(true);
                                }
                                if (hasChargeDensityForEntry) {
                                    DataActions::SetAllSliceGridVisible(true);
                                    if (magnetizationArrowAvailable) {
                                        DataActions::SetMagnetizationArrowGroupVisible(true);
                                    }
                                }
                            }
                            if (!gridNodes.empty()) {
                                DataActions::SetAllAdvancedGridVisible(entry.id, false, true);
                                DataActions::SetAllAdvancedGridVisible(entry.id, true, true);
                            }
                            hasChargeDensityVisibilityChange = true;
                        }
                    } else {
                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                            setChargeDensityContext(entry.id);
                            if (hasChargeDensityForEntry) {
                                if (!simpleGridEntries.empty()) {
                                    DataActions::SetAllSimpleGridVisible(true);
                                } else {
                                    DataActions::SetChargeDensityVisible(true);
                                }
                                if (hasChargeDensityForEntry) {
                                    DataActions::SetAllSliceGridVisible(true);
                                    if (magnetizationArrowAvailable) {
                                        DataActions::SetMagnetizationArrowGroupVisible(true);
                                    }
                                }
                            }
                            if (!gridNodes.empty()) {
                                DataActions::SetAllAdvancedGridVisible(entry.id, false, true);
                                DataActions::SetAllAdvancedGridVisible(entry.id, true, true);
                            }
                            hasChargeDensityVisibilityChange = true;
                        }
                    }

                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextDisabled("--");

                    ImGui::TableSetColumnIndex(3);
                    TextCenteredSizeT(gridDataCount);

                    ImGui::TableSetColumnIndex(4);
                    ImGui::TextDisabled("--");

                    if (gridDataOpen) {
                        if (hasChargeDensityForEntry) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            ImGuiTreeNodeFlags cdFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                         ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                         ImGuiTreeNodeFlags_DefaultOpen |
                                                         ImGuiTreeNodeFlags_SpanFullWidth;
                            if (simpleGridEntries.empty()) {
                                cdFlags |= ImGuiTreeNodeFlags_Leaf |
                                           ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                           ImGuiTreeNodeFlags_Bullet;
                            }
                            bool cdTreeOpen = ImGui::TreeNodeEx(
                                ("##ChargeDensity" + std::to_string(entry.id)).c_str(),
                                cdFlags, ICON_FA6_CLOUD"  Isosurface");

                            ImGui::TableSetColumnIndex(1);
                            if (allSimpleGridVisible) {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    setChargeDensityContext(entry.id);
                                    if (!simpleGridEntries.empty()) {
                                        DataActions::SetAllSimpleGridVisible(false);
                                    } else {
                                        DataActions::SetChargeDensityVisible(false);
                                    }
                                    hasChargeDensityVisibilityChange = true;
                                }
                            } else if (anySimpleGridVisible) {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    setChargeDensityContext(entry.id);
                                    if (!simpleGridEntries.empty()) {
                                        DataActions::SetAllSimpleGridVisible(true);
                                    } else {
                                        DataActions::SetChargeDensityVisible(true);
                                    }
                                    hasChargeDensityVisibilityChange = true;
                                }
                            } else {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    setChargeDensityContext(entry.id);
                                    if (!simpleGridEntries.empty()) {
                                        DataActions::SetAllSimpleGridVisible(true);
                                    } else {
                                        DataActions::SetChargeDensityVisible(true);
                                    }
                                    hasChargeDensityVisibilityChange = true;
                                }
                            }

                            ImGui::TableSetColumnIndex(2);
                            ImGui::TextDisabled("--");

                            ImGui::TableSetColumnIndex(3);
                            if (simpleGridEntries.empty()) {
                                ImGui::TextDisabled("--");
                            } else {
                                TextCenteredInt(static_cast<int>(simpleGridEntries.size()));
                            }

                            ImGui::TableSetColumnIndex(4);
                            ImGui::TextDisabled("--");

                            if (cdTreeOpen && !simpleGridEntries.empty()) {
                                for (const auto& simpleEntry : simpleGridEntries) {
                                    ImGui::TableNextRow();
                                    ImGui::TableSetColumnIndex(0);
                                    ImGuiTreeNodeFlags simpleFlags = ImGuiTreeNodeFlags_Leaf |
                                                                     ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                                     ImGuiTreeNodeFlags_Bullet |
                                                                     ImGuiTreeNodeFlags_SpanFullWidth;
                                    ImGui::TreeNodeEx(
                                        ("##SimpleGrid_" + std::to_string(entry.id) + "_" + simpleEntry.name).c_str(),
                                        simpleFlags, ICON_FA6_LAYER_GROUP"  %s", simpleEntry.name.c_str());
                                    if (ImGui::IsItemHovered() &&
                                        ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                                        activateIsosurfaceGridFromTree(entry.id, simpleEntry.name);
                                    }

                                    ImGui::TableSetColumnIndex(1);
                                    if (simpleEntry.visible) {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            setChargeDensityContext(entry.id);
                                            DataActions::SetSimpleGridVisible(simpleEntry.name, false);
                                            hasChargeDensityVisibilityChange = true;
                                        }
                                    } else {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            setChargeDensityContext(entry.id);
                                            DataActions::SetSimpleGridVisible(simpleEntry.name, true);
                                            hasChargeDensityVisibilityChange = true;
                                        }
                                    }

                                    ImGui::TableSetColumnIndex(2);
                                    ImGui::TextDisabled("--");

                                    ImGui::TableSetColumnIndex(3);
                                    ImGui::TextDisabled("--");

                                    ImGui::TableSetColumnIndex(4);
                                    ImGui::TextDisabled("--");
                                }
                                ImGui::TreePop();
                            }
                        }

                        if (!gridNodes.empty()) {
                            // Surface와 Volume은 같은 grid mesh 목록을 공유하지만 renderer mode가 다르다.
                            // volumeMode가 data visibility key와 DataMenuRequest를 함께 결정한다.
                            auto renderAdvancedGridGroup = [&](const char* groupLabel,
                                                               const char* groupSuffix,
                                                               bool volumeMode,
                                                               bool anyGridVisible,
                                                               bool allGridVisible) {
                                const DataMenuRequest request = volumeMode
                                    ? DataMenuRequest::Volumetric
                                    : DataMenuRequest::Surface;
                                ImGui::TableNextRow();
                                ImGui::TableSetColumnIndex(0);
                                ImGuiTreeNodeFlags groupFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                                ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                                ImGuiTreeNodeFlags_DefaultOpen |
                                                                ImGuiTreeNodeFlags_SpanFullWidth;
                                std::string groupId = "##GridRoot_" + std::to_string(entry.id) + "_" + groupSuffix;
                                bool groupOpen = ImGui::TreeNodeEx(groupId.c_str(), groupFlags,
                                                                   ICON_FA6_LAYER_GROUP"  %s", groupLabel);

                                ImGui::TableSetColumnIndex(1);
                                if (allGridVisible) {
                                    TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                                    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                        setChargeDensityContext(entry.id);
                                        DataActions::SetAllAdvancedGridVisible(
                                            entry.id, volumeMode, false);
                                        hasChargeDensityVisibilityChange = true;
                                    }
                                } else if (anyGridVisible) {
                                    TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
                                    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                        setChargeDensityContext(entry.id);
                                        DataActions::SetAllAdvancedGridVisible(
                                            entry.id, volumeMode, true);
                                        hasChargeDensityVisibilityChange = true;
                                    }
                                } else {
                                    TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                                    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                        setChargeDensityContext(entry.id);
                                        DataActions::SetAllAdvancedGridVisible(
                                            entry.id, volumeMode, true);
                                        hasChargeDensityVisibilityChange = true;
                                    }
                                }

                                ImGui::TableSetColumnIndex(2);
                                ImGui::TextDisabled("--");

                                ImGui::TableSetColumnIndex(3);
                                TextCenteredInt(static_cast<int>(gridNodes.size()));

                                ImGui::TableSetColumnIndex(4);
                                ImGui::TextDisabled("--");

                                if (!groupOpen) {
                                    return;
                                }

                                for (const auto& gridNode : gridNodes) {
                                    ImGui::TableNextRow();
                                    ImGui::TableSetColumnIndex(0);
                                    ImGuiTreeNodeFlags gridFlags = ImGuiTreeNodeFlags_Leaf |
                                                                   ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                                   ImGuiTreeNodeFlags_Bullet |
                                                                   ImGuiTreeNodeFlags_SpanFullWidth;
                                    std::string nodeId = "##GridNode_" + std::to_string(gridNode.id) +
                                                         "_" + groupSuffix;
                                    ImGui::TreeNodeEx(
                                        nodeId.c_str(),
                                        gridFlags,
                                        ICON_FA6_LAYER_GROUP"  %s",
                                        gridNode.name.c_str());
                                    if (ImGui::IsItemHovered() &&
                                        ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                                        s_SelectedMeshId = gridNode.id;
                                        openChargeDensityViewer(entry.id, request);
                                        DataActions::SetAdvancedGridVisible(
                                            gridNode.id, volumeMode, true);
                                        hasChargeDensityVisibilityChange = true;
                                    }

                                    ImGui::TableSetColumnIndex(1);
                                    const bool visible = DataActions::IsAdvancedGridVisible(
                                        gridNode.id, volumeMode);
                                    if (visible) {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            setChargeDensityContext(entry.id);
                                            DataActions::SetAdvancedGridVisible(
                                                gridNode.id, volumeMode, false);
                                            hasChargeDensityVisibilityChange = true;
                                        }
                                    } else {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                                            ICON_FA6_EYE_SLASH);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            setChargeDensityContext(entry.id);
                                            DataActions::SetAdvancedGridVisible(
                                                gridNode.id, volumeMode, true);
                                            hasChargeDensityVisibilityChange = true;
                                        }
                                    }

                                    ImGui::TableSetColumnIndex(2);
                                    ImGui::TextDisabled("--");

                                    ImGui::TableSetColumnIndex(3);
                                    ImGui::TextDisabled("--");

                                    ImGui::TableSetColumnIndex(4);
                                    ImGui::TextDisabled("--");
                                }
                                ImGui::TreePop();
                            };

                            renderAdvancedGridGroup("Surface", "Surface", false, anySurfaceVisible, allSurfaceVisible);
                            renderAdvancedGridGroup("Volume", "Volume", true, anyVolumeVisible, allVolumeVisible);
                        }

                        if (hasChargeDensityForEntry) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            ImGuiTreeNodeFlags planeFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                            ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                            ImGuiTreeNodeFlags_DefaultOpen |
                                                            ImGuiTreeNodeFlags_SpanFullWidth;
                            if (sliceGridEntries.empty()) {
                                planeFlags |= ImGuiTreeNodeFlags_Leaf |
                                              ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                              ImGuiTreeNodeFlags_Bullet;
                            }
                            const std::string planeGroupId = "##PlaneGroup_" + std::to_string(entry.id);
                            const bool planeOpen = ImGui::TreeNodeEx(
                                planeGroupId.c_str(), planeFlags, ICON_FA6_LAYER_GROUP"  Plane");
                            if (ImGui::IsItemHovered() &&
                                ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                                openSliceViewer(entry.id);
                            }

                            ImGui::TableSetColumnIndex(1);
                            ImGui::BeginDisabled(!hasChargeDensityForEntry);
                            if (allPlaneVisible) {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    setChargeDensityContext(entry.id);
                                    DataActions::SetAllSliceGridVisible(false);
                                    hasChargeDensityVisibilityChange = true;
                                }
                            } else if (anyPlaneVisible) {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.65f), ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    setChargeDensityContext(entry.id);
                                    DataActions::SetAllSliceGridVisible(true);
                                    hasChargeDensityVisibilityChange = true;
                                }
                            } else {
                                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    setChargeDensityContext(entry.id);
                                    DataActions::SetAllSliceGridVisible(true);
                                    hasChargeDensityVisibilityChange = true;
                                }
                            }
                            ImGui::EndDisabled();

                            ImGui::TableSetColumnIndex(2);
                            ImGui::TextDisabled("--");

                            ImGui::TableSetColumnIndex(3);
                            if (sliceGridEntries.empty()) {
                                ImGui::TextDisabled("--");
                            } else {
                                TextCenteredInt(static_cast<int>(sliceGridEntries.size()));
                            }

                            ImGui::TableSetColumnIndex(4);
                            ImGui::TextDisabled("--");

                            if (planeOpen && !sliceGridEntries.empty()) {
                                for (const auto& sliceEntry : sliceGridEntries) {
                                    ImGui::TableNextRow();
                                    ImGui::TableSetColumnIndex(0);
                                    ImGuiTreeNodeFlags sliceGridFlags = ImGuiTreeNodeFlags_Leaf |
                                                                        ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                                        ImGuiTreeNodeFlags_Bullet |
                                                                        ImGuiTreeNodeFlags_SpanFullWidth;
                                    const std::string sliceNodeId =
                                        "##PlaneGrid_" + std::to_string(entry.id) + "_" + sliceEntry.name;
                                    ImGui::TreeNodeEx(sliceNodeId.c_str(), sliceGridFlags,
                                                      ICON_FA6_LAYER_GROUP"  %s", sliceEntry.name.c_str());
                                    if (ImGui::IsItemHovered() &&
                                        ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                                        activateSliceGridFromTree(entry.id, sliceEntry.name);
                                    }

                                    ImGui::TableSetColumnIndex(1);
                                    if (sliceEntry.visible) {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            setChargeDensityContext(entry.id);
                                            DataActions::SetSliceGridVisible(sliceEntry.name, false);
                                            hasChargeDensityVisibilityChange = true;
                                        }
                                    } else {
                                        TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                                            ICON_FA6_EYE_SLASH);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            setChargeDensityContext(entry.id);
                                            DataActions::SetSliceGridVisible(sliceEntry.name, true);
                                            hasChargeDensityVisibilityChange = true;
                                        }
                                    }

                                    ImGui::TableSetColumnIndex(2);
                                    ImGui::TextDisabled("--");

                                    ImGui::TableSetColumnIndex(3);
                                    ImGui::TextDisabled("--");

                                    ImGui::TableSetColumnIndex(4);
                                    ImGui::TextDisabled("--");
                                }
                                ImGui::TreePop();
                            }
                        }

                        if (magnetizationArrowAvailable) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            const bool hasMagnetizationArrowChildren =
                                !magnetizationArrowElementGroups.empty();
                            ImGuiTreeNodeFlags arrowFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                            ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                            ImGuiTreeNodeFlags_SpanFullWidth;
                            if (!hasMagnetizationArrowChildren) {
                                arrowFlags |= ImGuiTreeNodeFlags_Leaf |
                                              ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                              ImGuiTreeNodeFlags_Bullet;
                            }
                            const std::string arrowNodeId =
                                "##MagnetizationArrow_" + std::to_string(entry.id);
                            const bool arrowGroupOpen = ImGui::TreeNodeEx(
                                arrowNodeId.c_str(),
                                arrowFlags,
                                ICON_FA6_LAYER_GROUP"  magnetization_arrow");
                            if (ImGui::IsItemHovered() &&
                                ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                                openMagnetizationArrowViewer(entry.id);
                            }

                            ImGui::TableSetColumnIndex(1);
                            if (allMagnetizationArrowVisible) {
                                TextColoredCentered(
                                    ImVec4(curColor.x, curColor.y, curColor.z, 1.0f),
                                    ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    setChargeDensityContext(entry.id);
                                    DataActions::SetMagnetizationArrowGroupVisible(false);
                                    hasChargeDensityVisibilityChange = true;
                                }
                            } else if (anyMagnetizationArrowVisible) {
                                TextColoredCentered(
                                    ImVec4(curColor.x, curColor.y, curColor.z, 0.65f),
                                    ICON_FA6_EYE);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    setChargeDensityContext(entry.id);
                                    DataActions::SetMagnetizationArrowGroupVisible(true);
                                    hasChargeDensityVisibilityChange = true;
                                }
                            } else {
                                TextColoredCentered(
                                    ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                    ICON_FA6_EYE_SLASH);
                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                    setChargeDensityContext(entry.id);
                                    DataActions::SetMagnetizationArrowGroupVisible(true);
                                    hasChargeDensityVisibilityChange = true;
                                }
                            }

                            ImGui::TableSetColumnIndex(2);
                            ImGui::TextDisabled("--");

                            ImGui::TableSetColumnIndex(3);
                            TextCenteredSizeT(magnetizationArrowEntries.size());

                            ImGui::TableSetColumnIndex(4);
                            ImGui::TextDisabled("--");

                            if (arrowGroupOpen && hasMagnetizationArrowChildren) {
                                for (const auto& elementGroup : magnetizationArrowElementGroups) {
                                    ImGui::TableNextRow();
                                    ImGui::TableSetColumnIndex(0);
                                    const bool hasElementChildren = !elementGroup.atoms.empty();
                                    ImGuiTreeNodeFlags elementFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                                     ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                                     ImGuiTreeNodeFlags_SpanFullWidth;
                                    if (!hasElementChildren) {
                                        elementFlags |= ImGuiTreeNodeFlags_Leaf |
                                                        ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                        ImGuiTreeNodeFlags_Bullet;
                                    }
                                    const std::string elementNodeId =
                                        "##MagnetizationArrowElement_" + std::to_string(entry.id) + "_" +
                                        elementGroup.element;
                                    const bool elementOpen = ImGui::TreeNodeEx(
                                        elementNodeId.c_str(),
                                        elementFlags,
                                        ICON_FA6_CIRCLE"  %s",
                                        elementGroup.element.c_str());

                                    std::vector<uint32_t> elementArrowAtomIds;
                                    bool anyElementArrowVisible = false;
                                    bool allElementArrowVisible = true;
                                    for (const auto& treeEntry : elementGroup.atoms) {
                                        if (treeEntry.hasOriginalArrow && treeEntry.original.atomId != 0) {
                                            elementArrowAtomIds.push_back(treeEntry.original.atomId);
                                            anyElementArrowVisible =
                                                anyElementArrowVisible || treeEntry.original.visible;
                                            allElementArrowVisible =
                                                allElementArrowVisible && treeEntry.original.visible;
                                        }
                                        for (const auto& surroundingEntry : treeEntry.surrounding) {
                                            if (surroundingEntry.atomId == 0) {
                                                continue;
                                            }
                                            elementArrowAtomIds.push_back(surroundingEntry.atomId);
                                            anyElementArrowVisible =
                                                anyElementArrowVisible || surroundingEntry.visible;
                                            allElementArrowVisible =
                                                allElementArrowVisible && surroundingEntry.visible;
                                        }
                                    }
                                    if (elementArrowAtomIds.empty()) {
                                        allElementArrowVisible = false;
                                    }

                                    ImGui::TableSetColumnIndex(1);
                                    if (elementArrowAtomIds.empty()) {
                                        ImGui::TextDisabled("--");
                                    } else if (allElementArrowVisible) {
                                        TextColoredCentered(
                                            ImVec4(curColor.x, curColor.y, curColor.z, 1.0f),
                                            ICON_FA6_EYE);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            setChargeDensityContext(entry.id);
                                            DataActions::SetMagnetizationArrowEntriesVisible(
                                                elementArrowAtomIds,
                                                false);
                                            hasChargeDensityVisibilityChange = true;
                                        }
                                    } else if (anyElementArrowVisible) {
                                        TextColoredCentered(
                                            ImVec4(curColor.x, curColor.y, curColor.z, 0.65f),
                                            ICON_FA6_EYE);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            setChargeDensityContext(entry.id);
                                            DataActions::SetMagnetizationArrowEntriesVisible(
                                                elementArrowAtomIds,
                                                true);
                                            hasChargeDensityVisibilityChange = true;
                                        }
                                    } else {
                                        TextColoredCentered(
                                            ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                            ICON_FA6_EYE_SLASH);
                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                            setChargeDensityContext(entry.id);
                                            DataActions::SetMagnetizationArrowEntriesVisible(
                                                elementArrowAtomIds,
                                                true);
                                            hasChargeDensityVisibilityChange = true;
                                        }
                                    }

                                    ImGui::TableSetColumnIndex(2);
                                    ImGui::TextDisabled("--");

                                    ImGui::TableSetColumnIndex(3);
                                    TextCenteredSizeT(elementArrowAtomIds.size());

                                    ImGui::TableSetColumnIndex(4);
                                    ImGui::TextDisabled("--");

                                    if (hasElementChildren && elementOpen) {
                                        for (const auto& treeEntry : elementGroup.atoms) {
                                            ImGui::TableNextRow();
                                            ImGui::TableSetColumnIndex(0);
                                            const bool hasSurroundingChildren = !treeEntry.surrounding.empty();
                                            ImGuiTreeNodeFlags originalFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                                                               ImGuiTreeNodeFlags_OpenOnDoubleClick |
                                                                               ImGuiTreeNodeFlags_SpanFullWidth;
                                            if (!hasSurroundingChildren) {
                                                originalFlags |= ImGuiTreeNodeFlags_Leaf |
                                                                 ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                                 ImGuiTreeNodeFlags_Bullet;
                                            }
                                            const std::string originalNodeId =
                                                "##MagnetizationArrowOriginal_" + std::to_string(entry.id) + "_" +
                                                std::to_string(treeEntry.original.atomId);
                                            const bool originalOpen = ImGui::TreeNodeEx(
                                                originalNodeId.c_str(),
                                                originalFlags,
                                                ICON_FA6_LAYER_GROUP"  %s",
                                                treeEntry.original.label.c_str());
                                            if (ImGui::IsItemHovered() &&
                                                ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) &&
                                                treeEntry.hasOriginalArrow) {
                                                openMagnetizationArrowViewer(entry.id);
                                                DataActions::SetMagnetizationArrowEntryVisible(
                                                    treeEntry.original.atomId,
                                                    true);
                                                hasChargeDensityVisibilityChange = true;
                                            }

                                            ImGui::TableSetColumnIndex(1);
                                            if (!treeEntry.hasOriginalArrow) {
                                                ImGui::TextDisabled("--");
                                            } else if (treeEntry.original.visible) {
                                                TextColoredCentered(
                                                    ImVec4(curColor.x, curColor.y, curColor.z, 1.0f),
                                                    ICON_FA6_EYE);
                                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                                    setChargeDensityContext(entry.id);
                                                    DataActions::SetMagnetizationArrowEntryVisible(
                                                        treeEntry.original.atomId,
                                                        false);
                                                    hasChargeDensityVisibilityChange = true;
                                                }
                                            } else {
                                                TextColoredCentered(
                                                    ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                                    ICON_FA6_EYE_SLASH);
                                                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                                    setChargeDensityContext(entry.id);
                                                    DataActions::SetMagnetizationArrowEntryVisible(
                                                        treeEntry.original.atomId,
                                                        true);
                                                    hasChargeDensityVisibilityChange = true;
                                                }
                                            }

                                            ImGui::TableSetColumnIndex(2);
                                            ImGui::TextDisabled("--");

                                            ImGui::TableSetColumnIndex(3);
                                            if (hasSurroundingChildren) {
                                                TextCenteredSizeT(treeEntry.surrounding.size());
                                            } else {
                                                ImGui::TextDisabled("--");
                                            }

                                            ImGui::TableSetColumnIndex(4);
                                            ImGui::TextDisabled("--");

                                            if (hasSurroundingChildren && originalOpen) {
                                                for (const auto& surroundingEntry : treeEntry.surrounding) {
                                                    ImGui::TableNextRow();
                                                    ImGui::TableSetColumnIndex(0);
                                                    ImGuiTreeNodeFlags surroundingFlags =
                                                        ImGuiTreeNodeFlags_Leaf |
                                                        ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                                        ImGuiTreeNodeFlags_Bullet |
                                                        ImGuiTreeNodeFlags_SpanFullWidth;
                                                    const std::string surroundingNodeId =
                                                        "##MagnetizationArrowSurrounding_" +
                                                        std::to_string(entry.id) + "_" +
                                                        std::to_string(surroundingEntry.atomId);
                                                    ImGui::TreeNodeEx(
                                                        surroundingNodeId.c_str(),
                                                        surroundingFlags,
                                                        ICON_FA6_LAYER_GROUP"  %s",
                                                        surroundingEntry.label.c_str());
                                                    if (ImGui::IsItemHovered() &&
                                                        ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                                                        openMagnetizationArrowViewer(entry.id);
                                                        DataActions::SetMagnetizationArrowEntryVisible(
                                                            surroundingEntry.atomId,
                                                            true);
                                                        hasChargeDensityVisibilityChange = true;
                                                    }

                                                    ImGui::TableSetColumnIndex(1);
                                                    if (surroundingEntry.visible) {
                                                        TextColoredCentered(
                                                            ImVec4(curColor.x, curColor.y, curColor.z, 1.0f),
                                                            ICON_FA6_EYE);
                                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                                            setChargeDensityContext(entry.id);
                                                            DataActions::SetMagnetizationArrowEntryVisible(
                                                                surroundingEntry.atomId,
                                                                false);
                                                            hasChargeDensityVisibilityChange = true;
                                                        }
                                                    } else {
                                                        TextColoredCentered(
                                                            ImVec4(curColor.x, curColor.y, curColor.z, 0.4f),
                                                            ICON_FA6_EYE_SLASH);
                                                        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                                                            setChargeDensityContext(entry.id);
                                                            DataActions::SetMagnetizationArrowEntryVisible(
                                                                surroundingEntry.atomId,
                                                                true);
                                                            hasChargeDensityVisibilityChange = true;
                                                        }
                                                    }

                                                    ImGui::TableSetColumnIndex(2);
                                                    ImGui::TextDisabled("--");

                                                    ImGui::TableSetColumnIndex(3);
                                                    ImGui::TextDisabled("--");

                                                    ImGui::TableSetColumnIndex(4);
                                                    ImGui::TextDisabled("--");
                                                }
                                                ImGui::TreePop();
                                            }
                                        }
                                        ImGui::TreePop();
                                    }
                                }
                                ImGui::TreePop();
                            }
                        }

                        ImGui::TreePop();
                    }
                }
                ImGui::EndDisabled();
                ImGui::TreePop();
            }
        }

        ImGui::EndTable();
        if (hasChargeDensityVisibilityChange) {
            DataActions::SyncViewTypeState();
        }
    }
}

void ModelTree::renderMeshTable(ImGuiTableFlags tableFlags) {
    constexpr int32_t TABLE_COLUMN_COUNT = 4;
    static const char* tableHeaders[TABLE_COLUMN_COUNT] = { "Name", "Id", "Show", "Remove" };
    static ImGuiTableColumnFlags tableColumnFlags[TABLE_COLUMN_COUNT] = {
        ImGuiTableColumnFlags_WidthStretch,
        ImGuiTableColumnFlags_WidthFixed,
        ImGuiTableColumnFlags_WidthFixed,
        ImGuiTableColumnFlags_WidthFixed
    };
    static float tableColumnSizes[TABLE_COLUMN_COUNT] = { 27.0f, 3.0f, 4.0f, 4.0f };

    bool isOpen = ImGui::CollapsingHeader("Mesh Tree", ImGuiTreeNodeFlags_DefaultOpen);
    if (isOpen && ImGui::BeginTable("MeshTree_Table", TABLE_COLUMN_COUNT, tableFlags)) {
        for (int iCol = 0; iCol < TABLE_COLUMN_COUNT; iCol++) {
            ImGui::TableSetupColumn(tableHeaders[iCol], tableColumnFlags[iCol], App::TextBaseWidth() * tableColumnSizes[iCol]);
        }

        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
        for (int iCol = 0; iCol < TABLE_COLUMN_COUNT; iCol++) {
            ImGui::TableSetColumnIndex(iCol);
            ImGui::PushID(iCol);
            ImGui::TableHeader(tableHeaders[iCol]);
            if (iCol == 2) {
                App::AddTooltip("Show/Hide Mesh");
            }
            else if (iCol == 3) {
                App::AddTooltip("Delete Mesh");
            }
            ImGui::PopID();
        }

        const MeshTreeNodeSnapshot rootNode = MeshUiActions::GetMeshTreeRootSnapshot();
        if (rootNode.mesh.exists) {
            renderMeshTree(rootNode);
        }

        ImGui::EndTable();
    }

    // s_DeleteMeshId는 popup 도입 전 직접 삭제 경로의 잔여 상태이다.
    // 현재 trash icon은 s_PendingDeleteMeshId와 확인 popup을 우선 사용한다.
    MeshDetail& meshDetail = MeshDetail::Instance();
    if (s_DeleteMeshId != -1) {
        if (s_DeleteMeshId != 0) {
            MeshUiActions::DeleteMesh(s_DeleteMeshId);
        } else {
            SPDLOG_ERROR("Cannot delete the root node.");
        }
        s_DeleteMeshId = -1;
    }
    else {
        // 더블클릭으로 선택 해제
        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && ImGui::IsWindowFocused()) {
            s_SelectedMeshId = -1;

            meshDetail.SetHasEdgeMeshColorChanged(false);
            meshDetail.SetHasEdgeMeshOpacityChanged(false);
            meshDetail.SetHasFaceMeshColorChanged(false);
            meshDetail.SetHasFaceMeshOpacityChanged(false);
            meshDetail.SetHasFaceMeshEdgeColorChanged(false);
            meshDetail.SetHasVolumeMeshColorChanged(false);
            meshDetail.SetHasVolumeMeshOpacityChanged(false);
            meshDetail.SetHasVolumeMeshEdgeColorChanged(false);
            meshDetail.SetHasVolumeRenderOpacityMinChanged(false);
            meshDetail.SetHasVolumeRenderOpacityMaxChanged(false);
            meshDetail.SetHasVolumeWindowLevelChanged(false);
            meshDetail.SetHasVolumeColorCurveChanged(false);
            meshDetail.SetHasVolumeSampleDistanceChanged(false);
        }
    }
}

void ModelTree::renderMeshTree(const MeshTreeNodeSnapshot& node) {
    if (!node.mesh.exists || node.hiddenInMeshTree) {
        return;
    }

    const MeshUiSnapshot& mesh = node.mesh;

    ImGuiTreeNodeFlags flagOpen = 
        ImGuiTreeNodeFlags_OpenOnArrow | 
        ImGuiTreeNodeFlags_OpenOnDoubleClick | 
        ImGuiTreeNodeFlags_DefaultOpen | 
        ImGuiTreeNodeFlags_SpanFullWidth;
    ImGuiTreeNodeFlags flagNoOpen = 
        ImGuiTreeNodeFlags_Leaf | 
        ImGuiTreeNodeFlags_NoTreePushOnOpen | 
        ImGuiTreeNodeFlags_Bullet | 
        ImGuiTreeNodeFlags_SpanFullWidth;

    bool isTreeOpen = false;
    bool isXsfStructure = mesh.isXsfStructure;

    ImGui::TableNextRow();

    // Column 0: Mesh name
    ImGui::TableSetColumnIndex(0);
    std::string meshNodeId = std::to_string(mesh.id);
    ImGuiTreeNodeFlags selectFlag = s_SelectedMeshId == mesh.id ? ImGuiTreeNodeFlags_Selected : ImGuiTreeNodeFlags_None;
    
    if (!node.children.empty()) {
        isTreeOpen = ImGui::TreeNodeEx(meshNodeId.c_str(), flagOpen | selectFlag, ICON_FA6_CUBES"  %s", mesh.name.c_str());
    } else {
        const char* icon = isXsfStructure ? ICON_FA6_ATOM : ICON_FA6_CUBE;
        ImGui::TreeNodeEx(meshNodeId.c_str(), flagNoOpen | selectFlag, "%s  %s", icon, mesh.name.c_str());
    }

    // Click event
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
        MeshDetail& meshDetail = MeshDetail::Instance();

        if (s_SelectedMeshId != mesh.id) {
            s_SelectedMeshId = mesh.id;

            if (!isXsfStructure) {
                meshDetail.SetUiEdgeMeshColor(mesh.edgeColor.data());
                meshDetail.SetUiEdgeMeshOpacity(mesh.edgeOpacity);
                meshDetail.SetUiEdgeMeshVisibility(mesh.edgeVisibility);

                meshDetail.SetUiFaceMeshColor(mesh.faceColor.data());
                meshDetail.SetUiFaceMeshOpacity(mesh.faceOpacity);
                meshDetail.SetUiFaceMeshVisibility(mesh.faceVisibility);

                meshDetail.SetUiVolumeMeshColor(mesh.volumeMeshColor.data());
                meshDetail.SetUiVolumeMeshOpacity(mesh.volumeMeshOpacity);
                meshDetail.SetUiVolumeMeshEdgeColor(mesh.volumeMeshEdgeColor.data());
                meshDetail.SetUiVolumeMeshVisibility(mesh.volumeVisibility);

                // Volume rendering settings (다른 사람 코드에서 추가)
                meshDetail.SetUiVolumeWindowLevel(mesh.volumeWindow, mesh.volumeLevel);
                meshDetail.SetUiVolumeRenderOpacityMin(mesh.volumeRenderOpacityMin);
                meshDetail.SetUiVolumeRenderOpacity(mesh.volumeRenderOpacityMax);
                meshDetail.SetUiVolumeRenderMode(
                    mesh.volumeRenderMode == mesh::domain::VolumeRenderMode::Volume ? 1 : 0);
                meshDetail.SetUiVolumeColorPreset(static_cast<int>(mesh.volumeColorPreset));
                meshDetail.SetUiVolumeColorCurve(mesh.volumeColorMidpoint, mesh.volumeColorSharpness);
                meshDetail.SetUiVolumeSampleDistanceIndex(mesh.volumeSampleDistanceIndex);
                meshDetail.SetUiVolumeQuality(static_cast<int>(mesh.volumeQuality));
            }
        }
        else {
            s_SelectedMeshId = -1;

            meshDetail.SetHasEdgeMeshColorChanged(false);
            meshDetail.SetHasEdgeMeshOpacityChanged(false);
            meshDetail.SetHasFaceMeshColorChanged(false);
            meshDetail.SetHasFaceMeshOpacityChanged(false);
            meshDetail.SetHasFaceMeshEdgeColorChanged(false);
            meshDetail.SetHasVolumeMeshColorChanged(false);
            meshDetail.SetHasVolumeMeshOpacityChanged(false);
            meshDetail.SetHasVolumeMeshEdgeColorChanged(false);
            meshDetail.SetHasVolumeRenderOpacityMinChanged(false);
            meshDetail.SetHasVolumeRenderOpacityMaxChanged(false);
            meshDetail.SetHasVolumeWindowLevelChanged(false);
            meshDetail.SetHasVolumeColorCurveChanged(false);
            meshDetail.SetHasVolumeSampleDistanceChanged(false);
        }
    }

    // Column 1: Mesh id
    ImGui::TableSetColumnIndex(1);
    TextCenteredInt(mesh.id);

    // Column 2: Show/Hide mesh icon
    ImGui::TableSetColumnIndex(2);
    if (mesh.id != 0) {
        ImVec4 curColor = ImGui::GetStyleColorVec4(ImGuiCol_Text);
        
        if (isXsfStructure) {
            bool isVisible = ModelTreeStructureActions::IsStructureVisible(mesh.id);
            
            if (isVisible) {
                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    ModelTreeStructureActions::SetStructureVisible(mesh.id, false);
                    MeshUiActions::HideMesh(mesh.id);
                }
            } else {
                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    ModelTreeStructureActions::SetStructureVisible(mesh.id, true);
                    MeshUiActions::SetUiVolumeMeshVisibility(true);
                    MeshUiActions::ShowMesh(mesh.id);
                    DataActions::HideGridDataForStructure(mesh.id);
                }
            }
        } else {
            if (node.visibilityState == MeshTreeVisibilityState::Visible) {
                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 1.0f), ICON_FA6_EYE);
                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    MeshUiActions::HideMesh(mesh.id);
                }
            } else if (node.visibilityState == MeshTreeVisibilityState::Partial) {
                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE);
                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    MeshUiActions::ShowMesh(mesh.id);
                }
            } else if (node.visibilityState == MeshTreeVisibilityState::Hidden) {
                TextColoredCentered(ImVec4(curColor.x, curColor.y, curColor.z, 0.4f), ICON_FA6_EYE_SLASH);
                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    MeshUiActions::ShowMesh(mesh.id);
                }
            }
        }
    }

    // Column 3: Delete mesh icon
    ImGui::TableSetColumnIndex(3);
    if (mesh.id != 0) {
        TextColoredCentered(ImVec4(0.7f, 0.0f, 0.0f, 1.0f), ICON_FA6_TRASH_CAN);
        
        if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            s_PendingDeleteMeshId = mesh.id;
            s_ShowDeleteConfirmPopup = true;
        }
    }

    if (isTreeOpen) {
        for (const MeshTreeNodeSnapshot& child : node.children) {
            renderMeshTree(child);
        }
        ImGui::TreePop();
    }
}
