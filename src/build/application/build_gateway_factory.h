/**
 * @file build_gateway_factory.h
 * @brief Build application gateway provider declarations.
 */
#pragma once

#include "build_atoms_gateway.h"

#include <memory>

class AtomsTemplate;

namespace build::application {

/**
 * @brief Returns the default runtime Build atoms gateway.
 */
BuildAtomsGateway& DefaultBuildAtomsGateway();

/**
 * @brief Creates a Build atoms gateway bound to a specific legacy AtomsTemplate instance.
 */
std::unique_ptr<BuildAtomsGateway> MakeBuildAtomsGateway(AtomsTemplate* atomsTemplate);

} // namespace build::application
