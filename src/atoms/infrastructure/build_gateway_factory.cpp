/**
 * @file build_gateway_factory.cpp
 * @brief Connects Build application ports to the legacy AtomsSceneRuntime adapter.
 */
#include "../../build/application/build_gateway_factory.h"

#include "atoms_scene_build_gateway.h"

namespace build::application {

BuildAtomsGateway& DefaultBuildAtomsGateway() {
    static atoms::infrastructure::AtomsSceneBuildGateway gateway;
    return gateway;
}

std::unique_ptr<BuildAtomsGateway> MakeBuildAtomsGateway(AtomsSceneRuntime* atomsSceneRuntime) {
    return std::make_unique<atoms::infrastructure::AtomsSceneBuildGateway>(
        atomsSceneRuntime);
}

} // namespace build::application
