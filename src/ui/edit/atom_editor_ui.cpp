/**
 * @file atom_editor_ui.cpp
 * @brief Renders the Created Atoms editing UI through the edit application facade.
 */
#include "atom_editor_ui.h"

#include "../../config/log_config.h"
#include "../../edit/application/atom_edit_view_model.h"
#include "../widgets/ui_color_utils.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>

namespace ui::edit {
namespace {

using ::edit::application::AtomEditViewModel;
using ::edit::application::AtomEditorAtomRow;
using ::edit::application::AtomEditorAtomType;

const char* atomTypeLabel(AtomEditorAtomType type) {
    return type == AtomEditorAtomType::Original ? "ORIG" : "SURR";
}

std::string buildSurroundingSymbolText(const AtomEditorAtomRow& atom) {
    if (atom.originalAtomId == 0) {
        return atom.symbol + "(?)";
    }
    if (atom.hasOriginalTracking) {
        return atom.symbol + "(#" + std::to_string(atom.originalDisplayIndex) + ")";
    }
    return atom.symbol + "(ID:" + std::to_string(atom.originalAtomId) + ")";
}

std::string buildAtomTooltip(const AtomEditorAtomRow& atom) {
    std::string tooltipText =
        "Atom ID: " + std::to_string(atom.id) +
        "\nInstance Index: " + std::to_string(atom.instanceIndex) +
        "\nInstanced: " + (atom.isInstanced ? "Yes" : "No") +
        "\nEditable: " + (atom.editable ? "Yes" : "No");

    if (atom.atomType == AtomEditorAtomType::Surrounding && atom.originalAtomId != 0) {
        if (atom.hasOriginalTracking) {
            tooltipText +=
                "\nDerived from: Original Atom #" +
                std::to_string(atom.originalDisplayIndex) +
                " (ID: " + std::to_string(atom.originalAtomId) + ")";
        }
        else {
            tooltipText +=
                "\nDerived from: Original Atom ID " +
                std::to_string(atom.originalAtomId) +
                " (not found in current list)";
        }
    }

    return tooltipText;
}

} // namespace

AtomEditorUI::AtomEditorUI(AtomsSceneRuntime* parent)
    : m_parent(parent) {
    SPDLOG_DEBUG("AtomEditorUI initialized");
}

void AtomEditorUI::render() {
    const auto snapshot = AtomEditViewModel::GetSnapshot(m_parent);

    ImGui::Text("Total atoms: %d", static_cast<int>(snapshot.createdAtomCount));
    ImGui::Text("Total bonds: %d", static_cast<int>(snapshot.createdBondCount));

    ImGui::Separator();

    if (ImGui::Checkbox("Fractional coordinates", &m_useFractionalCoords)) {
        SPDLOG_DEBUG(
            "Fractional coordinates mode changed to: {}",
            m_useFractionalCoords ? "enabled" : "disabled");
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Show coordinates as fractional (a, b, c) instead of Cartesian (X, Y, Z)");
    }

    ImGui::SameLine();

    m_boundaryAtomsEnabled = snapshot.boundaryAtomsVisible;
    bool boundaryAtomsEnabled = m_boundaryAtomsEnabled;
    if (ImGui::Checkbox("Boundary atoms", &boundaryAtomsEnabled)) {
        m_boundaryAtomsEnabled = boundaryAtomsEnabled;
        SPDLOG_INFO(
            "{} boundary atoms visualization",
            boundaryAtomsEnabled ? "Enabling" : "Disabling");
        AtomEditViewModel::SetBoundaryAtomsEnabled(m_parent, boundaryAtomsEnabled);
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Show/hide atoms at unit cell boundaries\nand their bonds with original atoms");
    }

    ImGui::SameLine();

    const bool previousEditMode = m_editMode;
    if (ImGui::Checkbox("Edit mode##atomEdit", &m_editMode)) {
        if (!m_editMode && previousEditMode && m_hasChanges) {
            SPDLOG_INFO("Exiting edit mode - applying changes and updating rendering");
            AtomEditViewModel::ApplyChanges(m_parent);
            m_hasChanges = false;
        }
        else if (m_editMode && !previousEditMode) {
            SPDLOG_DEBUG("Entering edit mode");
        }
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            m_editMode
                ? "Exit edit mode and apply changes\n(atoms and bonds will be updated)"
                : "Enter edit mode to modify atom symbols and positions");
    }

