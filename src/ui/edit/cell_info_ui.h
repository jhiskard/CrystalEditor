/**
 * @file cell_info_ui.h
 * @brief Cell Information 섹션에서 unit cell matrix를 표시/편집하는 CellInfoUI를 선언한다.
 *
 * @details CellInfoUI는 CellEditViewModel snapshot을 ImGui table로 노출하고, edit mode 동안 입력된 값을
 * facade의 modified state로 표시한다. 실제 inverse matrix 재계산, unit cell renderer 갱신, atom fractional
 * 좌표 재계산, surrounding atom 재생성은 edit mode 종료 시 EditService와 legacy gateway로 위임한다.
 *
 * @warning cell matrix는 atom 좌표계와 surrounding/bond 상태의 기준이므로, UI에서 값을 직접 적용하지
 * 말고 edit mode 종료 경로를 통해 batch 처리해야 한다.
 */
#pragma once

#include <imgui.h>

class AtomsSceneRuntime;

namespace ui::edit {

/**
 * @brief "Cell Information" 섹션 전용 UI class.
 *
 * @details render()는 edit mode toggle과 3x3 cell matrix table을 그린다. edit mode가 true에서
 * false로 바뀌는 frame에서 parent에 변경 적용을 위임한다. 이 class는 UI mode 상태만 보관하며,
 * cell state 자체의 수명과 renderer resource는 소유하지 않는다.
 */
class CellInfoUI {
public:
    /**
     * @brief parent AtomsSceneRuntime에 연결된 cell information UI를 생성한다.
     *
     * @param[in] parent cell 변경 적용과 renderer/batch update API를 제공하는 상위 객체.
     */
    explicit CellInfoUI(AtomsSceneRuntime* parent);

    /**
     * @brief "Cell Information" 섹션 전체를 렌더링한다.
     *
     * @details parent가 없으면 오류 안내만 표시한다. 정상 연결 시 CellEditViewModel snapshot을 표시하고,
     * edit mode에서 InputFloat로 값을 수정할 수 있다.
     */
    void render();

private:
    /// @name Parent bridge
    /// @{
    AtomsSceneRuntime* m_parent;  ///< cell 변경 적용을 위임할 parent AtomsSceneRuntime.
    /// @}

    /// @name Edit mode state
    /// @{
    bool m_editMode     = false;  ///< 현재 frame의 cell matrix edit mode.
    bool m_prevEditMode = false;  ///< 이전 frame의 edit mode. true->false 전환 감지에 사용한다.
    /// @}
    
    /**
     * @brief edit mode가 종료될 때 cell matrix 변경사항을 parent에 적용한다.
     *
     * @details EditService는 legacy AtomsSceneRuntime apply 경로를 호출하며, 그 경로는 BatchGuard를 사용해 inverse matrix, unit cell,
     * atom fractional 좌표, surrounding atom 상태를 한 번에 갱신한다.
     */
    void applyCellChangesOnEditEnd();
};

} // namespace ui::edit
