/**
 * @file lattice_plane.cpp
 * @brief Builds finite fractional-coordinate polygons for crystallographic planes.
 */
#include "lattice_plane.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace {

constexpr double kPlaneEpsilon = 1e-8;

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

double Dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 Cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

double Norm(const Vec3& v) {
    return std::sqrt(Dot(v, v));
}

Vec3 Normalize(const Vec3& v) {
    const double length = Norm(v);
    if (length <= kPlaneEpsilon) {
        return {};
    }
    return {v.x / length, v.y / length, v.z / length};
}

Vec3 ToVec3(const utilities::lattice_plane::LatticePlanePoint& point) {
    return {point.u, point.v, point.w};
}

bool IsNearPoint(
    const utilities::lattice_plane::LatticePlanePoint& a,
    const utilities::lattice_plane::LatticePlanePoint& b,
    double epsilon = 1e-6) {
    const double du = a.u - b.u;
    const double dv = a.v - b.v;
    const double dw = a.w - b.w;
    return (du * du + dv * dv + dw * dw) <= epsilon * epsilon;
}

void AddUniquePoint(
    std::vector<utilities::lattice_plane::LatticePlanePoint>& points,
    const utilities::lattice_plane::LatticePlanePoint& point) {
    for (const auto& existing : points) {
        if (IsNearPoint(existing, point)) {
            return;
        }
    }
    points.push_back(point);
}

void SetCoordinate(utilities::lattice_plane::LatticePlanePoint& point, int axis, double value) {
    switch (axis) {
    case 0:
        point.u = value;
        break;
    case 1:
        point.v = value;
        break;
    default:
        point.w = value;
        break;
    }
}

std::array<int, 3> MillerArray(
    const utilities::lattice_plane::LatticePlaneSettings& settings) {
    return {settings.h, settings.k, settings.l};
}

std::vector<utilities::lattice_plane::LatticePlanePoint> SortPolygonVertices(
    const std::vector<utilities::lattice_plane::LatticePlanePoint>& points,
    int h,
    int k,
    int l) {
    if (points.size() < 3) {
        return {};
    }

    Vec3 center {};
    for (const auto& point : points) {
        center.x += point.u;
        center.y += point.v;
        center.z += point.w;
    }
    const double invCount = 1.0 / static_cast<double>(points.size());
    center.x *= invCount;
    center.y *= invCount;
    center.z *= invCount;

    const Vec3 normal = Normalize({
        static_cast<double>(h),
        static_cast<double>(k),
        static_cast<double>(l)
    });
    if (Norm(normal) <= kPlaneEpsilon) {
        return {};
    }

    Vec3 reference = (std::abs(normal.z) < 0.9) ? Vec3{0.0, 0.0, 1.0}
                                                : Vec3{0.0, 1.0, 0.0};
    Vec3 uAxis = Normalize(Cross(reference, normal));
    if (Norm(uAxis) <= kPlaneEpsilon) {
        reference = {1.0, 0.0, 0.0};
        uAxis = Normalize(Cross(reference, normal));
    }
    const Vec3 vAxis = Normalize(Cross(normal, uAxis));
    if (Norm(uAxis) <= kPlaneEpsilon || Norm(vAxis) <= kPlaneEpsilon) {
        return {};
    }

    std::vector<utilities::lattice_plane::LatticePlanePoint> sorted = points;
    std::sort(sorted.begin(), sorted.end(), [&](const auto& a, const auto& b) {
        const Vec3 va = ToVec3(a);
        const Vec3 vb = ToVec3(b);
        const Vec3 ra {va.x - center.x, va.y - center.y, va.z - center.z};
        const Vec3 rb {vb.x - center.x, vb.y - center.y, vb.z - center.z};
        const double angleA = std::atan2(Dot(ra, vAxis), Dot(ra, uAxis));
        const double angleB = std::atan2(Dot(rb, vAxis), Dot(rb, uAxis));
        return angleA < angleB;
    });

    return sorted;
}

utilities::lattice_plane::LatticePlaneGeometry BuildInCellGeometry(
    const utilities::lattice_plane::LatticePlaneSettings& settings) {
    utilities::lattice_plane::LatticePlaneGeometry geometry;
    const double offset = 1.0 + static_cast<double>(settings.distanceFromOrigin);

    const std::array<utilities::lattice_plane::LatticePlanePoint, 8> corners = {{
        {0.0, 0.0, 0.0},
        {1.0, 0.0, 0.0},
        {0.0, 1.0, 0.0},
        {1.0, 1.0, 0.0},
        {0.0, 0.0, 1.0},
        {1.0, 0.0, 1.0},
        {0.0, 1.0, 1.0},
        {1.0, 1.0, 1.0},
    }};

    constexpr int kEdges[12][2] = {
        {0, 1}, {0, 2}, {0, 4}, {1, 3}, {1, 5}, {2, 3},
        {2, 6}, {3, 7}, {4, 5}, {4, 6}, {5, 7}, {6, 7}
    };

    auto signedDistance = [&](const utilities::lattice_plane::LatticePlanePoint& point) {
        return static_cast<double>(settings.h) * point.u +
               static_cast<double>(settings.k) * point.v +
               static_cast<double>(settings.l) * point.w -
               offset;
    };

    std::vector<utilities::lattice_plane::LatticePlanePoint> intersections;
    intersections.reserve(12);

    for (const auto& edge : kEdges) {
        const auto& p0 = corners[edge[0]];
        const auto& p1 = corners[edge[1]];
        const double d0 = signedDistance(p0);
        const double d1 = signedDistance(p1);

        if (std::abs(d0) <= kPlaneEpsilon) {
            AddUniquePoint(intersections, p0);
        }
        if (std::abs(d1) <= kPlaneEpsilon) {
            AddUniquePoint(intersections, p1);
        }
        if ((d0 < -kPlaneEpsilon && d1 > kPlaneEpsilon) ||
            (d0 > kPlaneEpsilon && d1 < -kPlaneEpsilon)) {
            const double t = d0 / (d0 - d1);
            utilities::lattice_plane::LatticePlanePoint point;
            point.u = p0.u + (p1.u - p0.u) * t;
            point.v = p0.v + (p1.v - p0.v) * t;
            point.w = p0.w + (p1.w - p0.w) * t;
            AddUniquePoint(intersections, point);
        }
    }

    geometry.vertices = SortPolygonVertices(intersections, settings.h, settings.k, settings.l);
    return geometry;
}

