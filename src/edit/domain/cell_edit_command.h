/**
 * @file cell_edit_command.h
 * @brief Cell matrix 편집 적용 명령 marker type을 선언한다.
 */
#pragma once

namespace edit::domain {

struct CellEditCommand {
    bool applyPendingMatrix = true; ///< legacy cellInfo.modified 상태를 적용한다.
};

} // namespace edit::domain