    ImGui::Separator();

    if (snapshot.batchMode) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "Batch mode active - updates optimized");
        ImGui::Separator();
    }

    if (renderAtomTable(m_editMode, m_useFractionalCoords)) {
        m_hasChanges = true;
    }
}

bool AtomEditorUI::renderAtomTable(bool editMode, bool useFractionalCoords) {
    const auto snapshot = AtomEditViewModel::GetSnapshot(m_parent);
    const auto& allAtoms = snapshot.rows;

    if (allAtoms.empty()) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "No atoms created yet.");
        return false;
    }

    bool hasChanges = false;

    ImGuiTableFlags tableFlags =
        ImGuiTableFlags_SizingFixedFit |
        ImGuiTableFlags_Reorderable |
        ImGuiTableFlags_Borders |
        ImGuiTableFlags_RowBg;

    ImVec2 tableSize(0.0f, 0.0f);
    if (allAtoms.size() > 20) {
        tableSize = ImVec2(0.0f, 1000.0f);
        tableFlags |= ImGuiTableFlags_ScrollY;
    }

    const int columnCount = editMode ? 9 : 8;
    const ImGuiTableFlags columnFlags = ImGuiTableColumnFlags_WidthStretch;

    if (ImGui::BeginTable("AtomsTable", columnCount, tableFlags, tableSize)) {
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
        }
        else {
            ImGui::TableSetupColumn("X", columnFlags);
            ImGui::TableSetupColumn("Y", columnFlags);
            ImGui::TableSetupColumn("Z", columnFlags);
        }
        ImGui::TableSetupColumn("Radius", columnFlags);

        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        for (std::size_t i = 0; i < allAtoms.size(); ++i) {
            const AtomEditorAtomRow& atom = allAtoms[i];
            const bool isOriginal = atom.atomType == AtomEditorAtomType::Original;

            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%zu", i + 1);

            ImGui::TableSetColumnIndex(1);
            ImGui::PushID(static_cast<int>(i * 2));
            if (atom.editable) {
                bool selected = atom.selected;
                if (ImGui::Checkbox("##select", &selected)) {
                    AtomEditViewModel::SetAtomSelected(m_parent, atom.id, selected);
                    SPDLOG_DEBUG(
                        "Atom {} ({}) selection changed to: {}",
                        i + 1,
                        atom.symbol,
                        selected ? "selected" : "deselected");
                }
            }
            else {
                ImGui::BeginDisabled();
                bool dummySelected = false;
                ImGui::Checkbox("##select_disabled", &dummySelected);
                ImGui::EndDisabled();
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("Surrounding atoms cannot be selected");
                }
            }
            ImGui::PopID();

            int nextColumnIndex = 2;
            if (editMode) {
                ImGui::TableSetColumnIndex(2);
                ImGui::PushID(static_cast<int>(i * 2 + 1));
                if (atom.editable && atom.modified) {
                    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.0f, 1.0f), "MOD");
                }
                else if (atom.editable) {
                    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "---");
                }
                else {
                    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "N/A");
                }
                ImGui::PopID();
                nextColumnIndex = 3;
            }

            ImGui::TableSetColumnIndex(nextColumnIndex);
            if (isOriginal) {
                ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "%s", atomTypeLabel(atom.atomType));
            }
            else {
                ImGui::TextColored(ImVec4(0.8f, 0.6f, 0.2f, 1.0f), "%s", atomTypeLabel(atom.atomType));
            }
            if (ImGui::IsItemHovered()) {
                const std::string tooltipText = buildAtomTooltip(atom);
                ImGui::SetTooltip("%s", tooltipText.c_str());
            }

            ImGui::TableSetColumnIndex(nextColumnIndex + 1);
            ImVec4 bgColor = ui::widgets::ToImVec4(atom.color);
            if (!isOriginal) {
                bgColor.x *= 0.7f;
                bgColor.y *= 0.7f;
                bgColor.z *= 0.7f;
            }
            bgColor.w = 0.3f;
            const ImVec4 textColor = ui::widgets::GetContrastTextColor(bgColor);
            ImGui::TableSetBgColor(
                ImGuiTableBgTarget_CellBg,
                ImGui::ColorConvertFloat4ToU32(bgColor));

            if (!editMode || !atom.editable) {
                const std::string displayText = atom.editable
                    ? atom.symbol
                    : buildSurroundingSymbolText(atom);
                ImGui::TextColored(textColor, "%s", displayText.c_str());
                if (!atom.editable && ImGui::IsItemHovered()) {
                    if (atom.originalAtomId != 0 && atom.hasOriginalTracking) {
                        ImGui::SetTooltip(
                            "Surrounding atom derived from:\nOriginal Atom #%zu (ID: %u)",
                            atom.originalDisplayIndex,
                            atom.originalAtomId);
                    }
                    else if (atom.originalAtomId != 0) {
                        ImGui::SetTooltip(
                            "Surrounding atom derived from:\nOriginal Atom ID %u (not in current list)",
                            atom.originalAtomId);
                    }
                    else {
                        ImGui::SetTooltip("Surrounding atom with unknown origin\n(originalAtomId not set)");
                    }
                }
            }
            else {
                char symbolBuffer[16];
                std::strncpy(symbolBuffer, atom.tempSymbol.c_str(), sizeof(symbolBuffer) - 1);
                symbolBuffer[sizeof(symbolBuffer) - 1] = '\0';

                ImGui::SetNextItemWidth(-1);
                ImGui::PushID(static_cast<int>(i * 10 + 5));
                if (ImGui::InputText("##symbol", symbolBuffer, sizeof(symbolBuffer))) {
                    AtomEditViewModel::SetAtomTempSymbol(atom.id, std::string(symbolBuffer));
                    hasChanges = true;
                    SPDLOG_DEBUG("Atom {} symbol changed to: {}", i + 1, symbolBuffer);
                }
                ImGui::PopID();
            }

            const auto& coords = useFractionalCoords ? atom.fracPosition : atom.position;
            const auto& tempCoords = useFractionalCoords ? atom.tempFracPosition : atom.tempPosition;

            for (int component = 0; component < 3; ++component) {
                ImGui::TableSetColumnIndex(nextColumnIndex + 2 + component);
                if (!editMode || !atom.editable) {
                    ImGui::Text("%.4f", coords[component]);
                    continue;
                }

                float value = tempCoords[component];
                char inputId[16];
                std::snprintf(inputId, sizeof(inputId), "##coord%d", component);
                ImGui::SetNextItemWidth(-1);
                ImGui::PushID(static_cast<int>(i * 10 + 6 + component));
                if (ImGui::InputFloat(inputId, &value, 0.01f, 0.1f, "%.4f")) {
                    AtomEditViewModel::SetAtomTempCoordinate(
                        atom.id,
                        useFractionalCoords,
                        component,
                        value);
                    hasChanges = true;
                    SPDLOG_DEBUG(
                        "Atom {} coordinate[{}] changed to: {:.4f}",
                        i + 1,
                        component,
                        value);
                }
                ImGui::PopID();
            }

            ImGui::TableSetColumnIndex(nextColumnIndex + 5);
            if (!editMode || !atom.editable) {
                ImGui::Text("%.3f", atom.radius);
            }
            else {
                float tempRadius = atom.tempRadius;
                ImGui::SetNextItemWidth(-1);
                ImGui::PushID(static_cast<int>(i * 10 + 9));
                if (ImGui::InputFloat("##radius", &tempRadius, 0.01f, 0.1f, "%.3f")) {
                    tempRadius = std::clamp(tempRadius, 0.3f, 5.0f);
                    AtomEditViewModel::SetAtomTempRadius(atom.id, tempRadius);
                    hasChanges = true;
                    SPDLOG_DEBUG("Atom {} radius changed to: {:.3f}", i + 1, tempRadius);
                }
                ImGui::PopID();
            }
        }

        ImGui::EndTable();
    }

    renderSelectionPanel(editMode, useFractionalCoords, &hasChanges);

    ImGui::Text("Showing %zu atoms", allAtoms.size());

    int originalCount = 0;
    int surroundingCount = 0;
    int trackedSurrounding = 0;
    int untrackedSurrounding = 0;
    for (const AtomEditorAtomRow& atom : allAtoms) {
        if (atom.atomType == AtomEditorAtomType::Original) {
            originalCount += 1;
            continue;
        }

        surroundingCount += 1;
        if (atom.hasOriginalTracking) {
            trackedSurrounding += 1;
        }
        else {
            untrackedSurrounding += 1;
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
                }
                else {
                    ImGui::SameLine();
                    ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "]");
                }
            }
            else {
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
    }
    else {
        ImGui::TextColored(
            useFractionalCoords
                ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f)
                : ImVec4(0.8f, 0.8f, 0.2f, 1.0f),
            "%s",
            useFractionalCoords ? "[Fractional]" : "[Cartesian]");
    }

    ImGui::Separator();

    const auto selection = AtomEditViewModel::GetSelectionSummary();
    if (!selection.displayIndices.empty()) {
        ImGui::TextColored(
            ImVec4(0.2f, 0.8f, 0.2f, 1.0f),
            "Selected atoms: %zu (ORIG only)",
            selection.displayIndices.size());

        if (selection.displayIndices.size() < 20) {
            ImGui::TextWrapped("Atom indices: ");
            ImGui::SameLine();

            std::string indicesText;
            for (std::size_t i = 0; i < selection.displayIndices.size(); ++i) {
                if (i > 0) {
                    indicesText += ", ";
                }
                indicesText += std::to_string(selection.displayIndices[i]);
            }
            ImGui::TextWrapped("%s", indicesText.c_str());
        }
        else {
            ImGui::TextWrapped("Selected by element: ");

            std::string elementCountsText;
            for (std::size_t i = 0; i < selection.elementCounts.size(); ++i) {
                const auto& stats = selection.elementCounts[i];
                if (i > 0) {
                    elementCountsText += ", ";
                }
                elementCountsText += stats.symbol + "(" + std::to_string(stats.selected) + ")";
            }
            ImGui::TextWrapped("%s", elementCountsText.c_str());
        }
    }

    const bool hasSelectedAtoms = !selection.displayIndices.empty();
    ImGui::BeginDisabled(!hasSelectedAtoms);
    if (ImGui::Button("Delete Selected")) {
        AtomEditViewModel::DeleteSelected(m_parent);
    }
    ImGui::EndDisabled();

    ImGui::SameLine();

    const bool hasRestoreData = AtomEditViewModel::HasDeletedAtomsForRestore();
    ImGui::BeginDisabled(!hasRestoreData);
    if (ImGui::Button("Restore Deleted")) {
        AtomEditViewModel::RestoreDeleted(m_parent);
    }
    ImGui::EndDisabled();

    if (!hasSelectedAtoms) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "No atoms selected");
    }

    if (surroundingCount > 0) {
        ImGui::TextColored(
            ImVec4(0.8f, 0.6f, 0.2f, 1.0f),
            "Surrounding atoms: %d (view only)",
            surroundingCount);
        if (trackedSurrounding > 0) {
            ImGui::SameLine();
            ImGui::TextColored(
                ImVec4(0.2f, 0.8f, 0.2f, 1.0f),
                "- %d with origin tracking",
                trackedSurrounding);
        }
        if (untrackedSurrounding > 0) {
            if (trackedSurrounding > 0) {
                ImGui::TextColored(
                    ImVec4(1.0f, 0.6f, 0.2f, 1.0f),
                    "- %d without origin tracking",
                    untrackedSurrounding);
            }
            else {
                ImGui::SameLine();
                ImGui::TextColored(
                    ImVec4(1.0f, 0.6f, 0.2f, 1.0f),
                    "- %d without origin tracking",
                    untrackedSurrounding);
            }
        }
    }

    if (editMode) {
        ImGui::Separator();
        const int modifiedCount = AtomEditViewModel::GetModifiedOriginalAtomCount();
        if (modifiedCount > 0) {
            ImGui::TextColored(
                ImVec4(1.0f, 0.6f, 0.0f, 1.0f),
                "Modified atoms: %d (ORIG only)",
                modifiedCount);
            ImGui::TextColored(
                ImVec4(0.6f, 0.6f, 1.0f, 1.0f),
                "Uncheck 'Edit mode' to apply changes");
        }
        else {
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "No modifications made");
        }

        if (surroundingCount > 0) {
            ImGui::TextColored(
                ImVec4(0.8f, 0.6f, 0.2f, 1.0f),
                "Note: %d surrounding atoms are read-only",
                surroundingCount);
            if (untrackedSurrounding > 0) {
                ImGui::TextColored(
                    ImVec4(1.0f, 0.6f, 0.2f, 1.0f),
                    "Warning: %d surrounding atoms have unknown origin",
                    untrackedSurrounding);
            }
        }
    }

    return hasChanges;
}

