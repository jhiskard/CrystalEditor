/**
 * @file measurement_menu_mapper.cpp
 * @brief Measurement menu mapper 구현.
 */
#include "measurement_menu_mapper.h"

namespace ui::measurement {

::measurement::domain::MeasurementMode ToMeasurementMode(ui::menu::MeasurementCommand item) {
    using ::measurement::domain::MeasurementMode;
    switch (item) {
    case ui::menu::MeasurementCommand::Distance:
        return MeasurementMode::Distance;
    case ui::menu::MeasurementCommand::Angle:
        return MeasurementMode::Angle;
    case ui::menu::MeasurementCommand::Dihedral:
        return MeasurementMode::Dihedral;
    case ui::menu::MeasurementCommand::GeometricCenter:
        return MeasurementMode::GeometricCenter;
    case ui::menu::MeasurementCommand::CenterOfMass:
        return MeasurementMode::CenterOfMass;
    }
    return MeasurementMode::Distance;
}

} // namespace ui::measurement
