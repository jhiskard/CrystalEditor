/**
 * @file atoms_scene_edit_gateway.h
 * @brief Declares the Edit port adapter for legacy AtomsSceneRuntime.
 */
#pragma once

#include "../../edit/application/edit_atoms_gateway.h"

class AtomsSceneRuntime;

namespace atoms::infrastructure {

/**
 * @brief Compatibility gateway between the Edit feature and AtomsSceneRuntime.
 */
class AtomsSceneEditGateway final : public edit::application::EditAtomsGateway {
public:
    explicit AtomsSceneEditGateway(AtomsSceneRuntime* atomsSceneRuntime = nullptr);

    void RequestSection(edit::domain::EditSection section) override;
    void RenderCreatedAtomsWindow(bool* openWindow) override;
    void RenderBondsManagementWindow(bool* openWindow) override;
    void RenderCellInformationWindow(bool* openWindow) override;
    void ApplyAtomChanges() override;
    void ApplyCellChanges() override;

private:
    AtomsSceneRuntime& atomsSceneRuntime() const;

    AtomsSceneRuntime* m_atomsSceneRuntime = nullptr;
};

} // namespace atoms::infrastructure
