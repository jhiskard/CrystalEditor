/**
 * @file measurement_type.cpp
 * @brief Measurement type label helper 구현.
 */
#include "measurement_type.h"

namespace measurement::domain {

const char* MeasurementTypeLabel(MeasurementType type) {
    switch (type) {
    case MeasurementType::Distance:
        return "Distance";
    case MeasurementType::Angle:
        return "Angle";
    case MeasurementType::Dihedral:
        return "Dihedral";
    case MeasurementType::GeometricCenter:
        return "Geometric Center";
    case MeasurementType::CenterOfMass:
        return "Center of Mass";
    }
    return "Measurement";
}

} // namespace measurement::domain

