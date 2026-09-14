/**
 * @file legacy_file_loader_adapter.cpp
 * @brief file port 구현을 FileLoader::Instance() 호출로 위임한다.
 */

#include "legacy_file_loader_adapter.h"

#include "file/infrastructure/file_loader_runtime_adapter.h"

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

void LegacyFileLoaderAdapter::OpenStructureFileDialog() {
    FileLoader::Instance().OpenStructureFileBrowser();
}

void LegacyFileLoaderAdapter::RequestOpenStructureImport() {
    FileLoader::Instance().RequestOpenStructureImport();
}

void LegacyFileLoaderAdapter::HandleStructureFile(const std::string& fileName) {
    FileLoader::HandleStructureFile(fileName);
}

void LegacyFileLoaderAdapter::ExportStructure(file::domain::StructureExportFormat format) {
    FileLoader::Instance().ExportStructure(ToLegacyExportFormat(format));
}

} // namespace file::infrastructure
