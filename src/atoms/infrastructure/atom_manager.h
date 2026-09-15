/**
 * @file atom_manager.h
 * @brief Atoms domain의 atom 상태와 symbol별 renderer 입력 group을 선언한다.
 *
 * @details 이 파일은 original atom 목록(createdAtoms), periodic image 목록(surroundingAtoms),
 * 그리고 VTKRenderer가 소비하는 symbol별 transform/color/id 배열(atomGroups)의 기준 구조를
 * 정의한다. 현재 구현에서는 domain 객체가 VTK transform smart pointer를 함께 보관하므로,
 * 순수 데이터 모델과 renderer 입력 계약이 섞여 있는 경계 파일로 취급해야 한다.
 *
 * @warning AtomInfo 또는 AtomGroupInfo의 필드를 바꾸면 runtime port 구현체, AtomEditorUI,
 * SurroundingAtomManager, BatchUpdateSystem, VTKRenderer의 동기화 경로를 함께 확인해야 한다.
 */
#pragma once

#include "../../config/log_config.h"
#include "atoms/domain/atom_domain_runtime_port.h"
#include "atoms/domain/color.h"

#include <string>
#include <vector>
#include <cstdint>
#include <vtkSmartPointer.h>
#include <vtkTransform.h>
#include <vtkPolyData.h>
#include <vtkAppendPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>


namespace atoms {
namespace domain {

class ElementDatabase;

/**
 * @brief atom container와 renderer group에서 original atom과 주변 periodic image를 구분한다.
 */
enum class AtomType {
    ORIGINAL,   ///< 사용자가 생성하거나 구조 파일에서 읽은 원본 atom.
    SURROUNDING ///< periodic boundary 표시를 위해 생성된 주변 atom.
};

/**
 * @brief 단일 atom의 domain 상태와 editor 임시값을 보관한다.
 *
 * @details position/fracPosition은 현재 확정된 Cartesian/Fractional 좌표이고,
 * tempPosition/tempFracPosition/tempRadius/tempSymbol은 AtomEditorUI 편집 중인 값을 저장한다.
 * renderer에는 개별 actor가 아니라 AtomGroupInfo의 instancing transform/color 배열로 전달된다.
 *
 * @note SURROUNDING atom은 originalAtomId로 원본 atom을 추적한다.
 */
struct AtomInfo {
    // ========================================================================
    // Core properties
    // ========================================================================
    std::string symbol; ///< 원소 기호. 예: "C", "Si".
    Color4f color; ///< renderer에 전달할 atom 표시 색상.
    float radius; ///< viewer sphere 표시 반지름.
    float bondRadius = 0.0f; ///< bond 판정에 사용하는 내부 반지름.
    float position[3]; ///< 현재 Cartesian 좌표.
    float fracPosition[3]; ///< 현재 cell matrix 기준 Fractional 좌표.
    
    // ========================================================================
    // Editing state
    // ========================================================================
    std::string tempSymbol; ///< AtomEditorUI 편집 중인 원소 기호.
    float tempPosition[3]; ///< AtomEditorUI 편집 중인 Cartesian 좌표.
    float tempFracPosition[3]; ///< AtomEditorUI 편집 중인 Fractional 좌표.
    float tempRadius; ///< AtomEditorUI 편집 중인 표시 반지름.
    bool modified = false; ///< temp 값이 확정 값과 달라 apply 대상이면 true.
    bool selected = false; ///< created atom selection 상태.
    
    // ========================================================================
    // Unified rendering linkage
    // ========================================================================
    uint32_t id = 0; ///< original/surrounding 공용 atom 고유 id.
    int32_t structureId = -1; ///< ModelTree structure id. 미배정 상태이면 -1.
    AtomType atomType = AtomType::ORIGINAL; ///< original atom 또는 surrounding atom 구분.
    bool isInstanced = true; ///< 현재 renderer 경로는 항상 instancing group을 사용한다.
    size_t instanceIndex = SIZE_MAX; ///< AtomGroupInfo 배열 안의 instance index cache.
    uint32_t originalAtomId = 0; ///< SURROUNDING atom이 참조하는 ORIGINAL atom id.
    
    // ========================================================================
    // Constructors
    // ========================================================================
    
    /// 기본 생성자. 배열 필드는 호출자가 채워야 한다.
    AtomInfo() = default;
    
