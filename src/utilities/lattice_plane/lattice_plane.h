/**
 * @file lattice_plane.h
 * @brief Fractional-coordinate geometry helpers for crystallographic lattice planes.
 */
#pragma once

#include <vector>

namespace utilities::lattice_plane {

enum class LatticePlaneType {
    InCell = 0,
    Abc = 1
};

struct LatticePlaneSettings {
    bool visible = false;
    bool showCrystalVectors = false;
    int h = 1;
    int k = 1;
    int l = 1;
    float distanceFromOrigin = 0.0f;
    float color[3] = {0.2f, 0.65f, 1.0f};
    float opacity = 0.7f;
    LatticePlaneType type = LatticePlaneType::InCell;
};

struct LatticePlanePoint {
    double u = 0.0;
    double v = 0.0;
    double w = 0.0;
};

struct LatticePlaneGeometry {
    std::vector<LatticePlanePoint> vertices;
};

bool IsValidMillerIndices(int h, int k, int l);
int CountNonZeroMillerIndices(int h, int k, int l);
bool IsAbcPlaneTypeAllowed(int h, int k, int l);
float GetLatticePlaneDistanceMin(int h, int k, int l);
float GetLatticePlaneDistanceMax(int h, int k, int l);
LatticePlaneSettings SanitizeLatticePlaneSettings(const LatticePlaneSettings& settings);
LatticePlaneGeometry BuildLatticePlaneGeometry(const LatticePlaneSettings& settings);

} // namespace utilities::lattice_plane
