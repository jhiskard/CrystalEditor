/**
 * @file bravais_lattice_ui.h
 * @brief Bravais 격자 템플릿 선택과 lattice parameter 입력 UI를 선언한다.
 *
 * @details BravaisLatticeUI는 14가지 Bravais lattice별 기본 parameter와 결정계 filter 상태를
 * 보관하고, 선택된 lattice를 BuildService와 legacy gateway로 적용한다. 기존 atom을 유지하는
 * 적용 경로에서는 cell matrix 변경 후 atom Cartesian 좌표와 bond/surrounding 상태가 함께 갱신된다.
 *
 * @warning lattice parameter 변경은 현재 UI instance의 임시 parameter에 먼저 반영된다. 선택 적용 시
 * 기존 atom 간 예상 겹침을 검사하고, 필요하면 사용자 확인 popup을 거친 뒤 parent 상태를 바꾼다.
 */
#pragma once

#include "../../atoms/domain/crystal_structure.h"
#include "../../atoms/domain/crystal_system.h"
// #include <imgui.h>
#include <array>
#include <string>

// Forward declaration
class AtomsSceneRuntime;

namespace ui::build {

/**
 * @brief Bravais 격자 템플릿 UI class.
 *
 * @details render()는 결정계 filter, lattice table, 선택 lattice 설명, overlap warning popup을
 * 순서대로 렌더링한다. 이 class는 UI 선택 상태와 lattice parameter preset만 보관하며, 실제 unit
 * cell 생성, atom 재배치, bond 재생성, renderer 갱신은 parent AtomsSceneRuntime에 위임한다.
 */
class BravaisLatticeUI {
public:
    /**
     * @brief parent AtomsSceneRuntime에 연결된 Bravais lattice UI를 생성한다.
     *
     * @param[in] parent unit cell, atom, bond, renderer 갱신 API를 제공하는 상위 객체.
     *
     * @post 14개 Bravais lattice의 기본 parameter가 초기화되고, filter는 Cubic만 표시하도록 시작한다.
     */
    explicit BravaisLatticeUI(AtomsSceneRuntime* parent);
    
    /**
     * @brief 기본 소멸자.
     */
    ~BravaisLatticeUI() = default;
    
    /**
     * @brief Bravais lattice template UI 전체를 렌더링한다.
     *
     * @details Crystal Builder section 또는 Build split window에서 호출된다. 선택 action은
     * overlap 예측을 먼저 수행하고, 안전하면 즉시 BuildService에 lattice 적용을 요청한다.
     */
    void render();
    
    /**
     * @brief 현재 선택된 lattice type index를 반환한다.
     *
     * @return 선택된 lattice index. -1이면 아직 선택되지 않은 상태.
     */
    int getSelectedLatticeType() const { return m_selectedLatticeType; }
    
    /**
     * @brief 지정 lattice의 현재 UI parameter를 반환한다.
     *
     * @param[in] index lattice index. 유효 범위는 0 이상 14 미만이다.
     * @return 내부 m_latticeParams 항목에 대한 const reference.
     *
     * @pre index가 0~13 범위 안에 있어야 한다. 현재 구현은 bounds check를 수행하지 않는다.
     */
    const atoms::domain::BravaisParameters& getLatticeParams(int index) const {
        return m_latticeParams[index];
    }
    
    /**
     * @brief 현재 선택 상태를 초기화한다.
     *
     * @post m_selectedLatticeType이 -1로 돌아가고 parameter preset은 유지된다.
     */
    void clearSelection();
    
private:
    // ========================================================================
    // 렌더링 메서드
    // ========================================================================
    
    /**
     * @brief 결정계별 표시 filter checkbox row를 렌더링한다.
     *
     * @details Cubic, Tetragonal, Orthorhombic 등 결정계별 boolean filter를 직접 갱신한다.
     */
    void renderCategoryFilter();
    
    /**
     * @brief lattice 선택 button과 parameter input table을 렌더링한다.
     *
     * @details 현재 filter에서 보이는 lattice만 row로 표시하고, 각 row의 parameter input은
     * renderParameterInputs()에 위임한다.
     */
    void renderLatticeTable();
    
    /**
     * @brief 지정 lattice의 parameter input UI를 렌더링한다.
     *
     * @param[in] latticeIndex lattice index. 유효 범위는 0 이상 14 미만이다.
     *
     * @details lattice type 제약에 맞춰 a/b/c와 alpha/beta/gamma 입력을 묶고, 같은 값이어야 하는
     * parameter는 한 input 변경으로 동기화한다.
     */
    void renderParameterInputs(int latticeIndex);
    
    /**
     * @brief 선택된 lattice의 이름과 상세 설명 tree를 렌더링한다.
     */
    void renderLatticeDescription();
    
