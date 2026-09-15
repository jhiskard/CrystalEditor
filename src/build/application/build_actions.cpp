/**
 * @file build_actions.cpp
 * @brief Build feature action facade 구현.
 */
#include "build_actions.h"

#include "build_gateway_factory.h"
#include "build_service.h"
#include "build_window_controller.h"
#include "../domain/build_section.h"

namespace build::application {

void BuildActions::OpenAddAtoms(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus) {
    windows.periodicTable = true;
    if (requestFocus) {
        requestFocus(windows::application::FocusTarget::PeriodicTable);
    }

    BuildAtomsGateway& gateway = DefaultBuildAtomsGateway();
    BuildService::RequestSection(gateway, domain::BuildSection::AddAtoms);
}

void BuildActions::OpenBravaisLatticeTemplates(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus) {
    windows.crystalTemplates = true;
    if (requestFocus) {
        requestFocus(windows::application::FocusTarget::CrystalTemplates);
    }

    BuildAtomsGateway& gateway = DefaultBuildAtomsGateway();
    BuildService::RequestSection(gateway, domain::BuildSection::BravaisLatticeTemplates);
}

void BuildActions::RenderPeriodicTableWindow(bool* openWindow) {
    BuildAtomsGateway& gateway = DefaultBuildAtomsGateway();
    BuildWindowController::RenderPeriodicTable(gateway, openWindow);
}

void BuildActions::RenderCrystalTemplatesWindow(bool* openWindow) {
    BuildAtomsGateway& gateway = DefaultBuildAtomsGateway();
    BuildWindowController::RenderCrystalTemplates(gateway, openWindow);
}

bool BuildActions::HasUnitCell(AtomsSceneRuntime* atomsSceneRuntime) {
    auto gateway = MakeBuildAtomsGateway(atomsSceneRuntime);
    return gateway->HasUnitCell();
}

build::domain::BuildResult BuildActions::CreateAtom(
    AtomsSceneRuntime* atomsSceneRuntime,
    const char* symbol,
    const atoms::domain::Color4f& color,
    float radius,
    const float position[3]) {
    auto gateway = MakeBuildAtomsGateway(atomsSceneRuntime);
    return BuildService::CreateAtom(*gateway, symbol, color, radius, position);
}

build::domain::BuildResult BuildActions::ApplyBravaisLattice(
    AtomsSceneRuntime* atomsSceneRuntime,
    const build::domain::BravaisLatticeCommand& command) {
    auto gateway = MakeBuildAtomsGateway(atomsSceneRuntime);
    return BuildService::ApplyBravaisLattice(*gateway, command);
}

} // namespace build::application

