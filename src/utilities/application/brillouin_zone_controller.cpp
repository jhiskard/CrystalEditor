/**
 * @file brillouin_zone_controller.cpp
 * @brief Brillouin Zone scene mode controller를 구현한다.
 */
#include "brillouin_zone_controller.h"

#include "../domain/special_points.h"
#include "../../config/log_config.h"

namespace utilities::application {

bool BrillouinZoneController::EnterSceneMode(
    BrillouinZoneRenderGateway& gateway,
    const utilities::brillouin_zone::BrillouinZoneOptions& options,
    std::string& outErrorMessage) {
    outErrorMessage.clear();

    utilities::brillouin_zone::BrillouinZoneCellInfo cellInfo {};
    if (!gateway.GetCurrentCellInfo(cellInfo)) {
        outErrorMessage = "Cell information is not available";
        SPDLOG_ERROR("{}", outErrorMessage);
        return false;
    }

    SPDLOG_INFO("Calculating BZ vertices...");
    auto bzData =
        utilities::brillouin_zone::BZCalculator::calculateBZVertices(cellInfo.reciprocalCell);
    if (!bzData.success) {
        outErrorMessage = "BZ calculation failed: " + bzData.errorMessage;
        SPDLOG_ERROR("{}", outErrorMessage);
        return false;
    }

    if (!m_savedCameraState.valid) {
        gateway.CaptureCameraState(m_savedCameraState);
    }

    gateway.SetAtomAndBondGroupsVisible(false);
    m_wasCellVisible = gateway.IsUnitCellVisible();
    if (m_wasCellVisible) {
        gateway.SetUnitCellVisible(false);
    }

    std::string path = options.path;
    if (path == "All" || path == "all" || path == "ALL") {
        const std::string latticeType =
            utilities::brillouin_zone::SpecialPointsDatabase::detectLatticeType(cellInfo.cell);
        path = utilities::brillouin_zone::SpecialPointsDatabase::getDefaultPath(latticeType);
        SPDLOG_INFO("Auto-selected BZ path '{}' for lattice type '{}'", path, latticeType);
    }

    gateway.CreateBrillouinZonePlot(
        bzData,
        cellInfo,
        path,
        options.npoints,
        options.showVectors,
        options.showLabels);
    gateway.FitViewToVisibleProps();
    SPDLOG_INFO("=== Switched to BZ Plot mode ===");
    return true;
}

void BrillouinZoneController::ExitSceneMode(BrillouinZoneRenderGateway& gateway) {
    SPDLOG_INFO("=== Switching to Crystal mode ===");

    gateway.SetBrillouinZonePlotVisible(false);
    gateway.ClearBrillouinZonePlot();
    gateway.SetAtomAndBondGroupsVisible(true);
    if (m_wasCellVisible && !gateway.IsUnitCellVisible()) {
        gateway.SetUnitCellVisible(true);
    }

    if (m_savedCameraState.valid) {
        gateway.RestoreCameraState(m_savedCameraState);
        m_savedCameraState.valid = false;
    }

    gateway.RequestRender();
    SPDLOG_INFO("=== Back to crystal mode ===");
}

} // namespace utilities::application
