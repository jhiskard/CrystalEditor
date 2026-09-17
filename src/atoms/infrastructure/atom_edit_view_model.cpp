#include "edit/application/atom_edit_view_model.h"

#include "atoms/infrastructure/atom_manager.h"
#include "atoms/infrastructure/atoms_scene_runtime.h"
#include "atoms/infrastructure/bond_manager.h"
#include "atoms/infrastructure/cell_manager.h"
#include "edit/application/edit_actions.h"

#include <algorithm>
#include <map>
#include <unordered_map>

namespace edit::application {
namespace {

std::vector<atoms::domain::AtomInfo> g_lastDeletedAtoms;

atoms::domain::AtomInfo* findCreatedAtom(std::uint32_t atomId) {
    auto it = std::find_if(
        atoms::domain::createdAtoms.begin(),
        atoms::domain::createdAtoms.end(),
        [atomId](const atoms::domain::AtomInfo& atom) {
            return atom.id == atomId;
        });
    return it == atoms::domain::createdAtoms.end() ? nullptr : &(*it);
}

std::array<float, 3> copyVec3(const float source[3]) {
    return { source[0], source[1], source[2] };
}

AtomEditorAtomRow makeRow(
    const atoms::domain::AtomInfo& atom,
    bool editable,
    const std::map<std::uint32_t, std::size_t>& originalIdToDisplayIndex) {
    AtomEditorAtomRow row;
    row.id = atom.id;
    row.symbol = atom.symbol;
    row.color = atom.color;
    row.radius = atom.radius;
    row.position = copyVec3(atom.position);
    row.fracPosition = copyVec3(atom.fracPosition);
    row.tempSymbol = atom.tempSymbol;
    row.tempPosition = copyVec3(atom.tempPosition);
    row.tempFracPosition = copyVec3(atom.tempFracPosition);
    row.tempRadius = atom.tempRadius;
    row.modified = atom.modified;
    row.selected = atom.selected;
    row.atomType = atom.atomType == atoms::domain::AtomType::ORIGINAL
        ? AtomEditorAtomType::Original
        : AtomEditorAtomType::Surrounding;
    row.editable = editable;
    row.isInstanced = atom.isInstanced;
    row.instanceIndex = atom.instanceIndex;
    row.originalAtomId = atom.originalAtomId;

    const auto originalIt = originalIdToDisplayIndex.find(atom.originalAtomId);
    if (atom.originalAtomId != 0 && originalIt != originalIdToDisplayIndex.end()) {
        row.hasOriginalTracking = true;
        row.originalDisplayIndex = originalIt->second;
    }
    return row;
}

void syncSelection(AtomsSceneRuntime* atomsSceneRuntime) {
    if (atomsSceneRuntime != nullptr) {
        atomsSceneRuntime->SyncCreatedAtomSelectionVisualsFromState();
    }
}

void rebuildBondsAfterAtomListChange(AtomsSceneRuntime* atomsSceneRuntime, bool wasSurroundingsVisible) {
    atomsSceneRuntime->clearAllBonds();
    if (wasSurroundingsVisible) {
        atomsSceneRuntime->createSurroundingAtoms();
    }
    else if (!atoms::domain::createdAtoms.empty()) {
        atomsSceneRuntime->createAllBonds();
    }
}

void reindexOriginalAtomGroups() {
    std::unordered_map<std::uint32_t, std::size_t> idToIndex;
    idToIndex.reserve(atoms::domain::createdAtoms.size());
    for (std::size_t i = 0; i < atoms::domain::createdAtoms.size(); ++i) {
        idToIndex[atoms::domain::createdAtoms[i].id] = i;
    }

    for (auto& [symbol, group] : atoms::domain::atomGroups) {
        const std::size_t count =
            std::min({ group.atomIds.size(), group.atomTypes.size(), group.originalIndices.size() });
        for (std::size_t i = 0; i < count; ++i) {
            if (group.atomTypes[i] != atoms::domain::AtomType::ORIGINAL) {
                continue;
            }
            const auto it = idToIndex.find(group.atomIds[i]);
            if (it != idToIndex.end()) {
                group.originalIndices[i] = it->second;
            }
        }
    }
}

} // namespace

AtomEditorSnapshot AtomEditViewModel::GetSnapshot(AtomsSceneRuntime* atomsSceneRuntime) {
    AtomEditorSnapshot snapshot;
    snapshot.createdAtomCount = atoms::domain::createdAtoms.size();
    snapshot.createdBondCount = atoms::domain::createdBonds.size();
    snapshot.boundaryAtomsVisible =
        atomsSceneRuntime != nullptr && atomsSceneRuntime->isSurroundingsVisible();
    snapshot.batchMode = atomsSceneRuntime != nullptr && atomsSceneRuntime->isBatchMode();

    std::map<std::uint32_t, std::size_t> originalIdToDisplayIndex;
    for (std::size_t i = 0; i < atoms::domain::createdAtoms.size(); ++i) {
        if (atoms::domain::createdAtoms[i].id != 0) {
            originalIdToDisplayIndex[atoms::domain::createdAtoms[i].id] = i + 1;
        }
    }

    snapshot.rows.reserve(
        atoms::domain::createdAtoms.size() +
        (snapshot.boundaryAtomsVisible ? atoms::domain::surroundingAtoms.size() : 0));
    for (const auto& atom : atoms::domain::createdAtoms) {
        snapshot.rows.push_back(makeRow(atom, true, originalIdToDisplayIndex));
    }
    if (snapshot.boundaryAtomsVisible) {
        for (const auto& atom : atoms::domain::surroundingAtoms) {
            snapshot.rows.push_back(makeRow(atom, false, originalIdToDisplayIndex));
        }
    }

    return snapshot;
}

AtomSelectionSummary AtomEditViewModel::GetSelectionSummary() {
    AtomSelectionSummary summary;
    std::map<std::string, AtomElementSelectionStats> elementCounts;

    for (std::size_t i = 0; i < atoms::domain::createdAtoms.size(); ++i) {
        const auto& atom = atoms::domain::createdAtoms[i];
        if (!atom.selected) {
            continue;
        }

        summary.displayIndices.push_back(i + 1);
        auto& stats = elementCounts[atom.symbol];
        stats.symbol = atom.symbol;
        stats.selected += 1;
    }

    for (auto& [symbol, stats] : elementCounts) {
        summary.elementCounts.push_back(stats);
    }
    return summary;
}

std::vector<AtomElementSelectionStats> AtomEditViewModel::GetElementSelectionStats() {
    std::map<std::string, AtomElementSelectionStats> statsBySymbol;
    for (const auto& atom : atoms::domain::createdAtoms) {
        auto& stats = statsBySymbol[atom.symbol];
        stats.symbol = atom.symbol;
        stats.total += 1;
        if (atom.selected) {
            stats.selected += 1;
        }
    }

    std::vector<AtomElementSelectionStats> stats;
    stats.reserve(statsBySymbol.size());
    for (const auto& [symbol, value] : statsBySymbol) {
        stats.push_back(value);
    }
    return stats;
}

int AtomEditViewModel::GetModifiedOriginalAtomCount() {
    int count = 0;
    for (const auto& atom : atoms::domain::createdAtoms) {
        if (atom.modified) {
            count += 1;
        }
    }
    return count;
}

bool AtomEditViewModel::HasDeletedAtomsForRestore() {
    return !g_lastDeletedAtoms.empty();
}

void AtomEditViewModel::SetBoundaryAtomsEnabled(AtomsSceneRuntime* atomsSceneRuntime, bool enabled) {
    if (atomsSceneRuntime != nullptr) {
        atomsSceneRuntime->SetBoundaryAtomsEnabled(enabled);
    }
}

void AtomEditViewModel::ApplyChanges(AtomsSceneRuntime* atomsSceneRuntime) {
    if (atomsSceneRuntime != nullptr) {
        EditActions::ApplyAtomChanges(atomsSceneRuntime);
    }
}

void AtomEditViewModel::SetAtomSelected(
    AtomsSceneRuntime* atomsSceneRuntime,
    std::uint32_t atomId,
    bool selected) {
    atoms::domain::AtomInfo* atom = findCreatedAtom(atomId);
    if (atom == nullptr) {
        return;
    }
    atom->selected = selected;
    syncSelection(atomsSceneRuntime);
}

void AtomEditViewModel::SetAtomTempSymbol(std::uint32_t atomId, const std::string& symbol) {
    atoms::domain::AtomInfo* atom = findCreatedAtom(atomId);
    if (atom == nullptr) {
        return;
    }
    atom->tempSymbol = symbol;
    atom->modified = true;
}

void AtomEditViewModel::SetAtomTempCoordinate(
    std::uint32_t atomId,
    bool useFractionalCoords,
    int component,
    float value) {
    if (component < 0 || component >= 3) {
        return;
    }

    atoms::domain::AtomInfo* atom = findCreatedAtom(atomId);
    if (atom == nullptr) {
        return;
    }

    if (useFractionalCoords) {
        atom->tempFracPosition[component] = value;
        atoms::domain::fractionalToCartesian(
            atom->tempFracPosition,
            atom->tempPosition,
            cellInfo.matrix);
    }
    else {
        atom->tempPosition[component] = value;
        atoms::domain::cartesianToFractional(
            atom->tempPosition,
            atom->tempFracPosition,
            cellInfo.invmatrix);
    }
    atom->modified = true;
}

void AtomEditViewModel::SetAtomTempRadius(std::uint32_t atomId, float radius) {
    atoms::domain::AtomInfo* atom = findCreatedAtom(atomId);
    if (atom == nullptr) {
        return;
    }
    atom->tempRadius = radius;
    atom->modified = true;
}

void AtomEditViewModel::SelectAll(AtomsSceneRuntime* atomsSceneRuntime) {
    for (auto& atom : atoms::domain::createdAtoms) {
        atom.selected = true;
    }
    syncSelection(atomsSceneRuntime);
}

void AtomEditViewModel::SelectNone(AtomsSceneRuntime* atomsSceneRuntime) {
    for (auto& atom : atoms::domain::createdAtoms) {
        atom.selected = false;
    }
    syncSelection(atomsSceneRuntime);
}

void AtomEditViewModel::InvertSelection(AtomsSceneRuntime* atomsSceneRuntime) {
    for (auto& atom : atoms::domain::createdAtoms) {
        atom.selected = !atom.selected;
    }
    syncSelection(atomsSceneRuntime);
}

void AtomEditViewModel::SetElementSelected(
    AtomsSceneRuntime* atomsSceneRuntime,
    const std::string& symbol,
    bool selected) {
    for (auto& atom : atoms::domain::createdAtoms) {
        if (atom.symbol == symbol) {
            atom.selected = selected;
        }
    }
    syncSelection(atomsSceneRuntime);
}

bool AtomEditViewModel::TranslateSelectedAndApply(
    AtomsSceneRuntime* atomsSceneRuntime,
    bool useFractionalCoords,
    const float delta[3]) {
    bool anySelected = false;
    for (auto& atom : atoms::domain::createdAtoms) {
        if (!atom.selected) {
            continue;
        }

        if (useFractionalCoords) {
            atom.tempFracPosition[0] += delta[0];
            atom.tempFracPosition[1] += delta[1];
            atom.tempFracPosition[2] += delta[2];
            atoms::domain::fractionalToCartesian(
                atom.tempFracPosition,
                atom.tempPosition,
                cellInfo.matrix);
        }
        else {
            atom.tempPosition[0] += delta[0];
            atom.tempPosition[1] += delta[1];
            atom.tempPosition[2] += delta[2];
            atoms::domain::cartesianToFractional(
                atom.tempPosition,
                atom.tempFracPosition,
                cellInfo.invmatrix);
        }

        atom.modified = true;
        anySelected = true;
    }

    if (anySelected) {
        ApplyChanges(atomsSceneRuntime);
    }
    return anySelected;
}

bool AtomEditViewModel::SetSelectedRadiusAndApply(AtomsSceneRuntime* atomsSceneRuntime, float radius) {
    bool anySelected = false;
    for (auto& atom : atoms::domain::createdAtoms) {
        if (!atom.selected) {
            continue;
        }
        atom.tempRadius = radius;
        atom.modified = true;
        anySelected = true;
    }

    if (anySelected) {
        ApplyChanges(atomsSceneRuntime);
    }
    return anySelected;
}

bool AtomEditViewModel::DeleteSelected(AtomsSceneRuntime* atomsSceneRuntime) {
    if (atomsSceneRuntime == nullptr) {
        return false;
    }

    g_lastDeletedAtoms.clear();
    for (const auto& atom : atoms::domain::createdAtoms) {
        if (atom.selected) {
            g_lastDeletedAtoms.push_back(atom);
        }
    }
    if (g_lastDeletedAtoms.empty()) {
        return false;
    }

    const bool wasSurroundingsVisible = atomsSceneRuntime->isSurroundingsVisible();
    if (wasSurroundingsVisible) {
        atomsSceneRuntime->hideSurroundingAtoms();
    }

    auto guard = atomsSceneRuntime->createBatchGuard();

    for (const auto& atom : atoms::domain::createdAtoms) {
        if (atom.selected && atom.id != 0) {
            ::removeAtomFromGroup(atom.symbol, atom.id);
        }
    }

    atoms::domain::createdAtoms.erase(
        std::remove_if(
            atoms::domain::createdAtoms.begin(),
            atoms::domain::createdAtoms.end(),
            [](const atoms::domain::AtomInfo& atom) {
                return atom.selected;
            }),
        atoms::domain::createdAtoms.end());

    reindexOriginalAtomGroups();
    rebuildBondsAfterAtomListChange(atomsSceneRuntime, wasSurroundingsVisible);
    syncSelection(atomsSceneRuntime);
    return true;
}

bool AtomEditViewModel::RestoreDeleted(AtomsSceneRuntime* atomsSceneRuntime) {
    if (atomsSceneRuntime == nullptr || g_lastDeletedAtoms.empty()) {
        return false;
    }

    const bool wasSurroundingsVisible = atomsSceneRuntime->isSurroundingsVisible();
    if (wasSurroundingsVisible) {
        atomsSceneRuntime->hideSurroundingAtoms();
    }

    auto guard = atomsSceneRuntime->createBatchGuard();

    for (const auto& atom : g_lastDeletedAtoms) {
        atomsSceneRuntime->createAtomSphere(
            atom.symbol.c_str(),
            atom.color,
            atom.radius,
            atom.position,
            atoms::domain::AtomType::ORIGINAL);
    }
    g_lastDeletedAtoms.clear();

    rebuildBondsAfterAtomListChange(atomsSceneRuntime, wasSurroundingsVisible);
    syncSelection(atomsSceneRuntime);
    return true;
}

} // namespace edit::application
