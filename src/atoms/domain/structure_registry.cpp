/**
 * @file structure_registry.cpp
 * @brief atomistic structure registry 저장소 조작을 구현한다.
 */
#include "structure_registry.h"

namespace atoms::domain {

void StructureRegistry::Clear() {
    currentStructureId = -1;
    loadedFileName.clear();
    structureVisible = true;
    structures.clear();
    unitCells.clear();
    structureBondsVisible.clear();
}

void StructureRegistry::RegisterStructure(int32_t id, const std::string& name) {
    if (id < 0) {
        return;
    }

    StructureEntry entry;
    entry.id = id;
    entry.name = name;
    entry.visible = true;

    structures[id] = entry;
    structureBondsVisible[id] = true;
    currentStructureId = id;
}

bool StructureRegistry::RemoveStructure(int32_t id) {
    const bool removed = structures.erase(id) > 0;
    structureBondsVisible.erase(id);
    unitCells.erase(id);
    if (currentStructureId == id) {
        currentStructureId = -1;
    }
    return removed;
}

bool StructureRegistry::HasStructures() const {
    return !structures.empty();
}

} // namespace atoms::domain
