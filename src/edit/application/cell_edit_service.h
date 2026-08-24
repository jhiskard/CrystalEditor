/**
 * @file cell_edit_service.h
 * @brief Cell matrix 편집 적용 service를 선언한다.
 */
#pragma once

#include "edit_atoms_gateway.h"
#include "../domain/cell_edit_command.h"
#include "../domain/edit_result.h"

namespace edit::application {

/**
 * @brief Cell edit use case service.
 */
class CellEditService {
public:
    static edit::domain::EditResult Apply(
        EditAtomsGateway& gateway,
        const edit::domain::CellEditCommand& command = {});
};

} // namespace edit::application

