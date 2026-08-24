/**
 * @file measurement_calculator.cpp
 * @brief Measurement 순수 계산 helper 구현.
 */
#include "measurement_calculator.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace measurement::domain {
namespace {

constexpr double kEps = 1e-8;
constexpr double kPi = 3.14159265358979323846;
constexpr double kRadToDeg = 180.0 / kPi;

double VectorNorm(const Vec3& vec) {
    return std::sqrt(vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2]);
}

Vec3 NormalizeVector(const Vec3& vec) {
    const double norm = VectorNorm(vec);
    if (norm <= 1e-12) {
        return { 0.0, 0.0, 0.0 };
    }
    return { vec[0] / norm, vec[1] / norm, vec[2] / norm };
}

Vec3 CrossVector(const Vec3& lhs, const Vec3& rhs) {
    return {
        lhs[1] * rhs[2] - lhs[2] * rhs[1],
        lhs[2] * rhs[0] - lhs[0] * rhs[2],
        lhs[0] * rhs[1] - lhs[1] * rhs[0]
    };
}

double DotVector(const Vec3& lhs, const Vec3& rhs) {
    return lhs[0] * rhs[0] + lhs[1] * rhs[1] + lhs[2] * rhs[2];
}

Vec3 PickPerpendicularAxis(const Vec3& vec) {
    if (std::fabs(vec[2]) < 0.8) {
        return { 0.0, 0.0, 1.0 };
    }
    return { 0.0, 1.0, 0.0 };
}

Vec3 ToVec3(const float pos[3]) {
    return {
        static_cast<double>(pos[0]),
        static_cast<double>(pos[1]),
        static_cast<double>(pos[2])
    };
}

Vec3 SubtractVector(const Vec3& lhs, const Vec3& rhs) {
    return { lhs[0] - rhs[0], lhs[1] - rhs[1], lhs[2] - rhs[2] };
}

Vec3 AddVector(const Vec3& lhs, const Vec3& rhs) {
    return { lhs[0] + rhs[0], lhs[1] + rhs[1], lhs[2] + rhs[2] };
}

Vec3 ScaleVector(const Vec3& vec, double scale) {
    return { vec[0] * scale, vec[1] * scale, vec[2] * scale };
}

Vec3 ProjectVectorToPlane(const Vec3& vec, const Vec3& planeNormalUnit) {
    return SubtractVector(vec, ScaleVector(planeNormalUnit, DotVector(vec, planeNormalUnit)));
}

Vec3 RotateVectorAroundAxis(const Vec3& vec, const Vec3& axisUnit, double angleRad) {
    const double cosTheta = std::cos(angleRad);
    const double sinTheta = std::sin(angleRad);
    const auto term1 = ScaleVector(vec, cosTheta);
    const auto term2 = ScaleVector(CrossVector(axisUnit, vec), sinTheta);
    const auto term3 = ScaleVector(axisUnit, DotVector(axisUnit, vec) * (1.0 - cosTheta));
    return AddVector(AddVector(term1, term2), term3);
}

} // namespace

