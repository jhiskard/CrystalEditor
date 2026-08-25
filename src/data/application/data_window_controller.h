/**
 * @file data_window_controller.h
 * @brief Data viewer window 렌더링 진입점을 선언한다.
 */
#pragma once

#include "data_atoms_gateway.h"

namespace data::application {

/**
 * @brief Data split window render facade.
 */
class DataWindowController {
public:
    static void RenderChargeDensityViewer(DataAtomsGateway& gateway, bool* openWindow);
    static void RenderSliceViewer(DataAtomsGateway& gateway, bool* openWindow);
    static void RenderMagnetizationArrowViewer(DataAtomsGateway& gateway, bool* openWindow);
};

} // namespace data::application
