/**
 * @file edit_atoms_gateway.h
 * @brief Edit application layer가 legacy atom scene에 접근하기 위한 port를 선언한다.
 */
#pragma once

#include "../domain/edit_section.h"

namespace edit::application {

/**
 * @brief Edit feature가 필요로 하는 legacy scene/editor 작업 port.
 *
 * @details Phase 6 책임 분리: Edit application/service는 AtomsSceneRuntime singleton과 concrete UI를
 * 직접 include하지 않고 이 gateway만 통해 section request, window render, apply 작업을 위임한다.
 */
class EditAtomsGateway {
public:
    virtual ~EditAtomsGateway() = default;

    /**
     * @brief Edit menu section request를 legacy editor state에 전달한다.
     */
    virtual void RequestSection(edit::domain::EditSection section) = 0;

    /**
     * @brief Created Atoms 단독 window 렌더링을 위임한다.
     */
    virtual void RenderCreatedAtomsWindow(bool* openWindow) = 0;

    /**
     * @brief Bonds Management 단독 window 렌더링을 위임한다.
     */
    virtual void RenderBondsManagementWindow(bool* openWindow) = 0;

    /**
     * @brief Cell Information 단독 window 렌더링을 위임한다.
     */
    virtual void RenderCellInformationWindow(bool* openWindow) = 0;

    /**
     * @brief atom 편집 적용 요청을 legacy editor에 전달한다.
     */
    virtual void ApplyAtomChanges() = 0;

    /**
     * @brief cell matrix 편집 적용 요청을 legacy editor에 전달한다.
     */
    virtual void ApplyCellChanges() = 0;
};

} // namespace edit::application
