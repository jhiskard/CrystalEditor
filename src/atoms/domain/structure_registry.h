/**
 * @file structure_registry.h
 * @brief atomistic structure/file/unit-cell visibility registry를 선언한다.
 *
 * @details P12-H에서 AtomsSceneRuntime에 흩어져 있던 current structure id, loaded file name,
 * structure entry, per-structure bond visibility, unit cell visibility 상태의 저장소를
 * domain registry로 고정한다. AtomsSceneRuntime public API는 유지하되 저장 책임은 이 타입으로
 * 이동한다.
 */
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace atoms::domain {

struct StructureEntry {
    int32_t id = -1;
    std::string name;
    bool visible = true;
};

struct UnitCellEntry {
    std::array<std::array<float, 3>, 3> matrix{};
    bool hasCell = false;
    bool visible = true;
};

class StructureRegistry {
public:
    void Clear();
    void RegisterStructure(int32_t id, const std::string& name);
    bool RemoveStructure(int32_t id);
    bool HasStructures() const;

    int32_t currentStructureId = -1;
    std::string loadedFileName;
    bool structureVisible = true;
    std::unordered_map<int32_t, StructureEntry> structures;
    std::unordered_map<int32_t, UnitCellEntry> unitCells;
    std::unordered_map<int32_t, bool> structureBondsVisible;
};

} // namespace atoms::domain
