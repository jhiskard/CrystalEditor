/**
 * @file measurement_menu_mapper.h
 * @brief UI menu command를 Measurement domain mode로 변환한다.
 */
#pragma once

#include "../../measurement/domain/measurement_mode.h"
#include "../menu/main_menu_bar.h"

namespace ui::measurement {

/**
 * @brief MainMenuBar MeasurementCommand를 domain MeasurementMode로 변환한다.
 */
::measurement::domain::MeasurementMode ToMeasurementMode(ui::menu::MeasurementCommand item);

} // namespace ui::measurement
