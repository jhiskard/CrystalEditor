/**
 * @file structure_file_kind.h
 * @brief structure import routing 결과로 사용하는 file kind를 정의한다.
 *
 * @details Phase 5 책임 분리로 FileLoader 내부 enum을 file domain 경계로 옮긴다.
 * enum 값과 의미는 Phase 4의 `.xsf`, XSF DATAGRID_3D, CHGCAR, POSCAR/CONTCAR,
 * CIF, MOL, FDF, unknown routing 계약을 그대로 보존한다.
 */
#pragma once

namespace file::domain {

/**
 * @brief 구조 파일 자동 import에서 판별한 parser routing 대상.
 */
enum class StructureFileKind {
    XsfGrid, ///< XSF DATAGRID_3D grid import 경로.
    Chgcar,  ///< CHGCAR parser 경로.
    Xsf,     ///< 일반 XSF structure parser 경로.
    Poscar,  ///< POSCAR/CONTCAR parser 경로.
    Cif,     ///< CIF parser 경로.
    Mol,     ///< MOL parser 경로.
    Fdf,     ///< SIESTA FDF parser 경로.
    Unknown  ///< 지원하지 않는 format으로 import failure popup 대상.
};

} // namespace file::domain
