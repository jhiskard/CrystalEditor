/**
 * @file atoms/infrastructure/bond_renderer.h
 * @brief bond domain group data를 VTKRenderer의 결합 group pipeline 갱신으로 위임하는 facade를 선언한다.
 *
 * @details BondRenderer는 domain::BondGroupInfo에 모인 두 색상 결합 segment transform/color 목록을
 * VTKRenderer::updateBondGroup() 호출 형태로 전달하는 얇은 infrastructure adapter이다.
 * 결합 생성 판단, transform 계산, VTK actor/pipeline 생성은 각각 domain layer와 VTKRenderer가 담당한다.
 *
 * @warning m_vtkRenderer가 nullptr이면 renderer 위임 함수는 아무 작업도 하지 않는다.
 * 호출자는 renderer 재설정 시 setRenderer()를 통해 유효한 VTKRenderer를 다시 연결해야 한다.
 */
#pragma once

#include <string>

namespace atoms {
namespace domain {
struct BondGroupInfo;
} // namespace domain

namespace infrastructure {

class VTKRenderer;

/**
 * @brief 결합 group rendering 요청을 VTKRenderer로 전달하는 facade.
 *
 * @details AtomsSceneRuntime/domain 계층은 BondRenderer를 통해 결합 group key와 BondGroupInfo만 전달하고,
 * 실제 두 색상 cylinder actor 구성, mapper/appender 갱신, VtkViewer actor 등록은 VTKRenderer가 수행한다.
 * 이 클래스는 renderer 소유권을 갖지 않으며 pointer binding과 null guard만 담당한다.
 *
 * @note CP2 전환 과정에서 기존 VTKRenderer 결합 렌더링 경로를 유지하기 위한 얇은 wrapper이다.
 */
class BondRenderer {
public:
    /**
     * @brief VTKRenderer binding을 받아 BondRenderer를 생성한다.
     *
     * @param[in] renderer 위임 대상 VTKRenderer. nullptr이면 이후 public 동작은 no-op이다.
     */
    explicit BondRenderer(VTKRenderer* renderer);

    /**
     * @brief 위임 대상 VTKRenderer pointer를 교체한다.
     *
     * @param[in] renderer 새 위임 대상. nullptr을 전달하면 결합 렌더링 호출은 무시된다.
     * @post m_vtkRenderer가 renderer로 갱신된다.
     */
    void setRenderer(VTKRenderer* renderer);

    /**
     * @brief 결합 type key에 대응하는 VTKRenderer bond group pipeline 초기화를 요청한다.
     *
     * @param[in] key domain::BondGroupInfo와 VTKRenderer가 공유하는 결합 group key.
     * @param[in] radius 결합 cylinder base radius.
     *
     * @post renderer가 유효하면 VTKRenderer::initializeBondGroup()으로 위임된다.
     */
    void initializeBondGroup(const std::string& key, float radius);

    /**
     * @brief domain 결합 group 데이터를 VTKRenderer의 두 색상 segment actor에 반영한다.
     *
     * @param[in] key 갱신할 결합 group key.
     * @param[in] group transforms1/transforms2와 colors1/colors2를 담은 domain 결합 group 정보.
     *
     * @post renderer가 유효하면 group의 transform/color vector가 VTKRenderer::updateBondGroup()으로 전달된다.
     * @warning transforms1, transforms2, colors1, colors2 크기 일관성은 VTKRenderer::updateBondGroup()의
     * 검증 경로와 함께 유지되어야 한다.
     */
    void updateBondGroup(const std::string& key, const atoms::domain::BondGroupInfo& group);

    /**
     * @brief 모든 결합 group pipeline 제거를 VTKRenderer에 요청한다.
     *
     * @post renderer가 유효하면 VTKRenderer::clearAllBondGroups()가 호출된다.
     */
    void clearAllBondGroups();

private:
    /// @name Renderer binding
    /// @{
    VTKRenderer* m_vtkRenderer = nullptr; ///< 결합 VTK actor/pipeline 갱신을 위임할 non-owning renderer pointer.
    /// @}
};

} // namespace infrastructure
} // namespace atoms
