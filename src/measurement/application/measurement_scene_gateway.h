/**
 * @file measurement_scene_gateway.h
 * @brief Measurement application service가 사용하는 scene gateway interface를 선언한다.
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
 * @brief Measurement workflow와 legacy scene owner 사이의 application port.
 *
 * @details Phase 7 책임 분리: application 계층은 AtomsTemplate singleton을 직접 알지 않고
 * 이 gateway를 통해 mode, picking, list, overlay 계약을 위임한다.
 */
class MeasurementSceneGateway {
public:
    virtual ~MeasurementSceneGateway() = default;

    virtual domain::MeasurementMode GetMode() const = 0;
    virtual bool IsModeActive() const = 0;
    virtual bool IsDragSelectionEnabled() const = 0;
    virtual void EnterMode(domain::MeasurementMode mode) = 0;
    virtual void ExitMode() = 0;
    virtual void HandleClickByPicker(vtkActor* actor, double pickPos[3]) = 0;
    virtual void HandleEmptyClick() = 0;
    /**
     * @brief center 계열 Measurement drag selection을 scene owner에게 위임한다.
     *
     * @details Phase 7 계약 보존: application 계층은 renderer를 소유하지 않고,
     * 기존 화면 사각형 선택 계약만 port로 통과시킨다.
     */
    virtual void HandleDragSelectionInScreenRect(
        int x0,
        int y0,
        int x1,
        int y1,
        vtkRenderer* renderer,
        int screenHeight) = 0;
    virtual void RenderModeOverlay() = 0;
    virtual std::vector<domain::MeasurementListItem> GetMeasurementsForStructure(int32_t structureId) = 0;
    virtual void SetMeasurementVisible(uint32_t measurementId, bool visible) = 0;
    virtual void RemoveMeasurement(uint32_t measurementId) = 0;
    virtual void RemoveMeasurementsByStructure(int32_t structureId) = 0;
};

} // namespace measurement::application
