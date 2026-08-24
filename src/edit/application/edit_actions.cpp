/**
 * @file edit_actions.cpp
 * @brief Edit feature action facade 구현.
 */
#include "edit_actions.h"

#include "edit_window_controller.h"
#include "../infrastructure/legacy_atoms_template_edit_gateway.h"

namespace edit::application {
namespace {

void RequestSection(infrastructure::LegacyAtomsTemplateEditGateway& gateway, domain::EditSection section) {
    gateway.RequestSection(section);
}

} // namespace

void EditActions::OpenAtoms(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus) {
    windows.createdAtoms = true;
    if (requestFocus) {
        requestFocus(windows::application::FocusTarget::CreatedAtoms);
    }

    infrastructure::LegacyAtomsTemplateEditGateway gateway;
    RequestSection(gateway, domain::EditSection::Atoms);
}

void EditActions::OpenBonds(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus) {
    windows.bondsManagement = true;
    if (requestFocus) {
        requestFocus(windows::application::FocusTarget::BondsManagement);
    }

    infrastructure::LegacyAtomsTemplateEditGateway gateway;
    RequestSection(gateway, domain::EditSection::Bonds);
}

void EditActions::OpenCell(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus) {
    windows.cellInformation = true;
    if (requestFocus) {
        requestFocus(windows::application::FocusTarget::CellInformation);
    }

    infrastructure::LegacyAtomsTemplateEditGateway gateway;
    RequestSection(gateway, domain::EditSection::Cell);
}

void EditActions::RenderCreatedAtomsWindow(bool* openWindow) {
    infrastructure::LegacyAtomsTemplateEditGateway gateway;
    EditWindowController::RenderCreatedAtoms(gateway, openWindow);
}

void EditActions::RenderBondsManagementWindow(bool* openWindow) {
    infrastructure::LegacyAtomsTemplateEditGateway gateway;
    EditWindowController::RenderBondsManagement(gateway, openWindow);
}

void EditActions::RenderCellInformationWindow(bool* openWindow) {
    infrastructure::LegacyAtomsTemplateEditGateway gateway;
    EditWindowController::RenderCellInformation(gateway, openWindow);
}

} // namespace edit::application