void AtomEditorUI::renderSelectionPanel(bool editMode, bool useFractionalCoords, bool* hasChanges) {
    (void)editMode;

    const auto elementStats = AtomEditViewModel::GetElementSelectionStats();
    if (elementStats.empty()) {
        return;
    }

    int selectedCount = 0;
    for (const auto& stats : elementStats) {
        selectedCount += stats.selected;
    }

    ImGui::Separator();
    ImGui::Text("Select by element");
    ImGui::Spacing();

    if (ImGui::Button("Select all")) {
        AtomEditViewModel::SelectAll(m_parent);
    }
    ImGui::SameLine();
    if (ImGui::Button("Select none")) {
        AtomEditViewModel::SelectNone(m_parent);
    }
    ImGui::SameLine();
    if (ImGui::Button("Invert selection")) {
        AtomEditViewModel::InvertSelection(m_parent);
    }
    ImGui::Spacing();

    int index = 0;
    for (const auto& stats : elementStats) {
        if (index > 0) {
            ImGui::SameLine();
        }

        bool checked = stats.total > 0 && stats.selected == stats.total;
        ImGui::PushID(stats.symbol.c_str());
        if (ImGui::Checkbox(stats.symbol.c_str(), &checked)) {
            AtomEditViewModel::SetElementSelected(m_parent, stats.symbol, checked);
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Total: %d, Selected: %d", stats.total, stats.selected);
        }
        ImGui::PopID();

        index += 1;
    }

    ImGui::Separator();
    ImGui::Text("Translate selected");
    ImGui::Spacing();

    ImGui::BeginDisabled(selectedCount <= 0);

    static float translateDelta[3] = { 0.0f, 0.0f, 0.0f };
    const char* label = useFractionalCoords ? "Delta (a,b,c)" : "Delta (X,Y,Z)";
    ImGui::InputFloat3(label, translateDelta, "%.4f");

    if (ImGui::Button("Apply translation")) {
        const bool applied = AtomEditViewModel::TranslateSelectedAndApply(
            m_parent,
            useFractionalCoords,
            translateDelta);
        if (applied && hasChanges != nullptr) {
            *hasChanges = false;
        }
    }

    ImGui::EndDisabled();

    ImGui::Separator();
    ImGui::Text("Set radius (selected) as");
    ImGui::Spacing();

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
        const bool applied = AtomEditViewModel::SetSelectedRadiusAndApply(m_parent, selectedRadiusValue);
        if (applied && hasChanges != nullptr) {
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
