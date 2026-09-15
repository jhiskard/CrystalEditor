/**
 * @file bond_edit_service.h
 * @brief Bonds Management service marker를 선언한다.
 *
 * @details Phase 6에서는 bond UI의 세부 style/parameter 조작이 아직 AtomsSceneRuntime compatibility
 * API에 남아 있다. 이 service는 Edit 경계의 후속 분리 위치를 명시한다.
 */
#pragma once

#include "../domain/bond_edit_command.h"
#include "../domain/edit_result.h"

namespace edit::application {

class BondEditService {
public:
    static edit::domain::EditResult MarkHandled(const edit::domain::BondEditCommand& command = {});
};

} // namespace edit::application

