#pragma once

#include "atoms/domain/crystal_structure.h"

#include <string>

namespace build::application {

struct BuildOverlapCheckResult {
    bool hasOverlap { false };
    float minDistance { 0.0f };
    float minThreshold { 0.0f };
    std::string symbolA;
    std::string symbolB;
};

class BuildAtomsViewModel {
public:
    static BuildOverlapCheckResult CheckPredictedOverlap(
        atoms::domain::BravaisLatticeType type,
        const atoms::domain::BravaisParameters& params);

    static void FractionalToCartesian(const float fractional[3], float cartesian[3]);
};

} // namespace build::application
