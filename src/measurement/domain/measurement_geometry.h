/**
 * @file measurement_geometry.h
 * @brief Measurement 계산 결과 geometry DTO를 선언한다.
 */
#pragma once

#include <array>
#include <vector>

namespace measurement::domain {

using Vec3 = std::array<double, 3>;

/**
 * @brief angle measurement arc와 label 위치 계산 결과.
 */
struct AngleMeasurementGeometry {
    double angleDeg = 0.0; ///< angle value in degrees.
    Vec3 arcStart {};
    Vec3 arcEnd {};
    Vec3 arcCenter {};
    Vec3 textPos {};
};

/**
 * @brief dihedral measurement actor 생성에 필요한 계산 결과.
 */
struct DihedralMeasurementGeometry {
    double dihedralDeg = 0.0; ///< oriented dihedral angle in degrees.
    Vec3 textPos {}; ///< value label world position.
    std::array<Vec3, 4> helperPlaneQuadA {}; ///< first helper plane quad.
    std::array<Vec3, 4> helperPlaneQuadB {}; ///< second helper plane quad.
    std::vector<Vec3> helperArcPoints; ///< helper arc polyline points.
};

/**
 * @brief mass weighted center 계산 입력.
 */
struct WeightedPosition {
    Vec3 position {};
    double mass = 1.0;
};

} // namespace measurement::domain

