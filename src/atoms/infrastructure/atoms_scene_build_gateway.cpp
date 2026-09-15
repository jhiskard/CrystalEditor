/**
 * @file atoms_scene_build_gateway.cpp
 * @brief Implements the Build adapter for legacy AtomsSceneRuntime.
 */
#include "atoms_scene_build_gateway.h"

#include "atoms/infrastructure/atoms_scene_runtime.h"

namespace atoms::infrastructure {

AtomsSceneBuildGateway::AtomsSceneBuildGateway(AtomsSceneRuntime* atomsSceneRuntime)
    : m_atomsSceneRuntime(atomsSceneRuntime) {}

AtomsSceneRuntime& AtomsSceneBuildGateway::atomsSceneRuntime() const {
    return m_atomsSceneRuntime != nullptr ? *m_atomsSceneRuntime : AtomsSceneRuntime::Instance();
}

void AtomsSceneBuildGateway::RequestSection(build::domain::BuildSection section) {
    switch (section) {
    case build::domain::BuildSection::AddAtoms:
        atomsSceneRuntime().RequestBuilderSection(AtomsSceneRuntime::BuilderSectionRequest::AddAtoms);
        return;
    case build::domain::BuildSection::BravaisLatticeTemplates:
        atomsSceneRuntime().RequestBuilderSection(
            AtomsSceneRuntime::BuilderSectionRequest::BravaisLatticeTemplates);
        return;
    }
}

void AtomsSceneBuildGateway::RenderPeriodicTableWindow(bool* openWindow) {
    atomsSceneRuntime().RenderPeriodicTableWindow(openWindow);
}

void AtomsSceneBuildGateway::RenderCrystalTemplatesWindow(bool* openWindow) {
    atomsSceneRuntime().RenderCrystalTemplatesWindow(openWindow);
}

bool AtomsSceneBuildGateway::HasUnitCell() const {
    return atomsSceneRuntime().hasUnitCell();
}

void AtomsSceneBuildGateway::CreateAtom(
    const char* symbol,
    const atoms::domain::Color4f& color,
    float radius,
    const float position[3]) {
    atomsSceneRuntime().createAtomSphere(symbol, color, radius, position);
}

void AtomsSceneBuildGateway::ApplyBravaisLattice(
    const build::domain::BravaisLatticeCommand& command) {
    atomsSceneRuntime().setBravaisLattice(
        command.type,
        command.parameters,
        command.preserveExistingAtoms);
}

} // namespace atoms::infrastructure
