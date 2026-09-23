/**
 * @file brillouin_zone_service.cpp
 * @brief Brillouin Zone Plot application service 구현.
 */
#include "brillouin_zone_service.h"

#include "../brillouin_zone/special_points.h"
#include "../../config/log_config.h"

namespace utilities::application {

void BrillouinZoneService::RequestPanel(BrillouinZoneSceneGateway& sceneGateway) {
    sceneGateway.RequestBrillouinZoneSection();
}

bool BrillouinZoneService::EnterMode(
    BrillouinZoneSceneGateway& sceneGateway,
    BrillouinZoneVisibilityGateway& visibilityGateway,
    const brillouin_zone::BrillouinZoneOptions& options,
    std::string& outErrorMessage) {
    outErrorMessage.clear();

    const int32_t targetStructureId =
        visibilityGateway.TargetStructureIdForBrillouinZoneSuppression();
    const bool hadVisibleGridData =
        visibilityGateway.IsChargeDensityGridDataVisibleForStructure(targetStructureId);

    // Phase 9 계약 보존: BZ actor 생성 전에 Measurement와 Data grid/volume을 먼저 suppress하고,
    // 진입 실패 시 같은 service에서 즉시 restore한다.
    visibilityGateway.SetMeasurementVisibilitySuppressedForBZ(true);
    visibilityGateway.SetChargeDensityGridDataSuppressedForBZ(targetStructureId, true);
    visibilityGateway.SetLatticePlaneSuppressedForBZ(true);

    const bool success =
        sceneGateway.EnterBrillouinZoneSceneMode(options, outErrorMessage);

    if (!success) {
        visibilityGateway.SetLatticePlaneSuppressedForBZ(false);
        visibilityGateway.SetChargeDensityGridDataSuppressedForBZ(targetStructureId, false);
        visibilityGateway.SetMeasurementVisibilitySuppressedForBZ(false);
        return false;
    }

    if (hadVisibleGridData) {
        sceneGateway.ResetViewAfterVisibleDataSuppression();
    }

    return true;
}

void BrillouinZoneService::ExitMode(
    BrillouinZoneSceneGateway& sceneGateway,
    BrillouinZoneVisibilityGateway& visibilityGateway) {
    sceneGateway.ExitBrillouinZoneSceneMode();

    const int32_t targetStructureId =
        visibilityGateway.TargetStructureIdForBrillouinZoneSuppression();
    visibilityGateway.SetLatticePlaneSuppressedForBZ(false);
    visibilityGateway.SetChargeDensityGridDataSuppressedForBZ(targetStructureId, false);
    visibilityGateway.SetMeasurementVisibilitySuppressedForBZ(false);
}

bool BrillouinZoneService::IsModeActive(const BrillouinZoneSceneGateway& sceneGateway) {
    return sceneGateway.IsBrillouinZoneModeActive();
}

brillouin_zone::SpecialPointTable BrillouinZoneService::BuildSpecialPointTable(
    const BrillouinZoneSceneGateway& sceneGateway) {
    double cell[3][3] {};
    brillouin_zone::SpecialPointTable table {};
    if (!sceneGateway.GetCurrentCellMatrix(cell)) {
        table.latticeType = "cubic";
        return table;
    }

    table.latticeType =
        brillouin_zone::SpecialPointsDatabase::detectLatticeType(cell);
    const auto points =
        brillouin_zone::SpecialPointsDatabase::getSpecialPoints(table.latticeType);
    table.points.reserve(points.size());
    for (const auto& [label, position] : points) {
        table.points.push_back({label, position});
    }
    return table;
}

} // namespace utilities::application
