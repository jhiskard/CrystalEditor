/**
 * @file legacy_atoms_template_build_gateway.cpp
 * @brief Implements the Build adapter for legacy AtomsTemplate.
 */
#include "legacy_atoms_template_build_gateway.h"

#include "../atoms_template.h"

namespace atoms::infrastructure {

LegacyAtomsTemplateBuildGateway::LegacyAtomsTemplateBuildGateway(AtomsTemplate* atomsTemplate)
    : m_atomsTemplate(atomsTemplate) {}

AtomsTemplate& LegacyAtomsTemplateBuildGateway::atomsTemplate() const {
    return m_atomsTemplate != nullptr ? *m_atomsTemplate : AtomsTemplate::Instance();
}

void LegacyAtomsTemplateBuildGateway::RequestSection(build::domain::BuildSection section) {
    switch (section) {
    case build::domain::BuildSection::AddAtoms:
        atomsTemplate().RequestBuilderSection(AtomsTemplate::BuilderSectionRequest::AddAtoms);
        return;
    case build::domain::BuildSection::BravaisLatticeTemplates:
        atomsTemplate().RequestBuilderSection(
            AtomsTemplate::BuilderSectionRequest::BravaisLatticeTemplates);
        return;
    }
}

void LegacyAtomsTemplateBuildGateway::RenderPeriodicTableWindow(bool* openWindow) {
    atomsTemplate().RenderPeriodicTableWindow(openWindow);
}

void LegacyAtomsTemplateBuildGateway::RenderCrystalTemplatesWindow(bool* openWindow) {
    atomsTemplate().RenderCrystalTemplatesWindow(openWindow);
}

bool LegacyAtomsTemplateBuildGateway::HasUnitCell() const {
    return atomsTemplate().hasUnitCell();
}

void LegacyAtomsTemplateBuildGateway::CreateAtom(
    const char* symbol,
    const atoms::domain::Color4f& color,
    float radius,
    const float position[3]) {
    atomsTemplate().createAtomSphere(symbol, color, radius, position);
}

void LegacyAtomsTemplateBuildGateway::ApplyBravaisLattice(
    const build::domain::BravaisLatticeCommand& command) {
    atomsTemplate().setBravaisLattice(
        command.type,
        command.parameters,
        command.preserveExistingAtoms);
}

} // namespace atoms::infrastructure
