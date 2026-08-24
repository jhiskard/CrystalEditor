/**
 * @file measurement_service.h
 * @brief Measurement workflow application service를 선언한다.
 */
#pragma once

#include "measurement_scene_gateway.h"

namespace measurement::application {

/**
 * @brief Measurement mode/list/picking 호출을 gateway 뒤로 모으는 service.
 */
class MeasurementService {
public:
    static bool IsModeActive(MeasurementSceneGateway& gateway, domain::MeasurementMode mode);
    static bool IsAnyModeActive(MeasurementSceneGateway& gateway);
    static bool IsDragSelectionEnabled(MeasurementSceneGateway& gateway);
    static void EnterMode(MeasurementSceneGateway& gateway, domain::MeasurementMode mode);
    static void HandleClickByPicker(MeasurementSceneGateway& gateway, vtkActor* actor, double pickPos[3]);
    static void HandleEmptyClick(MeasurementSceneGateway& gateway);
    /**
     * @brief Measurement center drag selection 계약을 gateway로 전달한다.
     */
    static void HandleDragSelectionInScreenRect(
        MeasurementSceneGateway& gateway,
        int x0,
        int y0,
        int x1,
        int y1,
        vtkRenderer* renderer,
        int screenHeight);
    static void RenderModeOverlay(MeasurementSceneGateway& gateway);
    static std::vector<domain::MeasurementListItem> GetMeasurementsForStructure(
        MeasurementSceneGateway& gateway,
        int32_t structureId);
    static void SetMeasurementVisible(MeasurementSceneGateway& gateway, uint32_t measurementId, bool visible);
    static void RemoveMeasurement(MeasurementSceneGateway& gateway, uint32_t measurementId);
    static void RemoveMeasurementsByStructure(MeasurementSceneGateway& gateway, int32_t structureId);
};

} // namespace measurement::application
