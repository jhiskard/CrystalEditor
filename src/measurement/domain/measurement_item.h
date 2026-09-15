/**
 * @file measurement_item.h
 * @brief Measurement list UI에 전달할 domain DTO를 선언한다.
 */
#pragma once

#include "measurement_type.h"

#include <cstdint>
#include <string>

namespace measurement::domain {

/**
 * @brief ModelTree와 measurement list UI에 전달하는 measurement 요약 정보.
 */
struct MeasurementListItem {
    uint32_t id = 0; ///< measurement id. AtomsSceneRuntime 생명주기 동안 증가한다.
    MeasurementType type = MeasurementType::Distance; ///< 삭제/표시 분기에 사용할 measurement 종류.
    std::string displayName; ///< UI에 표시할 atom label 기반 이름.
    bool visible = true; ///< 사용자가 선택한 표시 상태.
};

/**
 * @brief 기존 distance 전용 UI와 호환하기 위한 measurement 요약 정보.
 */
struct DistanceMeasurementListItem {
    uint32_t id = 0; ///< distance measurement id.
    std::string displayName; ///< UI 표시 이름.
    bool visible = true; ///< 사용자가 선택한 표시 상태.
};

} // namespace measurement::domain

