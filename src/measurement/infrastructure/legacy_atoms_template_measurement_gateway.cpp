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

void LegacyAtomsTemplateMeasurementGateway::HandleClickByPicker(vtkActor* actor, double pickPos[3]) {
    atomsTemplate().HandleMeasurementClickByPicker(actor, pickPos);
}

void LegacyAtomsTemplateMeasurementGateway::HandleEmptyClick() {
    atomsTemplate().HandleMeasurementEmptyClick();
}

void LegacyAtomsTemplateMeasurementGateway::HandleDragSelectionInScreenRect(
    int x0,
    int y0,
    int x1,
    int y1,
    vtkRenderer* renderer,
    int screenHeight) {
    atomsTemplate().HandleDragSelectionInScreenRect(x0, y0, x1, y1, renderer, screenHeight, true);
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