utilities::lattice_plane::LatticePlaneGeometry BuildAbcGeometry(
    const utilities::lattice_plane::LatticePlaneSettings& settings) {
    utilities::lattice_plane::LatticePlaneGeometry geometry;
    const auto indices = MillerArray(settings);
    const double offset = 1.0 + static_cast<double>(settings.distanceFromOrigin);

    std::vector<int> nonZeroAxes;
    int zeroAxis = -1;
    for (int axis = 0; axis < 3; ++axis) {
        if (indices[axis] == 0) {
            zeroAxis = axis;
        } else {
            nonZeroAxes.push_back(axis);
        }
    }

    std::vector<utilities::lattice_plane::LatticePlanePoint> vertices;
    if (nonZeroAxes.size() == 3) {
        vertices.reserve(3);
        for (int axis = 0; axis < 3; ++axis) {
            utilities::lattice_plane::LatticePlanePoint point;
            SetCoordinate(point, axis, offset / static_cast<double>(indices[axis]));
            AddUniquePoint(vertices, point);
        }
    } else if (nonZeroAxes.size() == 2 && zeroAxis >= 0) {
        utilities::lattice_plane::LatticePlanePoint p0;
        utilities::lattice_plane::LatticePlanePoint p1;
        SetCoordinate(p0, nonZeroAxes[0], offset / static_cast<double>(indices[nonZeroAxes[0]]));
        SetCoordinate(p1, nonZeroAxes[1], offset / static_cast<double>(indices[nonZeroAxes[1]]));

        utilities::lattice_plane::LatticePlanePoint p2 = p1;
        utilities::lattice_plane::LatticePlanePoint p3 = p0;
        SetCoordinate(p2, zeroAxis, 1.0);
        SetCoordinate(p3, zeroAxis, 1.0);

        AddUniquePoint(vertices, p0);
        AddUniquePoint(vertices, p1);
        AddUniquePoint(vertices, p2);
        AddUniquePoint(vertices, p3);
    }

    if (vertices.size() < 3) {
        geometry.vertices.clear();
        return geometry;
    }

    geometry.vertices = vertices;
    return geometry;
}

} // namespace

namespace utilities::lattice_plane {

bool IsValidMillerIndices(int h, int k, int l) {
    return !(h == 0 && k == 0 && l == 0);
}

int CountNonZeroMillerIndices(int h, int k, int l) {
    int count = 0;
    count += (h != 0) ? 1 : 0;
    count += (k != 0) ? 1 : 0;
    count += (l != 0) ? 1 : 0;
    return count;
}

bool IsAbcPlaneTypeAllowed(int h, int k, int l) {
    return IsValidMillerIndices(h, k, l) &&
           CountNonZeroMillerIndices(h, k, l) > 1;
}

float GetLatticePlaneDistanceMin(int h, int k, int l) {
    return IsValidMillerIndices(h, k, l) ? -1.0f : 0.0f;
}

float GetLatticePlaneDistanceMax(int h, int k, int l) {
    if (!IsValidMillerIndices(h, k, l)) {
        return 0.0f;
    }
    return static_cast<float>(h + k + l - 1);
}

LatticePlaneSettings SanitizeLatticePlaneSettings(const LatticePlaneSettings& settings) {
    LatticePlaneSettings result = settings;
    result.h = std::clamp(result.h, 0, 6);
    result.k = std::clamp(result.k, 0, 6);
    result.l = std::clamp(result.l, 0, 6);
    result.opacity = std::clamp(result.opacity, 0.1f, 1.0f);
    for (float& channel : result.color) {
        channel = std::clamp(channel, 0.0f, 1.0f);
    }

    if (!IsValidMillerIndices(result.h, result.k, result.l)) {
        result.visible = false;
        result.distanceFromOrigin = 0.0f;
        result.type = LatticePlaneType::InCell;
        return result;
    }

    if (!IsAbcPlaneTypeAllowed(result.h, result.k, result.l)) {
        result.type = LatticePlaneType::InCell;
    }

    const float minDistance = GetLatticePlaneDistanceMin(result.h, result.k, result.l);
    const float maxDistance = GetLatticePlaneDistanceMax(result.h, result.k, result.l);
    result.distanceFromOrigin = std::clamp(result.distanceFromOrigin, minDistance, maxDistance);
    return result;
}

LatticePlaneGeometry BuildLatticePlaneGeometry(const LatticePlaneSettings& settings) {
    const LatticePlaneSettings sanitized = SanitizeLatticePlaneSettings(settings);
    if (!sanitized.visible ||
        !IsValidMillerIndices(sanitized.h, sanitized.k, sanitized.l)) {
        return {};
    }

    if (sanitized.type == LatticePlaneType::Abc &&
        IsAbcPlaneTypeAllowed(sanitized.h, sanitized.k, sanitized.l)) {
        return BuildAbcGeometry(sanitized);
    }

    return BuildInCellGeometry(sanitized);
}

} // namespace utilities::lattice_plane
