/**
 * @file structure_export_service.h
 * @brief structure export application service port를 선언한다.
 *
 * @details legacy FileLoader type으로의 export format 변환은 infrastructure에
 * 둔다. application interface는 file domain enum에만 의존하게 유지한다.
 */
#pragma once

#include "../domain/structure_export_format.h"

namespace file::application {

class IStructureExportService {
public:
    virtual ~IStructureExportService() = default;

    virtual void ExportStructure(file::domain::StructureExportFormat format) = 0;
};

} // namespace file::application
