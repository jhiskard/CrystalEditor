/**
 * @file data_window_controller.cpp
 * @brief Data viewer window controller 구현.
 */
#include "data_window_controller.h"

namespace data::application {

void DataWindowController::RenderChargeDensityViewer(DataAtomsGateway& gateway, bool* openWindow) {
    gateway.RenderChargeDensityViewerWindow(openWindow);
}

void DataWindowController::RenderSliceViewer(DataAtomsGateway& gateway, bool* openWindow) {
    gateway.RenderSliceViewerWindow(openWindow);
}

void DataWindowController::RenderMagnetizationArrowViewer(DataAtomsGateway& gateway, bool* openWindow) {
    gateway.RenderMagnetizationArrowViewerWindow(openWindow);
}

} // namespace data::application
