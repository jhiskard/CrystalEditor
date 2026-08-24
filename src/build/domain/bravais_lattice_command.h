/**
 * @file bravais_lattice_command.h
 * @brief Bravais lattice 적용 요청 값을 선언한다.
 *
 * @details BravaisLatticeType 순서와 parameter 의미는 atoms domain 계약을 그대로 사용한다.
 * Phase 6은 적용 책임을 gateway/service 경계로 감싸되 lattice 종류나 parameter 해석을 변경하지 않는다.
 */
#pragma once

#include "../../atoms/domain/crystal_structure.h"

namespace build::domain {

/**
 * @brief Bravais lattice 적용 명령.
 */
struct BravaisLatticeCommand {
    atoms::domain::BravaisLatticeType type;       ///< 적용할 Bravais lattice type.
    atoms::domain::BravaisParameters parameters;  ///< UI에서 선택한 lattice parameter.
    bool preserveExistingAtoms = true;            ///< 기존 atom 유지 여부.
};

} // namespace build::domain

