/**
 * @file measurement_actions.cpp
 * @brief Measurement feature action facade 구현.
 */
#include "measurement_actions.h"

#include "measurement_service.h"
#include "../infrastructure/legacy_atoms_template_measurement_gateway.h"

namespace measurement::application {
namespace {

measurement::infrastructure::LegacyAtomsTemplateMeasurementGateway MakeGateway() {
    return measurement::infrastructure::LegacyAtomsTemplateMeasurementGateway {};
}

} // namespace

bool MeasurementActions::IsModeActive(domain::MeasurementMode mode) {
    auto gateway = MakeGateway();
    return MeasurementService::IsModeActive(gateway, mode);
}

bool MeasurementActions::IsAnyModeActive() {
    auto gateway = MakeGateway();
    return MeasurementService::IsAnyModeActive(gateway);
}

bool MeasurementActions::IsDragSelectionEnabled() {
    auto gateway = MakeGateway();
    return MeasurementService::IsDragSelectionEnabled(gateway);
}

void MeasurementActions::EnterMode(domain::MeasurementMode mode) {
    auto gateway = MakeGateway();
    MeasurementService::EnterMode(gateway, mode);
}

void MeasurementActions::HandleClickByPicker(vtkActor* actor, double pickPos[3]) {
    auto gateway = MakeGateway();
    MeasurementService::HandleClickByPicker(gateway, actor, pickPos);
}

void MeasurementActions::HandleEmptyClick() {
    auto gateway = MakeGateway();
    MeasurementService::HandleEmptyClick(gateway);
}

void MeasurementActions::HandleDragSelectionInScreenRect(
    int x0,
    int y0,
    int x1,
    int y1,
    vtkRenderer* renderer,
    int screenHeight) {
    auto gateway = MakeGateway();
    MeasurementService::HandleDragSelectionInScreenRect(
        gateway,
        x0,
        y0,
        x1,
        y1,
        renderer,
        screenHeight);
}

void MeasurementActions::RenderModeOverlay() {
    auto gateway = MakeGateway();
    MeasurementService::RenderModeOverlay(gateway);
}

std::vector<domain::MeasurementListItem> MeasurementActions::GetMeasurementsForStructure(int32_t structureId) {
    auto gateway = MakeGateway();
    return MeasurementService::GetMeasurementsForStructure(gateway, structureId);
}

void MeasurementActions::SetMeasurementVisible(uint32_t measurementId, bool visible) {
    auto gateway = MakeGateway();
    MeasurementService::SetMeasurementVisible(gateway, measurementId, visible);
}

void MeasurementActions::RemoveMeasurement(uint32_t measurementId) {
    auto gateway = MakeGateway();
    MeasurementService::RemoveMeasurement(gateway, measurementId);
}

void MeasurementActions::RemoveMeasurementsByStructure(int32_t structureId) {
    auto gateway = MakeGateway();
    MeasurementService::RemoveMeasurementsByStructure(gateway, structureId);
}

} // namespace measurement::application
