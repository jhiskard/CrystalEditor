/**
 * @file structure_import_service.h
 * @brief structure import application service port를 선언한다.
 *
 * @details Phase 2에서는 legacy FileLoader가 routing, parsing, popup state
 * 관리를 계속 수행한다. 이 interface는 이후 분리를 위한 use case 진입점을
 * 먼저 고정한다.
 */
#pragma once

#include <string>

namespace file::application {

class IStructureImportService {
public:
    virtual ~IStructureImportService() = default;

    virtual void RequestOpenStructureImport() = 0;
    virtual void HandleStructureFile(const std::string& fileName) = 0;
};

} // namespace file::application
