/**
 * @file file_format_registry.h
 * @brief structure file format detector application helper를 선언한다.
 *
 * @details FileLoader의 parser 실행 순서는 유지하고, content marker와 filename 기반
 * 판별 규칙만 application registry로 분리한다.
 */
#pragma once

#include "../domain/structure_file_kind.h"

#include <string>

namespace file::application {

/**
 * @brief 파일 내용과 파일명 관례를 함께 사용해 구조 파일 format을 결정한다.
 *
 * @param[in] filePath MemFS absolute path. 예: `/CHGCAR`.
 * @param[in] fileName host/embind에서 전달된 root 기준 파일명.
 * @return Phase 4와 동일한 parser routing 대상.
 *
 * @warning XSF DATAGRID_3D content marker는 `.xsf` 확장자보다 먼저 판정해야 한다.
 */
file::domain::StructureFileKind DetectStructureFileKind(
    const std::string& filePath,
    const std::string& fileName);

} // namespace file::application
