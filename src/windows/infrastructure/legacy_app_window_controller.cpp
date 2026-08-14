/**
 * @file legacy_app_window_controller.cpp
 * @brief window/progress port 구현을 App public wrapper 호출로 위임한다.
 */

#include "legacy_app_window_controller.h"

#include "../../app.h"

namespace windows::infrastructure {

bool LegacyAppWindowController::Show(windows::domain::WindowId id, bool show) {
    using windows::domain::WindowId;

    switch (id) {
    case WindowId::PeriodicTable:
        App::ShowAtomsTemplateWindow(show);
        return true;
    case WindowId::CreatedAtoms:
        App::ShowCrystalEditorWindow(show);
        return true;
    case WindowId::ChargeDensityViewer:
        App::ShowAdvancedViewWindow(show);
        return true;
    case WindowId::SliceViewer:
        App::ShowSliceViewerWindow(show);
        return true;
    case WindowId::MagnetizationArrowViewer:
        App::ShowMagnetizationArrowViewerWindow(show);
        return true;
    case WindowId::Viewer:
    case WindowId::ModelTree:
    case WindowId::CrystalTemplates:
    case WindowId::BrillouinZonePlot:
    case WindowId::BondsManagement:
    case WindowId::CellInformation:
        return false;
    }

    return false;
}

bool LegacyAppWindowController::Focus(windows::domain::WindowId id) {
    using windows::domain::WindowId;

    switch (id) {
    case WindowId::ChargeDensityViewer:
        App::FocusChargeDensityViewerWindow();
        return true;
    case WindowId::SliceViewer:
        App::FocusSliceViewerWindow();
        return true;
    case WindowId::MagnetizationArrowViewer:
        App::FocusMagnetizationArrowViewerWindow();
        return true;
    case WindowId::Viewer:
    case WindowId::ModelTree:
    case WindowId::PeriodicTable:
    case WindowId::CrystalTemplates:
    case WindowId::BrillouinZonePlot:
    case WindowId::CreatedAtoms:
    case WindowId::BondsManagement:
    case WindowId::CellInformation:
        return false;
    }

    return false;
}

void LegacyAppWindowController::SetProgressText(
    const std::string& title,
    const std::string& text) {
    App::SetProgressPopupText(title, text);
}

void LegacyAppWindowController::SetProgress(float progress) {
    App::Instance().SetProgress(progress);
}

void LegacyAppWindowController::ShowProgress(bool show) {
    App::ShowProgressPopup(show);
}

} // namespace windows::infrastructure
