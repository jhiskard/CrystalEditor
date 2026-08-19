/**
 * @file about_dialog.h
 * @brief About Crystal Viewer modal renderer를 선언한다.
 *
 * @details Phase 4 책임 분리로 About popup UI를 App 구현부에서 `src/ui/dialogs`로 이동한다.
 * 호출자는 표시 flag만 소유하고, dialog는 기존 layout과 Phase 표시 계약을 보존한다.
 */
#pragma once

namespace ui::dialogs {

/**
 * @brief About Crystal Viewer modal popup renderer.
 */
class AboutDialog {
public:
    /**
     * @brief About modal을 기존 title/layout으로 렌더링한다.
     *
     * @param[in,out] showPopup popup 표시 여부. Close 버튼을 누르면 false로 갱신된다.
     */
    static void Render(bool& showPopup);
};

} // namespace ui::dialogs
