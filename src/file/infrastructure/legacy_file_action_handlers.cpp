/**
 * @file legacy_file_action_handlers.cpp
 * @brief FileActions를 legacy FileLoader compatibility facade에 연결한다.
 */
#include "legacy_file_action_handlers.h"

#include "../application/file_actions.h"
#include "file/infrastructure/file_loader_runtime_adapter.h"

#include <utility>

namespace file::infrastructure {
namespace {

FileLoader::ExportFormat ToLegacyExportFormat(file::domain::StructureExportFormat format) {
    switch (format) {
    case file::domain::StructureExportFormat::Xsf:
        return FileLoader::ExportFormat::XSF;
    case file::domain::StructureExportFormat::Cif:
        return FileLoader::ExportFormat::CIF;
    case file::domain::StructureExportFormat::Mol:
        return FileLoader::ExportFormat::MOL;
    }

    return FileLoader::ExportFormat::XSF;
}

} // namespace

void InstallLegacyFileActionHandlers() {
    file::application::FileActionHandlers handlers;
    handlers.requestOpenStructureImport = []() {
        FileLoader::Instance().RequestOpenStructureImport();
    };
    handlers.exportStructure = [](file::domain::StructureExportFormat format) {
        FileLoader::Instance().ExportStructure(ToLegacyExportFormat(format));
    };
    handlers.integrateXsf = []() {
        FileLoader::Instance().IntegrateXSF();
    };
    handlers.renderFileDialogs = []() {
        FileLoader::Instance().RenderXsfGridImportPopups();
        FileLoader::Instance().RenderExportWarningPopup();
    };
    file::application::FileActions::Configure(std::move(handlers));
}

} // namespace file::infrastructure

namespace file::application {

void InstallDefaultFileActionHandlers() {
    file::infrastructure::InstallLegacyFileActionHandlers();
}

} // namespace file::application
