/**
 * @file brillouin_zone_controller.h
 * @brief Brillouin Zone scene mode controller와 render gateway 계약을 선언한다.
 *
 * @details Phase 10 책임 분리: controller는 legacy scene/rendering/camera concrete를
 * 직접 알지 않는다. BZ 계산 결과와 option DTO만 다루고, scene actor/camera side effect는
 * infrastructure gateway가 수행한다.
 */
#pragma once

#include "../brillouin_zone/brillouin_zone_calculator.h"
#include "../brillouin_zone/brillouin_zone_cell_info.h"
#include "../brillouin_zone/brillouin_zone_options.h"
#include "../../viewer/application/camera_state.h"

#include <string>

namespace utilities::application {

/**
 * @brief BZ controller가 scene/camera/rendering side effect를 위임하는 port.
 */
class BrillouinZoneRenderGateway {
public:
    virtual ~BrillouinZoneRenderGateway() = default;

    virtual bool GetCurrentCellInfo(
        utilities::brillouin_zone::BrillouinZoneCellInfo& outCellInfo) const = 0;
    virtual bool IsUnitCellVisible() const = 0;
    virtual void SetAtomAndBondGroupsVisible(bool visible) = 0;
    virtual void SetUnitCellVisible(bool visible) = 0;
    virtual bool CaptureCameraState(viewer::domain::CameraState& outState) const = 0;
    virtual void RestoreCameraState(const viewer::domain::CameraState& state) = 0;
    virtual void CreateBrillouinZonePlot(
        const utilities::brillouin_zone::BZVerticesResult& bzData,
        const utilities::brillouin_zone::BrillouinZoneCellInfo& cellInfo,
        const std::string& path,
        int npoints,
        bool showVectors,
        bool showLabels) = 0;
    virtual void SetBrillouinZonePlotVisible(bool visible) = 0;
    virtual void ClearBrillouinZonePlot() = 0;
    virtual void FitViewToVisibleProps() = 0;
    virtual void RequestRender() = 0;
};

/**
 * @brief BZ plot mode 진입/종료 orchestration.
 */
class BrillouinZoneController {
public:
    bool EnterSceneMode(
        BrillouinZoneRenderGateway& gateway,
        const utilities::brillouin_zone::BrillouinZoneOptions& options,
        std::string& outErrorMessage);

    void ExitSceneMode(BrillouinZoneRenderGateway& gateway);

private:
    bool m_wasCellVisible = false; ///< BZ mode 진입 전 unit cell 표시 상태.
    viewer::domain::CameraState m_savedCameraState {}; ///< BZ mode 진입 전 camera 상태.
};

} // namespace utilities::application

