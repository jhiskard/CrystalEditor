/**
 * @file edit_windows.cpp
 * @brief Edit feature UI instance ownership과 content rendering을 구현한다.
 */
#include "edit_windows.h"

#include "atom_editor_ui.h"
#include "bond_ui.h"
#include "cell_info_ui.h"

#include <memory>

namespace ui::edit {
namespace {

/**
 * @brief Created Atoms UI instance를 ui/edit 경계에서 지연 생성한다.
 */
AtomEditorUI& AtomEditor(AtomsTemplate& atomsTemplate) {
    static std::unique_ptr<AtomEditorUI> ui;
    if (!ui) {
        ui = std::make_unique<AtomEditorUI>(&atomsTemplate);
    }
    return *ui;
}

/**
 * @brief Bonds Management UI instance를 ui/edit 경계에서 지연 생성한다.
 */
BondUI& BondEditor(AtomsTemplate& atomsTemplate) {
    static std::unique_ptr<BondUI> ui;
    if (!ui) {
        ui = std::make_unique<BondUI>(&atomsTemplate);
    }
    return *ui;
}

/**
 * @brief Cell Information UI instance를 ui/edit 경계에서 지연 생성한다.
 */
CellInfoUI& CellEditor(AtomsTemplate& atomsTemplate) {
    static std::unique_ptr<CellInfoUI> ui;
    if (!ui) {
        ui = std::make_unique<CellInfoUI>(&atomsTemplate);
    }
    return *ui;
}

} // namespace

void EditWindows::RenderCreatedAtomsContent(AtomsTemplate& atomsTemplate) {
    AtomEditor(atomsTemplate).render();
}

void EditWindows::RenderBondsManagementContent(AtomsTemplate& atomsTemplate) {
    BondEditor(atomsTemplate).render();
}

void EditWindows::RenderCellInformationContent(AtomsTemplate& atomsTemplate) {
    CellEditor(atomsTemplate).render();
}

} // namespace ui::edit

