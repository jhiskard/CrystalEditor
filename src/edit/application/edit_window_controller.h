/**
 * @file edit_window_controller.h
 * @brief Edit split window 렌더링 진입점을 선언한다.
 */
#pragma once

#include "edit_atoms_gateway.h"

namespace edit::application {

/**
 * @brief Edit split window render facade.
 */
class EditWindowController {
public:
    static void RenderCreatedAtoms(EditAtomsGateway& gateway, bool* openWindow);
    static void RenderBondsManagement(EditAtomsGateway& gateway, bool* openWindow);
    static void RenderCellInformation(EditAtomsGateway& gateway, bool* openWindow);
};

} // namespace edit::application

