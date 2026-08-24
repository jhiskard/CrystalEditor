/**
 * @file measurement_style.h
 * @brief Measurement style snapshot domain type을 선언한다.
 *
 * @details style 값은 UI control과 actor 적용 경계가 공유하는 데이터 계약이다.
 * VTK/ImGui type을 포함하지 않아 domain/application 경계에서 안전하게 사용할 수 있다.
 */
#pragma once

#include <array>

namespace measurement::domain {

/**
 * @brief distance measurement style snapshot.
 */
struct DistanceStyle {
    std::array<float, 3> lineColor { 0.133333f, 0.133333f, 0.133333f };
    float lineWidth = 2.0f;
    float labelScale = 1.0f;
};

/**
 * @brief angle measurement style snapshot.
 */
struct AngleStyle {
    std::array<float, 3> lineColor { 0.133333f, 0.133333f, 0.133333f };
    float lineWidth = 2.0f;
    float arcRadiusScale = 1.0f;
    float labelScale = 1.0f;
};

/**
 * @brief dihedral measurement style snapshot.
 */
struct DihedralStyle {
    std::array<float, 3> baseLineColor { 0.133333f, 0.133333f, 0.133333f };
    float baseLineWidth = 2.0f;
    std::array<float, 3> helperPlane1Color { 0.0f, 0.0f, 1.0f };
    float helperPlane1Opacity = 0.2f;
    std::array<float, 3> helperPlane2Color { 125.0f / 255.0f, 0.0f, 1.0f };
    float helperPlane2Opacity = 0.2f;
    float labelScale = 1.0f;
};

/**
 * @brief center measurement marker and label style snapshot.
 */
struct CenterStyle {
    std::array<float, 3> centerPlusColor { 1.0f, 0.0f, 0.0f };
    float centerPlusScale = 1.0f;
    std::array<float, 3> selectedPlusColor { 0.0f, 0.0f, 0.0f };
    float selectedPlusScale = 1.0f;
    float coordinateLabelScale = 1.0f;
};

} // namespace measurement::domain

