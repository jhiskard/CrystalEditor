/**
 * @file structure_import_dialogs.h
 * @brief File import 관련 ImGui modal renderer를 선언한다.
 *
 * @details Phase 5 책임 분리: FileLoader가 소유한 legacy state를 참조로 받아
 * popup title/button label과 표시 순서를 Phase 4와 동일하게 렌더링한다.
 */
#pragma once

#include <functional>
#include <string>

namespace ui::file {

/**
 * @brief structure import popup renderer가 소비하는 state reference 묶음.
 */
struct StructureImportDialogState {
    bool& showStructureReplacePopup;      ///< `Clear Current Data and Import?` open flag.
    bool& showStructureImportErrorPopup;  ///< `Import Structure Failed` open flag.
    std::string& structureImportErrorTitle; ///< import failure title override.
    std::string& structureImportErrorMessage; ///< import failure message.
    bool& showXsfGridReplacePopup;        ///< `Replace Atoms and Cell?` open flag.
    bool& showXsfGridCellWarningPopup;    ///< `XSF Cell Warning` open flag.
    std::string& xsfGridCellWarningText;  ///< cell warning message.
};

/**
 * @brief popup button이 호출할 application/legacy callback 묶음.
 */
struct StructureImportDialogCallbacks {
    std::function<void()> confirmSceneReplace;     ///< scene replace Yes.
    std::function<void()> cancelSceneReplace;      ///< scene replace No.
    std::function<void()> confirmXsfGridReplace;   ///< XSF grid atoms/cell Yes.
    std::function<void()> cancelXsfGridReplace;    ///< XSF grid atoms/cell No.
    std::function<void()> closeImportError;        ///< import failure OK.
};

/**
 * @brief structure import 관련 modal popup들을 렌더링한다.
 */
void RenderStructureImportDialogs(
    StructureImportDialogState state,
    const StructureImportDialogCallbacks& callbacks);

} // namespace ui::file
