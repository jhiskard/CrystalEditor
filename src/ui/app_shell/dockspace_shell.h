/**
 * @file dockspace_shell.h
 * @brief 최상위 DockSpace parent window 렌더링 helper를 선언한다.
 *
 * @details Phase 4 책임 분리로 App의 DockSpace hosting 코드를 UI shell 경계로 이동한다.
 * menu, layout preset 적용, 실제 child window 렌더링은 별도 책임으로 남긴다.
 */
#pragma once

#include <imgui.h>

namespace ui::app_shell {

/**
 * @brief 한 frame의 DockSpace parent window 상태.
 */
struct DockspaceFrame {
    ImGuiID dockspaceId = 0;                              ///< DockBuilder와 DockSpace에 사용할 id.
    ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_None; ///< DockSpace flag.
    bool dockingEnabled = false;                          ///< ImGui docking enable 여부.
};

/**
 * @brief App 최상위 DockSpace window를 열고 닫는 UI shell helper.
 */
class DockspaceShell {
public:
    /**
     * @brief DockSpace parent window를 시작한다.
     *
     * @param[in] fullDockSpace viewport 전체를 덮는 기존 full dockspace mode 여부.
     * @return layout service와 DockSpace submit에 필요한 frame 정보.
     */
    static DockspaceFrame Begin(bool fullDockSpace);

    /**
     * @brief 기존 docking enable 조건을 보존해 DockSpace를 submit한다.
     */
    static void SubmitDockspace(const DockspaceFrame& frame);

    /**
     * @brief DockSpace parent window를 종료한다.
     */
    static void End();
};

} // namespace ui::app_shell
