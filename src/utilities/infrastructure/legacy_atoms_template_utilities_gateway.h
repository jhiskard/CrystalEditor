/**
 * @file legacy_atoms_template_utilities_gateway.h
 * @brief Utilities application port를 legacy AtomsTemplate singleton에 연결하는 adapter를 선언한다.
 */
#pragma once

#include "../application/brillouin_zone_scene_gateway.h"
#include "../application/brillouin_zone_visibility_gateway.h"

#include <cstdint>

class AtomsTemplate;

namespace utilities::infrastructure {

/**
 * @brief Phase 9 Utilities feature와 AtomsTemplate 사이의 compatibility gateway.
 *
 * @details App/Menu/Toolbar/BZ UI는 UtilitiesActions만 호출하고, 기존 AtomsTemplate section,
 * BZ controller, Data/Measurement suppression state 접근은 이 infrastructure adapter가 보존한다.
 */
class LegacyAtomsTemplateUtilitiesGateway final
    : public utilities::application::BrillouinZoneSceneGateway,
      public utilities::application::BrillouinZoneVisibilityGateway {
public:
    explicit LegacyAtomsTemplateUtilitiesGateway(AtomsTemplate* atomsTemplate = nullptr);

    void RequestBrillouinZoneSection() override;
    void RenderBrillouinZonePlotWindow(bool* openWindow) override;
    bool EnterBrillouinZoneSceneMode(
        const utilities::brillouin_zone::BrillouinZoneOptions& options,
        std::string& outErrorMessage) override;
    void ExitBrillouinZoneSceneMode() override;
    bool IsBrillouinZoneModeActive() const override;
    bool GetCurrentCellMatrix(double outCell[3][3]) const override;
    void ResetViewAfterVisibleDataSuppression() override;

    int32_t TargetStructureIdForBrillouinZoneSuppression() const override;
    bool IsChargeDensityGridDataVisibleForStructure(int32_t structureId) const override;
    void SetChargeDensityGridDataSuppressedForBZ(
        int32_t structureId,
        bool suppressed) override;
    void SetMeasurementVisibilitySuppressedForBZ(bool suppressed) override;

private:
    AtomsTemplate& atomsTemplate() const;

    AtomsTemplate* m_atomsTemplate = nullptr; ///< 테스트나 window-local 호출이 주입할 수 있는 optional legacy instance.
};

} // namespace utilities::infrastructure
