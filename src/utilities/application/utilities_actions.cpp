/**
 * @file utilities_actions.cpp
 * @brief Utilities feature action facade 구현.
 */
#include "utilities_actions.h"

#include "brillouin_zone_service.h"
#include "utilities_gateway_factory.h"
#include "utilities_window_controller.h"

namespace utilities::application {
namespace {

BrillouinZoneSceneGateway& SceneGateway() {
    return DefaultBrillouinZoneSceneGateway();
}

BrillouinZoneVisibilityGateway& VisibilityGateway() {
    return DefaultBrillouinZoneVisibilityGateway();
}

UtilitiesSceneGateway& UtilityGateway() {
    return DefaultUtilitiesSceneGateway();
}

} // namespace

void UtilitiesActions::OpenUtilitiesMenu(
    windows::domain::WindowState& windows,
    const FocusRequester& requestFocus,
    utilities::domain::UtilitiesMenuRequest request) {
    switch (request) {
    case utilities::domain::UtilitiesMenuRequest::BrillouinZone:
        windows.brillouinZonePlot = true;
        if (requestFocus) {
            requestFocus(windows::application::FocusTarget::BrillouinZonePlot);
        }
        BrillouinZoneService::RequestPanel(SceneGateway());
        return;
    case utilities::domain::UtilitiesMenuRequest::LatticePlane:
        windows.latticePlane = true;
        if (requestFocus) {
            requestFocus(windows::application::FocusTarget::LatticePlane);
        }
        return;
    }
}

void UtilitiesActions::RenderBrillouinZonePlotWindow(bool* openWindow) {
    UtilitiesWindowController::RenderBrillouinZonePlot(SceneGateway(), openWindow);
}

void UtilitiesActions::RenderLatticePlaneWindow(bool* openWindow) {
    UtilitiesWindowController::RenderLatticePlane(UtilityGateway(), openWindow);
}

bool UtilitiesActions::EnterBrillouinZoneMode(
    const brillouin_zone::BrillouinZoneOptions& options,
    std::string& outErrorMessage) {
    return BrillouinZoneService::EnterMode(
        SceneGateway(),
        VisibilityGateway(),
        options,
        outErrorMessage);
}

void UtilitiesActions::ExitBrillouinZoneMode() {
    BrillouinZoneService::ExitMode(SceneGateway(), VisibilityGateway());
}

bool UtilitiesActions::IsBrillouinZoneModeActive() {
    return BrillouinZoneService::IsModeActive(SceneGateway());
}

brillouin_zone::SpecialPointTable UtilitiesActions::GetSpecialPointTable() {
    return BrillouinZoneService::BuildSpecialPointTable(SceneGateway());
}

} // namespace utilities::application
