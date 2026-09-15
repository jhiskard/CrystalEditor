/**
 * @file ui/windows/model_tree_window.h
 * @brief Mesh와 원자 구조 계층을 표시하는 ModelTree ImGui window singleton을 선언한다.
 *
 * @details ModelTree는 App::renderImGuiWindows()에서 호출되는 UI 표시 축의 진입점이다.
 * 일반 Mesh tree와 Crystal Structure tree를 같은 창에 렌더링하고, 선택 Mesh id와
 * 삭제/measurement clear 확인 popup 상태를 static으로 보관한다. 실제 Mesh/Atoms 데이터
 * 소유, VTK actor 생성, charge density renderer 관리는 MeshManager, AtomsSceneRuntime,
 * ChargeDensityUI, VtkViewer 쪽으로 위임한다. 주요 직접 의존 흐름은 MeshManager/LcrsTree,
 * AtomsSceneRuntime, ChargeDensityUI, App focus API이다.
 *
 * @warning ModelTree UI는 표시 전용처럼 보이지만 Mesh visibility/delete, atom/bond/label,
 * measurement, grid visibility와 App focus 요청까지 직접 트리거한다. tree row를 추가하거나
 * 선택/삭제 흐름을 바꾸면 MeshDetail, MeshGroupDetail, MeshManager, AtomsSceneRuntime,
 * ChargeDensityUI 호출 경로를 함께 확인해야 한다.
 * @see MeshManager
 * @see AtomsSceneRuntime
 * @see ChargeDensityUI
 */
#pragma once

#include "macro/singleton_macro.h"

// ImGui
#include <imgui.h>

// Standard library
#include <cstdint>

class TreeNode;


/**
 * @brief Model Tree 창의 최상위 renderer와 선택 상태를 관리하는 singleton.
 *
 * @details Render()는 Mesh Tree, Crystal Structure tree, 삭제 확인 popup, measurement clear
 * popup을 한 ImGui window 안에서 순서대로 렌더링한다. Mesh tree는 MeshManager의 LcrsTree를
 * 순회하고, structure tree는 AtomsSceneRuntime의 구조/원자/결합/측정/grid 상태를 읽어 표시한다.
 * 선택 Mesh id는 MeshDetail과 MeshGroupDetail 렌더링 기준으로 사용된다.
 *
 * @note Mesh 객체, atom/bond domain 상태, VTK prop 생명주기는 ModelTree가 소유하지 않는다.
 * @warning renderXsfStructureTable()은 여러 Atoms/charge density 상태를 직접 조작하므로
 * 작은 UI 변경도 renderer visibility, focus request, grid cache 동기화에 영향을 줄 수 있다.
 */
class ModelTree {
    DECLARE_SINGLETON(ModelTree)

public:
    /**
     * @brief Model Tree ImGui window를 렌더링한다.
     *
     * @param[in,out] openWindow ImGui window 열림 상태 포인터. nullptr이면 닫기 버튼 상태를
     * 외부로 전달하지 않는다.
     *
     * @details App frame 루프에서 호출되며 Mesh Tree, Crystal Structure tree, 확인 popup을
     * 순서대로 그린다. 사용자 조작은 MeshManager visibility/delete, MeshDetail UI state sync,
     * AtomsSceneRuntime structure/measurement/grid 상태 변경으로 이어질 수 있다.
     *
     * @pre ImGui frame이 시작된 뒤 호출되어야 한다.
     * @post 선택, visibility, 삭제 대기, measurement clear 대기 상태가 사용자 입력에 따라 갱신될 수 있다.
     * @warning 현재 구현은 ImGui::Begin() 반환값을 확인하지 않고 내부 table을 렌더링한다.
     */
    void Render(bool* openWindow = nullptr);

