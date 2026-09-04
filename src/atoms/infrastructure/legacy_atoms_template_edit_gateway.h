/**
 * @file legacy_atoms_template_edit_gateway.h
 * @brief Declares the Edit port adapter for legacy AtomsTemplate.
 */
#pragma once

#include "../../edit/application/edit_atoms_gateway.h"

class AtomsTemplate;

namespace atoms::infrastructure {

/**
 * @brief Compatibility gateway between the Edit feature and AtomsTemplate.
 */
class LegacyAtomsTemplateEditGateway final : public edit::application::EditAtomsGateway {
public:
    explicit LegacyAtomsTemplateEditGateway(AtomsTemplate* atomsTemplate = nullptr);

    void RequestSection(edit::domain::EditSection section) override;
    void RenderCreatedAtomsWindow(bool* openWindow) override;
    void RenderBondsManagementWindow(bool* openWindow) override;
    void RenderCellInformationWindow(bool* openWindow) override;
    void ApplyAtomChanges() override;
    void ApplyCellChanges() override;

private:
    AtomsTemplate& atomsTemplate() const;

    AtomsTemplate* m_atomsTemplate = nullptr;
};

} // namespace atoms::infrastructure
