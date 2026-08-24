/**
 * @file build_service.cpp
 * @brief Build feature service 구현.
 */
#include "build_service.h"

namespace build::application {

build::domain::BuildResult BuildService::RequestSection(
    BuildAtomsGateway& gateway,
    build::domain::BuildSection section) {
    gateway.RequestSection(section);
    return build::domain::BuildResult::Accepted();
}

build::domain::BuildResult BuildService::CreateAtom(
    BuildAtomsGateway& gateway,
    const char* symbol,
    const atoms::domain::Color4f& color,
    float radius,
    const float position[3]) {
    gateway.CreateAtom(symbol, color, radius, position);
    return build::domain::BuildResult::Accepted();
}

build::domain::BuildResult BuildService::ApplyBravaisLattice(
    BuildAtomsGateway& gateway,
    const build::domain::BravaisLatticeCommand& command) {
    gateway.ApplyBravaisLattice(command);
    return build::domain::BuildResult::Accepted();
}

} // namespace build::application

