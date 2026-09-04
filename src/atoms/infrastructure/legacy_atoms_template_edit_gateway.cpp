/**
 * @file legacy_atoms_template_edit_gateway.cpp
 * @brief Implements the Edit adapter for legacy AtomsTemplate.
 */
#include "legacy_atoms_template_edit_gateway.h"

#include "../atoms_template.h"

namespace atoms::infrastructure {

LegacyAtomsTemplateEditGateway::LegacyAtomsTemplateEditGateway(AtomsTemplate* atomsTemplate)
    : m_atomsTemplate(atomsTemplate) {}

AtomsTemplate& LegacyAtomsTemplateEditGateway::atomsTemplate() const {
    return m_atomsTemplate != nullptr ? *m_atomsTemplate : AtomsTemplate::Instance();
}

void LegacyAtomsTemplateEditGateway::RequestSection(edit::domain::EditSection section) {
    switch (section) {
    case edit::domain::EditSection::Atoms:
        atomsTemplate().RequestEditorSection(AtomsTemplate::EditorSectionRequest::Atoms);
        return;
    case edit::domain::EditSection::Bonds:
        atomsTemplate().RequestEditorSection(AtomsTemplate::EditorSectionRequest::Bonds);
        return;
    case edit::domain::EditSection::Cell:
        atomsTemplate().RequestEditorSection(AtomsTemplate::EditorSectionRequest::Cell);
        return;
    }
}

void LegacyAtomsTemplateEditGateway::RenderCreatedAtomsWindow(bool* openWindow) {
    atomsTemplate().RenderCreatedAtomsWindow(openWindow);
}

void LegacyAtomsTemplateEditGateway::RenderBondsManagementWindow(bool* openWindow) {
    atomsTemplate().RenderBondsManagementWindow(openWindow);
}

void LegacyAtomsTemplateEditGateway::RenderCellInformationWindow(bool* openWindow) {
    atomsTemplate().RenderCellInformationWindow(openWindow);
}

void LegacyAtomsTemplateEditGateway::ApplyAtomChanges() {
    atomsTemplate().applyAtomChanges();
}

void LegacyAtomsTemplateEditGateway::ApplyCellChanges() {
    atomsTemplate().applyCellChanges();
}

} // namespace atoms::infrastructure
