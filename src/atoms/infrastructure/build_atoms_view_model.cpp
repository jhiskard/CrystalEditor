#include "build/application/build_atoms_view_model.h"

#include "atoms/infrastructure/atom_manager.h"
#include "atoms/infrastructure/cell_manager.h"

#include <array>
#include <cmath>
#include <vector>

namespace build::application {

BuildOverlapCheckResult BuildAtomsViewModel::CheckPredictedOverlap(
    atoms::domain::BravaisLatticeType type,
    const atoms::domain::BravaisParameters& params) {
    BuildOverlapCheckResult result;

    const auto& atoms = atoms::domain::createdAtoms;
    if (atoms.size() < 2) {
        return result;
    }

    constexpr float kOverlapThresholdScale = 0.8f;

    float cellMatrix[3][3];
    atoms::domain::CrystalStructureGenerator::generateLatticeVectors(type, params, cellMatrix);

    std::vector<std::array<float, 3>> positions;
    std::vector<float> radii;
    std::vector<std::string> symbols;
    positions.reserve(atoms.size());
    radii.reserve(atoms.size());
    symbols.reserve(atoms.size());

    for (const auto& atom : atoms) {
        std::array<float, 3> cartPos { 0.0f, 0.0f, 0.0f };
        atoms::domain::fractionalToCartesian(atom.fracPosition, cartPos.data(), cellMatrix);
        positions.push_back(cartPos);
        radii.push_back(atom.modified ? atom.tempRadius : atom.radius);
        symbols.push_back(atom.modified ? atom.tempSymbol : atom.symbol);
    }

    float worstRatio = 1.0f;
    for (std::size_t i = 0; i < positions.size(); ++i) {
        for (std::size_t j = i + 1; j < positions.size(); ++j) {
            const double dx = positions[j][0] - positions[i][0];
            const double dy = positions[j][1] - positions[i][1];
            const double dz = positions[j][2] - positions[i][2];
            const double distance = std::sqrt(dx * dx + dy * dy + dz * dz);
            const double threshold = (radii[i] + radii[j]) * kOverlapThresholdScale;
            if (threshold <= 0.0) {
                continue;
            }

            const double ratio = distance / threshold;
            if (ratio < worstRatio) {
                worstRatio = static_cast<float>(ratio);
                result.minDistance = static_cast<float>(distance);
                result.minThreshold = static_cast<float>(threshold);
                result.symbolA = symbols[i];
                result.symbolB = symbols[j];
            }

            if (ratio < 1.0f) {
                result.hasOverlap = true;
            }
        }
    }

    return result;
}

void BuildAtomsViewModel::FractionalToCartesian(const float fractional[3], float cartesian[3]) {
    atoms::domain::fractionalToCartesian(fractional, cartesian, cellInfo.matrix);
}

} // namespace build::application
