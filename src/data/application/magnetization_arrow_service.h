/**
 * @file magnetization_arrow_service.h
 * @brief magnetization arrow workflow application service를 선언한다.
 */
#pragma once

#include "data_atoms_gateway.h"

namespace data::application {

/**
 * @brief magnetization arrow list/action service.
 */
class MagnetizationArrowService {
public:
    static bool HasData(DataAtomsGateway& gateway);
    static void SetGroupVisible(DataAtomsGateway& gateway, bool visible);
    static bool SetEntriesVisible(
        DataAtomsGateway& gateway,
        const std::vector<uint32_t>& atomIds,
        bool visible);
    static bool SetEntryVisible(DataAtomsGateway& gateway, uint32_t atomId, bool visible);
    static std::vector<data::domain::MagnetizationArrowEntry> GetEntries(DataAtomsGateway& gateway);
    static std::vector<data::domain::MagnetizationArrowElementGroupEntry> GetElementGroups(DataAtomsGateway& gateway);
};

} // namespace data::application
