/**
 * @file atoms_scene_utilities_gateway.h
 * @brief Utilities application port를 legacy AtomsSceneRuntime singleton에 연결하는 adapter를 선언한다.
 */
#pragma once

#include "../application/brillouin_zone_controller.h"
#include "../application/brillouin_zone_scene_gateway.h"
#include "../application/brillouin_zone_visibility_gateway.h"
#include "../application/utilities_scene_gateway.h"

#include <cstdint>

class AtomsSceneRuntime;

namespace utilities::infrastructure {

/**
 * @brief Phase 9 Utilities feature와 AtomsSceneRuntime 사이의 compatibility gateway.
 *
 * @details App/Menu/Toolbar/BZ UI는 UtilitiesActions만 호출하고, 기존 AtomsSceneRuntime section,
 * BZ controller, Data/Measurement suppression state 접근은 이 infrastructure adapter가 보존한다.
 */
class AtomsSceneUtilitiesGateway final
    : public utilities::application::BrillouinZoneSceneGateway,
      public utilities::application::BrillouinZoneVisibilityGateway,
      public utilities::application::BrillouinZoneRenderGateway,
      public utilities::application::UtilitiesSceneGateway {
public:
    explicit AtomsSceneUtilitiesGateway(AtomsSceneRuntime* atomsSceneRuntime = nullptr);

    void RequestBrillouinZoneSection() override;
    void RenderBrillouinZonePlotWindow(bool* openWindow) override;
    void RenderLatticePlaneWindow(bool* openWindow) override;
    bool EnterBrillouinZoneSceneMode(
        const utilities::brillouin_zone::BrillouinZoneOptions& options,
        std::string& outErrorMessage) override;
    void ExitBrillouinZoneSceneMode() override;
    bool IsBrillouinZoneModeActive() const override;
    bool GetCurrentCellMatrix(double outCell[3][3]) const override;
    void ResetViewAfterVisibleDataSuppression() override;

    bool GetCurrentCellInfo(
        utilities::brillouin_zone::BrillouinZoneCellInfo& outCellInfo) const override;
    bool IsUnitCellVisible() const override;
    void SetAtomAndBondGroupsVisible(bool visible) override;
    void SetUnitCellVisible(bool visible) override;
    bool CaptureCameraState(viewer::domain::CameraState& outState) const override;
    void RestoreCameraState(const viewer::domain::CameraState& state) override;
    void CreateBrillouinZonePlot(
        const utilities::brillouin_zone::BZVerticesResult& bzData,
        const utilities::brillouin_zone::BrillouinZoneCellInfo& cellInfo,
        const std::string& path,
        int npoints,
        bool showVectors,
        bool showLabels) override;
    void SetBrillouinZonePlotVisible(bool visible) override;
    void ClearBrillouinZonePlot() override;
    void FitViewToVisibleProps() override;
    void RequestRender() override;

    int32_t TargetStructureIdForBrillouinZoneSuppression() const override;
    bool IsChargeDensityGridDataVisibleForStructure(int32_t structureId) const override;
    void SetChargeDensityGridDataSuppressedForBZ(
        int32_t structureId,
        bool suppressed) override;
    void SetMeasurementVisibilitySuppressedForBZ(bool suppressed) override;
    void SetLatticePlaneSuppressedForBZ(bool suppressed) override;

private:
    AtomsSceneRuntime& atomsSceneRuntime() const;

    AtomsSceneRuntime* m_atomsSceneRuntime = nullptr; ///< 테스트나 window-local 호출이 주입할 수 있는 optional legacy instance.
};

} // namespace utilities::infrastructure
