/**
 * @file atoms_scene_measurement_gateway.cpp
 * @brief Measurement legacy gateway 구현.
 */
#include "atoms_scene_measurement_gateway.h"

#include "../../atoms/infrastructure/atoms_scene_runtime.h"

namespace measurement::infrastructure {

AtomsSceneMeasurementGateway::AtomsSceneMeasurementGateway(AtomsSceneRuntime* atomsSceneRuntime)
    : m_atomsSceneRuntime(atomsSceneRuntime) {
}

AtomsSceneRuntime& AtomsSceneMeasurementGateway::atomsSceneRuntime() const {
    return m_atomsSceneRuntime ? *m_atomsSceneRuntime : AtomsSceneRuntime::Instance();
}

domain::MeasurementMode AtomsSceneMeasurementGateway::GetMode() const {
    return atomsSceneRuntime().GetMeasurementMode();
}

bool AtomsSceneMeasurementGateway::IsModeActive() const {
    return atomsSceneRuntime().IsMeasurementModeActive();
}

bool AtomsSceneMeasurementGateway::IsDragSelectionEnabled() const {
    return atomsSceneRuntime().IsMeasurementDragSelectionEnabled();
}

void AtomsSceneMeasurementGateway::EnterMode(domain::MeasurementMode mode) {
    atomsSceneRuntime().EnterMeasurementMode(mode);
}

void AtomsSceneMeasurementGateway::ExitMode() {
    atomsSceneRuntime().ExitMeasurementMode();
}

void AtomsSceneMeasurementGateway::HandlePick(
    const viewer::domain::PickingResult& pick) {
    double pickPos[3] = {
        pick.worldPosition[0],
        pick.worldPosition[1],
        pick.worldPosition[2],
    };
    // Phase 10 계약 보존: opaque handle은 legacy adapter 내부에서만 VTK actor pointer로 복원한다.
    atomsSceneRuntime().HandleMeasurementClickByPicker(
        static_cast<vtkActor*>(pick.actorHandle),
        pickPos);
}

void AtomsSceneMeasurementGateway::HandleEmptyClick() {
    atomsSceneRuntime().HandleMeasurementEmptyClick();
}

void AtomsSceneMeasurementGateway::HandleDragSelectionInScreenRect(
    const viewer::domain::ScreenRect& rect) {
    atomsSceneRuntime().HandleDragSelectionInScreenRect(
        rect.x0,
        rect.y0,
        rect.x1,
        rect.y1,
        static_cast<vtkRenderer*>(rect.rendererHandle),
        rect.screenHeight,
        true);
}

void AtomsSceneMeasurementGateway::RenderModeOverlay() {
    atomsSceneRuntime().RenderMeasurementModeOverlay();
}

std::vector<domain::MeasurementListItem>
AtomsSceneMeasurementGateway::GetMeasurementsForStructure(int32_t structureId) {
    return atomsSceneRuntime().GetMeasurementsForStructure(structureId);
}

void AtomsSceneMeasurementGateway::SetMeasurementVisible(uint32_t measurementId, bool visible) {
    atomsSceneRuntime().SetMeasurementVisible(measurementId, visible);
}

void AtomsSceneMeasurementGateway::RemoveMeasurement(uint32_t measurementId) {
    atomsSceneRuntime().RemoveMeasurement(measurementId);
}

void AtomsSceneMeasurementGateway::RemoveMeasurementsByStructure(int32_t structureId) {
    atomsSceneRuntime().RemoveMeasurementsByStructure(structureId);
}

} // namespace measurement::infrastructure
