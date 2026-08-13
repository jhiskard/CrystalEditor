/**
 * @file menu_visibility_policy.cpp
 * @brief host/build profile별 ImGui menu 표시 정책을 구현한다.
 *
 * @details Phase 0 리팩터링에서 App의 File menu compile-time 분기를 이 구현으로 분리했다.
 * Header가 public policy 계약을 소유하고, 이 파일은 platform build profile helper 조회를 통해
 * 기존 web/vscode menu visibility 결과를 보존한다.
 */

#include "menu_visibility_policy.h"

#include "../../platform/build_profile.h"

namespace ui::menu {

bool MenuVisibilityPolicy::ShouldShowBrowserStructureImport() {
    return !platform::IsVscodeExtensionBuild();
}

} // namespace ui::menu
