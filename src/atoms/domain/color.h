/**
 * @file color.h
 * @brief Atoms domain/infrastructure에서 ImGui 없이 공유하는 RGBA 색상 타입을 정의한다.
 *
 * @details Color4f는 ElementDatabase의 Jmol 기본색, AtomInfo/BondInfo renderer group 색상,
 * VTKRenderer 입력 색상처럼 UI toolkit에 묶이면 안 되는 계층에서 사용된다. ImGui 변환과
 * contrast 계산은 ui::widgets::ui_color_utils.h가 담당한다.
 *
 * @warning 이 타입은 값을 clamp하지 않는다. renderer 또는 UI 변환 경로에서 필요에 따라
 * 0.0f~1.0f 범위로 보정해야 한다.
 */
#pragma once
#include <cstdint>

namespace atoms::domain {

/**
 * @brief UI 독립적인 normalized RGBA 색상 값.
 *
 * @details r/g/b/a 성분은 관례적으로 0.0f~1.0f 범위를 사용한다. 구조체 자체는 단순 값 타입이며
 * VTK, ImGui, OpenGL resource를 소유하지 않는다. domain layer에서는 ImVec4 대신 이 타입을
 * 저장하고, UI 또는 renderer adapter가 각 toolkit 색상 타입으로 변환한다.
 */
struct Color4f {
    float r = 0.f; ///< Red channel. Normalized 0.0f~1.0f 값을 기대한다.
    float g = 0.f; ///< Green channel. Normalized 0.0f~1.0f 값을 기대한다.
    float b = 0.f; ///< Blue channel. Normalized 0.0f~1.0f 값을 기대한다.
    float a = 1.f; ///< Alpha channel. 기본값은 완전 불투명이다.

    /**
     * @brief black, opaque 기본 색상으로 초기화한다.
     */
    constexpr Color4f() = default;

    /**
     * @brief 각 RGBA 성분을 지정해 색상 값을 생성한다.
     *
     * @param[in] r_ red channel.
     * @param[in] g_ green channel.
     * @param[in] b_ blue channel.
     * @param[in] a_ alpha channel. 생략하면 1.0f이다.
     *
     * @note 입력 값은 그대로 저장되며 clamp하지 않는다.
     */
    constexpr Color4f(float r_, float g_, float b_, float a_ = 1.f) : r(r_), g(g_), b(b_), a(a_) {}
};

} // namespace atoms::domain
