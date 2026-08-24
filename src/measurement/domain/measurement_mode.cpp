/**
 * @file measurement_mode.cpp
 * @brief Measurement mode domain helper 구현.
 */
#include "measurement_mode.h"

namespace measurement::domain {

bool IsMeasurementModeActive(MeasurementMode mode) {
    return mode != MeasurementMode::None;
}

bool IsCenterMeasurementMode(MeasurementMode mode) {
    return mode == MeasurementMode::GeometricCenter ||
           mode == MeasurementMode::CenterOfMass;
}

std::size_t MeasurementTargetPickCount(MeasurementMode mode) {
    switch (mode) {
    case MeasurementMode::Distance:
        return 2;
    case MeasurementMode::Angle:
        return 3;
    case MeasurementMode::Dihedral:
        return 4;
    case MeasurementMode::GeometricCenter:
    case MeasurementMode::CenterOfMass:
    case MeasurementMode::None:
    default:
        return 0;
    }
}

bool IsMeasurementDragSelectionEnabled(MeasurementMode mode) {
    return IsCenterMeasurementMode(mode);
}

const char* MeasurementModeOverlayLabel(MeasurementMode mode) {
    switch (mode) {
    case MeasurementMode::Distance:
        return "Distance Mode";
    case MeasurementMode::Angle:
        return "Angle Mode";
    case MeasurementMode::Dihedral:
        return "Dihedral Mode";
    case MeasurementMode::GeometricCenter:
        return "Geometric Center Mode";
    case MeasurementMode::CenterOfMass:
        return "Center of Mass Mode";
    case MeasurementMode::None:
    default:
        return "Measurement Mode";
    }
}

} // namespace measurement::domain

