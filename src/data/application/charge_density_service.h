/**
 * @file charge_density_service.h
 * @brief charge density/grid visibility application service를 선언한다.
 */
#pragma once

#include "data_atoms_gateway.h"

namespace data::application {

/**
 * @brief charge density simple/advanced grid workflow service.
 */
class ChargeDensityService {
public:
    static void RequestMenu(DataAtomsGateway& gateway, data::domain::DataMenuRequest request);
    static void SetStructureContext(DataAtomsGateway& gateway, int32_t structureId);
    static bool HasChargeDensity(DataAtomsGateway& gateway);
    static bool HasChargeDensityForStructure(DataAtomsGateway& gateway, int32_t structureId);
    static bool IsSimpleViewActive(DataAtomsGateway& gateway);
    static int32_t GetChargeDensityStructureId(DataAtomsGateway& gateway);
    static bool IsChargeDensityVisible(DataAtomsGateway& gateway);
    static void SetChargeDensityVisible(DataAtomsGateway& gateway, bool visible);
    static void SyncViewTypeState(DataAtomsGateway& gateway);
    static bool IsAdvancedGridVisible(DataAtomsGateway& gateway, int32_t meshId, bool volumeMode);
    static void SetAdvancedGridVisible(DataAtomsGateway& gateway, int32_t meshId, bool volumeMode, bool visible);
    static void SetAllAdvancedGridVisible(DataAtomsGateway& gateway, int32_t structureId, bool volumeMode, bool visible);
    static void HideGridDataForStructure(DataAtomsGateway& gateway, int32_t structureId);
    static std::vector<data::domain::GridVisibilityEntry> GetSimpleGridEntries(DataAtomsGateway& gateway);
    static bool SetSimpleGridVisible(DataAtomsGateway& gateway, const std::string& gridName, bool visible);
    static void SetAllSimpleGridVisible(DataAtomsGateway& gateway, bool visible);
    static bool ActivateIsosurfaceGridByName(DataAtomsGateway& gateway, const std::string& gridName);
    static data::domain::SimpleChargeDensityToolbarState GetSimpleToolbarState(DataAtomsGateway& gateway);
    static void UpdateSimpleAnimation(DataAtomsGateway& gateway);
    static void StartSimpleAnimation(DataAtomsGateway& gateway, float durationSeconds);
    static void StopSimpleAnimation(DataAtomsGateway& gateway);
    static void SetSimpleLevelPercent(DataAtomsGateway& gateway, float percent, bool stopAnimation);
};

} // namespace data::application
