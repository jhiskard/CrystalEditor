/**
 * @file atom_edit_service.cpp
 * @brief Created Atoms 편집 적용 service 구현.
 */
#include "atom_edit_service.h"

namespace edit::application {

edit::domain::EditResult AtomEditService::Apply(
    EditAtomsGateway& gateway,
    const edit::domain::AtomEditCommand&) {
    gateway.ApplyAtomChanges();
    return edit::domain::EditResult::Accepted();
}

} // namespace edit::application

