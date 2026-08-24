/**
 * @file legacy_atoms_template_edit_gateway.cpp
 * @brief Edit legacy AtomsTemplate gateway 구현.
 */
#include "legacy_atoms_template_edit_gateway.h"

#include "../../atoms/atoms_template.h"

namespace edit::infrastructure {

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

} // namespace edit::infrastructure

