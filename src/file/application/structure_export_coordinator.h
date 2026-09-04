/**
 * @file structure_export_coordinator.h
 * @brief structure export/integrate use case coordinator를 선언한다.
 *
 * @details FileLoader는 legacy facade로 남고, 단일 structure 선택, export data 수집,
 * formatter 호출, host bridge 위임은 이 application service가 담당한다.
 */
#pragma once

#include "../domain/export_request.h"

#include <cstdint>
#include <string>

namespace file::application {

/**
 * @brief export/integrate 실행 결과.
 */
struct StructureExportResult {
    bool warningShown = false; ///< true이면 호출자가 warning popup state를 열어야 한다.
    std::string warningText;   ///< popup 본문 메시지.
};

/**
 * @brief export 대상 단일 structure 선택값.
 */
struct StructureSelection {
    int32_t id = -1;
    std::string name;
};

struct ExportData;

/**
 * @brief Structure export use case가 scene snapshot을 얻기 위한 port.
 */
class StructureExportSceneGateway {
public:
    virtual ~StructureExportSceneGateway() = default;

    virtual bool ResolveSingleStructure(StructureSelection& out) const = 0;
    virtual bool CollectExportData(const StructureSelection& selection, ExportData& out) const = 0;
};

/**
 * @brief 현재 scene의 단일 structure를 text export 또는 integrate host bridge로 전달한다.
 */
class StructureExportCoordinator {
public:
    /**
     * @brief XSF/CIF/MOL export를 수행하고 host 저장 bridge로 전달한다.
     */
    static StructureExportResult ExportStructure(
        file::domain::ExportRequest request,
        const StructureExportSceneGateway& sceneGateway);

    /**
     * @brief XSF text를 생성해 `/api/integrate-xsf` host bridge로 전달한다.
     */
    static StructureExportResult IntegrateXsf(
        const StructureExportSceneGateway& sceneGateway);
};

} // namespace file::application
