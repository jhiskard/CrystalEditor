/**
 * @file structure_import_coordinator.h
 * @brief structure import request/handle/routing coordinator를 선언한다.
 *
 * @details Phase 5 책임 분리: FileLoader가 소유한 parser thread와 apply callback은 유지하되,
 * scene replace 결정, deferred MemFS 파일 처리, format별 routing switch는 application 경계로 옮긴다.
 */
#pragma once

#include "../domain/import_error.h"
#include "../domain/import_request.h"

#include <functional>
#include <string>

namespace file::application {

/**
 * @brief FileLoader legacy state에 접근하기 위한 callback/runtime 묶음.
 */
struct StructureImportRuntime {
    bool& replaceSceneOnNextStructureImport; ///< 다음 structure import가 replace transaction인지 여부.
    bool& showStructureReplacePopup;         ///< replace confirm popup 표시 flag.
    std::string& deferredStructureFileName;  ///< 확인 전 보관한 MemFS 파일명.

    std::function<bool()> hasSceneData;          ///< 현재 scene이 비었는지 확인한다.
    std::function<void()> openStructureDialog;   ///< browser/host file dialog를 연다.
    std::function<void()> beginReplaceTransaction; ///< rollback snapshot을 시작한다.
    std::function<void(const std::string&)> processStructureFile; ///< format routing thread를 시작한다.
    std::function<void(bool)> showProgressPopup; ///< progress popup 표시 상태를 바꾼다.
};

/**
 * @brief format별 parser dispatch callback 묶음.
 */
struct StructureImportRoutingHandlers {
    std::function<void()> processXsfGrid; ///< XSF DATAGRID_3D parser 경로.
    std::function<void()> processChgcar;  ///< CHGCAR parser 경로.
    std::function<void()> processXsf;     ///< XSF parser 경로.
    std::function<void()> processPoscar;  ///< POSCAR/CONTCAR parser 경로.
    std::function<void()> processCif;     ///< CIF parser 경로.
    std::function<void()> processMol;     ///< MOL parser 경로.
    std::function<void()> processFdf;     ///< FDF parser 경로.
    std::function<void(file::domain::ImportError)> reportError; ///< routing 실패 보고 경로.
};

/**
 * @brief structure import use case 결정 흐름.
 */
class StructureImportCoordinator {
public:
    /**
     * @brief 메뉴에서 구조 파일 import를 요청했을 때 replace 확인 또는 file dialog를 결정한다.
     */
    static void RequestOpenStructureImport(StructureImportRuntime runtime);

    /**
     * @brief MemFS 파일명을 받아 replace 확인 또는 parser routing 시작을 결정한다.
     */
    static void HandleStructureFile(
        StructureImportRuntime runtime,
        file::domain::ImportRequest request);

    /**
     * @brief file kind를 판별하고 format별 parser callback으로 dispatch한다.
     */
    static void RouteStructureFile(
        const std::string& fileName,
        const std::string& filePath,
        StructureImportRoutingHandlers handlers);
};

} // namespace file::application
