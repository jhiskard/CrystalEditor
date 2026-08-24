/**
 * @file legacy_atoms_template_edit_gateway.h
 * @brief Edit feature port를 legacy AtomsTemplate singleton에 연결하는 adapter를 선언한다.
 */
#pragma once

#include "../application/edit_atoms_gateway.h"

class AtomsTemplate;

namespace edit::infrastructure {

/**
 * @brief Phase 6 Edit feature와 AtomsTemplate 사이의 compatibility gateway.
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

    AtomsTemplate* m_atomsTemplate = nullptr; ///< UI-local gateway가 사용할 optional legacy instance.
};

} // namespace edit::infrastructure

