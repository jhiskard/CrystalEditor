/**
 * @file file_actions.cpp
 * @brief File menu action facade를 legacy FileLoader facade에 연결한다.
 *
 * @details embind public API 이름과 FileLoader compatibility wrapper는 유지하되,
 * App/menu 경계는 이 작은 facade만 호출하도록 한다.
 */
#include "file_actions.h"

#include "../../file_loader.h"

namespace file::application {

void FileActions::OpenStructureFile() {
    FileLoader::Instance().RequestOpenStructureImport();
}

void FileActions::ExportXsf() {
    FileLoader::Instance().ExportStructure(FileLoader::ExportFormat::XSF);
}

void FileActions::ExportCif() {
    FileLoader::Instance().ExportStructure(FileLoader::ExportFormat::CIF);
}

void FileActions::ExportMol() {
    FileLoader::Instance().ExportStructure(FileLoader::ExportFormat::MOL);
}

void FileActions::IntegrateXsf() {
    FileLoader::Instance().IntegrateXSF();
}

void FileActions::RenderFileDialogs() {
    FileLoader::Instance().RenderXsfGridImportPopups();
    FileLoader::Instance().RenderExportWarningPopup();
}

} // namespace file::application
