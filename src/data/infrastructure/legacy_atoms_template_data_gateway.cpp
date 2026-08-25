/**
 * @file legacy_atoms_template_data_gateway.cpp
 * @brief Data feature legacy AtomsTemplate adapter 구현.
 */
#include "legacy_atoms_template_data_gateway.h"

#include "../../atoms/atoms_template.h"
#include "../../atoms/ui/charge_density_ui.h"

#include <utility>

namespace data::infrastructure {
namespace {

AtomsTemplate::DataMenuRequest ToLegacyRequest(data::domain::DataMenuRequest request) {
    using data::domain::DataMenuRequest;
    switch (request) {
    case DataMenuRequest::Isosurface:
        return AtomsTemplate::DataMenuRequest::Isosurface;
    case DataMenuRequest::Surface:
        return AtomsTemplate::DataMenuRequest::Surface;
    case DataMenuRequest::Volumetric:
        return AtomsTemplate::DataMenuRequest::Volumetric;
    case DataMenuRequest::Plane:
        return AtomsTemplate::DataMenuRequest::Plane;
    case DataMenuRequest::MagnetizationArrow:
        return AtomsTemplate::DataMenuRequest::MagnetizationArrow;
    }
    return AtomsTemplate::DataMenuRequest::Isosurface;
}

data::domain::GridVisibilityEntry ToDomainGridEntry(
    const atoms::ui::ChargeDensityUI::SimpleGridEntry& entry) {
    return {entry.name, entry.visible};
}

data::domain::GridVisibilityEntry ToDomainGridEntry(
    const atoms::ui::ChargeDensityUI::SliceGridEntry& entry) {
    return {entry.name, entry.visible};
}

data::domain::MagnetizationArrowEntry ToDomainArrowEntry(
    const atoms::ui::ChargeDensityUI::MagnetizationArrowEntry& entry) {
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
    const atoms::ui::ChargeDensityUI::MagnetizationArrowTreeEntry& entry) {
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

LegacyAtomsTemplateDataGateway::LegacyAtomsTemplateDataGateway(AtomsTemplate* atomsTemplate)
    : m_atomsTemplate(atomsTemplate) {
}

AtomsTemplate& LegacyAtomsTemplateDataGateway::atomsTemplate() const {
    return m_atomsTemplate ? *m_atomsTemplate : AtomsTemplate::Instance();
}

void LegacyAtomsTemplateDataGateway::RequestDataMenu(data::domain::DataMenuRequest request) {
    atomsTemplate().RequestDataMenu(ToLegacyRequest(request));
}

void LegacyAtomsTemplateDataGateway::RenderChargeDensityViewerWindow(bool* openWindow) {
    atomsTemplate().RenderChargeDensityViewerWindow(openWindow);
}

void LegacyAtomsTemplateDataGateway::RenderSliceViewerWindow(bool* openWindow) {
    atomsTemplate().RenderSliceViewerWindow(openWindow);
}

void LegacyAtomsTemplateDataGateway::RenderMagnetizationArrowViewerWindow(bool* openWindow) {
    atomsTemplate().RenderMagnetizationArrowViewerWindow(openWindow);
}

void LegacyAtomsTemplateDataGateway::SetStructureContext(int32_t structureId) {
    AtomsTemplate& owner = atomsTemplate();
    owner.SetCurrentStructureId(structureId);
    owner.SetChargeDensityStructureId(structureId);
}

bool LegacyAtomsTemplateDataGateway::HasChargeDensity() const {
    return atomsTemplate().HasChargeDensity();
}

bool LegacyAtomsTemplateDataGateway::HasChargeDensityForStructure(int32_t structureId) const {
    AtomsTemplate& owner = atomsTemplate();
    return owner.HasChargeDensity() && owner.GetChargeDensityStructureId() == structureId;
}

bool LegacyAtomsTemplateDataGateway::IsSimpleViewActive() const {
    return atomsTemplate().IsChargeDensitySimpleViewActive();
}

int32_t LegacyAtomsTemplateDataGateway::GetChargeDensityStructureId() const {
    return atomsTemplate().GetChargeDensityStructureId();
}

bool LegacyAtomsTemplateDataGateway::IsChargeDensityVisible() const {
    return atomsTemplate().IsChargeDensityVisible();
}

void LegacyAtomsTemplateDataGateway::SetChargeDensityVisible(bool visible) {
    atomsTemplate().SetChargeDensityVisible(visible);
}

void LegacyAtomsTemplateDataGateway::SyncViewTypeState() {
    atomsTemplate().SyncChargeDensityViewTypeState();
}

bool LegacyAtomsTemplateDataGateway::IsAdvancedGridVisible(int32_t meshId, bool volumeMode) {
    return atomsTemplate().IsChargeDensityAdvancedGridVisible(meshId, volumeMode);
}

void LegacyAtomsTemplateDataGateway::SetAdvancedGridVisible(
    int32_t meshId,
    bool volumeMode,
    bool visible) {
    atomsTemplate().SetChargeDensityAdvancedGridVisible(meshId, volumeMode, visible);
}

void LegacyAtomsTemplateDataGateway::SetAllAdvancedGridVisible(
    int32_t structureId,
    bool volumeMode,
    bool visible) {
    atomsTemplate().SetAllChargeDensityAdvancedGridVisible(structureId, volumeMode, visible);
}

void LegacyAtomsTemplateDataGateway::HideGridDataForStructure(int32_t structureId) {
    atomsTemplate().HideChargeDensityGridDataForStructure(structureId);
}

std::vector<data::domain::GridVisibilityEntry>
LegacyAtomsTemplateDataGateway::GetSimpleGridEntries() const {
    std::vector<data::domain::GridVisibilityEntry> result;
    const auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    if (!chargeDensityUI) {
        return result;
    }
    const auto entries = chargeDensityUI->getSimpleGridEntries();
    result.reserve(entries.size());
    for (const auto& entry : entries) {
        result.push_back(ToDomainGridEntry(entry));
    }
    return result;
}

std::vector<data::domain::GridVisibilityEntry>
LegacyAtomsTemplateDataGateway::GetSliceGridEntries() const {
    std::vector<data::domain::GridVisibilityEntry> result;
    const auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    if (!chargeDensityUI) {
        return result;
    }
    const auto entries = chargeDensityUI->getSliceGridEntries();
    result.reserve(entries.size());
    for (const auto& entry : entries) {
        result.push_back(ToDomainGridEntry(entry));
    }
    return result;
}

bool LegacyAtomsTemplateDataGateway::SetSimpleGridVisible(
    const std::string& gridName,
    bool visible) {
    auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    return chargeDensityUI && chargeDensityUI->setSimpleGridVisible(gridName, visible);
}

bool LegacyAtomsTemplateDataGateway::SetSliceGridVisible(
    const std::string& gridName,
    bool visible) {
    auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    return chargeDensityUI && chargeDensityUI->setSliceGridVisible(gridName, visible);
}

void LegacyAtomsTemplateDataGateway::SetAllSimpleGridVisible(bool visible) {
    if (auto* chargeDensityUI = atomsTemplate().chargeDensityUI()) {
        chargeDensityUI->setAllSimpleGridVisible(visible);
    }
}

void LegacyAtomsTemplateDataGateway::SetAllSliceGridVisible(bool visible) {
    if (auto* chargeDensityUI = atomsTemplate().chargeDensityUI()) {
        chargeDensityUI->setAllSliceGridVisible(visible);
    }
}

bool LegacyAtomsTemplateDataGateway::IsSliceVisible() const {
    const auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    return chargeDensityUI && chargeDensityUI->isSliceVisible();
}

bool LegacyAtomsTemplateDataGateway::ActivateIsosurfaceGridByName(const std::string& gridName) {
    auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    return chargeDensityUI && chargeDensityUI->activateIsosurfaceGridByName(gridName);
}

bool LegacyAtomsTemplateDataGateway::ActivateSliceGridByName(const std::string& gridName) {
    auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    return chargeDensityUI && chargeDensityUI->activateSliceGridByName(gridName);
}

bool LegacyAtomsTemplateDataGateway::HasMagnetizationArrowData() const {
    const auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    return chargeDensityUI && chargeDensityUI->hasMagnetizationArrowData();
}

void LegacyAtomsTemplateDataGateway::SetMagnetizationArrowGroupVisible(bool visible) {
    if (auto* chargeDensityUI = atomsTemplate().chargeDensityUI()) {
        chargeDensityUI->setMagnetizationArrowGroupVisible(visible);
    }
}

bool LegacyAtomsTemplateDataGateway::SetMagnetizationArrowEntriesVisible(
    const std::vector<uint32_t>& atomIds,
    bool visible) {
    auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    return chargeDensityUI && chargeDensityUI->setMagnetizationArrowEntriesVisible(atomIds, visible);
}

bool LegacyAtomsTemplateDataGateway::SetMagnetizationArrowEntryVisible(uint32_t atomId, bool visible) {
    auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    return chargeDensityUI && chargeDensityUI->setMagnetizationArrowEntryVisible(atomId, visible);
}

std::vector<data::domain::MagnetizationArrowEntry>
LegacyAtomsTemplateDataGateway::GetMagnetizationArrowEntries() const {
    std::vector<data::domain::MagnetizationArrowEntry> result;
    const auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    if (!chargeDensityUI) {
        return result;
    }
    const auto entries = chargeDensityUI->getMagnetizationArrowEntries();
    result.reserve(entries.size());
    for (const auto& entry : entries) {
        result.push_back(ToDomainArrowEntry(entry));
    }
    return result;
}

std::vector<data::domain::MagnetizationArrowElementGroupEntry>
LegacyAtomsTemplateDataGateway::GetMagnetizationArrowElementGroups() const {
    std::vector<data::domain::MagnetizationArrowElementGroupEntry> result;
    const auto* chargeDensityUI = atomsTemplate().chargeDensityUI();
    if (!chargeDensityUI) {
        return result;
    }
    const auto groups = chargeDensityUI->getMagnetizationArrowElementGroups();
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
LegacyAtomsTemplateDataGateway::GetSimpleToolbarState() const {
    data::domain::SimpleChargeDensityToolbarState state;
    AtomsTemplate& owner = atomsTemplate();
    state.available = owner.HasChargeDensity() && owner.IsChargeDensitySimpleViewActive();
    const auto* chargeDensityUI = owner.chargeDensityUI();
    if (!state.available || !chargeDensityUI || !chargeDensityUI->hasData()) {
        state.available = false;
        return state;
    }

    state.playing = chargeDensityUI->isPlaying();
    state.levelPercent = chargeDensityUI->getLevelPercent();
    return state;
}

void LegacyAtomsTemplateDataGateway::UpdateSimpleAnimation() {
    if (auto* chargeDensityUI = atomsTemplate().chargeDensityUI()) {
        chargeDensityUI->updateAnimation();
    }
}

void LegacyAtomsTemplateDataGateway::StartSimpleAnimation(float durationSeconds) {
    if (auto* chargeDensityUI = atomsTemplate().chargeDensityUI()) {
        chargeDensityUI->startAnimation(durationSeconds);
    }
}

void LegacyAtomsTemplateDataGateway::StopSimpleAnimation() {
    if (auto* chargeDensityUI = atomsTemplate().chargeDensityUI()) {
        chargeDensityUI->stopAnimation();
    }
}

void LegacyAtomsTemplateDataGateway::SetSimpleLevelPercent(float percent, bool stopAnimation) {
    if (auto* chargeDensityUI = atomsTemplate().chargeDensityUI()) {
        chargeDensityUI->setLevelPercent(percent, stopAnimation);
    }
}

} // namespace data::infrastructure
