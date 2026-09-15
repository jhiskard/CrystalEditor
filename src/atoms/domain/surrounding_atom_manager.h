/**
 * @file surrounding_atom_manager.h
 * @brief Unit cell 경계 근처 원자의 periodic image 생성/제거 workflow를 선언한다.
 *
 * @details SurroundingAtomManager는 domain container의 original atom을 검사해 boundary 표시용
 * surrounding atom과 bond를 만들고, runtime port를 통해 renderer group과 batch update system까지
 * 갱신한다. 따라서 순수 데이터 변환기가 아니라 atoms scene 표시 상태를 함께 조정하는 manager이다.
 *
 * @warning 주변 원자 알고리즘을 변경할 때는 `createdAtoms`, `surroundingAtoms`,
 *          `createdBonds`, `surroundingBonds`, visibility flag, batch update, bond 재생성
 *          흐름을 함께 확인해야 한다.
 */
#pragma once

#include "atom_domain_runtime_port.h"

namespace atoms::domain {

/**
 * @brief Boundary atom 표시를 위한 surrounding atom 생성과 cleanup을 담당한다.
 *
 * 원본 atom의 fractional 좌표가 cell 경계 threshold 안에 있으면 필요한 lattice translation을
 * 더해 periodic image atom을 만든다. 생성된 surrounding atom은 읽기/시각화용이며, 원본 atom과
 * 연결되는 bond도 별도로 재생성된다.
 *
 * @note 표시 상태 자체는 runtime port의 surroundings flag를 통해 조회/저장한다.
 * @warning 이 클래스는 runtime port를 통해 renderer와 batch system을 호출한다.
 */
class SurroundingAtomManager {
public:
    /**
     * @brief 상위 runtime port를 참조하는 manager를 생성한다.
     *
     * @param[in] runtime surrounding atom 생성/삭제, renderer 갱신, batch system 접근을 제공하는 port.
     *                    nullptr이면 public 동작 함수는 조용히 반환한다.
     */
    explicit SurroundingAtomManager(AtomDomainRuntimePort* runtime);

    /**
     * @brief 현재 original atom과 cell 상태를 기준으로 surrounding atom과 bond를 생성한다.
     *
     * 기존 surrounding atom이 표시 중이면 먼저 제거한 뒤, cell 경계에 가까운 original atom을 찾아
     * 필요한 ±a, ±b, ±c 및 edge/corner translation 조합으로 periodic image를 만든다.
     *
     * @pre `createdAtoms`에 original atom이 있고 unit cell이 표시/정의되어 있어야 한다.
     * @post 성공 시 runtime port의 surroundings flag가 `true`가 되고 surrounding bond가 재생성된다.
     * @throws std::exception 내부 생성/렌더러 갱신 중 예외가 발생하면 partial state를 정리한 뒤 다시 던진다.
     */
    void createSurroundingAtoms();

    /**
     * @brief surrounding atom과 surrounding bond를 제거하고 original bond만 재생성한다.
     *
     * 모든 bond group을 비운 뒤 original atom 기준으로 bond graph를 다시 만들기 때문에, boundary
     * 표시를 끌 때 original/surrounding bond가 섞여 남는 것을 방지한다.
     *
     * @post 성공 시 runtime port의 surroundings flag가 `false`가 된다.
     * @throws std::exception cleanup 중 예외가 발생하면 surrounding container를 비우고 다시 던진다.
     */
    void hideSurroundingAtoms();

    /**
     * @brief runtime port에 저장된 surrounding atom 표시 상태를 반환한다.
     *
     * @return runtime port가 있으면 `isSurroundingsVisible()` 값, 없으면 `false`.
     */
    bool isVisible() const;

    /**
     * @brief runtime port의 surrounding atom 표시 flag를 직접 설정한다.
     *
     * @param[in] visible 저장할 표시 상태.
     *
     * @note 이 함수는 flag만 설정하고 atom/bond 생성 또는 제거는 수행하지 않는다.
     */
    void setVisible(bool visible);

private:
    AtomDomainRuntimePort* m_runtime = nullptr; ///< Renderer/batch/visibility 상태 접근을 위한 port pointer.
};

} // namespace atoms::domain
