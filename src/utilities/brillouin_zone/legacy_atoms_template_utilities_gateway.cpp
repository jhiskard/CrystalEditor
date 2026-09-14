/**
 * @file legacy_atoms_template_utilities_gateway.cpp
 * @brief Utilities legacy AtomsTemplate gateway 구현.
 */
#include "legacy_atoms_template_utilities_gateway.h"

#include "../../atoms/atoms_template.h"
#include "../../atoms/domain/cell_manager.h"
#include "vtk_viewer_runtime_adapter.h"
#include "vtk_brillouin_zone_plot_session.h"

#include <vtkCamera.h>

namespace utilities::infrastructure {
namespace {

utilities::application::BrillouinZoneController& Controller() {
    static utilities::application::BrillouinZoneController controller;
    return controller;
}

VtkBrillouinZonePlotSession& PlotSession() {
    static VtkBrillouinZonePlotSession session;
    return session;
}

} // namespace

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
    // Phase 10 계약 보존: facade/service 호출 순서는 유지하고 BZ scene/camera side effect만
    // controller port로 위임한다. AtomsTemplate은 더 이상 BZ scene controller를 소유하지 않는다.
    return Controller().EnterSceneMode(*this, options, outErrorMessage);
}

void LegacyAtomsTemplateUtilitiesGateway::ExitBrillouinZoneSceneMode() {
    Controller().ExitSceneMode(*this);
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

bool LegacyAtomsTemplateUtilitiesGateway::GetCurrentCellInfo(
    utilities::brillouin_zone::BrillouinZoneCellInfo& outCellInfo) const {
    if (!::cellInfo.hasCell) {
        return false;
    }

    // Phase 10 계약 보존: domain controller에는 VTK/AtomsTemplate concrete를 넘기지 않고,
    // 현재 legacy cell snapshot만 값 객체로 복사한다.
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            outCellInfo.cell[i][j] = static_cast<double>(::cellInfo.matrix[i][j]);
            outCellInfo.reciprocalCell[i][j] =
                static_cast<double>(::cellInfo.invmatrix[j][i]);
        }
    }
    return true;
}

bool LegacyAtomsTemplateUtilitiesGateway::IsUnitCellVisible() const {
    return atoms::domain::isCellVisible();
}

void LegacyAtomsTemplateUtilitiesGateway::SetAtomAndBondGroupsVisible(bool visible) {
    AtomsTemplate& atoms = atomsTemplate();
    if (!atoms.m_vtkRenderer) {
        return;
    }
    atoms.m_vtkRenderer->setAllAtomGroupsVisible(visible);
    atoms.m_vtkRenderer->setAllBondGroupsVisible(visible);
}

void LegacyAtomsTemplateUtilitiesGateway::SetUnitCellVisible(bool visible) {
    AtomsTemplate& atoms = atomsTemplate();
    if (atoms.m_vtkRenderer) {
        atoms.m_vtkRenderer->setUnitCellVisible(visible);
    }
}

bool LegacyAtomsTemplateUtilitiesGateway::CaptureCameraState(
    viewer::domain::CameraState& outState) const {
    vtkCamera* camera = VtkViewer::Instance().GetActiveCamera();
    if (camera == nullptr) {
        outState.valid = false;
        return false;
    }

    double position[3] {};
    double focalPoint[3] {};
    double viewUp[3] {};
    double clippingRange[2] {};
    camera->GetPosition(position);
    camera->GetFocalPoint(focalPoint);
    camera->GetViewUp(viewUp);
    camera->GetClippingRange(clippingRange);

    outState.position = {position[0], position[1], position[2]};
    outState.focalPoint = {focalPoint[0], focalPoint[1], focalPoint[2]};
    outState.viewUp = {viewUp[0], viewUp[1], viewUp[2]};
    outState.clippingRange = {clippingRange[0], clippingRange[1]};
    outState.parallelScale = camera->GetParallelScale();
    outState.parallelProjection = camera->GetParallelProjection() != 0;
    outState.valid = true;
    return true;
}

void LegacyAtomsTemplateUtilitiesGateway::RestoreCameraState(
    const viewer::domain::CameraState& state) {
    if (!state.valid) {
        return;
    }

    vtkCamera* camera = VtkViewer::Instance().GetActiveCamera();
    if (camera == nullptr) {
        return;
    }

    camera->SetPosition(state.position[0], state.position[1], state.position[2]);
    camera->SetFocalPoint(state.focalPoint[0], state.focalPoint[1], state.focalPoint[2]);
    camera->SetViewUp(state.viewUp[0], state.viewUp[1], state.viewUp[2]);
    camera->SetClippingRange(state.clippingRange[0], state.clippingRange[1]);
    camera->SetParallelScale(state.parallelScale);
    camera->SetParallelProjection(state.parallelProjection ? 1 : 0);
}

void LegacyAtomsTemplateUtilitiesGateway::CreateBrillouinZonePlot(
    const utilities::brillouin_zone::BZVerticesResult& bzData,
    const utilities::brillouin_zone::BrillouinZoneCellInfo& cellInfo,
    const std::string& path,
    int npoints,
    bool showVectors,
    bool showLabels) {
    PlotSession().CreateComplete(bzData, cellInfo, path, npoints, showVectors, showLabels);
}

void LegacyAtomsTemplateUtilitiesGateway::SetBrillouinZonePlotVisible(bool visible) {
    PlotSession().SetVisible(visible);
}

void LegacyAtomsTemplateUtilitiesGateway::ClearBrillouinZonePlot() {
    PlotSession().Clear();
}

void LegacyAtomsTemplateUtilitiesGateway::FitViewToVisibleProps() {
    VtkViewer::Instance().FitViewToVisibleProps();
}

void LegacyAtomsTemplateUtilitiesGateway::RequestRender() {
    VtkViewer::Instance().RequestRender();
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
