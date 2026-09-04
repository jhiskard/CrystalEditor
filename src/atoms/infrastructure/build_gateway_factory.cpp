/**
 * @file build_gateway_factory.cpp
 * @brief Connects Build application ports to the legacy AtomsTemplate adapter.
 */
#include "../../build/application/build_gateway_factory.h"

#include "legacy_atoms_template_build_gateway.h"

namespace build::application {

BuildAtomsGateway& DefaultBuildAtomsGateway() {
    static atoms::infrastructure::LegacyAtomsTemplateBuildGateway gateway;
    return gateway;
}

std::unique_ptr<BuildAtomsGateway> MakeBuildAtomsGateway(AtomsTemplate* atomsTemplate) {
    return std::make_unique<atoms::infrastructure::LegacyAtomsTemplateBuildGateway>(
        atomsTemplate);
}

} // namespace build::application
