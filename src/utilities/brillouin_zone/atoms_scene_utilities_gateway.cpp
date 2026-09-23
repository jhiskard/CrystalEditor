/**
 * @file atoms_scene_utilities_gateway.cpp
 * @brief Utilities legacy AtomsSceneRuntime gateway 구현.
 */
#include "atoms_scene_utilities_gateway.h"

#include "../../atoms/infrastructure/atoms_scene_runtime.h"
#include "../../atoms/infrastructure/cell_manager.h"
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

AtomsSceneUtilitiesGateway::AtomsSceneUtilitiesGateway(
    AtomsSceneRuntime* atomsSceneRuntime)
    : m_atomsSceneRuntime(atomsSceneRuntime) {}

AtomsSceneRuntime& AtomsSceneUtilitiesGateway::atomsSceneRuntime() const {
    return m_atomsSceneRuntime != nullptr ? *m_atomsSceneRuntime : AtomsSceneRuntime::Instance();
}

void AtomsSceneUtilitiesGateway::RequestBrillouinZoneSection() {
    atomsSceneRuntime().RequestBuilderSection(
        AtomsSceneRuntime::BuilderSectionRequest::BrillouinZone);
}

void AtomsSceneUtilitiesGateway::RenderBrillouinZonePlotWindow(bool* openWindow) {
    atomsSceneRuntime().RenderBrillouinZonePlotWindow(openWindow);
}

void AtomsSceneUtilitiesGateway::RenderLatticePlaneWindow(bool* openWindow) {
    atomsSceneRuntime().RenderLatticePlaneWindow(openWindow);
}

bool AtomsSceneUtilitiesGateway::EnterBrillouinZoneSceneMode(
    const utilities::brillouin_zone::BrillouinZoneOptions& options,
    std::string& outErrorMessage) {
    // Phase 10 계약 보존: facade/service 호출 순서는 유지하고 BZ scene/camera side effect만
    // controller port로 위임한다. AtomsSceneRuntime은 더 이상 BZ scene controller를 소유하지 않는다.
    return Controller().EnterSceneMode(*this, options, outErrorMessage);
}

void AtomsSceneUtilitiesGateway::ExitBrillouinZoneSceneMode() {
    Controller().ExitSceneMode(*this);
}

bool AtomsSceneUtilitiesGateway::IsBrillouinZoneModeActive() const {
    return atomsSceneRuntime().IsBZPlotMode();
}

bool AtomsSceneUtilitiesGateway::GetCurrentCellMatrix(double outCell[3][3]) const {
    float cell[3][3] {};
    atoms::domain::getCellMatrix(cell);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            outCell[i][j] = static_cast<double>(cell[i][j]);
        }
    }
    return true;
}

void AtomsSceneUtilitiesGateway::ResetViewAfterVisibleDataSuppression() {
    VtkViewer::Instance().ResetView();
}

bool AtomsSceneUtilitiesGateway::GetCurrentCellInfo(
    utilities::brillouin_zone::BrillouinZoneCellInfo& outCellInfo) const {
    if (!::cellInfo.hasCell) {
        return false;
    }

    // Phase 10 계약 보존: domain controller에는 VTK/AtomsSceneRuntime concrete를 넘기지 않고,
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

bool AtomsSceneUtilitiesGateway::IsUnitCellVisible() const {
    return atoms::domain::isCellVisible();
}

void AtomsSceneUtilitiesGateway::SetAtomAndBondGroupsVisible(bool visible) {
    AtomsSceneRuntime& atoms = atomsSceneRuntime();
    if (!atoms.m_vtkRenderer) {
        return;
    }
    atoms.m_vtkRenderer->setAllAtomGroupsVisible(visible);
    atoms.m_vtkRenderer->setAllBondGroupsVisible(visible);
}

void AtomsSceneUtilitiesGateway::SetUnitCellVisible(bool visible) {
    AtomsSceneRuntime& atoms = atomsSceneRuntime();
    if (atoms.m_vtkRenderer) {
        atoms.m_vtkRenderer->setUnitCellVisible(visible);
    }
}

bool AtomsSceneUtilitiesGateway::CaptureCameraState(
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

void AtomsSceneUtilitiesGateway::RestoreCameraState(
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

void AtomsSceneUtilitiesGateway::CreateBrillouinZonePlot(
    const utilities::brillouin_zone::BZVerticesResult& bzData,
    const utilities::brillouin_zone::BrillouinZoneCellInfo& cellInfo,
    const std::string& path,
    int npoints,
    bool showVectors,
    bool showLabels) {
    PlotSession().CreateComplete(bzData, cellInfo, path, npoints, showVectors, showLabels);
}

void AtomsSceneUtilitiesGateway::SetBrillouinZonePlotVisible(bool visible) {
    PlotSession().SetVisible(visible);
}

void AtomsSceneUtilitiesGateway::ClearBrillouinZonePlot() {
    PlotSession().Clear();
}

void AtomsSceneUtilitiesGateway::FitViewToVisibleProps() {
    VtkViewer::Instance().FitViewToVisibleProps();
}

void AtomsSceneUtilitiesGateway::RequestRender() {
    VtkViewer::Instance().RequestRender();
}

int32_t AtomsSceneUtilitiesGateway::TargetStructureIdForBrillouinZoneSuppression() const {
    const AtomsSceneRuntime& atoms = atomsSceneRuntime();
    return atoms.m_ChargeDensityStructureId >= 0
        ? atoms.m_ChargeDensityStructureId
        : atoms.m_CurrentStructureId;
}

bool AtomsSceneUtilitiesGateway::IsChargeDensityGridDataVisibleForStructure(
    int32_t structureId) const {
    return atomsSceneRuntime().isChargeDensityGridDataVisibleForStructure(structureId);
}

void AtomsSceneUtilitiesGateway::SetChargeDensityGridDataSuppressedForBZ(
    int32_t structureId,
    bool suppressed) {
    atomsSceneRuntime().setChargeDensityGridDataSuppressedForBZ(structureId, suppressed);
}

void AtomsSceneUtilitiesGateway::SetMeasurementVisibilitySuppressedForBZ(
    bool suppressed) {
    atomsSceneRuntime().setMeasurementVisibilitySuppressedByBZ(suppressed);
}

void AtomsSceneUtilitiesGateway::SetLatticePlaneSuppressedForBZ(bool suppressed) {
    atomsSceneRuntime().setLatticePlaneSuppressedByBZ(suppressed);
}

} // namespace utilities::infrastructure
