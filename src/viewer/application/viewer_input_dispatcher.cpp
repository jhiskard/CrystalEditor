/**
 * @file viewer_input_dispatcher.cpp
 * @brief Viewer input dispatcher를 현재 feature action facade에 연결한다.
 */
#include "viewer_input_dispatcher.h"

#include "../../measurement/application/measurement_actions.h"

namespace viewer::application {

bool ViewerInputDispatcher::IsFeaturePickModeActive() {
    return measurement::application::MeasurementActions::IsAnyModeActive();
}

bool ViewerInputDispatcher::IsFeatureDragSelectionEnabled() {
    return measurement::application::MeasurementActions::IsDragSelectionEnabled();
}

void ViewerInputDispatcher::HandleFeaturePick(
    const viewer::domain::PickingResult& pick) {
    measurement::application::MeasurementActions::HandlePick(pick);
}

void ViewerInputDispatcher::HandleFeatureEmptyClick() {
    measurement::application::MeasurementActions::HandleEmptyClick();
}

void ViewerInputDispatcher::HandleFeatureDragSelection(
    const viewer::domain::ScreenRect& rect) {
    measurement::application::MeasurementActions::HandleDragSelectionInScreenRect(rect);
}

void ViewerInputDispatcher::RenderFeatureModeOverlay() {
    measurement::application::MeasurementActions::RenderModeOverlay();
}

} // namespace viewer::application
