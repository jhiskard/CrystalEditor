#include "atoms/application/model_tree_structure_actions.h"

#include "atoms/infrastructure/atom_manager.h"
#include "atoms/infrastructure/atoms_scene_runtime.h"
#include "atoms/infrastructure/bond_manager.h"

namespace atoms::application {
namespace {

ModelTreeAtomType toTreeAtomType(atoms::domain::AtomType type) {
    return type == atoms::domain::AtomType::SURROUNDING
        ? ModelTreeAtomType::Surrounding
        : ModelTreeAtomType::Original;
}

ModelTreeBondType toTreeBondType(atoms::domain::BondType type) {
    return type == atoms::domain::BondType::SURROUNDING
        ? ModelTreeBondType::Surrounding
        : ModelTreeBondType::Original;
}

ModelTreeAtomInfo toTreeAtom(const atoms::domain::AtomInfo& atom) {
    ModelTreeAtomInfo info;
    info.symbol = atom.symbol;
    info.id = atom.id;
    info.structureId = atom.structureId;
    info.originalAtomId = atom.originalAtomId;
    info.atomType = toTreeAtomType(atom.atomType);
    return info;
}

ModelTreeBondInfo toTreeBond(const atoms::domain::BondInfo& bond) {
    ModelTreeBondInfo info;
    info.atom1Index = bond.atom1Index;
    info.atom2Index = bond.atom2Index;
    info.atom1Id = bond.atom1Id;
    info.atom2Id = bond.atom2Id;
    info.id = bond.id;
    info.structureId = bond.structureId;
    info.bondGroupKey = bond.bondGroupKey;
    info.bondType = toTreeBondType(bond.bondType);
    return info;
}

}  // namespace

std::vector<ModelTreeStructureActions::StructureEntry> ModelTreeStructureActions::GetStructures() {
    return AtomsSceneRuntime::Instance().GetStructures();
}

std::vector<ModelTreeAtomInfo> ModelTreeStructureActions::GetCreatedAtoms() {
    std::vector<ModelTreeAtomInfo> atoms;
    atoms.reserve(atoms::domain::createdAtoms.size());
    for (const auto& atom : atoms::domain::createdAtoms) {
        atoms.push_back(toTreeAtom(atom));
    }
    return atoms;
}

std::vector<ModelTreeAtomInfo> ModelTreeStructureActions::GetSurroundingAtoms() {
    std::vector<ModelTreeAtomInfo> atoms;
    atoms.reserve(atoms::domain::surroundingAtoms.size());
    for (const auto& atom : atoms::domain::surroundingAtoms) {
        atoms.push_back(toTreeAtom(atom));
    }
    return atoms;
}

std::vector<ModelTreeBondInfo> ModelTreeStructureActions::GetCreatedBonds() {
    std::vector<ModelTreeBondInfo> bonds;
    bonds.reserve(atoms::domain::createdBonds.size());
    for (const auto& bond : atoms::domain::createdBonds) {
        bonds.push_back(toTreeBond(bond));
    }
    return bonds;
}

std::vector<ModelTreeBondInfo> ModelTreeStructureActions::GetSurroundingBonds() {
    std::vector<ModelTreeBondInfo> bonds;
    bonds.reserve(atoms::domain::surroundingBonds.size());
    for (const auto& bond : atoms::domain::surroundingBonds) {
        bonds.push_back(toTreeBond(bond));
    }
    return bonds;
}

void ModelTreeStructureActions::RemoveStructure(int32_t structureId) {
    AtomsSceneRuntime::Instance().RemoveStructure(structureId);
}

bool ModelTreeStructureActions::IsStructureVisible(int32_t structureId) {
    return AtomsSceneRuntime::Instance().IsStructureVisible(structureId);
}

void ModelTreeStructureActions::SetStructureVisible(int32_t structureId, bool visible) {
    AtomsSceneRuntime::Instance().SetStructureVisible(structureId, visible);
}

size_t ModelTreeStructureActions::GetAtomCountForStructure(int32_t structureId) {
    return AtomsSceneRuntime::Instance().GetAtomCountForStructure(structureId);
}

bool ModelTreeStructureActions::IsAtomVisibleById(uint32_t atomId) {
    return AtomsSceneRuntime::Instance().IsAtomVisibleById(atomId);
}

void ModelTreeStructureActions::SetAtomVisibleById(uint32_t atomId, bool visible) {
    AtomsSceneRuntime::Instance().SetAtomVisibleById(atomId, visible);
}

void ModelTreeStructureActions::SetAtomVisibilityForIds(const std::vector<uint32_t>& atomIds, bool visible) {
    AtomsSceneRuntime::Instance().SetAtomVisibilityForIds(atomIds, visible);
}

bool ModelTreeStructureActions::IsAtomLabelVisibleById(uint32_t atomId) {
    return AtomsSceneRuntime::Instance().IsAtomLabelVisibleById(atomId);
}

void ModelTreeStructureActions::SetAtomLabelVisibleById(uint32_t atomId, bool visible) {
    AtomsSceneRuntime::Instance().SetAtomLabelVisibleById(atomId, visible);
}

void ModelTreeStructureActions::SetAtomLabelVisibilityForIds(
    const std::vector<uint32_t>& atomIds,
    bool visible) {
    AtomsSceneRuntime::Instance().SetAtomLabelVisibilityForIds(atomIds, visible);
}

bool ModelTreeStructureActions::IsBondsVisible(int32_t structureId) {
    return AtomsSceneRuntime::Instance().IsBondsVisible(structureId);
}

void ModelTreeStructureActions::SetBondsVisible(int32_t structureId, bool visible) {
    AtomsSceneRuntime::Instance().SetBondsVisible(structureId, visible);
}

bool ModelTreeStructureActions::IsBondVisibleById(uint32_t bondId) {
    return AtomsSceneRuntime::Instance().IsBondVisibleById(bondId);
}

void ModelTreeStructureActions::SetBondVisibleById(uint32_t bondId, bool visible) {
    AtomsSceneRuntime::Instance().SetBondVisibleById(bondId, visible);
}

void ModelTreeStructureActions::SetBondVisibilityForIds(const std::vector<uint32_t>& bondIds, bool visible) {
    AtomsSceneRuntime::Instance().SetBondVisibilityForIds(bondIds, visible);
}

bool ModelTreeStructureActions::IsBondLabelVisibleById(uint32_t bondId) {
    return AtomsSceneRuntime::Instance().IsBondLabelVisibleById(bondId);
}

void ModelTreeStructureActions::SetBondLabelVisibleById(uint32_t bondId, bool visible) {
    AtomsSceneRuntime::Instance().SetBondLabelVisibleById(bondId, visible);
}

void ModelTreeStructureActions::SetBondLabelVisibilityForIds(
    const std::vector<uint32_t>& bondIds,
    bool visible) {
    AtomsSceneRuntime::Instance().SetBondLabelVisibilityForIds(bondIds, visible);
}

bool ModelTreeStructureActions::HasUnitCell(int32_t structureId) {
    return AtomsSceneRuntime::Instance().HasUnitCell(structureId);
}

bool ModelTreeStructureActions::IsUnitCellVisible(int32_t structureId) {
    return AtomsSceneRuntime::Instance().IsUnitCellVisible(structureId);
}

void ModelTreeStructureActions::SetUnitCellVisible(int32_t structureId, bool visible) {
    AtomsSceneRuntime::Instance().SetUnitCellVisible(structureId, visible);
}

}  // namespace atoms::application
