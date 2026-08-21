/**
 * @file structure_export_coordinator.cpp
 * @brief structure export/integrate use case를 구현한다.
 */
#include "structure_export_coordinator.h"

#include "structure_export_formatter.h"
#include "../infrastructure/host_export_bridge.h"
#include "../../atoms/atoms_template.h"
#include "../../atoms/domain/atom_manager.h"
#include "../../atoms/domain/cell_manager.h"
#include "../../config/log_config.h"

#include <utility>

namespace file::application {
namespace {

constexpr const char* kExportSingleStructureWarning =
    "Export is available only when exactly one structure is loaded.";
constexpr const char* kIntegrateSingleStructureWarning =
    "Integrate requires exactly one structure to be loaded.";

struct StructureSelection {
    int32_t id = -1;
    std::string name;
};

StructureExportResult WarningResult(const char* text) {
    StructureExportResult result;
    result.warningShown = true;
    result.warningText = text;
    return result;
}

bool resolveSingleStructure(StructureSelection& out) {
    const AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();
    const int32_t id = atomsTemplate.GetCurrentStructureId();

    if (id < 0) {
        SPDLOG_WARN("ExportStructure: no current structure id");
        return false;
    }

    out.id = id;
    out.name = atomsTemplate.GetLoadedFileName();
    if (out.name.empty()) {
        out.name = "structure";
    }
    out.name = TrimExtension(out.name);
    return true;
}

bool collectExportData(const StructureSelection& selection, ExportData& out) {
    out.structureId = selection.id;
    out.name = selection.name;
    out.hasCell = atoms::domain::hasUnitCell();

    if (out.hasCell) {
        atoms::domain::getCellMatrix(out.cell);
    }

    for (const auto& atom : atoms::domain::createdAtoms) {
        if (atom.atomType != atoms::domain::AtomType::ORIGINAL) {
            continue;
        }
        if (out.structureId >= 0 && atom.structureId != out.structureId) {
            continue;
        }
        ExportAtom exportAtom;
        exportAtom.symbol = atom.symbol;
        exportAtom.position[0] = atom.position[0];
        exportAtom.position[1] = atom.position[1];
        exportAtom.position[2] = atom.position[2];
        out.atoms.push_back(std::move(exportAtom));
    }

    return !out.atoms.empty();
}

} // namespace

StructureExportResult StructureExportCoordinator::ExportStructure(file::domain::ExportRequest request) {
    StructureSelection selection;
    if (!resolveSingleStructure(selection)) {
        return WarningResult(kExportSingleStructureWarning);
    }

    ExportData data;
    if (!collectExportData(selection, data)) {
        return WarningResult(kExportSingleStructureWarning);
    }

    std::string content;
    std::string extension;
    switch (request.format) {
    case file::domain::StructureExportFormat::Xsf:
        content = BuildXsfContent(data);
        extension = "xsf";
        break;
    case file::domain::StructureExportFormat::Cif:
        content = BuildCifContent(data);
        extension = "cif";
        break;
    case file::domain::StructureExportFormat::Mol:
        content = BuildMolContent(data);
        extension = "mol";
        break;
    }

    if (content.empty()) {
        SPDLOG_WARN("ExportStructure: empty content");
        return {};
    }

    const std::string fileName = MakeExportFileName(data.name, extension.c_str());
    SPDLOG_INFO("ExportStructure: fileName='{}', contentSize={}", fileName, content.size());
    file::infrastructure::DownloadTextFileToHost(fileName, content);
    return {};
}

StructureExportResult StructureExportCoordinator::IntegrateXsf() {
    StructureSelection selection;
    if (!resolveSingleStructure(selection)) {
        return WarningResult(kIntegrateSingleStructureWarning);
    }

    ExportData data;
    if (!collectExportData(selection, data)) {
        return WarningResult(kIntegrateSingleStructureWarning);
    }

    const std::string content = BuildXsfContent(data);
    if (content.empty()) {
        SPDLOG_WARN("IntegrateXSF: empty content");
        return {};
    }

    const std::string fileName = MakeExportFileName(data.name, "xsf");
    SPDLOG_INFO("IntegrateXSF: fileName='{}', contentSize={}", fileName, content.size());
    file::infrastructure::PostXsfToIntegrateApi(fileName, content);
    return {};
}

} // namespace file::application
