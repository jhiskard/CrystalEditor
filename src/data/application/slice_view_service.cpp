/**
 * @file slice_view_service.cpp
 * @brief 2D Slice Viewer workflow application service 구현.
 */
#include "slice_view_service.h"

namespace data::application {

std::vector<data::domain::GridVisibilityEntry>
SliceViewService::GetSliceGridEntries(DataAtomsGateway& gateway) {
    return gateway.GetSliceGridEntries();
}

bool SliceViewService::SetSliceGridVisible(
    DataAtomsGateway& gateway,
    const std::string& gridName,
    bool visible) {
    return gateway.SetSliceGridVisible(gridName, visible);
}

void SliceViewService::SetAllSliceGridVisible(DataAtomsGateway& gateway, bool visible) {
    gateway.SetAllSliceGridVisible(visible);
}

bool SliceViewService::IsSliceVisible(DataAtomsGateway& gateway) {
    return gateway.IsSliceVisible();
}

bool SliceViewService::ActivateSliceGridByName(
    DataAtomsGateway& gateway,
    const std::string& gridName) {
    return gateway.ActivateSliceGridByName(gridName);
}

} // namespace data::application
