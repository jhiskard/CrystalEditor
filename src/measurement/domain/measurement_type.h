/**
 * @file measurement_type.h
 * @brief 저장된 measurement item의 domain type을 선언한다.
 */
#pragma once

namespace measurement::domain {

/**
 * @brief measurement list, visibility, 삭제 분기에 사용하는 종류.
 */
enum class MeasurementType {
    Distance = 0,
    Angle = 1,
    Dihedral = 2,
    GeometricCenter = 3,
    CenterOfMass = 4
};

/**
 * @brief ModelTree와 결과 문서에서 사용하는 보존 label을 반환한다.
 */
const char* MeasurementTypeLabel(MeasurementType type);

} // namespace measurement::domain

