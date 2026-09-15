/**
 * @file build_section.h
 * @brief Build 메뉴가 열 수 있는 기능 section 식별자를 선언한다.
 *
 * @details Phase 6 책임 분리로 App/menu 계층은 AtomsSceneRuntime의 legacy enum 대신
 * Build feature domain enum을 사용한다. enum 값은 UI label 계약을 바꾸지 않는다.
 */
#pragma once

namespace build::domain {

/**
 * @brief Build feature의 사용자 진입 section.
 */
enum class BuildSection {
    AddAtoms,                 ///< `Add atoms` menu와 Periodic Table section.
    BravaisLatticeTemplates,  ///< `Bravais Lattice Templates` menu와 Crystal Templates section.
};

} // namespace build::domain

