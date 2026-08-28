/**
 * @file camera_state.h
 * @brief VTK를 노출하지 않는 Viewer camera snapshot DTO를 선언한다.
 *
 * @details Phase 10 책임 분리: BZ controller는 camera 복원 시점만 조율하고,
 * 실제 vtkCamera 변환은 viewer/feature infrastructure gateway가 수행한다.
 */
#pragma once

#include <array>

namespace viewer::domain {

/**
 * @brief camera 위치, 방향, projection 상태 snapshot.
 */
struct CameraState {
    std::array<double, 3> position {0.0, 0.0, 0.0};
    std::array<double, 3> focalPoint {0.0, 0.0, 0.0};
    std::array<double, 3> viewUp {0.0, 1.0, 0.0};
    std::array<double, 2> clippingRange {0.0, 0.0};
    double parallelScale = 1.0;
    bool parallelProjection = false;
    bool valid = false;
};

} // namespace viewer::domain
