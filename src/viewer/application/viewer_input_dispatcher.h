/**
 * @file viewer_input_dispatcher.h
 * @brief Viewer input event를 feature action으로 전달하는 dispatcher를 선언한다.
 *
 * @details Phase 10 책임 분리: `VtkViewer` event loop는 feature action을 직접
 * include/call하지 않고 이 dispatcher로 picking DTO와 drag DTO만 전달한다.
 */
#pragma once

#include "../../common/picking_result.h"
#include "../../common/screen_rect.h"

namespace viewer::application {

/**
 * @brief Viewer input event를 현재 feature handler로 route한다.
 */
class ViewerInputDispatcher {
public:
    /// 현재 viewer pick event를 가로챌 feature mode가 활성화되어 있는지 반환한다.
    static bool IsFeaturePickModeActive();
    /// 현재 feature mode가 drag selection을 요구하는지 반환한다.
    static bool IsFeatureDragSelectionEnabled();
    /// Viewer pick 결과를 현재 feature handler로 전달한다.
    static void HandleFeaturePick(const viewer::domain::PickingResult& pick);
    /// 빈 pick 결과를 현재 feature handler로 전달한다.
    static void HandleFeatureEmptyClick();
    /// Viewer drag selection rectangle을 현재 feature handler로 전달한다.
    static void HandleFeatureDragSelection(const viewer::domain::ScreenRect& rect);
    /// 현재 feature mode overlay를 렌더링한다.
    static void RenderFeatureModeOverlay();
};

} // namespace viewer::application
