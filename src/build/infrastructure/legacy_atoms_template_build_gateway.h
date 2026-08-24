/**
 * @file legacy_atoms_template_build_gateway.h
 * @brief Build feature port를 legacy AtomsTemplate singleton에 연결하는 adapter를 선언한다.
 */
#pragma once

#include "../application/build_atoms_gateway.h"

class AtomsTemplate;

namespace build::infrastructure {

/**
 * @brief Phase 6 Build feature와 AtomsTemplate 사이의 compatibility gateway.
 *
 * @details singleton 접근과 legacy enum 변환을 이 infrastructure 경계에 모아 App/application layer가
 * AtomsTemplate concrete API를 직접 알지 않도록 한다.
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

    AtomsTemplate* m_atomsTemplate = nullptr; ///< UI-local gateway가 사용할 optional legacy instance.
};

} // namespace build::infrastructure

