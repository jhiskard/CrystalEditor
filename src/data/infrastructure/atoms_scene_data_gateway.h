/**
 * @file atoms_scene_data_gateway.h
 * @brief Data feature port를 legacy AtomsSceneRuntime singleton에 연결하는 adapter를 선언한다.
 */
#pragma once

#include "../application/data_atoms_gateway.h"

class AtomsSceneRuntime;

namespace data::infrastructure {

/**
 * @brief Phase 8 Data feature와 AtomsSceneRuntime 사이의 compatibility gateway.
 *
 * @details legacy enum 변환, ChargeDensityWindow pointer 접근, viewer window render wrapper 호출을
 * 이 infrastructure 경계에 모아 App/ModelTree/Toolbar가 legacy concrete API를 직접 알지 않도록 한다.
 */
class AtomsSceneDataGateway final : public data::application::DataAtomsGateway {
public:
    explicit AtomsSceneDataGateway(AtomsSceneRuntime* atomsSceneRuntime = nullptr);

    void RequestDataMenu(data::domain::DataMenuRequest request) override;
    void RenderChargeDensityViewerWindow(bool* openWindow) override;
    void RenderSliceViewerWindow(bool* openWindow) override;
    void RenderMagnetizationArrowViewerWindow(bool* openWindow) override;
    void SetStructureContext(int32_t structureId) override;
    bool HasChargeDensity() const override;
    bool HasChargeDensityForStructure(int32_t structureId) const override;
    bool IsSimpleViewActive() const override;
    int32_t GetChargeDensityStructureId() const override;
    bool IsChargeDensityVisible() const override;
    void SetChargeDensityVisible(bool visible) override;
    void SyncViewTypeState() override;
    bool IsAdvancedGridVisible(int32_t meshId, bool volumeMode) override;
    void SetAdvancedGridVisible(int32_t meshId, bool volumeMode, bool visible) override;
    void SetAllAdvancedGridVisible(int32_t structureId, bool volumeMode, bool visible) override;
    void HideGridDataForStructure(int32_t structureId) override;
    std::vector<data::domain::GridVisibilityEntry> GetSimpleGridEntries() const override;
    std::vector<data::domain::GridVisibilityEntry> GetSliceGridEntries() const override;
    bool SetSimpleGridVisible(const std::string& gridName, bool visible) override;
    bool SetSliceGridVisible(const std::string& gridName, bool visible) override;
    void SetAllSimpleGridVisible(bool visible) override;
    void SetAllSliceGridVisible(bool visible) override;
    bool IsSliceVisible() const override;
    bool ActivateIsosurfaceGridByName(const std::string& gridName) override;
    bool ActivateSliceGridByName(const std::string& gridName) override;
    bool HasMagnetizationArrowData() const override;
    void SetMagnetizationArrowGroupVisible(bool visible) override;
    bool SetMagnetizationArrowEntriesVisible(
        const std::vector<uint32_t>& atomIds,
        bool visible) override;
    bool SetMagnetizationArrowEntryVisible(uint32_t atomId, bool visible) override;
    std::vector<data::domain::MagnetizationArrowEntry> GetMagnetizationArrowEntries() const override;
    std::vector<data::domain::MagnetizationArrowElementGroupEntry> GetMagnetizationArrowElementGroups() const override;
    data::domain::SimpleChargeDensityToolbarState GetSimpleToolbarState() const override;
    void UpdateSimpleAnimation() override;
    void StartSimpleAnimation(float durationSeconds) override;
    void StopSimpleAnimation() override;
    void SetSimpleLevelPercent(float percent, bool stopAnimation) override;

private:
    AtomsSceneRuntime& atomsSceneRuntime() const;

    AtomsSceneRuntime* m_atomsSceneRuntime = nullptr; ///< 테스트/지역 gateway가 사용할 optional legacy instance.
};

} // namespace data::infrastructure
