/**
 * @file build_gateway_factory.h
 * @brief Build application gateway provider declarations.
 */
#pragma once

#include "build_atoms_gateway.h"

#include <memory>

class AtomsSceneRuntime;

namespace build::application {

/**
 * @brief Returns the default runtime Build atoms gateway.
 */
BuildAtomsGateway& DefaultBuildAtomsGateway();

/**
 * @brief Creates a Build atoms gateway bound to a specific legacy AtomsSceneRuntime instance.
 */
std::unique_ptr<BuildAtomsGateway> MakeBuildAtomsGateway(AtomsSceneRuntime* atomsSceneRuntime);

} // namespace build::application
