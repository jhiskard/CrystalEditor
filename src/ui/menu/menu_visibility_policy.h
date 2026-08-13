#pragma once

/**
 * @file menu_visibility_policy.h
 * @brief ImGui menu 항목의 host/build profile별 표시 정책을 선언한다.
 *
 * @details Phase 0 리팩터링에서 App menu 코드에 있던 `WB_VSCODE_EXTENSION` 직접 분기를
 * UI menu policy로 옮기기 위해 추가했다. 후속 Phase에서 main menu bar가 `src/ui/menu`로
 * 이동하더라도 File menu의 web/vscode 표시 계약을 같은 API로 보존한다.
 *
 * @warning 새 menu visibility 규칙을 추가할 때는 web build와 VSCode/WebView build의
 * 사용자 흐름 차이를 smoke checklist에 함께 기록해야 한다.
 */

namespace ui::menu {

/**
 * @brief host/build profile에 따라 menu item 표시 여부를 결정하는 UI policy.
 *
 * @details 이 클래스는 ImGui를 직접 호출하지 않고 표시 조건만 반환한다. UI render code는
 * 반환값에 따라 menu item을 그리며, 실제 File import 기능은 File feature application 계층으로
 * 위임하는 구조로 점진 이동한다.
 */
class MenuVisibilityPolicy {
public:
    /**
     * @brief File menu의 browser structure import 항목을 표시할지 반환한다.
     *
     * @return 일반 web build에서는 true, VSCode/WebView build에서는 false.
     *
     * @note VSCode/WebView에서는 파일 선택과 전달을 extension host가 담당하므로 browser import
     * menu item을 숨긴다.
     */
    static bool ShouldShowBrowserStructureImport();
};

} // namespace ui::menu
