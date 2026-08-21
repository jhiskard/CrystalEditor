/**
 * @file export_warning_dialog.h
 * @brief File export warning ImGui modal renderer를 선언한다.
 *
 * @details Phase 5 책임 분리: export/integrate 제한 안내 popup 렌더링을 FileLoader에서
 * ui/file 경계로 옮긴다. title, size, OK label은 Phase 4 계약을 유지한다.
 */
#pragma once

#include <string>

namespace ui::file {

/**
 * @brief export warning popup renderer가 소비하는 state reference 묶음.
 */
struct ExportWarningDialogState {
    bool& showWarningPopup;    ///< 다음 frame에 `Export Warning` popup을 열지 여부.
    std::string& warningText;  ///< 상세 warning text. 비어 있으면 기본 메시지를 쓴다.
};

/**
 * @brief export/integrate warning popup을 렌더링한다.
 */
void RenderExportWarningDialog(ExportWarningDialogState state);

} // namespace ui::file
