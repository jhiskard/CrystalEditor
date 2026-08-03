/**
 * @file crystal_system.h
 * @brief Bravais 격자 유형을 7개 결정계로 분류하는 매핑 유틸리티를 선언한다.
 */
#pragma once

#include "crystal_structure.h"
#include <vector>

namespace atoms {
namespace domain {

/**
 * @brief 14개 Bravais 격자를 분류하는 7개 결정계.
 *
 * 결정계는 UI의 격자 그룹 표시와 결정학 메타데이터 조회에 사용된다.
 * 열거값은 저장 포맷으로 사용하지 않으므로 영속화가 필요하면 명시적인 문자열
 * 변환 함수를 함께 사용해야 한다.
 */
enum class CrystalSystem {
    CUBIC,        ///< 입방정계. simple/body-centered/face-centered cubic을 포함한다.
    TETRAGONAL,   ///< 정방정계. simple/body-centered tetragonal을 포함한다.
    ORTHORHOMBIC, ///< 직방정계. simple/body/face/base-centered orthorhombic을 포함한다.
    MONOCLINIC,   ///< 단사정계. simple/base-centered monoclinic을 포함한다.
    TRICLINIC,    ///< 삼사정계. triclinic 단일 격자를 포함한다.
    RHOMBOHEDRAL, ///< 삼방정계. rhombohedral 단일 격자를 포함한다.
    HEXAGONAL     ///< 육방정계. hexagonal 단일 격자를 포함한다.
};

/**
 * @brief Bravais 격자 유형과 결정계 간의 정적 매핑을 제공한다.
 *
 * @note 이 클래스는 상태를 보유하지 않는 순수 조회 유틸리티이다.
 * @warning 새 Bravais 격자 유형이 추가되면 양방향 매핑, UI 그룹,
 *          특수점/기본 경로 지원 여부를 함께 점검해야 한다.
 */
class CrystalSystemMapper {
public:
    /**
     * @brief Bravais 격자 유형에 대응하는 결정계를 반환한다.
     *
     * @param type 조회할 Bravais 격자 유형.
     * @return 해당 격자가 속한 결정계. 알 수 없는 값의 폴백은
     *         삼사정계(@ref CrystalSystem::TRICLINIC)이다.
     */
    static CrystalSystem getCrystalSystem(BravaisLatticeType type);
    
    /**
     * @brief 특정 결정계에 속하는 Bravais 격자 유형 목록을 반환한다.
     *
     * @param system 조회할 결정계.
     * @return 해당 결정계의 Bravais 격자 유형 목록. 목록 순서는 UI 표시 순서와
     *         동일하게 유지되며, 유효하지 않은 enum 값은 빈 목록을 반환한다.
     *
     * @code
     * auto cubicLattices =
     *     CrystalSystemMapper::getLatticeTypes(CrystalSystem::CUBIC);
     * @endcode
     */
    static std::vector<BravaisLatticeType> getLatticeTypes(CrystalSystem system);
    
    /**
     * @brief 결정계의 영문 표시 이름을 반환한다.
     *
     * @param system 조회할 결정계.
     * @return UI 표시에 사용할 정적 문자열. 알 수 없는 값은 `"Unknown"`을 반환한다.
     */
    static const char* getCrystalSystemName(CrystalSystem system);
    
    /**
     * @brief 결정계의 축 조건과 대표 점군 대칭 설명을 반환한다.
     *
     * @param system 조회할 결정계.
     * @return 결정학 설명을 담은 정적 문자열. 알 수 없는 값은 빈 문자열을 반환한다.
     */
    static const char* getSymmetryDescription(CrystalSystem system);
};

} // namespace domain
} // namespace atoms
