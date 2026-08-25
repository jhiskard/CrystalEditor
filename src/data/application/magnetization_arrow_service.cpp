/**
 * @file magnetization_arrow_service.cpp
 * @brief magnetization arrow workflow application service 구현.
 */
#include "magnetization_arrow_service.h"

namespace data::application {

bool MagnetizationArrowService::HasData(DataAtomsGateway& gateway) {
    return gateway.HasMagnetizationArrowData();
}

void MagnetizationArrowService::SetGroupVisible(DataAtomsGateway& gateway, bool visible) {
    gateway.SetMagnetizationArrowGroupVisible(visible);
}

bool MagnetizationArrowService::SetEntriesVisible(
    DataAtomsGateway& gateway,
    const std::vector<uint32_t>& atomIds,
    bool visible) {
    return gateway.SetMagnetizationArrowEntriesVisible(atomIds, visible);
}

bool MagnetizationArrowService::SetEntryVisible(
    DataAtomsGateway& gateway,
    uint32_t atomId,
    bool visible) {
    return gateway.SetMagnetizationArrowEntryVisible(atomId, visible);
}

std::vector<data::domain::MagnetizationArrowEntry>
MagnetizationArrowService::GetEntries(DataAtomsGateway& gateway) {
    return gateway.GetMagnetizationArrowEntries();
}

std::vector<data::domain::MagnetizationArrowElementGroupEntry>
MagnetizationArrowService::GetElementGroups(DataAtomsGateway& gateway) {
    return gateway.GetMagnetizationArrowElementGroups();
}

} // namespace data::application
