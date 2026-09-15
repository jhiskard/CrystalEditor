/**
 * @file data_atoms_gateway.h
 * @brief Data application layer가 legacy atom/grid scene에 접근하기 위한 port를 선언한다.
 *
 * @details Phase 8 책임 분리: App, ModelTree, Toolbar는 AtomsSceneRuntime와 ChargeDensityUI를
 * 직접 include하지 않고 DataActions facade를 호출한다. 이 port는 기존 동작 계약을 보존하기 위해
 * legacy state host에 남아 있는 Data 작업을 infrastructure gateway로 위임한다.
 */
#pragma once

#include "../domain/data_menu_request.h"
#include "../domain/grid_display_settings.h"
#include "../domain/magnetization_arrow_item.h"

#include <cstdint>
#include <string>
#include <vector>

namespace data::application {

/**
 * @brief Data feature가 필요로 하는 legacy scene/UI 작업 port.
 */
class DataAtomsGateway {
public:
    virtual ~DataAtomsGateway() = default;

    /// Data menu request를 legacy scene state에 전달한다.
    virtual void RequestDataMenu(data::domain::DataMenuRequest request) = 0;

    /// Charge Density Viewer window 렌더링을 위임한다.
    virtual void RenderChargeDensityViewerWindow(bool* openWindow) = 0;

    /// 2D Slice Viewer window 렌더링을 위임한다.
    virtual void RenderSliceViewerWindow(bool* openWindow) = 0;

    /// Magnetization Arrow Viewer window 렌더링을 위임한다.
    virtual void RenderMagnetizationArrowViewerWindow(bool* openWindow) = 0;

    /// structure context를 Data workflow 기준으로 맞춘다.
    virtual void SetStructureContext(int32_t structureId) = 0;

    /// charge density가 로드되어 있으면 true를 반환한다.
    virtual bool HasChargeDensity() const = 0;

    /// charge density가 지정 structure에 귀속되어 있으면 true를 반환한다.
    virtual bool HasChargeDensityForStructure(int32_t structureId) const = 0;

    /// 현재 charge density view가 simple mode인지 반환한다.
    virtual bool IsSimpleViewActive() const = 0;

    /// 현재 charge density가 귀속된 structure id를 반환한다.
    virtual int32_t GetChargeDensityStructureId() const = 0;

    /// simple isosurface 표시 여부를 반환한다.
    virtual bool IsChargeDensityVisible() const = 0;

    /// simple isosurface 표시 여부를 변경한다.
    virtual void SetChargeDensityVisible(bool visible) = 0;

    /// view type에 따른 renderer visibility state를 다시 동기화한다.
    virtual void SyncViewTypeState() = 0;

    /// advanced grid visibility를 조회한다.
    virtual bool IsAdvancedGridVisible(int32_t meshId, bool volumeMode) = 0;

    /// advanced grid visibility를 변경한다.
    virtual void SetAdvancedGridVisible(int32_t meshId, bool volumeMode, bool visible) = 0;

    /// structure 하위 모든 advanced grid visibility를 변경한다.
    virtual void SetAllAdvancedGridVisible(int32_t structureId, bool volumeMode, bool visible) = 0;

    /// structure의 Data grid를 숨긴다.
    virtual void HideGridDataForStructure(int32_t structureId) = 0;

    /// simple grid visibility DTO 목록을 반환한다.
    virtual std::vector<data::domain::GridVisibilityEntry> GetSimpleGridEntries() const = 0;

    /// slice grid visibility DTO 목록을 반환한다.
    virtual std::vector<data::domain::GridVisibilityEntry> GetSliceGridEntries() const = 0;

    /// simple grid 하나의 visibility를 변경한다.
    virtual bool SetSimpleGridVisible(const std::string& gridName, bool visible) = 0;

    /// slice grid 하나의 visibility를 변경한다.
    virtual bool SetSliceGridVisible(const std::string& gridName, bool visible) = 0;

    /// 모든 simple grid visibility를 변경한다.
    virtual void SetAllSimpleGridVisible(bool visible) = 0;

    /// 모든 slice grid visibility를 변경한다.
    virtual void SetAllSliceGridVisible(bool visible) = 0;

    /// legacy slice actor 표시 flag를 반환한다.
    virtual bool IsSliceVisible() const = 0;

    /// grid 이름으로 isosurface workflow를 활성화한다.
    virtual bool ActivateIsosurfaceGridByName(const std::string& gridName) = 0;

    /// grid 이름으로 slice workflow를 활성화한다.
    virtual bool ActivateSliceGridByName(const std::string& gridName) = 0;

    /// magnetization arrow source data 존재 여부를 반환한다.
    virtual bool HasMagnetizationArrowData() const = 0;

    /// magnetization arrow 전체 group visibility를 변경한다.
    virtual void SetMagnetizationArrowGroupVisible(bool visible) = 0;

    /// atom id 목록의 magnetization arrow visibility를 변경한다.
    virtual bool SetMagnetizationArrowEntriesVisible(
        const std::vector<uint32_t>& atomIds,
        bool visible) = 0;

    /// 단일 atom magnetization arrow visibility를 변경한다.
    virtual bool SetMagnetizationArrowEntryVisible(uint32_t atomId, bool visible) = 0;

    /// magnetization arrow flat DTO 목록을 반환한다.
    virtual std::vector<data::domain::MagnetizationArrowEntry> GetMagnetizationArrowEntries() const = 0;

    /// magnetization arrow element group DTO 목록을 반환한다.
    virtual std::vector<data::domain::MagnetizationArrowElementGroupEntry> GetMagnetizationArrowElementGroups() const = 0;

    /// toolbar control을 표시할 수 있는 simple charge density 상태를 반환한다.
    virtual data::domain::SimpleChargeDensityToolbarState GetSimpleToolbarState() const = 0;

    /// toolbar animation frame update를 수행한다.
    virtual void UpdateSimpleAnimation() = 0;

    /// toolbar play action을 수행한다.
    virtual void StartSimpleAnimation(float durationSeconds) = 0;

    /// toolbar pause action을 수행한다.
    virtual void StopSimpleAnimation() = 0;

    /// toolbar level을 0.0~1.0 비율로 변경한다.
    virtual void SetSimpleLevelPercent(float percent, bool stopAnimation) = 0;
};

} // namespace data::application
