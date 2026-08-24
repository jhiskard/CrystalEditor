/**
 * @file atom_edit_service.h
 * @brief Created Atoms 편집 적용 service를 선언한다.
 */
#pragma once

#include "edit_atoms_gateway.h"
#include "../domain/atom_edit_command.h"
#include "../domain/edit_result.h"

namespace edit::application {

/**
 * @brief Atom edit use case service.
 */
class AtomEditService {
public:
    static edit::domain::EditResult Apply(
        EditAtomsGateway& gateway,
        const edit::domain::AtomEditCommand& command = {});
};

} // namespace edit::application

