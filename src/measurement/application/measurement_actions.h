/**
 * @file measurement_actions.h
 * @brief App, Viewer, ModelTree가 호출하는 Measurement facade를 선언한다.
 */
#pragma once

#include "../domain/measurement_item.h"
#include "../domain/measurement_mode.h"

#include <cstdint>
#include <vector>

class vtkActor;
class vtkRenderer;

namespace measurement::application {

/**
 * @brief Measurement feature action facade.
 *
 * @details Phase 7 책임 분리: 상위 UI와 Viewer는 AtomsTemplate concrete API 대신
 * 이 facade를 호출한다. 내부 legacy gateway가 기존 동작 계약을 보존한다.
 */
class MeasurementActions {
public:
    static bool IsModeActive(domain::MeasurementMode mode);
    static bool IsAnyModeActive();
    static bool IsDragSelectionEnabled();
    static void EnterMode(domain::MeasurementMode mode);
    static void HandleClickByPicker(vtkActor* actor, double pickPos[3]);
    static void HandleEmptyClick();
    static void HandleDragSelectionInScreenRect(
        int x0,
        int y0,
        int x1,
        int y1,
        vtkRenderer* renderer,
        int screenHeight);
    static void RenderModeOverlay();
    static std::vector<domain::MeasurementListItem> GetMeasurementsForStructure(int32_t structureId);
    static void SetMeasurementVisible(uint32_t measurementId, bool visible);
    static void RemoveMeasurement(uint32_t measurementId);
    static void RemoveMeasurementsByStructure(int32_t structureId);
};

} // namespace measurement::application
