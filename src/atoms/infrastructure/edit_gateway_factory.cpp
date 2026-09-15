/**
 * @file edit_gateway_factory.cpp
 * @brief Connects Edit application ports to the legacy AtomsSceneRuntime adapter.
 */
#include "../../edit/application/edit_gateway_factory.h"

#include "atoms_scene_edit_gateway.h"

namespace edit::application {

EditAtomsGateway& DefaultEditAtomsGateway() {
    static atoms::infrastructure::AtomsSceneEditGateway gateway;
    return gateway;
}

std::unique_ptr<EditAtomsGateway> MakeEditAtomsGateway(AtomsSceneRuntime* atomsSceneRuntime) {
    return std::make_unique<atoms::infrastructure::AtomsSceneEditGateway>(
        atomsSceneRuntime);
}

} // namespace edit::application
