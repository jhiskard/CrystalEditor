#pragma once

namespace atoms {
namespace infrastructure {

enum class GridCoordinateConvention {
    PeriodicPoint,  // p(i) = origin + i / n * vector
    EndpointPoint,  // p(i) = origin + i / (n - 1) * vector
    CellCentered    // p(i) = origin + (i + 0.5) / n * vector
};

} // namespace infrastructure
} // namespace atoms
