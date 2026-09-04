/**
 * @file brillouin_zone_controller.cpp
 * @brief Brillouin Zone scene mode controller를 구현한다.
 */
#include "brillouin_zone_controller.h"

#include "../brillouin_zone/special_points.h"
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

    // BZ mode는 unit cell의 사용자 선택 상태를 바꾸지 않고 renderer 전역 숨김만 적용한다.
    // 종료 시점의 domain visibility 조회값은 renderer suppress 상태를 반영하지 못할 수 있으므로,
    // 진입 전에 저장한 snapshot만 기준으로 cell renderer visibility를 복원한다.
    if (m_wasCellVisible) {
        gateway.SetUnitCellVisible(true);
    }
    m_wasCellVisible = false;

    if (m_savedCameraState.valid) {
        gateway.RestoreCameraState(m_savedCameraState);
        m_savedCameraState.valid = false;
    }

    gateway.RequestRender();
    SPDLOG_INFO("=== Back to crystal mode ===");
}

} // namespace utilities::application
