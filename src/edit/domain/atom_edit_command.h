/**
 * @file atom_edit_command.h
 * @brief Atom 편집 적용 명령의 marker type을 선언한다.
 *
 * @details Phase 6에서는 기존 Created Atoms UI의 임시 상태를 그대로 사용하므로 명령 payload는
 * legacy state 안에 남아 있다. 이 type은 후속 Phase에서 payload 이전 지점을 표시한다.
 */
#pragma once

namespace edit::domain {

struct AtomEditCommand {
    bool applyPendingChanges = true; ///< legacy temp atom 변경을 적용한다.
};

} // namespace edit::domain

