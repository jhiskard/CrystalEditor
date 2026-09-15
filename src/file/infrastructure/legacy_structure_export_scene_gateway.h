/**
 * @file legacy_structure_export_scene_gateway.h
 * @brief Structure export scene snapshot port를 legacy atoms scene에 연결한다.
 */
#pragma once

#include "../application/structure_export_coordinator.h"

namespace file::infrastructure {

/**
 * @brief 현재 AtomsSceneRuntime/atoms domain 상태를 export snapshot으로 복사하는 adapter.
 */
class LegacyStructureExportSceneGateway final
    : public file::application::StructureExportSceneGateway {
public:
    bool ResolveSingleStructure(
        file::application::StructureSelection& out) const override;

    bool CollectExportData(
        const file::application::StructureSelection& selection,
        file::application::ExportData& out) const override;
};

} // namespace file::infrastructure
