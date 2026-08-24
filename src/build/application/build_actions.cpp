/**
 * @file build_actions.cpp
 * @brief Build feature action facade 구현.
 */
#include "build_actions.h"

#include "build_service.h"
#include "build_window_controller.h"
#include "../domain/build_section.h"
#include "../infrastructure/legacy_atoms_template_build_gateway.h"

namespace build::application {

void BuildActions::OpenAddAtoms(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus) {
    windows.periodicTable = true;
    if (requestFocus) {
        requestFocus(windows::application::FocusTarget::PeriodicTable);
    }

    infrastructure::LegacyAtomsTemplateBuildGateway gateway;
    BuildService::RequestSection(gateway, domain::BuildSection::AddAtoms);
}

void BuildActions::OpenBravaisLatticeTemplates(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus) {
    windows.crystalTemplates = true;
    if (requestFocus) {
        requestFocus(windows::application::FocusTarget::CrystalTemplates);
    }

    infrastructure::LegacyAtomsTemplateBuildGateway gateway;
    BuildService::RequestSection(gateway, domain::BuildSection::BravaisLatticeTemplates);
}

void BuildActions::RenderPeriodicTableWindow(bool* openWindow) {
    infrastructure::LegacyAtomsTemplateBuildGateway gateway;
    BuildWindowController::RenderPeriodicTable(gateway, openWindow);
}

void BuildActions::RenderCrystalTemplatesWindow(bool* openWindow) {
    infrastructure::LegacyAtomsTemplateBuildGateway gateway;
    BuildWindowController::RenderCrystalTemplates(gateway, openWindow);
}

} // namespace build::application