double MeasurementCalculator::CalculateDistance(const float lhs[3], const float rhs[3]) {
    const double dx = static_cast<double>(lhs[0]) - static_cast<double>(rhs[0]);
    const double dy = static_cast<double>(lhs[1]) - static_cast<double>(rhs[1]);
    const double dz = static_cast<double>(lhs[2]) - static_cast<double>(rhs[2]);
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

bool MeasurementCalculator::ComputeAngleGeometry(
    const float point1[3],
    const float point2[3],
    const float point3[3],
    double arcRadiusScale,
    AngleMeasurementGeometry& geometry) {
    const Vec3 center = ToVec3(point2);
    const Vec3 vec1 = SubtractVector(ToVec3(point1), center);
    const Vec3 vec2 = SubtractVector(ToVec3(point3), center);

    const double len1 = VectorNorm(vec1);
    const double len2 = VectorNorm(vec2);
    if (len1 <= kEps || len2 <= kEps) {
        return false;
    }

    const Vec3 dir1 = NormalizeVector(vec1);
    const Vec3 dir2 = NormalizeVector(vec2);
    const double cosine = std::clamp(DotVector(dir1, dir2), -1.0, 1.0);
    geometry.angleDeg = std::acos(cosine) * kRadToDeg;

    const double radius = std::max(
        0.05,
        std::min(len1, len2) * 0.35 * std::max(0.05, arcRadiusScale));
    geometry.arcCenter = center;
    geometry.arcStart = AddVector(center, ScaleVector(dir1, radius));
    geometry.arcEnd = AddVector(center, ScaleVector(dir2, radius));

    Vec3 bisector = AddVector(dir1, dir2);
    if (VectorNorm(bisector) <= kEps) {
        Vec3 normal = CrossVector(dir1, dir2);
        if (VectorNorm(normal) <= kEps) {
            normal = CrossVector(dir1, PickPerpendicularAxis(dir1));
        }
        normal = NormalizeVector(normal);
        bisector = CrossVector(normal, dir1);
    }
    bisector = NormalizeVector(bisector);
    if (VectorNorm(bisector) <= kEps) {
        return false;
    }

    const double textRadius = radius * 1.18;
    geometry.textPos = AddVector(center, ScaleVector(bisector, textRadius));
    return true;
}

bool MeasurementCalculator::ComputeDihedralGeometry(
    const float point1[3],
    const float point2[3],
    const float point3[3],
    const float point4[3],
    DihedralMeasurementGeometry& geometry) {
    const auto p1 = ToVec3(point1);
    const auto p2 = ToVec3(point2);
    const auto p3 = ToVec3(point3);
    const auto p4 = ToVec3(point4);

    const auto b1 = SubtractVector(p2, p1);
    const auto b2 = SubtractVector(p3, p2);
    const auto b3 = SubtractVector(p4, p3);

    const double b2Len = VectorNorm(b2);
    if (b2Len <= kEps) {
        return false;
    }

    const auto n12 = CrossVector(b1, b2);
    const auto n23 = CrossVector(b2, b3);
    const double n12Len = VectorNorm(n12);
    const double n23Len = VectorNorm(n23);
    if (n12Len <= kEps || n23Len <= kEps) {
        return false;
    }

    const auto axis23 = NormalizeVector(b2);
    const double x = DotVector(n12, n23);
    const double y = b2Len * DotVector(b1, CrossVector(b2, b3));
    const double angleRad = std::atan2(y, x);
    geometry.dihedralDeg = angleRad * kRadToDeg;

    const auto proj1 = ProjectVectorToPlane(b1, axis23);
    const auto proj3 = ProjectVectorToPlane(b3, axis23);
    const double proj1Len = VectorNorm(proj1);
    const double proj3Len = VectorNorm(proj3);
    if (proj1Len <= kEps || proj3Len <= kEps) {
        return false;
    }

    const auto startDir = NormalizeVector(proj1);
    const auto endDir = NormalizeVector(proj3);
    const auto orthoDir = NormalizeVector(CrossVector(axis23, startDir));
    if (VectorNorm(orthoDir) <= kEps) {
        return false;
    }
    const auto mid23 = ScaleVector(AddVector(p2, p3), 0.5);

    const double arcRadius = std::max(0.05, std::min(proj1Len, proj3Len) * 0.6);
    const double planeRadius = std::max(0.05, arcRadius * 1.0);
    const double halfLen = std::max(0.08, b2Len * 0.55);

    const auto axisOffset = ScaleVector(axis23, halfLen);
    const auto planeOffset1 = ScaleVector(startDir, planeRadius);
    const auto planeOffset3 = ScaleVector(endDir, planeRadius);

    geometry.helperPlaneQuadA = {
        AddVector(SubtractVector(mid23, axisOffset), planeOffset1),
        AddVector(AddVector(mid23, axisOffset), planeOffset1),
        SubtractVector(AddVector(mid23, axisOffset), planeOffset1),
        SubtractVector(SubtractVector(mid23, axisOffset), planeOffset1)
    };
    geometry.helperPlaneQuadB = {
        AddVector(SubtractVector(mid23, axisOffset), planeOffset3),
        AddVector(AddVector(mid23, axisOffset), planeOffset3),
        SubtractVector(AddVector(mid23, axisOffset), planeOffset3),
        SubtractVector(SubtractVector(mid23, axisOffset), planeOffset3)
    };

    int arcResolution = 48;
    if (std::fabs(angleRad) < (kPi / 12.0)) {
        arcResolution = 24;
    }
    geometry.helperArcPoints.clear();
    geometry.helperArcPoints.reserve(static_cast<std::size_t>(arcResolution) + 1);
    for (int i = 0; i <= arcResolution; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(arcResolution);
        const double theta = angleRad * t;
        const auto dir = AddVector(
            ScaleVector(startDir, std::cos(theta)),
            ScaleVector(orthoDir, std::sin(theta)));
        geometry.helperArcPoints.push_back(AddVector(mid23, ScaleVector(dir, arcRadius)));
    }

    const auto textDir = NormalizeVector(RotateVectorAroundAxis(startDir, axis23, angleRad * 0.5));
    const double textRadius = arcRadius * 1.18;
    const double textAxisOffset = std::max(0.02, arcRadius * 0.12);
    geometry.textPos = AddVector(
        AddVector(mid23, ScaleVector(textDir, textRadius)),
        ScaleVector(axis23, textAxisOffset));

    return true;
}

bool MeasurementCalculator::CalculateGeometricCenter(const std::vector<Vec3>& positions, Vec3& center) {
    if (positions.empty()) {
        return false;
    }

    center = { 0.0, 0.0, 0.0 };
    for (const auto& position : positions) {
        center[0] += position[0];
        center[1] += position[1];
        center[2] += position[2];
    }
    const double scale = 1.0 / static_cast<double>(positions.size());
    center[0] *= scale;
    center[1] *= scale;
    center[2] *= scale;
    return true;
}

bool MeasurementCalculator::CalculateCenterOfMass(
    const std::vector<WeightedPosition>& positions,
    Vec3& center) {
    if (positions.empty()) {
        return false;
    }

    center = { 0.0, 0.0, 0.0 };
    double totalMass = 0.0;
    for (const auto& item : positions) {
        if (item.mass <= 0.0) {
            return false;
        }
        center[0] += item.position[0] * item.mass;
        center[1] += item.position[1] * item.mass;
        center[2] += item.position[2] * item.mass;
        totalMass += item.mass;
    }
    if (totalMass <= 1e-12) {
        return false;
    }
    center[0] /= totalMass;
    center[1] /= totalMass;
    center[2] /= totalMass;
    return true;
}

std::string MeasurementCalculator::FormatDistanceText(double distance) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4) << distance;
    return oss.str();
}

std::string MeasurementCalculator::FormatAngleText(double angleDeg) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4) << angleDeg << "°";
    return oss.str();
}

std::string MeasurementCalculator::FormatDihedralText(double angleDeg) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4) << angleDeg << "°";
    return oss.str();
}

std::string MeasurementCalculator::FormatCenterCoordinateText(
    MeasurementType type,
    const Vec3& centerPos) {
    const char* prefix = "Center(geom.)";
    if (type == MeasurementType::CenterOfMass) {
        prefix = "Center(mass)";
    }

    std::ostringstream oss;
    oss << prefix << " " << std::fixed << std::setprecision(4)
        << "(" << centerPos[0] << ", " << centerPos[1] << ", " << centerPos[2] << ")";
    return oss.str();
}

} // namespace measurement::domain

