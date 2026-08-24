/**
 * @file measurement_service.cpp
 * @brief Measurement workflow application service 구현.
 */
#include "measurement_service.h"

namespace measurement::application {

bool MeasurementService::IsModeActive(MeasurementSceneGateway& gateway, domain::MeasurementMode mode) {
    return gateway.GetMode() == mode;
}

bool MeasurementService::IsAnyModeActive(MeasurementSceneGateway& gateway) {
    return gateway.IsModeActive();
}

bool MeasurementService::IsDragSelectionEnabled(MeasurementSceneGateway& gateway) {
    return gateway.IsDragSelectionEnabled();
}

void MeasurementService::EnterMode(MeasurementSceneGateway& gateway, domain::MeasurementMode mode) {
    gateway.EnterMode(mode);
}

void MeasurementService::HandleClickByPicker(
    MeasurementSceneGateway& gateway,
    vtkActor* actor,
    double pickPos[3]) {
    gateway.HandleClickByPicker(actor, pickPos);
}

void MeasurementService::HandleEmptyClick(MeasurementSceneGateway& gateway) {
    gateway.HandleEmptyClick();
}

void MeasurementService::HandleDragSelectionInScreenRect(
    MeasurementSceneGateway& gateway,
    int x0,
    int y0,
    int x1,
    int y1,
    vtkRenderer* renderer,
    int screenHeight) {
    gateway.HandleDragSelectionInScreenRect(x0, y0, x1, y1, renderer, screenHeight);
}

void MeasurementService::RenderModeOverlay(MeasurementSceneGateway& gateway) {
    gateway.RenderModeOverlay();
}

std::vector<domain::MeasurementListItem> MeasurementService::GetMeasurementsForStructure(
    MeasurementSceneGateway& gateway,
    int32_t structureId) {
    return gateway.GetMeasurementsForStructure(structureId);
}

void MeasurementService::SetMeasurementVisible(
    MeasurementSceneGateway& gateway,
    uint32_t measurementId,
    bool visible) {
    gateway.SetMeasurementVisible(measurementId, visible);
}

void MeasurementService::RemoveMeasurement(MeasurementSceneGateway& gateway, uint32_t measurementId) {
    gateway.RemoveMeasurement(measurementId);
}

void MeasurementService::RemoveMeasurementsByStructure(
    MeasurementSceneGateway& gateway,
    int32_t structureId) {
    gateway.RemoveMeasurementsByStructure(structureId);
}

} // namespace measurement::application
