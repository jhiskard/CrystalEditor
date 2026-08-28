/**
 * @file legacy_atoms_template_measurement_gateway.cpp
 * @brief Measurement legacy gateway 구현.
 */
#include "legacy_atoms_template_measurement_gateway.h"

#include "../../atoms/atoms_template.h"

namespace measurement::infrastructure {

LegacyAtomsTemplateMeasurementGateway::LegacyAtomsTemplateMeasurementGateway(AtomsTemplate* atomsTemplate)
    : m_atomsTemplate(atomsTemplate) {
}

AtomsTemplate& LegacyAtomsTemplateMeasurementGateway::atomsTemplate() const {
    return m_atomsTemplate ? *m_atomsTemplate : AtomsTemplate::Instance();
}

domain::MeasurementMode LegacyAtomsTemplateMeasurementGateway::GetMode() const {
    return atomsTemplate().GetMeasurementMode();
}

bool LegacyAtomsTemplateMeasurementGateway::IsModeActive() const {
    return atomsTemplate().IsMeasurementModeActive();
}

bool LegacyAtomsTemplateMeasurementGateway::IsDragSelectionEnabled() const {
    return atomsTemplate().IsMeasurementDragSelectionEnabled();
}

void LegacyAtomsTemplateMeasurementGateway::EnterMode(domain::MeasurementMode mode) {
    atomsTemplate().EnterMeasurementMode(mode);
}

void LegacyAtomsTemplateMeasurementGateway::ExitMode() {
    atomsTemplate().ExitMeasurementMode();
}

void LegacyAtomsTemplateMeasurementGateway::HandlePick(
    const viewer::domain::PickingResult& pick) {
    double pickPos[3] = {
        pick.worldPosition[0],
        pick.worldPosition[1],
        pick.worldPosition[2],
    };
    // Phase 10 계약 보존: opaque handle은 legacy adapter 내부에서만 VTK actor pointer로 복원한다.
    atomsTemplate().HandleMeasurementClickByPicker(
        static_cast<vtkActor*>(pick.actorHandle),
        pickPos);
}

void LegacyAtomsTemplateMeasurementGateway::HandleEmptyClick() {
    atomsTemplate().HandleMeasurementEmptyClick();
}

void LegacyAtomsTemplateMeasurementGateway::HandleDragSelectionInScreenRect(
    const viewer::domain::ScreenRect& rect) {
    atomsTemplate().HandleDragSelectionInScreenRect(
        rect.x0,
        rect.y0,
        rect.x1,
        rect.y1,
        static_cast<vtkRenderer*>(rect.rendererHandle),
        rect.screenHeight,
        true);
}

void LegacyAtomsTemplateMeasurementGateway::RenderModeOverlay() {
    atomsTemplate().RenderMeasurementModeOverlay();
}

std::vector<domain::MeasurementListItem>
LegacyAtomsTemplateMeasurementGateway::GetMeasurementsForStructure(int32_t structureId) {
    return atomsTemplate().GetMeasurementsForStructure(structureId);
}

void LegacyAtomsTemplateMeasurementGateway::SetMeasurementVisible(uint32_t measurementId, bool visible) {
    atomsTemplate().SetMeasurementVisible(measurementId, visible);
}

void LegacyAtomsTemplateMeasurementGateway::RemoveMeasurement(uint32_t measurementId) {
    atomsTemplate().RemoveMeasurement(measurementId);
}

void LegacyAtomsTemplateMeasurementGateway::RemoveMeasurementsByStructure(int32_t structureId) {
    atomsTemplate().RemoveMeasurementsByStructure(structureId);
}

} // namespace measurement::infrastructure
