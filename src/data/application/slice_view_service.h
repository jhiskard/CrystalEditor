/**
 * @file slice_view_service.h
 * @brief 2D Slice Viewer workflow application service를 선언한다.
 */
#pragma once

#include "data_atoms_gateway.h"

namespace data::application {

/**
 * @brief slice grid visibility와 activation service.
 */
class SliceViewService {
public:
    static std::vector<data::domain::GridVisibilityEntry> GetSliceGridEntries(DataAtomsGateway& gateway);
    static bool SetSliceGridVisible(DataAtomsGateway& gateway, const std::string& gridName, bool visible);
    static void SetAllSliceGridVisible(DataAtomsGateway& gateway, bool visible);
    static bool IsSliceVisible(DataAtomsGateway& gateway);
    static bool ActivateSliceGridByName(DataAtomsGateway& gateway, const std::string& gridName);
};

} // namespace data::application
