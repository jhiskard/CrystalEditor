/**
 * @file legacy_atoms_template_build_gateway.h
 * @brief Declares the Build port adapter for legacy AtomsTemplate.
 */
#pragma once

#include "../../build/application/build_atoms_gateway.h"

class AtomsTemplate;

namespace atoms::infrastructure {

/**
 * @brief Compatibility gateway between the Build feature and AtomsTemplate.
 */
class LegacyAtomsTemplateBuildGateway final : public build::application::BuildAtomsGateway {
public:
    explicit LegacyAtomsTemplateBuildGateway(AtomsTemplate* atomsTemplate = nullptr);

    void RequestSection(build::domain::BuildSection section) override;
    void RenderPeriodicTableWindow(bool* openWindow) override;
    void RenderCrystalTemplatesWindow(bool* openWindow) override;
    bool HasUnitCell() const override;
    void CreateAtom(
        const char* symbol,
        const atoms::domain::Color4f& color,
        float radius,
        const float position[3]) override;
    void ApplyBravaisLattice(const build::domain::BravaisLatticeCommand& command) override;

private:
    AtomsTemplate& atomsTemplate() const;

    AtomsTemplate* m_atomsTemplate = nullptr;
};

} // namespace atoms::infrastructure
