/**
 * @file legacy_structure_export_scene_gateway.cpp
 * @brief Structure export scene snapshot port를 legacy atoms scene에 연결한다.
 */
#include "legacy_structure_export_scene_gateway.h"

#include "../application/structure_export_formatter.h"
#include "../../atoms/infrastructure/atoms_scene_runtime.h"
#include "../../atoms/infrastructure/atom_manager.h"
#include "../../atoms/infrastructure/cell_manager.h"
#include "../../config/log_config.h"

#include <utility>

namespace file::infrastructure {

bool LegacyStructureExportSceneGateway::ResolveSingleStructure(
    file::application::StructureSelection& out) const {
    const AtomsSceneRuntime& atomsSceneRuntime = AtomsSceneRuntime::Instance();
    const int32_t id = atomsSceneRuntime.GetCurrentStructureId();

    if (id < 0) {
        SPDLOG_WARN("ExportStructure: no current structure id");
        return false;
    }

    out.id = id;
    out.name = atomsSceneRuntime.GetLoadedFileName();
    return true;
}

bool LegacyStructureExportSceneGateway::CollectExportData(
    const file::application::StructureSelection& selection,
    file::application::ExportData& out) const {
    out.structureId = selection.id;
    out.name = selection.name;
    out.hasCell = atoms::domain::hasUnitCell();

    if (out.hasCell) {
        atoms::domain::getCellMatrix(out.cell);
    }

    for (const auto& atom : atoms::domain::createdAtoms) {
        if (atom.atomType != atoms::domain::AtomType::ORIGINAL) {
            continue;
        }
        if (out.structureId >= 0 && atom.structureId != out.structureId) {
            continue;
        }
        file::application::ExportAtom exportAtom;
        exportAtom.symbol = atom.symbol;
        exportAtom.position[0] = atom.position[0];
        exportAtom.position[1] = atom.position[1];
        exportAtom.position[2] = atom.position[2];
        out.atoms.push_back(std::move(exportAtom));
    }

    return !out.atoms.empty();
}

} // namespace file::infrastructure
