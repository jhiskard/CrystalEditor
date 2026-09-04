/**
 * @file edit_gateway_factory.cpp
 * @brief Connects Edit application ports to the legacy AtomsTemplate adapter.
 */
#include "../../edit/application/edit_gateway_factory.h"

#include "legacy_atoms_template_edit_gateway.h"

namespace edit::application {

EditAtomsGateway& DefaultEditAtomsGateway() {
    static atoms::infrastructure::LegacyAtomsTemplateEditGateway gateway;
    return gateway;
}

std::unique_ptr<EditAtomsGateway> MakeEditAtomsGateway(AtomsTemplate* atomsTemplate) {
    return std::make_unique<atoms::infrastructure::LegacyAtomsTemplateEditGateway>(
        atomsTemplate);
}

} // namespace edit::application
