/**
 * @file bond_edit_command.h
 * @brief Bond 편집 명령 marker type을 선언한다.
 */
#pragma once

namespace edit::domain {

struct BondEditCommand {
    bool rebuildAllBonds = true; ///< legacy 거리 parameter 기준으로 전체 bond를 다시 만든다.
};

} // namespace edit::domain

