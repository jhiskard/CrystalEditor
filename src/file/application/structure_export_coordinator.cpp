/**
 * @file structure_export_coordinator.cpp
 * @brief structure export/integrate use case를 구현한다.
 */
#include "structure_export_coordinator.h"

#include "structure_export_formatter.h"
#include "../infrastructure/host_export_bridge.h"
#include "../../config/log_config.h"

namespace file::application {
namespace {

constexpr const char* kExportSingleStructureWarning =
    "Export is available only when exactly one structure is loaded.";
constexpr const char* kIntegrateSingleStructureWarning =
    "Integrate requires exactly one structure to be loaded.";

StructureExportResult WarningResult(const char* text) {
    StructureExportResult result;
    result.warningShown = true;
    result.warningText = text;
    return result;
}

} // namespace

StructureExportResult StructureExportCoordinator::ExportStructure(
    file::domain::ExportRequest request,
    const StructureExportSceneGateway& sceneGateway) {
    StructureSelection selection;
    if (!sceneGateway.ResolveSingleStructure(selection)) {
        return WarningResult(kExportSingleStructureWarning);
    }
    selection.name = TrimExtension(selection.name.empty() ? "structure" : selection.name);

    ExportData data;
    if (!sceneGateway.CollectExportData(selection, data)) {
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

StructureExportResult StructureExportCoordinator::IntegrateXsf(
    const StructureExportSceneGateway& sceneGateway) {
    StructureSelection selection;
    if (!sceneGateway.ResolveSingleStructure(selection)) {
        return WarningResult(kIntegrateSingleStructureWarning);
    }
    selection.name = TrimExtension(selection.name.empty() ? "structure" : selection.name);

    ExportData data;
    if (!sceneGateway.CollectExportData(selection, data)) {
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
