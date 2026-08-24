/**
 * @file cell_edit_service.cpp
 * @brief Cell matrix 편집 적용 service 구현.
 */
#include "cell_edit_service.h"

namespace edit::application {

edit::domain::EditResult CellEditService::Apply(
    EditAtomsGateway& gateway,
    const edit::domain::CellEditCommand&) {
    gateway.ApplyCellChanges();
    return edit::domain::EditResult::Accepted();
}

} // namespace edit::application

