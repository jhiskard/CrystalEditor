/**
 * @file bond_manager.h
 * @brief Atoms domain의 bond 상태와 bond type별 renderer 입력 group을 선언한다.
 *
 * @details bond_manager는 createdBonds/surroundingBonds와 bondGroups를 기준 상태로
 * 관리한다. BondGroupInfo의 transform/color/id 배열은 BondRenderer/VTKRenderer가
 * 2-color cylinder pipeline을 갱신할 때 사용하는 입력 계약이다.
 *
 * @warning BondGroupInfo 배열 구조나 bond 생성 조건을 바꾸면 runtime port 구현체,
 * BatchUpdateSystem, BondRenderer, VTKRenderer, BondUI의 동기화 경로를 함께 확인해야 한다.
 */
#pragma once

#include "../../config/log_config.h"
#include "atoms/domain/atom_domain_runtime_port.h"
#include "atom_manager.h"
#include "atoms/domain/element_database.h"
#include "atoms/domain/color.h"

#include <string>
#include <vector>
#include <set>
#include <utility>

#include <vtkSmartPointer.h>
#include <vtkTransform.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkAppendPolyData.h>
#include <vtkMatrix4x4.h>

namespace atoms {
namespace domain {

/**
 * @brief original atom 사이의 bond와 surrounding atom이 포함된 bond를 구분한다.
 */
enum class BondType {
    ORIGINAL,   ///< original atom 사이의 기본 bond.
    SURROUNDING ///< surrounding atom이 포함된 periodic image 표시용 bond.
};

/**
 * @brief 단일 bond의 endpoint, structure, renderer group linkage를 보관한다.
 *
 * @details atom1Id/atom2Id가 현재 기준 endpoint 식별자이다. atom1Index/atom2Index는
 * legacy index 기반 경로와 UI 표시 경로를 위해 유지된다. 실제 renderer geometry는
 * BondGroupInfo의 transforms1/transforms2에 저장되고, instanceIndex가 그 위치를 가리킨다.
 */
struct BondInfo {
    // ========================================================================
    // Endpoint identity
    // ========================================================================
    int atom1Index; ///< 첫 번째 endpoint의 legacy container index.
    int atom2Index; ///< 두 번째 endpoint의 legacy container index.
    uint32_t atom1Id = 0; ///< 첫 번째 endpoint atom id.
    uint32_t atom2Id = 0; ///< 두 번째 endpoint atom id.
    
    // ========================================================================
    // Unified rendering linkage
    // ========================================================================
    uint32_t id = 0; ///< bond 고유 id.
    int32_t structureId = -1; ///< ModelTree structure id. 미배정 상태이면 -1.
    bool isInstanced = true; ///< 현재 renderer 경로는 항상 bond group instancing을 사용한다.
    std::string bondGroupKey; ///< bond type key. 예: "C-H".
    size_t instanceIndex = SIZE_MAX; ///< BondGroupInfo 배열 안의 instance index cache.
    BondType bondType = BondType::ORIGINAL; ///< original/surrounding bond 구분.
    
    // ========================================================================
    // Constructors
    // ========================================================================
    /// 기본 생성자. endpoint와 id는 호출자가 채워야 한다.
    BondInfo() = default;
    
    /**
     * @brief instancing bond metadata를 생성한다.
     *
     * @param[in] bondId bond 고유 id.
     * @param[in] idx1 첫 번째 endpoint legacy index.
     * @param[in] idx2 두 번째 endpoint legacy index.
     * @param[in] groupKey bond type group key.
     * @param[in] instIdx BondGroupInfo 배열 안의 instance index.
     * @param[in] type original/surrounding bond 구분.
     */
    BondInfo(uint32_t bondId, int idx1, int idx2, const std::string& groupKey, 
             size_t instIdx, BondType type = BondType::ORIGINAL)
        : id(bondId), atom1Index(idx1), atom2Index(idx2), isInstanced(true),
          bondGroupKey(groupKey), instanceIndex(instIdx), bondType(type) {
    }
};

/// original atom 사이의 bond 목록.
extern std::vector<atoms::domain::BondInfo> createdBonds;

/// surrounding atom이 포함된 bond 목록.
extern std::vector<atoms::domain::BondInfo> surroundingBonds;

/**
 * @brief bond type별 2-color cylinder instancing 입력 데이터.
 *
 * @details transforms1/colors1은 첫 번째 endpoint 색상 segment, transforms2/colors2는
 * 두 번째 endpoint 색상 segment를 나타낸다. 모든 배열과 bondIds는 같은 index를 공유한다.
 */
struct BondGroupInfo {
    std::string element1; ///< 첫 번째 원소 기호.
    std::string element2; ///< 두 번째 원소 기호.
    float radius; ///< legacy group radius field.

    std::string key; ///< 정렬된 bond type key. 예: "C-H".
    float baseRadius = 0.0f; ///< renderer group 초기화 기준 반지름.
    
    std::vector<vtkSmartPointer<vtkTransform>> transforms1; ///< 첫 번째 color segment transform 배열.
    std::vector<vtkSmartPointer<vtkTransform>> transforms2; ///< 두 번째 color segment transform 배열.
    std::vector<Color4f> colors1; ///< 첫 번째 color segment 색상 배열.
    std::vector<Color4f> colors2; ///< 두 번째 color segment 색상 배열.
    std::vector<uint32_t> bondIds; ///< instance별 bond id 배열.
    
