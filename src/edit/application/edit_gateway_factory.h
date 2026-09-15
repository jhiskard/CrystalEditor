/**
 * @file edit_gateway_factory.h
 * @brief Edit application gateway provider declarations.
 */
#pragma once

#include "edit_atoms_gateway.h"

#include <memory>

class AtomsSceneRuntime;

namespace edit::application {

/**
 * @brief Returns the default runtime Edit atoms gateway.
 */
EditAtomsGateway& DefaultEditAtomsGateway();

/**
 * @brief Creates an Edit atoms gateway bound to a specific legacy AtomsSceneRuntime instance.
 */
std::unique_ptr<EditAtomsGateway> MakeEditAtomsGateway(AtomsSceneRuntime* atomsSceneRuntime);

} // namespace edit::application
