/**
 * @file bond_ui.h
 * @brief Bonds Management 편집 섹션을 렌더링하는 BondUI를 선언한다.
 *
 * @details BondUI는 AtomsSceneRuntime가 소유한 결합 생성/삭제 API, bond style 값, 거리 판정
 * parameter, batch 성능 통계를 ImGui control로 노출한다. 실제 bondGroups, createdBonds,
 * surroundingBonds, VTK renderer 갱신은 parent AtomsSceneRuntime와 bond domain layer가 수행한다.
 *
 * @warning 거리 판정 parameter 변경은 전체 결합 재생성을 유발한다. boundary atom 표시 상태,
 * batch update 상태, renderer bond group pipeline 갱신 경로를 함께 확인해야 한다.
 */
#pragma once

#include <imgui.h>

class AtomsSceneRuntime;

namespace ui::edit {

/**
 * @brief Bonds Management 섹션 전용 UI class.
 *
 * @details render()는 parent 연결 상태를 확인한 뒤 결합 작업, 시각 style, 거리 생성 parameter,
 * 성능 통계 섹션을 순서대로 렌더링한다. 이 class는 parent pointer만 보관하며 결합 데이터와 VTK
 * resource를 직접 소유하지 않는다.
 */
class BondUI {
public:
    /**
     * @brief parent AtomsSceneRuntime에 연결된 bond 관리 UI를 생성한다.
     *
     * @param[in] parent bond domain 상태와 renderer update API를 제공하는 상위 객체.
     *
     * @warning parent가 nullptr이면 render()는 오류 안내만 표시하고 결합 생성/삭제/갱신 action은
     * 수행하지 않는다.
     */
    explicit BondUI(AtomsSceneRuntime* parent);

    /**
     * @brief Bonds Management UI 전체를 렌더링한다.
     *
     * @details AtomsSceneRuntime의 editor window 또는 통합 editor section에서 frame마다 호출된다.
     * 사용자의 입력은 즉시 parent API로 전달되며, 거리 parameter 변경처럼 재생성이 필요한 action은
     * batch guard 안에서 전체 bond를 다시 만든다.
     */
    void render();

private:
    /// @name Parent state bridge
    /// @{
    AtomsSceneRuntime* m_parent;  ///< bond domain 상태, renderer 갱신, batch guard에 접근하기 위한 상위 객체 포인터.
    /// @}

    /**
     * @brief 전체 결합 생성/삭제 action section을 렌더링한다.
     *
     * @details 버튼 action은 AtomsSceneRuntime::createAllBonds() 또는 clearAllBonds()로 위임한다.
     * 두 작업 모두 bondGroups와 renderer 상태를 크게 바꾸므로 batch guard를 사용한다.
     */
    void renderBondOperationsSection();

    /**
     * @brief 결합 두께와 opacity style control section을 렌더링한다.
     *
     * @details style 값 변경은 전체 bond 재생성이 아니라 기존 bond group renderer property 갱신으로
     * 반영한다.
     */
    void renderBondStyleSection();

    /**
     * @brief 결합 생성 거리 factor와 tolerance factor section을 렌더링한다.
     *
     * @details 두 parameter는 결합 판정 자체에 영향을 주므로 변경 즉시 전체 결합을 다시 생성한다.
     */
    void renderBondDistanceSection();

    /**
     * @brief bond update 성능 통계와 batch mode 안내 section을 렌더링한다.
     */
    void renderPerformanceSection();
};

} // namespace ui::edit
