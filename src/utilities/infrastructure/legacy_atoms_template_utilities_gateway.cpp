/**
 * @file legacy_atoms_template_utilities_gateway.cpp
 * @brief Utilities legacy AtomsTemplate gateway 구현.
 */
#include "legacy_atoms_template_utilities_gateway.h"

#include "../../atoms/atoms_template.h"
#include "../../atoms/domain/cell_manager.h"
#include "../../vtk_viewer.h"

namespace utilities::infrastructure {

LegacyAtomsTemplateUtilitiesGateway::LegacyAtomsTemplateUtilitiesGateway(
    AtomsTemplate* atomsTemplate)
    : m_atomsTemplate(atomsTemplate) {}

AtomsTemplate& LegacyAtomsTemplateUtilitiesGateway::atomsTemplate() const {
    return m_atomsTemplate != nullptr ? *m_atomsTemplate : AtomsTemplate::Instance();
}

void LegacyAtomsTemplateUtilitiesGateway::RequestBrillouinZoneSection() {
    atomsTemplate().RequestBuilderSection(
        AtomsTemplate::BuilderSectionRequest::BrillouinZone);
}

void LegacyAtomsTemplateUtilitiesGateway::RenderBrillouinZonePlotWindow(bool* openWindow) {
    atomsTemplate().RenderBrillouinZonePlotWindow(openWindow);
}

bool LegacyAtomsTemplateUtilitiesGateway::EnterBrillouinZoneSceneMode(
    const utilities::brillouin_zone::BrillouinZoneOptions& options,
    std::string& outErrorMessage) {
    return atomsTemplate().EnterBrillouinZoneSceneMode(options, outErrorMessage);
}

void LegacyAtomsTemplateUtilitiesGateway::ExitBrillouinZoneSceneMode() {
    atomsTemplate().ExitBrillouinZoneSceneMode();
}

bool LegacyAtomsTemplateUtilitiesGateway::IsBrillouinZoneModeActive() const {
    return atomsTemplate().IsBZPlotMode();
}

bool LegacyAtomsTemplateUtilitiesGateway::GetCurrentCellMatrix(double outCell[3][3]) const {
    float cell[3][3] {};
    atoms::domain::getCellMatrix(cell);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            outCell[i][j] = static_cast<double>(cell[i][j]);
        }
    }
    return true;
}

void LegacyAtomsTemplateUtilitiesGateway::ResetViewAfterVisibleDataSuppression() {
    VtkViewer::Instance().ResetView();
}

int32_t LegacyAtomsTemplateUtilitiesGateway::TargetStructureIdForBrillouinZoneSuppression() const {
    const AtomsTemplate& atoms = atomsTemplate();
    return atoms.m_ChargeDensityStructureId >= 0
        ? atoms.m_ChargeDensityStructureId
        : atoms.m_CurrentStructureId;
}

bool LegacyAtomsTemplateUtilitiesGateway::IsChargeDensityGridDataVisibleForStructure(
    int32_t structureId) const {
    return atomsTemplate().isChargeDensityGridDataVisibleForStructure(structureId);
}

void LegacyAtomsTemplateUtilitiesGateway::SetChargeDensityGridDataSuppressedForBZ(
    int32_t structureId,
    bool suppressed) {
    atomsTemplate().setChargeDensityGridDataSuppressedForBZ(structureId, suppressed);
}

void LegacyAtomsTemplateUtilitiesGateway::SetMeasurementVisibilitySuppressedForBZ(
    bool suppressed) {
    atomsTemplate().setMeasurementVisibilitySuppressedByBZ(suppressed);
}

} // namespace utilities::infrastructure