    /**
     * @brief 기본 atom 속성과 Cartesian 좌표로 AtomInfo를 생성한다.
     *
     * @param[in] sym 원소 기호.
     * @param[in] col 표시 색상.
     * @param[in] rad 표시 반지름과 초기 bondRadius.
     * @param[in] pos Cartesian 좌표.
     * @param[in] type original/surrounding atom 구분.
     *
     * @post tempSymbol/tempPosition/tempRadius는 확정 값과 같은 값으로 초기화된다.
     */
    AtomInfo(const std::string& sym, const Color4f& col, float rad, 
             const float pos[3], AtomType type = AtomType::ORIGINAL)
        : symbol(sym), color(col), radius(rad), bondRadius(rad), atomType(type), isInstanced(true) {
        position[0] = pos[0]; 
        position[1] = pos[1]; 
        position[2] = pos[2];
        
        // Fractional 좌표는 cell matrix가 준비된 호출 경로에서 별도로 채운다.
        fracPosition[0] = fracPosition[1] = fracPosition[2] = 0.0f;
        
        // Editor temp 값은 현재 확정 값과 같은 값으로 시작한다.
        tempSymbol = sym;
        tempPosition[0] = pos[0]; tempPosition[1] = pos[1]; tempPosition[2] = pos[2];
        tempFracPosition[0] = tempFracPosition[1] = tempFracPosition[2] = 0.0f;
        tempRadius = rad;
    }
};

/**
 * @brief symbol별 atom instancing 입력 데이터와 legacy VTK pointer를 보관한다.
 *
 * @details transforms, colors, atomIds, atomTypes, originalIndices는 같은 index를 공유한다.
 * VTKRenderer::updateAtomGroupVTK()는 이 배열을 입력으로 실제 actor pipeline을 갱신한다.
 * baseGeometry/appender/mapper/actor는 과거 직접 VTK 관리 경로의 흔적이며, 현재 활성 경로에서는
 * VTKRenderer가 실제 pipeline을 소유한다.
 */
struct AtomGroupInfo {
    std::string element; ///< 원소 기호. 예: "C", "H", "O".
    float baseRadius; ///< group sphere를 초기화할 때 사용한 기준 반지름.
    
    // ========================================================================
    // Unified group data
    // ========================================================================
    std::vector<vtkSmartPointer<vtkTransform>> transforms; ///< instance별 위치/scale transform.
    std::vector<Color4f> colors; ///< instance별 표시 색상.
    std::vector<uint32_t> atomIds; ///< instance별 atom id.
    std::vector<AtomType> atomTypes; ///< instance별 original/surrounding 구분.
    std::vector<size_t> originalIndices; ///< instance별 createdAtoms/surroundingAtoms container index.
    
    // ========================================================================
    // Legacy VTK pipeline fields
    // ========================================================================
    vtkSmartPointer<vtkPolyData> baseGeometry; ///< Legacy base sphere geometry.
    vtkSmartPointer<vtkAppendPolyData> appender; ///< Legacy instance append filter.
    vtkSmartPointer<vtkPolyDataMapper> mapper; ///< Legacy mapper pointer.
    vtkSmartPointer<vtkActor> actor; ///< Legacy actor pointer.
    
    // ========================================================================
    // Constructors
    // ========================================================================
    /// 빈 group을 기본 반지름 0.5로 생성한다.
    AtomGroupInfo() : baseRadius(0.5f) {
        baseGeometry = nullptr;
        appender = nullptr;
        mapper = nullptr;
        actor = nullptr;
    }
    
    /**
     * @brief 원소 기호와 기준 반지름으로 group metadata를 생성한다.
     */
    AtomGroupInfo(const std::string& elem, float radius) 
        : element(elem), baseRadius(radius) {
        baseGeometry = nullptr;
        appender = nullptr;
        mapper = nullptr;
        actor = nullptr;
    }
    
    // ========================================================================
    // VTK pipeline compatibility helpers
    // ========================================================================
    
    /**
     * @brief legacy 호출 호환용 초기화 hook.
     *
     * @note 실제 VTK actor pipeline은 VTKRenderer가 소유하므로 여기서는 로그만 남긴다.
     */
    void initializeVTKPipeline() {
        SPDLOG_DEBUG("AtomGroupInfo initialized for element: {} (VTK managed by VTKRenderer)", element);
    }

    /**
     * @brief group instance 배열을 비우고 legacy 호출 호환용 정리 로그를 남긴다.
     */
    void cleanupVTKPipeline() {
        transforms.clear();
        colors.clear();
        atomIds.clear();
        atomTypes.clear();
        originalIndices.clear();
        
        SPDLOG_DEBUG("AtomGroupInfo cleaned up for element: {} (VTK managed by VTKRenderer)", element);
    }

