/**
 * @file legacy_file_loader_adapter.h
 * @brief file application port를 legacy FileLoader singleton에 연결하는 adapter를 선언한다.
 *
 * @details Phase 2에서는 FileLoader를 활성 구현으로 유지하면서, 이후 재연결을
 * 위한 작은 application 쪽 호환 adapter를 먼저 노출한다.
 */
#pragma once

#include "../application/file_dialog.h"
#include "../application/structure_export_service.h"
#include "../application/structure_import_service.h"

namespace file::infrastructure {

class LegacyFileLoaderAdapter final
    : public file::application::IFileDialog
    , public file::application::IStructureImportService
    , public file::application::IStructureExportService {
public:
    void OpenStructureFileDialog() override;
    void RequestOpenStructureImport() override;
    void HandleStructureFile(const std::string& fileName) override;
    void ExportStructure(file::domain::StructureExportFormat format) override;
};

} // namespace file::infrastructure
