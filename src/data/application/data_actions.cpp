/**
 * @file data_actions.cpp
 * @brief Data feature action facade 구현.
 */
#include "data_actions.h"

#include "charge_density_service.h"
#include "data_gateway_factory.h"
#include "data_window_controller.h"
#include "magnetization_arrow_service.h"
#include "slice_view_service.h"

namespace data::application {
namespace {

class GatewayHandle {
public:
    explicit GatewayHandle(DataAtomsGateway& gateway)
        : m_gateway(gateway) {}

    operator DataAtomsGateway&() {
        return m_gateway;
    }

private:
    DataAtomsGateway& m_gateway; ///< application service 호출 동안 유지되는 runtime gateway 참조.
};

GatewayHandle MakeGateway() {
    return GatewayHandle {DefaultDataAtomsGateway()};
}

windows::application::FocusTarget FocusTargetFor(data::domain::DataMenuRequest request) {
    using data::domain::DataMenuRequest;
    switch (request) {
    case DataMenuRequest::Plane:
        return windows::application::FocusTarget::SliceViewer;
    case DataMenuRequest::MagnetizationArrow:
        return windows::application::FocusTarget::MagnetizationArrowViewer;
    case DataMenuRequest::Isosurface:
    case DataMenuRequest::Surface:
    case DataMenuRequest::Volumetric:
        return windows::application::FocusTarget::ChargeDensityViewer;
    }
    return windows::application::FocusTarget::ChargeDensityViewer;
}

void OpenWindowFor(windows::domain::WindowState& windows, data::domain::DataMenuRequest request) {
    windows.modelTree = true;
    using data::domain::DataMenuRequest;
    switch (request) {
    case DataMenuRequest::Plane:
        windows.sliceViewer = true;
        break;
    case DataMenuRequest::MagnetizationArrow:
        windows.magnetizationArrowViewer = true;
        break;
    case DataMenuRequest::Isosurface:
    case DataMenuRequest::Surface:
    case DataMenuRequest::Volumetric:
        windows.chargeDensityViewer = true;
        break;
    }
}

} // namespace

void DataActions::OpenDataMenu(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus,
    data::domain::DataMenuRequest request) {
    OpenWindowFor(windows, request);
    if (requestFocus) {
        requestFocus(FocusTargetFor(request));
    }

    auto gateway = MakeGateway();
    ChargeDensityService::RequestMenu(gateway, request);
}

void DataActions::RenderChargeDensityViewerWindow(bool* openWindow) {
    auto gateway = MakeGateway();
    DataWindowController::RenderChargeDensityViewer(gateway, openWindow);
}

void DataActions::RenderSliceViewerWindow(bool* openWindow) {
    auto gateway = MakeGateway();
    DataWindowController::RenderSliceViewer(gateway, openWindow);
}

void DataActions::RenderMagnetizationArrowViewerWindow(bool* openWindow) {
    auto gateway = MakeGateway();
    DataWindowController::RenderMagnetizationArrowViewer(gateway, openWindow);
}

void DataActions::SetStructureContext(int32_t structureId) {
    auto gateway = MakeGateway();
    ChargeDensityService::SetStructureContext(gateway, structureId);
}

bool DataActions::HasChargeDensity() {
    auto gateway = MakeGateway();
    return ChargeDensityService::HasChargeDensity(gateway);
}

bool DataActions::HasChargeDensityForStructure(int32_t structureId) {
    auto gateway = MakeGateway();
    return ChargeDensityService::HasChargeDensityForStructure(gateway, structureId);
}

bool DataActions::IsSimpleViewActive() {
    auto gateway = MakeGateway();
    return ChargeDensityService::IsSimpleViewActive(gateway);
}

int32_t DataActions::GetChargeDensityStructureId() {
    auto gateway = MakeGateway();
    return ChargeDensityService::GetChargeDensityStructureId(gateway);
}

bool DataActions::IsChargeDensityVisible() {
    auto gateway = MakeGateway();
    return ChargeDensityService::IsChargeDensityVisible(gateway);
}

void DataActions::SetChargeDensityVisible(bool visible) {
    auto gateway = MakeGateway();
    ChargeDensityService::SetChargeDensityVisible(gateway, visible);
}

void DataActions::SyncViewTypeState() {
    auto gateway = MakeGateway();
    ChargeDensityService::SyncViewTypeState(gateway);
}

void DataActions::RequestDataMenuForStructure(
    int32_t structureId,
    data::domain::DataMenuRequest request) {
    auto gateway = MakeGateway();
    ChargeDensityService::SetStructureContext(gateway, structureId);
    ChargeDensityService::RequestMenu(gateway, request);
}

bool DataActions::IsAdvancedGridVisible(int32_t meshId, bool volumeMode) {
    auto gateway = MakeGateway();
    return ChargeDensityService::IsAdvancedGridVisible(gateway, meshId, volumeMode);
}

void DataActions::SetAdvancedGridVisible(int32_t meshId, bool volumeMode, bool visible) {
    auto gateway = MakeGateway();
    ChargeDensityService::SetAdvancedGridVisible(gateway, meshId, volumeMode, visible);
}

void DataActions::SetAllAdvancedGridVisible(int32_t structureId, bool volumeMode, bool visible) {
    auto gateway = MakeGateway();
    ChargeDensityService::SetAllAdvancedGridVisible(gateway, structureId, volumeMode, visible);
}

void DataActions::HideGridDataForStructure(int32_t structureId) {
    auto gateway = MakeGateway();
    ChargeDensityService::HideGridDataForStructure(gateway, structureId);
}

std::vector<data::domain::GridVisibilityEntry> DataActions::GetSimpleGridEntries() {
    auto gateway = MakeGateway();
    return ChargeDensityService::GetSimpleGridEntries(gateway);
}

std::vector<data::domain::GridVisibilityEntry> DataActions::GetSliceGridEntries() {
    auto gateway = MakeGateway();
    return SliceViewService::GetSliceGridEntries(gateway);
}

bool DataActions::SetSimpleGridVisible(const std::string& gridName, bool visible) {
    auto gateway = MakeGateway();
    return ChargeDensityService::SetSimpleGridVisible(gateway, gridName, visible);
}

bool DataActions::SetSliceGridVisible(const std::string& gridName, bool visible) {
    auto gateway = MakeGateway();
    return SliceViewService::SetSliceGridVisible(gateway, gridName, visible);
}

void DataActions::SetAllSimpleGridVisible(bool visible) {
    auto gateway = MakeGateway();
    ChargeDensityService::SetAllSimpleGridVisible(gateway, visible);
}

void DataActions::SetAllSliceGridVisible(bool visible) {
    auto gateway = MakeGateway();
    SliceViewService::SetAllSliceGridVisible(gateway, visible);
}

bool DataActions::IsSliceVisible() {
    auto gateway = MakeGateway();
    return SliceViewService::IsSliceVisible(gateway);
}

bool DataActions::ActivateIsosurfaceGridFromTree(
    int32_t structureId,
    const std::string& gridName) {
    auto gateway = MakeGateway();
    ChargeDensityService::SetStructureContext(gateway, structureId);
    ChargeDensityService::RequestMenu(gateway, data::domain::DataMenuRequest::Isosurface);
    return ChargeDensityService::ActivateIsosurfaceGridByName(gateway, gridName);
}

bool DataActions::ActivateSliceGridFromTree(
    int32_t structureId,
    const std::string& gridName) {
    auto gateway = MakeGateway();
    ChargeDensityService::SetStructureContext(gateway, structureId);
    ChargeDensityService::RequestMenu(gateway, data::domain::DataMenuRequest::Plane);
    return SliceViewService::ActivateSliceGridByName(gateway, gridName);
}

bool DataActions::HasMagnetizationArrowData() {
    auto gateway = MakeGateway();
    return MagnetizationArrowService::HasData(gateway);
}

void DataActions::SetMagnetizationArrowGroupVisible(bool visible) {
    auto gateway = MakeGateway();
    MagnetizationArrowService::SetGroupVisible(gateway, visible);
}

bool DataActions::SetMagnetizationArrowEntriesVisible(
    const std::vector<uint32_t>& atomIds,
    bool visible) {
    auto gateway = MakeGateway();
    return MagnetizationArrowService::SetEntriesVisible(gateway, atomIds, visible);
}

bool DataActions::SetMagnetizationArrowEntryVisible(uint32_t atomId, bool visible) {
    auto gateway = MakeGateway();
    return MagnetizationArrowService::SetEntryVisible(gateway, atomId, visible);
}

std::vector<data::domain::MagnetizationArrowEntry>
DataActions::GetMagnetizationArrowEntries() {
    auto gateway = MakeGateway();
    return MagnetizationArrowService::GetEntries(gateway);
}

std::vector<data::domain::MagnetizationArrowElementGroupEntry>
DataActions::GetMagnetizationArrowElementGroups() {
    auto gateway = MakeGateway();
    return MagnetizationArrowService::GetElementGroups(gateway);
}

data::domain::SimpleChargeDensityToolbarState DataActions::GetSimpleToolbarState() {
    auto gateway = MakeGateway();
    return ChargeDensityService::GetSimpleToolbarState(gateway);
}

bool DataActions::ShouldShowSimpleToolbarControls() {
    return GetSimpleToolbarState().available;
}

void DataActions::UpdateSimpleAnimation() {
    auto gateway = MakeGateway();
    ChargeDensityService::UpdateSimpleAnimation(gateway);
}

void DataActions::StartSimpleAnimation(float durationSeconds) {
    auto gateway = MakeGateway();
    ChargeDensityService::StartSimpleAnimation(gateway, durationSeconds);
}

void DataActions::StopSimpleAnimation() {
    auto gateway = MakeGateway();
    ChargeDensityService::StopSimpleAnimation(gateway);
}

void DataActions::RestartSimpleAnimation(float durationSeconds) {
    auto gateway = MakeGateway();
    ChargeDensityService::StopSimpleAnimation(gateway);
    ChargeDensityService::SetSimpleLevelPercent(gateway, 0.0f, false);
    ChargeDensityService::StartSimpleAnimation(gateway, durationSeconds);
}

void DataActions::SetSimpleLevelPercent(float percent, bool stopAnimation) {
    auto gateway = MakeGateway();
    ChargeDensityService::SetSimpleLevelPercent(gateway, percent, stopAnimation);
}

} // namespace data::application
