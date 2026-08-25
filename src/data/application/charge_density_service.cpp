/**
 * @file charge_density_service.cpp
 * @brief charge density/grid visibility application service 구현.
 */
#include "charge_density_service.h"

namespace data::application {

void ChargeDensityService::RequestMenu(DataAtomsGateway& gateway, data::domain::DataMenuRequest request) {
    gateway.RequestDataMenu(request);
}

void ChargeDensityService::SetStructureContext(DataAtomsGateway& gateway, int32_t structureId) {
    gateway.SetStructureContext(structureId);
}

bool ChargeDensityService::HasChargeDensity(DataAtomsGateway& gateway) {
    return gateway.HasChargeDensity();
}

bool ChargeDensityService::HasChargeDensityForStructure(DataAtomsGateway& gateway, int32_t structureId) {
    return gateway.HasChargeDensityForStructure(structureId);
}

bool ChargeDensityService::IsSimpleViewActive(DataAtomsGateway& gateway) {
    return gateway.IsSimpleViewActive();
}

int32_t ChargeDensityService::GetChargeDensityStructureId(DataAtomsGateway& gateway) {
    return gateway.GetChargeDensityStructureId();
}

bool ChargeDensityService::IsChargeDensityVisible(DataAtomsGateway& gateway) {
    return gateway.IsChargeDensityVisible();
}

void ChargeDensityService::SetChargeDensityVisible(DataAtomsGateway& gateway, bool visible) {
    gateway.SetChargeDensityVisible(visible);
}

void ChargeDensityService::SyncViewTypeState(DataAtomsGateway& gateway) {
    gateway.SyncViewTypeState();
}

bool ChargeDensityService::IsAdvancedGridVisible(DataAtomsGateway& gateway, int32_t meshId, bool volumeMode) {
    return gateway.IsAdvancedGridVisible(meshId, volumeMode);
}

void ChargeDensityService::SetAdvancedGridVisible(
    DataAtomsGateway& gateway,
    int32_t meshId,
    bool volumeMode,
    bool visible) {
    gateway.SetAdvancedGridVisible(meshId, volumeMode, visible);
}

void ChargeDensityService::SetAllAdvancedGridVisible(
    DataAtomsGateway& gateway,
    int32_t structureId,
    bool volumeMode,
    bool visible) {
    gateway.SetAllAdvancedGridVisible(structureId, volumeMode, visible);
}

void ChargeDensityService::HideGridDataForStructure(DataAtomsGateway& gateway, int32_t structureId) {
    gateway.HideGridDataForStructure(structureId);
}

std::vector<data::domain::GridVisibilityEntry>
ChargeDensityService::GetSimpleGridEntries(DataAtomsGateway& gateway) {
    return gateway.GetSimpleGridEntries();
}

bool ChargeDensityService::SetSimpleGridVisible(
    DataAtomsGateway& gateway,
    const std::string& gridName,
    bool visible) {
    return gateway.SetSimpleGridVisible(gridName, visible);
}

void ChargeDensityService::SetAllSimpleGridVisible(DataAtomsGateway& gateway, bool visible) {
    gateway.SetAllSimpleGridVisible(visible);
}

bool ChargeDensityService::ActivateIsosurfaceGridByName(
    DataAtomsGateway& gateway,
    const std::string& gridName) {
    return gateway.ActivateIsosurfaceGridByName(gridName);
}

data::domain::SimpleChargeDensityToolbarState
ChargeDensityService::GetSimpleToolbarState(DataAtomsGateway& gateway) {
    return gateway.GetSimpleToolbarState();
}

void ChargeDensityService::UpdateSimpleAnimation(DataAtomsGateway& gateway) {
    gateway.UpdateSimpleAnimation();
}

void ChargeDensityService::StartSimpleAnimation(DataAtomsGateway& gateway, float durationSeconds) {
    gateway.StartSimpleAnimation(durationSeconds);
}

void ChargeDensityService::StopSimpleAnimation(DataAtomsGateway& gateway) {
    gateway.StopSimpleAnimation();
}

void ChargeDensityService::SetSimpleLevelPercent(
    DataAtomsGateway& gateway,
    float percent,
    bool stopAnimation) {
    gateway.SetSimpleLevelPercent(percent, stopAnimation);
}

} // namespace data::application