    /**
     * @brief 현재 Model Tree에서 선택된 Mesh id를 반환한다.
     *
     * @return 선택된 Mesh id. 선택이 없으면 -1.
     *
     * @details App::renderImGuiWindows(), MeshDetail, MeshGroupDetail, AtomsSceneRuntime 선택 동기화
     * 경로에서 현재 선택 대상을 판단할 때 사용한다.
     */
    static int32_t GetSelectedMeshId() { return s_SelectedMeshId; }

private:
    /// @name Mesh selection state
    /// @{
    static int32_t s_DeleteMeshId; ///< 일반 Mesh 직접 삭제 대기 id. 현재 주 삭제 흐름은 pending popup 상태를 사용한다.
    static int32_t s_SelectedMeshId; ///< 현재 선택된 Mesh id. -1이면 선택이 없으며 detail 창 렌더링 기준으로 사용된다.
    /// @}

    /**
     * @brief MeshManager의 LCRS Mesh tree node를 재귀적으로 렌더링한다.
     *
     * @param[in] node 렌더링을 시작할 TreeNode. nullptr이면 아무 작업도 하지 않는다.
     *
     * @details 일반 Mesh row의 선택, show/hide icon, 삭제 icon을 처리한다. 선택이 바뀌면
     * MeshDetail UI cache를 선택 Mesh의 현재 표시 속성으로 동기화하고, visibility icon은
     * MeshManager::ShowMesh()/HideMesh()로 위임한다.
     *
     * @post s_SelectedMeshId, s_PendingDeleteMeshId, s_ShowDeleteConfirmPopup이 사용자 입력에 따라
     * 갱신될 수 있다.
     */
    void renderMeshTree(TreeNode* node);

    /**
     * @brief 일반 Mesh Tree section table을 렌더링한다.
     *
     * @param[in] tableFlags ImGui table 생성에 사용할 공통 table flag.
     *
     * @details root node부터 renderMeshTree()로 순회하고, 창 빈 영역 double-click 선택 해제와
     * MeshDetail 변경 flag reset을 처리한다.
     */
    void renderMeshTable(ImGuiTableFlags tableFlags);

    /**
     * @brief Mesh 또는 structure 삭제 확인 popup을 렌더링하고 확정 입력을 처리한다.
     *
     * @details s_PendingDeleteMeshId가 XSF/CHGCAR structure이면 AtomsSceneRuntime::RemoveStructure()와
     * MeshManager::DeleteXsfStructure()를 함께 호출하고, 일반 Mesh이면 MeshManager::DeleteMesh()로
     * 삭제를 위임한다.
     *
     * @post 삭제 또는 취소 후 pending id와 popup flag가 초기화된다.
     */
    void renderDeleteConfirmPopup();

    /**
     * @brief structure measurement 전체 삭제 확인 popup을 렌더링한다.
     *
     * @details measurement clear는 AtomsSceneRuntime::RemoveMeasurementsByStructure()로 위임한다.
     * @post 확정 또는 취소 후 pending structure id와 popup flag가 초기화된다.
     */
    void renderClearMeasurementsConfirmPopup();

    /**
     * @brief Crystal Structure section table을 렌더링한다.
     *
     * @param[in] tableFlags ImGui table 생성에 사용할 공통 table flag.
     *
     * @details structure별 atoms, bonds, measurements, charge density grid, slice,
     * magnetization arrow 하위 tree를 구성한다. eye/label icon과 double-click action은
     * AtomsSceneRuntime, ChargeDensityUI, MeshManager, App focus API로 연결된다.
     *
     * @warning 새 grid 또는 하위 row 종류를 추가하면 count, visibility icon, label icon,
     * viewer focus, renderer visibility sync가 모두 일관적인지 확인해야 한다.
     */
    void renderXsfStructureTable(ImGuiTableFlags tableFlags);

    /// @name Deferred confirmation popup state
    /// @{
    static int32_t s_PendingDeleteMeshId; ///< 삭제 확인 popup에서 처리할 Mesh 또는 structure id.
    static bool s_ShowDeleteConfirmPopup; ///< 다음 Render()에서 삭제 확인 popup을 열어야 하는지 여부.
    static int32_t s_PendingClearMeasurementsStructureId; ///< measurement clear 확인 popup의 대상 structure id.
    static bool s_ShowClearMeasurementsConfirmPopup; ///< 다음 Render()에서 measurement clear 확인 popup을 열어야 하는지 여부.
    /// @}
};