    /// 빈 bond group을 기본 radius 0.1로 생성한다.
    BondGroupInfo() : radius(0.1f) {}
    
    /**
     * @brief 두 원소와 legacy radius 값으로 bond group metadata를 생성한다.
     */
    BondGroupInfo(const std::string& elem1, const std::string& elem2, float r) 
        : element1(elem1), element2(elem2), radius(r) {}
};

/// bond type key별 2-color renderer 입력 group.
extern std::map<std::string, atoms::domain::BondGroupInfo> bondGroups;

/// bond group이 존재하면 true를 반환한다.
bool hasBondGroup(const std::string& key);

/// bond group을 mutable pointer로 조회한다. 없으면 nullptr를 반환한다.
BondGroupInfo* findBondGroup(const std::string& key);

/**
 * @brief bond type key 기준 BondGroupInfo를 생성하거나 baseRadius를 갱신한다.
 */
void initializeBondGroup(const std::string& key, float baseRadius);

/// 모든 bond group 입력 배열과 group map을 비운다.
void clearAllBondGroups();

/// bondGroups 전체를 read-only reference로 반환한다.
const std::map<std::string, BondGroupInfo>& getBondGroups();

/// 모든 bond state와 renderer group을 정리한다.
void clearAllBonds(AtomDomainRuntimePort& runtime);

/// 원소쌍을 정렬해 안정적인 bond type key를 만든다.
std::string generateBondTypeKey(const std::string& element1, const std::string& element2);

/// 두 atom의 bondRadius 기준으로 renderer cylinder radius를 계산한다.
float calculateBondRadius(const AtomInfo& atom1, const AtomInfo& atom2);

/// atom id를 우선하고 pointer identity를 fallback으로 사용해 container index를 찾는다.
int findAtomIndex(const AtomInfo& atom, const std::vector<AtomInfo>& atomList);

/// atom id로 mutable AtomInfo pointer를 조회한다.
AtomInfo* findAtomById(uint32_t atomId, std::vector<AtomInfo>& atomList);

/**
 * @brief 두 atom 사이의 2-color bond segment transform 두 개를 계산한다.
 *
 * @return 첫 번째 endpoint 색상 segment transform과 두 번째 endpoint 색상 segment transform.
 * degenerate bond이면 둘 중 하나 이상이 nullptr일 수 있다.
 */
std::pair<vtkSmartPointer<vtkTransform>, vtkSmartPointer<vtkTransform>>
calculateBondTransforms2Color(const AtomInfo& atom1, const AtomInfo& atom2);

/**
 * @brief bond group의 병렬 instance 배열 끝에 2-color bond 입력을 추가한다.
 */
void addBondToGroup2Color(
    const std::string& bondTypeKey,
    vtkSmartPointer<vtkTransform> transform1,
    vtkSmartPointer<vtkTransform> transform2,
    const Color4f& color1,
    const Color4f& color2,
    uint32_t bondId
);

/// bond group에서 instanceIndex 위치의 2-color bond 입력을 제거한다.
bool removeBondFromGroup(const std::string& bondTypeKey, size_t instanceIndex);

/**
 * @brief 두 atom 사이의 bond state와 2-color renderer 입력을 생성한다.
 */
void createBond(
    AtomDomainRuntimePort& runtime,
    const AtomInfo& atom1,
    const AtomInfo& atom2,
    BondType bondType,
    float bondScalingFactor,
    const ElementDatabase& elementDB
);

/**
 * @brief 선택된 atom 범위에서 bond를 탐색하고 필요한 bond를 생성한다.
 *
 * @details spatial grid를 사용해 후보 pair 수를 줄인다. clearExisting이 true이면 대상 범위의
 * 기존 bond group/state를 먼저 정리한다.
 */
void createBondsForAtoms(
    AtomDomainRuntimePort& runtime,
    const std::vector<uint32_t>& atomIds,
    bool includeOriginal,
    bool includeSurrounding,
    bool clearExisting,
    float bondScalingFactor,
    const ElementDatabase& elementDB
);

/// 특정 created atom 기준으로 original/surrounding atom과의 bond를 추가한다.
void addBondsToGroups(
    AtomDomainRuntimePort& runtime,
    int atomIndex,
    float bondScalingFactor,
    const ElementDatabase& elementDB
);

/// 모든 bond group actor의 thickness를 갱신하고 group update를 예약한다.
void updateAllBondGroupThickness(AtomDomainRuntimePort& runtime, float thickness);

/// 모든 bond group actor의 opacity를 갱신하고 group update를 예약한다.
void updateAllBondGroupOpacity(AtomDomainRuntimePort& runtime, float opacity);

/**
 * @brief 두 원자 사이에 결합을 생성할지 판단 (도메인 로직)
 *
 * @param[in] atom1 첫 번째 atom.
 * @param[in] atom2 두 번째 atom.
 * @param[in] elementDB 현재 구현에서는 호환용으로 전달된다.
 * @param[in] bondScalingFactor bond 허용 거리 scaling factor.
 * @return distance가 허용 범위 안이면 true.
 */
bool shouldCreateBond(
    const AtomInfo& atom1,
    const AtomInfo& atom2,
    const ElementDatabase& elementDB,
    float bondScalingFactor
);

} // namespace domain
} // namespace atoms
