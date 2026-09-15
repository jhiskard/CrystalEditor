/**
 * @file atoms_scene_build_gateway.h
 * @brief Declares the Build port adapter for legacy AtomsSceneRuntime.
 */
#pragma once

#include "../../build/application/build_atoms_gateway.h"

class AtomsSceneRuntime;

namespace atoms::infrastructure {

/**
 * @brief Compatibility gateway between the Build feature and AtomsSceneRuntime.
 */
class AtomsSceneBuildGateway final : public build::application::BuildAtomsGateway {
public:
    explicit AtomsSceneBuildGateway(AtomsSceneRuntime* atomsSceneRuntime = nullptr);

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
    AtomsSceneRuntime& atomsSceneRuntime() const;

    AtomsSceneRuntime* m_atomsSceneRuntime = nullptr;
};

} // namespace atoms::infrastructure
