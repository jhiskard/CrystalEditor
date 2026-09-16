/**
 * @file atoms_scene_data_gateway.cpp
 * @brief Data feature legacy AtomsSceneRuntime adapter 구현.
 */
#include "atoms_scene_data_gateway.h"

#include "../../atoms/infrastructure/atoms_scene_runtime.h"
#include "../../ui/data/charge_density_window.h"

#include <utility>

namespace data::infrastructure {
namespace {

AtomsSceneRuntime::DataMenuRequest ToLegacyRequest(data::domain::DataMenuRequest request) {
    using data::domain::DataMenuRequest;
    switch (request) {
    case DataMenuRequest::Isosurface:
        return AtomsSceneRuntime::DataMenuRequest::Isosurface;
    case DataMenuRequest::Surface:
        return AtomsSceneRuntime::DataMenuRequest::Surface;
    case DataMenuRequest::Volumetric:
        return AtomsSceneRuntime::DataMenuRequest::Volumetric;
    case DataMenuRequest::Plane:
        return AtomsSceneRuntime::DataMenuRequest::Plane;
    case DataMenuRequest::MagnetizationArrow:
        return AtomsSceneRuntime::DataMenuRequest::MagnetizationArrow;
    }
    return AtomsSceneRuntime::DataMenuRequest::Isosurface;
}

data::domain::GridVisibilityEntry ToDomainGridEntry(
    const ui::data::ChargeDensityWindow::SimpleGridEntry& entry) {
    return {entry.name, entry.visible};
}

data::domain::GridVisibilityEntry ToDomainGridEntry(
    const ui::data::ChargeDensityWindow::SliceGridEntry& entry) {
    return {entry.name, entry.visible};
}

data::domain::MagnetizationArrowEntry ToDomainArrowEntry(
    const ui::data::ChargeDensityWindow::MagnetizationArrowEntry& entry) {
    data::domain::MagnetizationArrowEntry result;
    result.atomId = entry.atomId;
    result.element = entry.element;
    result.label = entry.label;
    result.visible = entry.visible;
    result.isSurrounding = entry.isSurrounding;
    result.originalAtomId = entry.originalAtomId;
    return result;
}

data::domain::MagnetizationArrowTreeEntry ToDomainArrowTreeEntry(
    const ui::data::ChargeDensityWindow::MagnetizationArrowTreeEntry& entry) {
    data::domain::MagnetizationArrowTreeEntry result;
    result.original = ToDomainArrowEntry(entry.original);
    result.hasOriginalArrow = entry.hasOriginalArrow;
    result.surrounding.reserve(entry.surrounding.size());
    for (const auto& surrounding : entry.surrounding) {
        result.surrounding.push_back(ToDomainArrowEntry(surrounding));
    }
    return result;
}

} // namespace

AtomsSceneDataGateway::AtomsSceneDataGateway(AtomsSceneRuntime* atomsSceneRuntime)
    : m_atomsSceneRuntime(atomsSceneRuntime) {
}

AtomsSceneRuntime& AtomsSceneDataGateway::atomsSceneRuntime() const {
    return m_atomsSceneRuntime ? *m_atomsSceneRuntime : AtomsSceneRuntime::Instance();
}

void AtomsSceneDataGateway::RequestDataMenu(data::domain::DataMenuRequest request) {
    atomsSceneRuntime().RequestDataMenu(ToLegacyRequest(request));
}

void AtomsSceneDataGateway::RenderChargeDensityViewerWindow(bool* openWindow) {
    atomsSceneRuntime().RenderChargeDensityViewerWindow(openWindow);
}

void AtomsSceneDataGateway::RenderSliceViewerWindow(bool* openWindow) {
    atomsSceneRuntime().RenderSliceViewerWindow(openWindow);
}

void AtomsSceneDataGateway::RenderMagnetizationArrowViewerWindow(bool* openWindow) {
    atomsSceneRuntime().RenderMagnetizationArrowViewerWindow(openWindow);
}

void AtomsSceneDataGateway::SetStructureContext(int32_t structureId) {
    AtomsSceneRuntime& owner = atomsSceneRuntime();
    owner.SetCurrentStructureId(structureId);
    owner.SetChargeDensityStructureId(structureId);
}

bool AtomsSceneDataGateway::HasChargeDensity() const {
    return atomsSceneRuntime().HasChargeDensity();
}

bool AtomsSceneDataGateway::HasChargeDensityForStructure(int32_t structureId) const {
    AtomsSceneRuntime& owner = atomsSceneRuntime();
    return owner.HasChargeDensity() && owner.GetChargeDensityStructureId() == structureId;
}

bool AtomsSceneDataGateway::IsSimpleViewActive() const {
    return atomsSceneRuntime().IsChargeDensitySimpleViewActive();
}

int32_t AtomsSceneDataGateway::GetChargeDensityStructureId() const {
    return atomsSceneRuntime().GetChargeDensityStructureId();
}

bool AtomsSceneDataGateway::IsChargeDensityVisible() const {
    return atomsSceneRuntime().IsChargeDensityVisible();
}

void AtomsSceneDataGateway::SetChargeDensityVisible(bool visible) {
    atomsSceneRuntime().SetChargeDensityVisible(visible);
}

void AtomsSceneDataGateway::SyncViewTypeState() {
    atomsSceneRuntime().SyncChargeDensityViewTypeState();
}

bool AtomsSceneDataGateway::IsAdvancedGridVisible(int32_t meshId, bool volumeMode) {
    return atomsSceneRuntime().IsChargeDensityAdvancedGridVisible(meshId, volumeMode);
}

void AtomsSceneDataGateway::SetAdvancedGridVisible(
    int32_t meshId,
    bool volumeMode,
    bool visible) {
    atomsSceneRuntime().SetChargeDensityAdvancedGridVisible(meshId, volumeMode, visible);
}

void AtomsSceneDataGateway::SetAllAdvancedGridVisible(
    int32_t structureId,
    bool volumeMode,
    bool visible) {
    atomsSceneRuntime().SetAllChargeDensityAdvancedGridVisible(structureId, volumeMode, visible);
}

void AtomsSceneDataGateway::HideGridDataForStructure(int32_t structureId) {
    atomsSceneRuntime().HideChargeDensityGridDataForStructure(structureId);
}

std::vector<data::domain::GridVisibilityEntry>
AtomsSceneDataGateway::GetSimpleGridEntries() const {
    std::vector<data::domain::GridVisibilityEntry> result;
    const auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    if (!chargeDensityWindow) {
        return result;
    }
    const auto entries = chargeDensityWindow->getSimpleGridEntries();
    result.reserve(entries.size());
    for (const auto& entry : entries) {
        result.push_back(ToDomainGridEntry(entry));
    }
    return result;
}

std::vector<data::domain::GridVisibilityEntry>
AtomsSceneDataGateway::GetSliceGridEntries() const {
    std::vector<data::domain::GridVisibilityEntry> result;
    const auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    if (!chargeDensityWindow) {
        return result;
    }
    const auto entries = chargeDensityWindow->getSliceGridEntries();
    result.reserve(entries.size());
    for (const auto& entry : entries) {
        result.push_back(ToDomainGridEntry(entry));
    }
    return result;
}

bool AtomsSceneDataGateway::SetSimpleGridVisible(
    const std::string& gridName,
    bool visible) {
    auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    return chargeDensityWindow && chargeDensityWindow->setSimpleGridVisible(gridName, visible);
}

bool AtomsSceneDataGateway::SetSliceGridVisible(
    const std::string& gridName,
    bool visible) {
    auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    return chargeDensityWindow && chargeDensityWindow->setSliceGridVisible(gridName, visible);
}

void AtomsSceneDataGateway::SetAllSimpleGridVisible(bool visible) {
    if (auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow()) {
        chargeDensityWindow->setAllSimpleGridVisible(visible);
    }
}

void AtomsSceneDataGateway::SetAllSliceGridVisible(bool visible) {
    if (auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow()) {
        chargeDensityWindow->setAllSliceGridVisible(visible);
    }
}

bool AtomsSceneDataGateway::IsSliceVisible() const {
    const auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    return chargeDensityWindow && chargeDensityWindow->isSliceVisible();
}

bool AtomsSceneDataGateway::ActivateIsosurfaceGridByName(const std::string& gridName) {
    auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    return chargeDensityWindow && chargeDensityWindow->activateIsosurfaceGridByName(gridName);
}

bool AtomsSceneDataGateway::ActivateSliceGridByName(const std::string& gridName) {
    auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    return chargeDensityWindow && chargeDensityWindow->activateSliceGridByName(gridName);
}

bool AtomsSceneDataGateway::HasMagnetizationArrowData() const {
    const auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    return chargeDensityWindow && chargeDensityWindow->hasMagnetizationArrowData();
}

void AtomsSceneDataGateway::SetMagnetizationArrowGroupVisible(bool visible) {
    if (auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow()) {
        chargeDensityWindow->setMagnetizationArrowGroupVisible(visible);
    }
}

bool AtomsSceneDataGateway::SetMagnetizationArrowEntriesVisible(
    const std::vector<uint32_t>& atomIds,
    bool visible) {
    auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    return chargeDensityWindow && chargeDensityWindow->setMagnetizationArrowEntriesVisible(atomIds, visible);
}

bool AtomsSceneDataGateway::SetMagnetizationArrowEntryVisible(uint32_t atomId, bool visible) {
    auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    return chargeDensityWindow && chargeDensityWindow->setMagnetizationArrowEntryVisible(atomId, visible);
}

std::vector<data::domain::MagnetizationArrowEntry>
AtomsSceneDataGateway::GetMagnetizationArrowEntries() const {
    std::vector<data::domain::MagnetizationArrowEntry> result;
    const auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    if (!chargeDensityWindow) {
        return result;
    }
    const auto entries = chargeDensityWindow->getMagnetizationArrowEntries();
    result.reserve(entries.size());
    for (const auto& entry : entries) {
        result.push_back(ToDomainArrowEntry(entry));
    }
    return result;
}

std::vector<data::domain::MagnetizationArrowElementGroupEntry>
AtomsSceneDataGateway::GetMagnetizationArrowElementGroups() const {
    std::vector<data::domain::MagnetizationArrowElementGroupEntry> result;
    const auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow();
    if (!chargeDensityWindow) {
        return result;
    }
    const auto groups = chargeDensityWindow->getMagnetizationArrowElementGroups();
    result.reserve(groups.size());
    for (const auto& group : groups) {
        data::domain::MagnetizationArrowElementGroupEntry converted;
        converted.element = group.element;
        converted.atoms.reserve(group.atoms.size());
        for (const auto& atomEntry : group.atoms) {
            converted.atoms.push_back(ToDomainArrowTreeEntry(atomEntry));
        }
        result.push_back(std::move(converted));
    }
    return result;
}

data::domain::SimpleChargeDensityToolbarState
AtomsSceneDataGateway::GetSimpleToolbarState() const {
    data::domain::SimpleChargeDensityToolbarState state;
    AtomsSceneRuntime& owner = atomsSceneRuntime();
    state.available = owner.HasChargeDensity() && owner.IsChargeDensitySimpleViewActive();
    const auto* chargeDensityWindow = owner.chargeDensityWindow();
    if (!state.available || !chargeDensityWindow || !chargeDensityWindow->hasData()) {
        state.available = false;
        return state;
    }

    state.playing = chargeDensityWindow->isPlaying();
    state.levelPercent = chargeDensityWindow->getLevelPercent();
    return state;
}

void AtomsSceneDataGateway::UpdateSimpleAnimation() {
    if (auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow()) {
        chargeDensityWindow->updateAnimation();
    }
}

void AtomsSceneDataGateway::StartSimpleAnimation(float durationSeconds) {
    if (auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow()) {
        chargeDensityWindow->startAnimation(durationSeconds);
    }
}

void AtomsSceneDataGateway::StopSimpleAnimation() {
    if (auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow()) {
        chargeDensityWindow->stopAnimation();
    }
}

void AtomsSceneDataGateway::SetSimpleLevelPercent(float percent, bool stopAnimation) {
    if (auto* chargeDensityWindow = atomsSceneRuntime().chargeDensityWindow()) {
        chargeDensityWindow->setLevelPercent(percent, stopAnimation);
    }
}

} // namespace data::infrastructure
