/**
 * @file brillouin_zone_visibility_gateway.h
 * @brief BZ mode 진입/종료 중 cross-feature visibility suppression port를 선언한다.
 */
#pragma once

#include <cstdint>

namespace utilities::application {

/**
 * @brief Data/Measurement visibility suppress와 restore를 감싸는 gateway.
 *
 * @details Phase 9에서 P8-DATA-06을 인계한다. BZ Plot service는 이 port를 통해
 * Data grid/volume과 Measurement actor의 기존 suppress/restore 순서를 보존한다.
 */
class BrillouinZoneVisibilityGateway {
public:
    virtual ~BrillouinZoneVisibilityGateway() = default;

    /**
     * @brief BZ mode suppression에 사용할 structure id를 반환한다.
     */
    virtual int32_t TargetStructureIdForBrillouinZoneSuppression() const = 0;

    /**
     * @brief 해당 structure에 현재 표시 중인 Data grid/volume이 있는지 반환한다.
     */
    virtual bool IsChargeDensityGridDataVisibleForStructure(int32_t structureId) const = 0;

    /**
     * @brief BZ mode용 Data grid/volume suppress 또는 restore를 적용한다.
     */
    virtual void SetChargeDensityGridDataSuppressedForBZ(
        int32_t structureId,
        bool suppressed) = 0;

    /**
     * @brief BZ mode용 Measurement actor suppress 또는 restore를 적용한다.
     */
    virtual void SetMeasurementVisibilitySuppressedForBZ(bool suppressed) = 0;

    /**
     * @brief BZ mode에서 Lattice Plane actor suppress 또는 restore를 적용한다.
     */
    virtual void SetLatticePlaneSuppressedForBZ(bool suppressed) = 0;
};

} // namespace utilities::application
