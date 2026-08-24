/**
 * @file edit_windows.h
 * @brief Edit feature ImGui content renderer를 선언한다.
 *
 * @details Phase 6 책임 분리로 Created Atoms, Bonds Management, Cell Information UI instance
 * 소유권은 AtomsTemplate에서 ui/edit 경계로 이동한다.
 */
#pragma once

class AtomsTemplate;

namespace ui::edit {

/**
 * @brief Edit split/legacy window content renderer.
 */
class EditWindows {
public:
    static void RenderCreatedAtomsContent(AtomsTemplate& atomsTemplate);
    static void RenderBondsManagementContent(AtomsTemplate& atomsTemplate);
    static void RenderCellInformationContent(AtomsTemplate& atomsTemplate);
};

} // namespace ui::edit

