/**
 * @file structure_export_format.h
 * @brief 지원하는 structure export format을 정의한다.
 *
 * @details application service가 legacy FileLoader::ExportFormat enum에
 * 직접 의존하지 않도록 하는 domain enum이다. legacy enum 변환은 infrastructure가
 * 담당한다.
 */
#pragma once

namespace file::domain {

enum class StructureExportFormat {
    Xsf,
    Cif,
    Mol
};

} // namespace file::domain
