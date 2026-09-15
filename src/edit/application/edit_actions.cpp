/**
 * @file edit_actions.cpp
 * @brief Edit feature action facade 구현.
 */
#include "edit_actions.h"

#include "atom_edit_service.h"
#include "cell_edit_service.h"
#include "edit_gateway_factory.h"
#include "edit_window_controller.h"

namespace edit::application {
namespace {

void RequestSection(EditAtomsGateway& gateway, domain::EditSection section) {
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

    EditAtomsGateway& gateway = DefaultEditAtomsGateway();
    RequestSection(gateway, domain::EditSection::Atoms);
}

void EditActions::OpenBonds(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus) {
    windows.bondsManagement = true;
    if (requestFocus) {
        requestFocus(windows::application::FocusTarget::BondsManagement);
    }

    EditAtomsGateway& gateway = DefaultEditAtomsGateway();
    RequestSection(gateway, domain::EditSection::Bonds);
}

void EditActions::OpenCell(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus) {
    windows.cellInformation = true;
    if (requestFocus) {
        requestFocus(windows::application::FocusTarget::CellInformation);
    }

    EditAtomsGateway& gateway = DefaultEditAtomsGateway();
    RequestSection(gateway, domain::EditSection::Cell);
}

void EditActions::RenderCreatedAtomsWindow(bool* openWindow) {
    EditAtomsGateway& gateway = DefaultEditAtomsGateway();
    EditWindowController::RenderCreatedAtoms(gateway, openWindow);
}

void EditActions::RenderBondsManagementWindow(bool* openWindow) {
    EditAtomsGateway& gateway = DefaultEditAtomsGateway();
    EditWindowController::RenderBondsManagement(gateway, openWindow);
}

void EditActions::RenderCellInformationWindow(bool* openWindow) {
    EditAtomsGateway& gateway = DefaultEditAtomsGateway();
    EditWindowController::RenderCellInformation(gateway, openWindow);
}

edit::domain::EditResult EditActions::ApplyAtomChanges(AtomsSceneRuntime* atomsSceneRuntime) {
    auto gateway = MakeEditAtomsGateway(atomsSceneRuntime);
    return AtomEditService::Apply(*gateway);
}

edit::domain::EditResult EditActions::ApplyCellChanges(AtomsSceneRuntime* atomsSceneRuntime) {
    auto gateway = MakeEditAtomsGateway(atomsSceneRuntime);
    return CellEditService::Apply(*gateway);
}

} // namespace edit::application

