/**
 * @file measurement_overlay_panel.h
 * @brief Measurement mode overlay와 style controls UI renderer를 선언한다.
 */
#pragma once

#include "../../measurement/domain/measurement_mode.h"
#include "../../measurement/domain/measurement_style.h"

#include <cstddef>
#include <functional>

namespace ui::measurement {

/**
 * @brief Measurement mode overlay 렌더링 입력 상태.
 */
struct MeasurementOverlayPanelState {
    ::measurement::domain::MeasurementMode mode = ::measurement::domain::MeasurementMode::None;
    std::size_t pickedCount = 0;
    bool stylePanelExpanded = false;
};

/**
 * @brief Measurement mode overlay가 호출할 action 묶음.
 */
struct MeasurementOverlayPanelActions {
    std::function<void()> exitMode;
    std::function<void()> clearPicked;
    std::function<void()> applyPicked;
    std::function<void()> toggleStylePanel;
    std::function<void()> renderStyleOptions;
};

/**
 * @brief Measurement style controls에 전달할 허용 범위.
 */
struct MeasurementStyleBounds {
    float minLineWidth = 2.0f;
    float maxLineWidth = 18.0f;
    float minLabelScale = 1.0f;
    float maxLabelScale = 3.0f;
    float minAngleArcRadiusScale = 0.6f;
    float maxAngleArcRadiusScale = 2.0f;
    float minDihedralPlaneOpacity = 0.05f;
    float maxDihedralPlaneOpacity = 0.60f;
};

/**
 * @brief Measurement style controls가 갱신할 style reference 묶음.
 */
struct MeasurementStylePanelState {
    ::measurement::domain::MeasurementMode mode;
    ::measurement::domain::DistanceStyle& distanceStyle;
    ::measurement::domain::AngleStyle& angleStyle;
    ::measurement::domain::DihedralStyle& dihedralStyle;
    ::measurement::domain::CenterStyle& geometricCenterStyle;
    ::measurement::domain::CenterStyle& centerOfMassStyle;
    MeasurementStyleBounds bounds;
};

/**
 * @brief Measurement style controls 렌더링 결과.
 */
struct MeasurementStylePanelResult {
    bool styleChanged = false;
    bool rebuildAngleGeometry = false;
};

/**
 * @brief Measurement overlay panel renderer.
 */
class MeasurementOverlayPanel {
public:
    static void RenderModeOverlay(
        const MeasurementOverlayPanelState& state,
        const MeasurementOverlayPanelActions& actions);
    static MeasurementStylePanelResult RenderStyleControls(MeasurementStylePanelState state);
};

} // namespace ui::measurement

