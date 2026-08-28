/**
 * @file legacy_atoms_template_measurement_gateway.h
 * @brief Measurement application port를 legacy AtomsTemplate singleton에 연결한다.
 */
#pragma once

#include "../application/measurement_scene_gateway.h"

class AtomsTemplate;

namespace measurement::infrastructure {

/**
 * @brief Phase 7 Measurement feature와 AtomsTemplate 사이의 compatibility gateway.
 */
class LegacyAtomsTemplateMeasurementGateway final
    : public measurement::application::MeasurementSceneGateway {
public:
    explicit LegacyAtomsTemplateMeasurementGateway(AtomsTemplate* atomsTemplate = nullptr);

    domain::MeasurementMode GetMode() const override;
    bool IsModeActive() const override;
    bool IsDragSelectionEnabled() const override;
    void EnterMode(domain::MeasurementMode mode) override;
    void ExitMode() override;
    void HandlePick(const viewer::domain::PickingResult& pick) override;
    void HandleEmptyClick() override;
    void HandleDragSelectionInScreenRect(const viewer::domain::ScreenRect& rect) override;
    void RenderModeOverlay() override;
    std::vector<domain::MeasurementListItem> GetMeasurementsForStructure(int32_t structureId) override;
    void SetMeasurementVisible(uint32_t measurementId, bool visible) override;
    void RemoveMeasurement(uint32_t measurementId) override;
    void RemoveMeasurementsByStructure(int32_t structureId) override;

private:
    AtomsTemplate& atomsTemplate() const;

    AtomsTemplate* m_atomsTemplate = nullptr; ///< 테스트/호환 호출이 주입할 수 있는 optional legacy instance.
};

} // namespace measurement::infrastructure
