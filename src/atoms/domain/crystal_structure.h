/**
 * @file crystal_structure.h
 * @brief 14개 Bravais lattice type과 lattice parameter 기반 cell 생성 API를 선언한다.
 *
 * @details CrystalStructureGenerator는 BravaisLatticeUI에서 선택한 lattice type과
 * BravaisParameters를 cell matrix와 기본 fractional atom position으로 변환한다. 실제 unit cell actor
 * 생성과 atom 등록은 AtomsSceneRuntime이 담당하며, 이 파일은 결정학 metadata와 수학 변환만 제공한다.
 *
 * @warning BravaisLatticeType의 값 순서는 BravaisLatticeUI의 parameter 배열 index와 직접 연결된다.
 * type을 추가하거나 순서를 바꾸면 CrystalSystemMapper, BravaisLatticeUI, special point/default path
 * 지원 여부를 함께 확인해야 한다.
 */
#pragma once

#include <array>
#include <vector>
#include <string>

namespace atoms {
namespace domain {

/**
 * @brief CrystalViewer가 지원하는 14개 Bravais lattice type.
 *
 * @details enum 정수 값은 UI combo index와 동일하게 사용된다. 기존 저장값이나 UI 배열과의 호환을
 * 위해 재정렬하지 말고 새 lattice를 추가할 경우 관련 UI/mapper 배열을 같이 확장해야 한다.
 */
enum class BravaisLatticeType {
    SIMPLE_CUBIC = 0,              ///< Simple cubic (SC).
    BODY_CENTERED_CUBIC = 1,       ///< Body-centered cubic (BCC).
    FACE_CENTERED_CUBIC = 2,       ///< Face-centered cubic (FCC).
    SIMPLE_TETRAGONAL = 3,         ///< Simple tetragonal (ST).
    BODY_CENTERED_TETRAGONAL = 4,  ///< Body-centered tetragonal (BCT).
    SIMPLE_ORTHORHOMBIC = 5,       ///< Simple orthorhombic (SO).
    BODY_CENTERED_ORTHORHOMBIC = 6, ///< Body-centered orthorhombic (BCO).
    FACE_CENTERED_ORTHORHOMBIC = 7, ///< Face-centered orthorhombic (FCO).
    BASE_CENTERED_ORTHORHOMBIC = 8, ///< Base-centered orthorhombic (BCO/C).
    SIMPLE_MONOCLINIC = 9,         ///< Simple monoclinic (SM).
    BASE_CENTERED_MONOCLINIC = 10, ///< Base-centered monoclinic (BCM).
    TRICLINIC = 11,                ///< Triclinic.
    RHOMBOHEDRAL = 12,             ///< Rhombohedral/trigonal.
    HEXAGONAL = 13                 ///< Hexagonal.
};

/**
 * @brief Bravais lattice vector 생성을 위한 길이/각도 parameter.
 *
 * @details a/b/c는 lattice vector 길이이며, alpha/beta/gamma는 degree 단위 각도이다.
 * UI에서는 lattice type별 제약 조건에 맞춰 일부 값만 편집 가능하게 노출한다.
 */
struct BravaisParameters {
    float a = 1.0f;      ///< Lattice constant a in angstrom.
    float b = 1.0f;      ///< Lattice constant b in angstrom.
    float c = 1.0f;      ///< Lattice constant c in angstrom.
    float alpha = 90.0f; ///< Angle alpha in degrees.
    float beta = 90.0f;  ///< Angle beta in degrees.
    float gamma = 90.0f; ///< Angle gamma in degrees.
};

/**
 * @brief Bravais lattice type에서 cell matrix와 기본 atom 위치 metadata를 생성하는 utility.
 *
 * @details 모든 함수는 static이며 외부 상태를 소유하지 않는다. centered lattice는 conventional cell의
 * 추가 원자 위치를 반환하지 않고 primitive vector로 변환하는 정책을 사용한다.
 */
class CrystalStructureGenerator {
public:
    /**
     * @brief Bravais lattice type과 parameter에서 primitive lattice vector matrix를 생성한다.
     *
     * @param[in] type Bravais lattice type.
     * @param[in] params lattice 길이와 각도 parameter.
     * @param[out] cellMatrix 생성된 3x3 cell matrix.
     *
     * @details 출력 행렬은 row-vector 형식이다.
     * `cellMatrix[row][col]`은 `row`번째 lattice vector의 `col`번째 Cartesian 성분이다.
     * centered cubic/tetragonal/orthorhombic/monoclinic type은 conventional cell이 아니라 primitive
     * vector set으로 변환된다.
     *
     * @warning gamma가 0 또는 180도에 가까운 simple/triclinic 계열 입력은 sin(gamma) 분모가 작아질
     * 수 있다. UI parameter validation을 변경할 때 이 경로를 함께 확인해야 한다.
     */
    static void generateLatticeVectors(
        BravaisLatticeType type,
        const BravaisParameters& params,
        float cellMatrix[3][3]
    );

    /**
     * @brief primitive cell 기준 기본 fractional atom position을 생성한다.
     *
     * @param[in] type Bravais lattice type.
     * @return fractional atom position 목록.
     *
     * @details 현재 구현은 centered lattice도 primitive vector로 변환하므로 원점 하나만 반환한다.
     * conventional cell 원자 basis를 표시하려면 이 정책과 AtomsSceneRuntime::setBravaisLattice() 흐름을
     * 함께 바꿔야 한다.
     */
    static std::vector<std::array<float, 3>> generateAtomPositions(
        BravaisLatticeType type
    );

    /**
     * @brief lattice type에 대한 설명 문자열을 반환한다.
     *
     * @param[in] type Bravais lattice type.
     * @return UI 설명용 영문 문자열.
     */
    static const char* getLatticeDescription(BravaisLatticeType type);

    /**
     * @brief lattice type의 UI 표시 이름을 반환한다.
     *
     * @param[in] type Bravais lattice type.
     * @return 예: "Simple Cubic (SC)".
     */
    static const char* getLatticeName(BravaisLatticeType type);

    /**
     * @brief lattice type이 속한 crystal system 이름을 반환한다.
     *
     * @param[in] type Bravais lattice type.
     * @return 예: "Cubic", "Tetragonal". 알 수 없는 값이면 "Unknown".
     */
    static const char* getCrystalSystemName(BravaisLatticeType type);

    /**
     * @brief lattice type별 parameter 제약 조건 문자열을 반환한다.
     *
     * @param[in] type Bravais lattice type.
     * @return UI 표시용 제약 조건 문자열. 알 수 없는 값이면 빈 문자열.
     */
    static const char* getLatticeConstraints(BravaisLatticeType type);

private:
    /**
     * @brief degree 단위 각도를 radian으로 변환한다.
     *
     * @param[in] degrees degree 단위 각도.
     * @return radian 단위 각도.
     */
    static constexpr float degToRad(float degrees) {
        return degrees * 3.14159265358979323846f / 180.0f;
    }
};

} // namespace domain
} // namespace atoms
