/**
 * @file edit_actions.h
 * @brief App/menu가 호출하는 Edit feature facade를 선언한다.
 */
#pragma once

#include "../../windows/application/focus_service.h"
#include "../../windows/domain/window_state.h"
#include "../domain/edit_result.h"

#include <functional>

class AtomsSceneRuntime;

namespace edit::application {

/**
 * @brief Edit menu와 split window render action facade.
 */
class EditActions {
public:
    using FocusRequester = std::function<void(windows::application::FocusTarget)>;

    static void OpenAtoms(
        windows::domain::WindowState& windows,
        const FocusRequester& requestFocus);

    static void OpenBonds(
        windows::domain::WindowState& windows,
        const FocusRequester& requestFocus);

    static void OpenCell(
        windows::domain::WindowState& windows,
        const FocusRequester& requestFocus);

    static void RenderCreatedAtomsWindow(bool* openWindow);
    static void RenderBondsManagementWindow(bool* openWindow);
    static void RenderCellInformationWindow(bool* openWindow);

    static edit::domain::EditResult ApplyAtomChanges(AtomsSceneRuntime* atomsSceneRuntime);
    static edit::domain::EditResult ApplyCellChanges(AtomsSceneRuntime* atomsSceneRuntime);
};

} // namespace edit::application
