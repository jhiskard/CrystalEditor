/**
 * @file measurement_mode.h
 * @brief Measurement picking mode domain type을 선언한다.
 *
 * @details Phase 7 책임 분리: AtomsSceneRuntime에 있던 mode enum과 mode별 pick 규칙을
 * measurement domain 경계로 이동한다. UI label과 기존 menu 동작 계약은 변경하지 않는다.
 */
#pragma once

#include <cstddef>

namespace measurement::domain {

/**
 * @brief Viewer picking으로 생성할 measurement workflow 종류.
 */
enum class MeasurementMode {
    None = 0,
    Distance = 1,
    Angle = 2,
    Dihedral = 3,
    GeometricCenter = 4,
    CenterOfMass = 5
};

/**
 * @brief mode가 활성 상태이면 true를 반환한다.
 */
bool IsMeasurementModeActive(MeasurementMode mode);

/**
 * @brief Geometric Center 또는 Center of Mass mode이면 true를 반환한다.
 */
bool IsCenterMeasurementMode(MeasurementMode mode);

/**
 * @brief fixed-count measurement mode가 요구하는 pick count를 반환한다.
 *
 * @details center 계열 mode는 Apply/Enter 확정 방식이므로 0을 반환한다.
 */
std::size_t MeasurementTargetPickCount(MeasurementMode mode);

/**
 * @brief center 계열 drag rectangle selection 허용 여부를 반환한다.
 */
bool IsMeasurementDragSelectionEnabled(MeasurementMode mode);

/**
 * @brief 기존 overlay title 계약에 맞는 mode label을 반환한다.
 */
const char* MeasurementModeOverlayLabel(MeasurementMode mode);

} // namespace measurement::domain

