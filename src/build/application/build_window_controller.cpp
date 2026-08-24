/**
 * @file build_window_controller.cpp
 * @brief Build split window controller 구현.
 */
#include "build_window_controller.h"

namespace build::application {

void BuildWindowController::RenderPeriodicTable(BuildAtomsGateway& gateway, bool* openWindow) {
    gateway.RenderPeriodicTableWindow(openWindow);
}

void BuildWindowController::RenderCrystalTemplates(BuildAtomsGateway& gateway, bool* openWindow) {
    gateway.RenderCrystalTemplatesWindow(openWindow);
}

} // namespace build::application

