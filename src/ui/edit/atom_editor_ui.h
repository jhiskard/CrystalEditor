/**
 * @file atom_editor_ui.h
 * @brief Created Atoms 편집 섹션을 렌더링하는 AtomEditorUI를 선언한다.
 *
 * @details AtomEditorUI는 AtomsSceneRuntime가 소유한 atom/bond/cell 상태를 ImGui 편집 UI로 노출한다.
 * ORIGINAL atom은 선택, symbol, 좌표, radius 편집 대상이고, SURROUNDING atom은 boundary 표시용
 * 읽기 전용 row로 취급한다. 실제 atom 생성, 삭제, batch update, renderer 동기화는 parent
 * AtomsSceneRuntime와 domain manager 함수로 위임한다.
 *
 * @warning 편집 흐름을 바꿀 때는 createdAtoms, surroundingAtoms, atomGroups, bond 재생성,
 * 선택 상태 시각화 동기화가 같은 순서로 갱신되는지 확인해야 한다.
 */
#pragma once

#include <imgui.h>
#include <string>
#include <vector>

// Forward declarations
class AtomsSceneRuntime;

namespace ui::edit {

/**
 * @brief "Created Atoms" 편집 섹션 전용 UI class.
 *
 * @details render()는 atom 개수, 좌표 표시 모드, boundary atom 표시, edit mode toggle을 그린 뒤
 * renderAtomTable()과 renderSelectionPanel()로 상세 편집 UI를 위임한다. 이 class는 UI 상태와
 * parent pointer만 보관하며, atom domain container의 수명은 소유하지 않는다.
 */
class AtomEditorUI {
public:
    /**
     * @brief parent AtomsSceneRuntime에 연결된 editor UI를 생성한다.
     *
     * @param[in] parent atom domain 상태와 renderer update API를 제공하는 상위 객체.
     *
     * @warning parent가 nullptr이면 표시 전용 일부 UI는 그려질 수 있지만, 선택 시각화 동기화,
     * atom 삭제/복원, batch 적용은 수행되지 않는다.
     */
    explicit AtomEditorUI(AtomsSceneRuntime* parent);

    /**
     * @brief "Created Atoms" 섹션 전체를 렌더링한다.
     *
     * @details App/AtomsSceneRuntime frame render 경로에서 호출된다. edit mode 종료 시 pending 변경을
     * EditService와 legacy gateway를 통해 기존 AtomsSceneRuntime apply 계약으로 적용한다.
     */
    void render();

private:
    /// @name Parent and UI state
    /// @{
    AtomsSceneRuntime* m_parent;  ///< 도메인/상태에 접근하기 위한 상위 객체 포인터.

    bool m_editMode = false;              ///< edit mode UI 상태 후보. 현재 render()는 legacy static 상태를 사용한다.
    bool m_hasChanges = false;            ///< pending 변경 여부 후보. 현재 render()는 legacy static 상태를 사용한다.
    bool m_useFractionalCoords = false;   ///< fractional 좌표 표시 후보. 현재 render()는 legacy static 상태를 사용한다.
    bool m_boundaryAtomsEnabled = false;  ///< boundary atom 표시 checkbox와 parent surroundings 상태를 동기화한다.
    /// @}

    /**
     * @brief atom 목록 table과 선택/삭제/복원 요약 UI를 렌더링한다.
     *
     * @param[in] editMode true이면 ORIGINAL atom의 symbol, 좌표, radius input을 활성화한다.
     * @param[in] useFractionalCoords true이면 a/b/c 좌표를 표시하고, false이면 X/Y/Z 좌표를 표시한다.
     * @return table 또는 하위 selection panel에서 pending 변경이 발생했으면 true.
     *
     * @details createdAtoms와 필요한 경우 surroundingAtoms를 하나의 표시 목록으로 결합한다.
     * SURROUNDING atom은 원본 추적 정보를 표시하지만 선택과 편집은 막는다.
     */
    bool renderAtomTable(bool editMode, bool useFractionalCoords);

    /**
     * @brief element별 선택, 선택 atom 이동, 선택 atom radius 일괄 적용 UI를 렌더링한다.
     *
     * @param[in] editMode 현재 edit mode 여부. 현재 구현에서는 mode별 분기를 직접 사용하지 않는다.
     * @param[in] useFractionalCoords true이면 이동 delta를 fractional 좌표로 해석한다.
     * @param[in,out] hasChanges caller의 pending 변경 flag. 즉시 apply하는 bulk 작업 뒤 false로 되돌릴 수 있다.
     */
    void renderSelectionPanel(bool editMode, bool useFractionalCoords, bool* hasChanges);
};

} // namespace ui::edit
