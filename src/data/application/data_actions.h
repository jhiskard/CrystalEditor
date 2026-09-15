/**
 * @file data_actions.h
 * @brief App/Menu/ModelTree/Toolbar가 호출하는 Data feature facade를 선언한다.
 */
#pragma once

#include "../domain/data_menu_request.h"
#include "../domain/grid_display_settings.h"
#include "../domain/magnetization_arrow_item.h"
#include "../../windows/application/focus_service.h"
#include "../../windows/domain/window_state.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace data::application {

/**
 * @brief Data menu, viewer window, tree action, toolbar action facade.
 *
 * @details Phase 8 책임 분리: 상위 UI는 legacy AtomsSceneRuntime/ChargeDensityUI의 concrete
 * enum이나 pointer를 직접 사용하지 않고 이 facade를 통한다. 내부 gateway가 기존 Data 동작 계약을 보존한다.
 */
class DataActions {
public:
    using FocusRequester = std::function<void(windows::application::FocusTarget)>;

    static void OpenDataMenu(
        windows::domain::WindowState& windows,
        const FocusRequester& requestFocus,
        data::domain::DataMenuRequest request);

    static void RenderChargeDensityViewerWindow(bool* openWindow);
    static void RenderSliceViewerWindow(bool* openWindow);
    static void RenderMagnetizationArrowViewerWindow(bool* openWindow);

    static void SetStructureContext(int32_t structureId);
    static bool HasChargeDensity();
    static bool HasChargeDensityForStructure(int32_t structureId);
    static bool IsSimpleViewActive();
    static int32_t GetChargeDensityStructureId();
    static bool IsChargeDensityVisible();
    static void SetChargeDensityVisible(bool visible);
    static void SyncViewTypeState();

    static void RequestDataMenuForStructure(
        int32_t structureId,
        data::domain::DataMenuRequest request);

    static bool IsAdvancedGridVisible(int32_t meshId, bool volumeMode);
    static void SetAdvancedGridVisible(int32_t meshId, bool volumeMode, bool visible);
    static void SetAllAdvancedGridVisible(int32_t structureId, bool volumeMode, bool visible);
    static void HideGridDataForStructure(int32_t structureId);

    static std::vector<data::domain::GridVisibilityEntry> GetSimpleGridEntries();
    static std::vector<data::domain::GridVisibilityEntry> GetSliceGridEntries();
    static bool SetSimpleGridVisible(const std::string& gridName, bool visible);
    static bool SetSliceGridVisible(const std::string& gridName, bool visible);
    static void SetAllSimpleGridVisible(bool visible);
    static void SetAllSliceGridVisible(bool visible);
    static bool IsSliceVisible();
    static bool ActivateIsosurfaceGridFromTree(int32_t structureId, const std::string& gridName);
    static bool ActivateSliceGridFromTree(int32_t structureId, const std::string& gridName);

    static bool HasMagnetizationArrowData();
    static void SetMagnetizationArrowGroupVisible(bool visible);
    static bool SetMagnetizationArrowEntriesVisible(
        const std::vector<uint32_t>& atomIds,
        bool visible);
    static bool SetMagnetizationArrowEntryVisible(uint32_t atomId, bool visible);
    static std::vector<data::domain::MagnetizationArrowEntry> GetMagnetizationArrowEntries();
    static std::vector<data::domain::MagnetizationArrowElementGroupEntry> GetMagnetizationArrowElementGroups();

    static data::domain::SimpleChargeDensityToolbarState GetSimpleToolbarState();
    static bool ShouldShowSimpleToolbarControls();
    static void UpdateSimpleAnimation();
    static void StartSimpleAnimation(float durationSeconds);
    static void StopSimpleAnimation();
    static void RestartSimpleAnimation(float durationSeconds);
    static void SetSimpleLevelPercent(float percent, bool stopAnimation);
};

} // namespace data::application
