/**
 * @file edit_section.h
 * @brief Edit 메뉴가 열 수 있는 기능 section 식별자를 선언한다.
 */
#pragma once

namespace edit::domain {

/**
 * @brief Edit feature의 사용자 진입 section.
 */
enum class EditSection {
    Atoms, ///< `Atoms` menu와 Created Atoms section.
    Bonds, ///< `Bonds` menu와 Bonds Management section.
    Cell,  ///< `Cell` menu와 Cell Information section.
};

} // namespace edit::domain

