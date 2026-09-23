/**
 * @file focus_service.cpp
 * @brief FocusService의 title mapping과 focus retry state 계산을 구현한다.
 */

#include "focus_service.h"

#include "../../ui/icons/FontAwesome6.h"

namespace windows::application {

void FocusService::Request(FocusRequestState& state, FocusTarget target) {
    state.target = target;
    state.passesRemaining = 2;
}

void FocusService::Clear(FocusRequestState& state) {
    state.target = FocusTarget::None;
    state.passesRemaining = 0;
}

const char* FocusService::WindowTitle(windows::domain::WindowId id) {
    using windows::domain::WindowId;

    switch (id) {
    case WindowId::Viewer:
        return ICON_FA6_DISPLAY "  Viewer";
    case WindowId::ModelTree:
        return ICON_FA6_FOLDER_TREE "  Model Tree";
    case WindowId::PeriodicTable:
        return "Periodic Table";
    case WindowId::CrystalTemplates:
        return "Crystal Templates";
    case WindowId::BrillouinZonePlot:
        return "Brillouin Zone Plot";
    case WindowId::LatticePlane:
        return "Lattice Plane";
    case WindowId::CreatedAtoms:
        return "Created Atoms";
    case WindowId::BondsManagement:
        return "Bonds Management";
    case WindowId::CellInformation:
        return "Cell Information";
    case WindowId::ChargeDensityViewer:
        return "Charge Density Viewer";
    case WindowId::SliceViewer:
        return "2D Slice Viewer";
    case WindowId::MagnetizationArrowViewer:
        return "Magnetization Arrow Viewer";
    }
    return "";
}

const char* FocusService::WindowTitle(FocusTarget target) {
    using windows::domain::WindowId;

    switch (target) {
    case FocusTarget::ModelTree:
        return WindowTitle(WindowId::ModelTree);
    case FocusTarget::PeriodicTable:
        return WindowTitle(WindowId::PeriodicTable);
    case FocusTarget::CrystalTemplates:
        return WindowTitle(WindowId::CrystalTemplates);
    case FocusTarget::BrillouinZonePlot:
        return WindowTitle(WindowId::BrillouinZonePlot);
    case FocusTarget::LatticePlane:
        return WindowTitle(WindowId::LatticePlane);
    case FocusTarget::CreatedAtoms:
        return WindowTitle(WindowId::CreatedAtoms);
    case FocusTarget::BondsManagement:
        return WindowTitle(WindowId::BondsManagement);
    case FocusTarget::CellInformation:
        return WindowTitle(WindowId::CellInformation);
    case FocusTarget::ChargeDensityViewer:
        return WindowTitle(WindowId::ChargeDensityViewer);
    case FocusTarget::SliceViewer:
        return WindowTitle(WindowId::SliceViewer);
    case FocusTarget::MagnetizationArrowViewer:
        return WindowTitle(WindowId::MagnetizationArrowViewer);
    case FocusTarget::None:
        break;
    }
    return nullptr;
}

bool FocusService::IsTargetVisible(
    FocusTarget target,
    const windows::domain::WindowState& windowState) {
    using windows::domain::WindowId;

    switch (target) {
    case FocusTarget::ModelTree:
        return windowState.IsVisible(WindowId::ModelTree);
    case FocusTarget::PeriodicTable:
        return windowState.IsVisible(WindowId::PeriodicTable);
    case FocusTarget::CrystalTemplates:
        return windowState.IsVisible(WindowId::CrystalTemplates);
    case FocusTarget::BrillouinZonePlot:
        return windowState.IsVisible(WindowId::BrillouinZonePlot);
    case FocusTarget::LatticePlane:
        return windowState.IsVisible(WindowId::LatticePlane);
    case FocusTarget::CreatedAtoms:
        return windowState.IsVisible(WindowId::CreatedAtoms);
    case FocusTarget::BondsManagement:
        return windowState.IsVisible(WindowId::BondsManagement);
    case FocusTarget::CellInformation:
        return windowState.IsVisible(WindowId::CellInformation);
    case FocusTarget::ChargeDensityViewer:
        return windowState.IsVisible(WindowId::ChargeDensityViewer);
    case FocusTarget::SliceViewer:
        return windowState.IsVisible(WindowId::SliceViewer);
    case FocusTarget::MagnetizationArrowViewer:
        return windowState.IsVisible(WindowId::MagnetizationArrowViewer);
    case FocusTarget::None:
        break;
    }
    return false;
}

const char* FocusService::ConsumePendingFocusTarget(
    FocusRequestState& state,
    const windows::domain::WindowState& windowState) {
    if (state.target == FocusTarget::None || state.passesRemaining <= 0) {
        return nullptr;
    }

    const char* targetWindowName = nullptr;
    if (IsTargetVisible(state.target, windowState)) {
        targetWindowName = WindowTitle(state.target);
    }

    if (targetWindowName != nullptr) {
        --state.passesRemaining;
    }
    else {
        state.passesRemaining = 0;
    }

    if (state.passesRemaining <= 0) {
        state.target = FocusTarget::None;
    }

    return targetWindowName;
}

const char* FocusService::ConsumeModelTreeFocusRequest(
    bool& requestModelTreeFocus,
    const windows::domain::WindowState& windowState) {
    if (!requestModelTreeFocus || !windowState.modelTree) {
        return nullptr;
    }

    requestModelTreeFocus = false;
    return WindowTitle(windows::domain::WindowId::ModelTree);
}

} // namespace windows::application
