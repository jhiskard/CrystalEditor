/**
 * @file measurement_calculator.h
 * @brief Measurement 순수 계산 책임을 선언한다.
 *
 * @details Phase 7 책임 분리: Distance/Angle/Dihedral/Geometric Center/Center of Mass
 * 계산은 VTK actor 생성과 분리해 domain helper로 제공한다.
 */
#pragma once

#include "measurement_geometry.h"
#include "measurement_type.h"

#include <string>
#include <vector>

namespace measurement::domain {

/**
 * @brief Measurement 계산과 표시 문자열 포맷을 담당하는 순수 helper.
 */
class MeasurementCalculator {
public:
    static double CalculateDistance(const float lhs[3], const float rhs[3]);
    static bool ComputeAngleGeometry(
        const float point1[3],
        const float point2[3],
        const float point3[3],
        double arcRadiusScale,
        AngleMeasurementGeometry& geometry);
    static bool ComputeDihedralGeometry(
        const float point1[3],
        const float point2[3],
        const float point3[3],
        const float point4[3],
        DihedralMeasurementGeometry& geometry);
    static bool CalculateGeometricCenter(const std::vector<Vec3>& positions, Vec3& center);
    static bool CalculateCenterOfMass(const std::vector<WeightedPosition>& positions, Vec3& center);

    static std::string FormatDistanceText(double distance);
    static std::string FormatAngleText(double angleDeg);
    static std::string FormatDihedralText(double angleDeg);
    static std::string FormatCenterCoordinateText(MeasurementType type, const Vec3& centerPos);
};

} // namespace measurement::domain

