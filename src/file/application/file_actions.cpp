/**
 * @file file_actions.cpp
 * @brief File menu action facade를 configured file action handlers에 연결한다.
 *
 * @details embind public API 이름과 FileLoader compatibility wrapper는 유지하되,
 * App/menu 경계는 이 작은 facade만 호출하도록 한다.
 */
#include "file_actions.h"

#include <utility>

namespace file::application {
namespace {

FileActionHandlers& Handlers() {
    static FileActionHandlers handlers;
    return handlers;
}

void Export(file::domain::StructureExportFormat format) {
    if (Handlers().exportStructure) {
        Handlers().exportStructure(format);
    }
}

} // namespace

void FileActions::Configure(FileActionHandlers handlers) {
    Handlers() = std::move(handlers);
}

void FileActions::OpenStructureFile() {
    if (Handlers().requestOpenStructureImport) {
        Handlers().requestOpenStructureImport();
    }
}

void FileActions::ExportXsf() {
    Export(file::domain::StructureExportFormat::Xsf);
}

void FileActions::ExportCif() {
    Export(file::domain::StructureExportFormat::Cif);
}

void FileActions::ExportMol() {
    Export(file::domain::StructureExportFormat::Mol);
}

void FileActions::IntegrateXsf() {
    if (Handlers().integrateXsf) {
        Handlers().integrateXsf();
    }
}

void FileActions::RenderFileDialogs() {
    if (Handlers().renderFileDialogs) {
        Handlers().renderFileDialogs();
    }
}

} // namespace file::application
