/**
 * @file build_service.h
 * @brief Build UI action을 legacy scene gateway 호출로 변환하는 service를 선언한다.
 */
#pragma once

#include "build_atoms_gateway.h"
#include "../domain/build_result.h"

namespace build::application {

/**
 * @brief Build feature use case service.
 *
 * @details Phase 6에서는 기존 atom 생성과 Bravais lattice 적용 의미를 바꾸지 않고
 * AtomsSceneRuntime 직접 호출만 gateway 뒤로 숨긴다.
 */
class BuildService {
public:
    static build::domain::BuildResult RequestSection(
        BuildAtomsGateway& gateway,
        build::domain::BuildSection section);

    static build::domain::BuildResult CreateAtom(
        BuildAtomsGateway& gateway,
        const char* symbol,
        const atoms::domain::Color4f& color,
        float radius,
        const float position[3]);

    static build::domain::BuildResult ApplyBravaisLattice(
        BuildAtomsGateway& gateway,
        const build::domain::BravaisLatticeCommand& command);
};

} // namespace build::application

