/**
 * @file edit_window_controller.cpp
 * @brief Edit split window controller 구현.
 */
#include "edit_window_controller.h"

namespace edit::application {

void EditWindowController::RenderCreatedAtoms(EditAtomsGateway& gateway, bool* openWindow) {
    gateway.RenderCreatedAtomsWindow(openWindow);
}

void EditWindowController::RenderBondsManagement(EditAtomsGateway& gateway, bool* openWindow) {
    gateway.RenderBondsManagementWindow(openWindow);
}

void EditWindowController::RenderCellInformation(EditAtomsGateway& gateway, bool* openWindow) {
    gateway.RenderCellInformationWindow(openWindow);
}

} // namespace edit::application

