/**
 * @file atoms/infrastructure/bond_renderer.cpp
 * @brief BondRenderer의 renderer binding과 VTKRenderer 위임 호출을 구현한다.
 *
 * @details setRenderer()를 제외한 renderer 위임 함수는 m_vtkRenderer가 없으면 조용히 return하고,
 * renderer가 유효할 때만 결합 group 초기화, 갱신, 전체 clear 요청을 VTKRenderer로 전달한다. API 계약은 header에 기록하고,
 * 이 파일에는 별도 helper가 없으므로 멤버 함수별 Doxygen을 반복하지 않는다.
 */
#include "bond_renderer.h"

#include "vtk_renderer.h"
#include "atoms/infrastructure/bond_manager.h"

namespace atoms {
namespace infrastructure {

BondRenderer::BondRenderer(VTKRenderer* renderer)
    : m_vtkRenderer(renderer) {}

void BondRenderer::setRenderer(VTKRenderer* renderer) {
    m_vtkRenderer = renderer;
}

void BondRenderer::initializeBondGroup(const std::string& key, float radius) {
    if (!m_vtkRenderer) {
        return;
    }
    m_vtkRenderer->initializeBondGroup(key, radius);
}

void BondRenderer::updateBondGroup(const std::string& key, const atoms::domain::BondGroupInfo& group) {
    if (!m_vtkRenderer) {
        return;
    }
    m_vtkRenderer->updateBondGroup(key,
                                   group.transforms1,
                                   group.transforms2,
                                   group.colors1,
                                   group.colors2);
}

void BondRenderer::clearAllBondGroups() {
    if (!m_vtkRenderer) {
        return;
    }
    m_vtkRenderer->clearAllBondGroups();
}

} // namespace infrastructure
} // namespace atoms