    // ========================================================================
    // 이벤트 핸들러
    // ========================================================================
    
    /**
     * @brief lattice button 선택 시 parent 적용 또는 warning popup 요청을 처리한다.
     *
     * @param[in] latticeIndex 선택된 lattice index.
     *
     * @details 기존 atom을 유지한 적용에서 예상 overlap이 발견되면 즉시 적용하지 않고 pending popup
 * 상태를 채운다. 안전하면 Build application gateway로 preserveExistingAtoms=true 적용을 요청한다.
     */
    void onLatticeSelected(int latticeIndex);

    /**
     * @brief lattice 변경으로 예상 atom overlap이 있을 때 확인 popup을 렌더링한다.
     *
     * @details 사용자가 기존 atom을 지울지 유지할지 선택하면 pending lattice를 parent에 적용하고
     * popup 상태를 초기화한다.
     */
    void renderOverlapWarningPopup();

    /**
     * @brief 선택 lattice 적용 후 기존 atom 간 거리가 과도하게 가까워지는지 예측한다.
     *
     * @param[in] type lattice type.
     * @param[in] params lattice parameter.
     * @param[out] outMinDistance 가장 가까운 atom pair의 예측 Cartesian 거리.
     * @param[out] outMinThreshold warning 기준 거리.
     * @param[out] outSymbolA 가장 가까운 atom A의 element symbol.
     * @param[out] outSymbolB 가장 가까운 atom B의 element symbol.
     * @return warning popup이 필요하면 true.
     *
     * @details BuildAtomsViewModel이 기존 atom snapshot의 fractional 좌표를 새 lattice matrix로 변환해 모든 atom pair를
     * 검사한다. 기준 거리는 두 atom radius 합에 내부 scale을 곱해 계산한다.
     */
    bool checkPredictedOverlap(
        atoms::domain::BravaisLatticeType type,
        const atoms::domain::BravaisParameters& params,
        float& outMinDistance,
        float& outMinThreshold,
        std::string& outSymbolA,
        std::string& outSymbolB
    ) const;
    
    // ========================================================================
    // 유틸리티 메서드
    // ========================================================================
    
    /**
     * @brief lattice가 현재 결정계 filter에서 표시 대상인지 확인한다.
     *
     * @param[in] latticeIndex lattice index.
     * @return 표시 대상이면 true.
     */
    bool isLatticeVisible(int latticeIndex) const;
    
    /**
     * @brief 14개 Bravais lattice의 기본 parameter preset을 초기화한다.
     */
    void initializeDefaultParameters();
    
    /**
     * @brief lattice index에 대응하는 표시 이름을 반환한다.
     *
     * @param[in] latticeIndex lattice index.
     * @return CrystalStructureGenerator가 제공하는 lattice name.
     */
    const char* getLatticeName(int latticeIndex) const;
    
    // ========================================================================
    // 멤버 변수
    // ========================================================================
    
    AtomsSceneRuntime* m_parent;  ///< unit cell/atom/bond 적용을 위임할 parent AtomsSceneRuntime.
    
    // UI State
    int m_selectedLatticeType;  ///< 현재 선택된 lattice index. -1이면 선택 없음.
    std::array<atoms::domain::BravaisParameters, 14> m_latticeParams;  ///< 각 lattice의 editable parameter preset.
    
    // Filter State (결정계별 필터)
    bool m_showCubic;         ///< Cubic lattice row 표시 여부.
    bool m_showTetragonal;    ///< Tetragonal lattice row 표시 여부.
    bool m_showOrthorhombic;  ///< Orthorhombic lattice row 표시 여부.
    bool m_showMonoclinic;    ///< Monoclinic lattice row 표시 여부.
    bool m_showTriclinic;     ///< Triclinic lattice row 표시 여부.
    bool m_showRhombohedral;  ///< Rhombohedral lattice row 표시 여부.
    bool m_showHexagonal;     ///< Hexagonal lattice row 표시 여부.

    // Overlap warning popup state
    bool m_requestOverlapWarningPopup;  ///< true이면 다음 render에서 overlap warning popup을 연다.
    int m_pendingLatticeIndex;          ///< popup 응답을 기다리는 lattice index. -1이면 pending 없음.
    float m_pendingMinDistance;         ///< popup에 표시할 가장 가까운 atom pair 거리.
    float m_pendingMinThreshold;        ///< popup에 표시할 warning 기준 거리.
    std::string m_pendingSymbolA;       ///< 가장 가까운 atom pair의 첫 번째 element symbol.
    std::string m_pendingSymbolB;       ///< 가장 가까운 atom pair의 두 번째 element symbol.
    
};

} // namespace ui::build
