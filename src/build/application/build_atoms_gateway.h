/**
 * @file build_atoms_gateway.h
 * @brief Build application layer가 atom scene에 접근하기 위한 port를 선언한다.
 *
 * @details Phase 6 책임 분리: Build application/service는 AtomsSceneRuntime singleton을 직접 include하지
 * 않고 이 gateway를 통해 menu section, window render, atom 생성, Bravais lattice 적용을 위임한다.
 */
#pragma once

#include "../domain/bravais_lattice_command.h"
#include "../domain/build_section.h"
#include "../../atoms/domain/color.h"

namespace build::application {

/**
 * @brief Build feature가 필요로 하는 legacy scene/editor 작업 port.
 */
class BuildAtomsGateway {
public:
    virtual ~BuildAtomsGateway() = default;

    /**
     * @brief Build menu section request를 legacy scene에 전달한다.
     */
    virtual void RequestSection(build::domain::BuildSection section) = 0;

    /**
     * @brief Periodic Table 단독 window 렌더링을 위임한다.
     */
    virtual void RenderPeriodicTableWindow(bool* openWindow) = 0;

    /**
     * @brief Crystal Templates 단독 window 렌더링을 위임한다.
     */
    virtual void RenderCrystalTemplatesWindow(bool* openWindow) = 0;

    /**
     * @brief unit cell 존재 여부를 조회한다.
     */
    virtual bool HasUnitCell() const = 0;

    /**
     * @brief atom 생성 요청을 legacy scene에 전달한다.
     */
    virtual void CreateAtom(
        const char* symbol,
        const atoms::domain::Color4f& color,
        float radius,
        const float position[3]) = 0;

    /**
     * @brief Bravais lattice 적용 요청을 legacy scene에 전달한다.
     */
    virtual void ApplyBravaisLattice(const build::domain::BravaisLatticeCommand& command) = 0;
};

} // namespace build::application