    /**
     * @brief renderer에 보낼 instance data가 있으면 true를 반환한다.
     */
    bool isVTKPipelineInitialized() const {
        return !transforms.empty();
    }
};

/// 사용자가 생성하거나 파일 import로 들어온 original atom 목록.
extern std::vector<atoms::domain::AtomInfo> createdAtoms;

/// periodic boundary 표시를 위해 생성된 주변 atom 목록.
extern std::vector<atoms::domain::AtomInfo> surroundingAtoms; 

/// symbol별 renderer instancing 입력 데이터.
extern std::map<std::string, atoms::domain::AtomGroupInfo> atomGroups;

/**
 * @brief symbol 기준 AtomGroupInfo를 생성하거나 baseRadius를 갱신한다.
 *
 * @param[in] symbol 원소 기호.
 * @param[in] radius group 기준 반지름.
 */
void initializeAtomGroup(const std::string& symbol, float radius);

/// symbol group이 존재하면 true를 반환한다.
bool hasAtomGroup(const std::string& symbol);

/// symbol group을 mutable pointer로 조회한다. 없으면 nullptr를 반환한다.
AtomGroupInfo* findAtomGroup(const std::string& symbol);

/**
 * @brief symbol group의 병렬 instance 배열 끝에 atom renderer 입력을 추가한다.
 *
 * @param[in] symbol atom이 속한 원소 기호.
 * @param[in] transform instance 위치/scale transform.
 * @param[in] color instance 표시 색상.
 * @param[in] atomId AtomInfo::id.
 * @param[in] atomType original/surrounding 구분.
 * @param[in] originalIndex atomType에 대응하는 container index.
 *
 * @pre initializeAtomGroup(symbol, radius)가 먼저 호출되어 group이 존재해야 한다.
 */
void addAtomToGroup(const std::string& symbol,
                    vtkSmartPointer<vtkTransform> transform,
                    const Color4f& color,
                    uint32_t atomId,
                    AtomType atomType,
                    size_t originalIndex);

/**
 * @brief symbol group에서 atomId에 해당하는 instance를 병렬 배열에서 제거한다.
 *
 * @return instance를 찾고 제거했으면 true, group 또는 atom id가 없으면 false.
 */
bool removeAtomFromGroup(const std::string& symbol, uint32_t atomId);

/// 모든 symbol group instance data와 group map을 비운다.
void clearAllAtomGroups();

/// atomGroups 전체를 read-only reference로 반환한다.
const std::map<std::string, AtomGroupInfo>& getAtomGroups();

/**
 * @brief bond 계산에 사용할 atom 위치와 bond radius를 반환한다.
 *
 * @param[in] atom 조회할 atom.
 * @param[out] position Cartesian 좌표. modified atom이면 tempPosition을 반환한다.
 * @param[out] radius bond 판정용 반지름. 최소값은 0.001이다.
 * @return position/radius를 채우면 true, 예외가 발생하면 false.
 */
bool getAtomPositionAndRadius(
    const atoms::domain::AtomInfo& atom, double position[3], double& radius
);

/// ORIGINAL/SURROUNDING 공용 atom id를 발급한다.
uint32_t generateUniqueAtomId();

/// atom_manager 내부 surrounding visibility flag를 반환한다.
bool isSurroundingsVisible();

/// atom_manager 내부 surrounding visibility flag를 설정한다.
void setSurroundingsVisible(bool visible);

/**
 * @brief AtomEditorUI의 temp 편집값을 createdAtoms와 atomGroups에 적용한다.
 *
 * @param[in,out] runtime renderer/batch/bond 재생성 API를 제공하는 domain runtime port.
 * @param[in] bondScalingFactor 현재 구현에서는 유지 호환용으로만 전달된다.
 * @param[in] elementDB symbol 변경 시 기본 색상/반지름/mass 조회에 사용할 element database.
 *
 * @details symbol 변경은 atom을 기존 group에서 제거한 뒤 새 group에 추가한다.
 * position 변경은 transform과 fractional 좌표를 갱신한다. position/symbol 변경처럼 bond에
 * 영향을 주는 변경이 있으면 surrounding atom을 임시 제거하고 bond를 full rebuild한다.
 */
void applyAtomChanges(AtomDomainRuntimePort& runtime,
                      float bondScalingFactor,
                      const ElementDatabase& elementDB);

} // namespace domain
} // namespace atoms
