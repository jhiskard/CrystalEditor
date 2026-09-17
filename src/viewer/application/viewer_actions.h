/**
 * @file viewer_actions.h
 * @brief Viewer UI/feature command facade를 선언한다.
 *
 * @details Phase 10 책임 분리: Toolbar는 이 facade만 호출하고 `VtkViewer` singleton을
 * 직접 알지 않는다. public API 이름과 host bootstrap 계약은 변경하지 않는다.
 */
#pragma once

#include "../../enum/viewer_enums.h"

namespace viewer::application {

/**
 * @brief Viewer camera와 render command의 UI-facing facade.
 */
class ViewerActions {
public:
    static void SetProjectionMode(ProjectionMode mode);
    static void ResetView();
    static void AlignCameraToCellAxis(int axisIndex);
    static void AlignCameraToIcellAxis(int axisIndex);
    static float GetArrowRotateStepDeg();
    static void SetArrowRotateStepDeg(float stepDeg);
    static bool IsBoundaryAtomsEnabled();
    static void SetBoundaryAtomsEnabled(bool enabled);
    static bool HasUnitCell();
    static void SetAllMeshDisplayMode(MeshDisplayMode mode);
};

} // namespace viewer::application
