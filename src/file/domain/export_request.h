/**
 * @file export_request.h
 * @brief structure export application service 요청 값을 정의한다.
 *
 * @details Phase 5 책임 분리 후에도 public menu label과 legacy FileLoader::ExportFormat
 * 이름은 유지된다. application 경계 안에서는 domain StructureExportFormat만 사용한다.
 */
#pragma once

#include "structure_export_format.h"

namespace file::domain {

/**
 * @brief 단일 structure text export 요청.
 */
struct ExportRequest {
    StructureExportFormat format = StructureExportFormat::Xsf; ///< 생성할 text format.
};

} // namespace file::domain
