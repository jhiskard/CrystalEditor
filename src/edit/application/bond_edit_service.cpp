/**
 * @file bond_edit_service.cpp
 * @brief Bonds Management service marker 구현.
 */
#include "bond_edit_service.h"

namespace edit::application {

edit::domain::EditResult BondEditService::MarkHandled(const edit::domain::BondEditCommand&) {
    return edit::domain::EditResult::Accepted();
}

} // namespace edit::application

