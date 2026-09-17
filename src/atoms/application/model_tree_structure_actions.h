#pragma once

#include "atoms/domain/structure_registry.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace atoms::application {

enum class ModelTreeAtomType {
    Original = 0,
    Surrounding = 1
};

enum class ModelTreeBondType {
    Original = 0,
    Surrounding = 1
};

struct ModelTreeAtomInfo {
    std::string symbol;
    uint32_t id { 0 };
    int32_t structureId { -1 };
    uint32_t originalAtomId { 0 };
    ModelTreeAtomType atomType { ModelTreeAtomType::Original };
};

struct ModelTreeBondInfo {
    int atom1Index { -1 };
    int atom2Index { -1 };
    uint32_t atom1Id { 0 };
    uint32_t atom2Id { 0 };
    uint32_t id { 0 };
    int32_t structureId { -1 };
    std::string bondGroupKey;
    ModelTreeBondType bondType { ModelTreeBondType::Original };
};

class ModelTreeStructureActions {
public:
    using StructureEntry = atoms::domain::StructureEntry;

    static std::vector<StructureEntry> GetStructures();
    static std::vector<ModelTreeAtomInfo> GetCreatedAtoms();
    static std::vector<ModelTreeAtomInfo> GetSurroundingAtoms();
    static std::vector<ModelTreeBondInfo> GetCreatedBonds();
    static std::vector<ModelTreeBondInfo> GetSurroundingBonds();

    static void RemoveStructure(int32_t structureId);
    static bool IsStructureVisible(int32_t structureId);
    static void SetStructureVisible(int32_t structureId, bool visible);
    static size_t GetAtomCountForStructure(int32_t structureId);

    static bool IsAtomVisibleById(uint32_t atomId);
    static void SetAtomVisibleById(uint32_t atomId, bool visible);
    static void SetAtomVisibilityForIds(const std::vector<uint32_t>& atomIds, bool visible);
    static bool IsAtomLabelVisibleById(uint32_t atomId);
    static void SetAtomLabelVisibleById(uint32_t atomId, bool visible);
    static void SetAtomLabelVisibilityForIds(const std::vector<uint32_t>& atomIds, bool visible);

    static bool IsBondsVisible(int32_t structureId);
    static void SetBondsVisible(int32_t structureId, bool visible);
    static bool IsBondVisibleById(uint32_t bondId);
    static void SetBondVisibleById(uint32_t bondId, bool visible);
    static void SetBondVisibilityForIds(const std::vector<uint32_t>& bondIds, bool visible);
    static bool IsBondLabelVisibleById(uint32_t bondId);
    static void SetBondLabelVisibleById(uint32_t bondId, bool visible);
    static void SetBondLabelVisibilityForIds(const std::vector<uint32_t>& bondIds, bool visible);

    static bool HasUnitCell(int32_t structureId);
    static bool IsUnitCellVisible(int32_t structureId);
    static void SetUnitCellVisible(int32_t structureId, bool visible);
};

}  // namespace atoms::application
