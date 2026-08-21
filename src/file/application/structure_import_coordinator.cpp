/**
 * @file structure_import_coordinator.cpp
 * @brief structure import request/handle/routing coordinator를 구현한다.
 */
#include "structure_import_coordinator.h"

#include "file_format_registry.h"
#include "../../config/log_config.h"

namespace file::application {

void StructureImportCoordinator::RequestOpenStructureImport(StructureImportRuntime runtime) {
    runtime.replaceSceneOnNextStructureImport = false;
    runtime.deferredStructureFileName.clear();

    if (runtime.hasSceneData && !runtime.hasSceneData()) {
        if (runtime.openStructureDialog) {
            runtime.openStructureDialog();
        }
        return;
    }

    runtime.showStructureReplacePopup = true;
}

void StructureImportCoordinator::HandleStructureFile(
    StructureImportRuntime runtime,
    file::domain::ImportRequest request) {
    if (!runtime.replaceSceneOnNextStructureImport &&
        runtime.hasSceneData &&
        runtime.hasSceneData()) {
        runtime.deferredStructureFileName = request.fileName;
        runtime.showStructureReplacePopup = true;
        if (runtime.showProgressPopup) {
            runtime.showProgressPopup(false);
        }
        return;
    }

    if (runtime.replaceSceneOnNextStructureImport) {
        if (runtime.beginReplaceTransaction) {
            runtime.beginReplaceTransaction();
        }
        runtime.replaceSceneOnNextStructureImport = false;
    }

    if (runtime.processStructureFile) {
        runtime.processStructureFile(request.fileName);
    }
}

void StructureImportCoordinator::RouteStructureFile(
    const std::string& fileName,
    const std::string& filePath,
    StructureImportRoutingHandlers handlers) {
    using file::domain::StructureFileKind;

    try {
        const StructureFileKind kind = DetectStructureFileKind(filePath, fileName);

        switch (kind) {
        case StructureFileKind::XsfGrid:
            SPDLOG_INFO("Detected DATAGRID_3D in structure file: {}", fileName);
            if (handlers.processXsfGrid) {
                handlers.processXsfGrid();
            }
            return;
        case StructureFileKind::Chgcar:
            SPDLOG_INFO("Detected CHGCAR structure file: {}", fileName);
            if (handlers.processChgcar) {
                handlers.processChgcar();
            }
            return;
        case StructureFileKind::Xsf:
            SPDLOG_INFO("Detected XSF structure file: {}", fileName);
            if (handlers.processXsf) {
                handlers.processXsf();
            }
            return;
        case StructureFileKind::Poscar:
            SPDLOG_INFO("Detected POSCAR/CONTCAR structure file: {}", fileName);
            if (handlers.processPoscar) {
                handlers.processPoscar();
            }
            return;
        case StructureFileKind::Cif:
            SPDLOG_INFO("Detected CIF structure file: {}", fileName);
            if (handlers.processCif) {
                handlers.processCif();
            }
            return;
        case StructureFileKind::Mol:
            SPDLOG_INFO("Detected MOL structure file: {}", fileName);
            if (handlers.processMol) {
                handlers.processMol();
            }
            return;
        case StructureFileKind::Fdf:
            SPDLOG_INFO("Detected FDF structure file: {}", fileName);
            if (handlers.processFdf) {
                handlers.processFdf();
            }
            return;
        case StructureFileKind::Unknown:
            break;
        }

        if (handlers.reportError) {
            handlers.reportError({
                "Import Structure Failed",
                "Unsupported structure file format. Expected XSF, XSF DATAGRID_3D, CHGCAR, POSCAR, CONTCAR, CIF, MOL, or FDF.",
                filePath
            });
        }
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error routing structure file {}: {}", fileName, e.what());
        if (handlers.reportError) {
            handlers.reportError({
                "Import Structure Failed",
                e.what(),
                filePath
            });
        }
    } catch (...) {
        SPDLOG_ERROR("Unknown error routing structure file {}", fileName);
        if (handlers.reportError) {
            handlers.reportError({
                "Import Structure Failed",
                "Unexpected error while routing the selected structure file.",
                filePath
            });
        }
    }
}

} // namespace file::application
