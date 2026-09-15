/**
 * @file build_actions.h
 * @brief App/menu가 호출하는 Build feature facade를 선언한다.
 */
#pragma once

#include "../../windows/application/focus_service.h"
#include "../../windows/domain/window_state.h"
#include "../../atoms/domain/color.h"
#include "../domain/bravais_lattice_command.h"
#include "../domain/build_result.h"

#include <functional>

class AtomsSceneRuntime;

namespace build::application {

/**
 * @brief Build menu와 split window render action facade.
 *
 * @details Phase 6 책임 분리: App은 BuildActions만 알고 AtomsSceneRuntime section enum과 render wrapper를
 * 직접 호출하지 않는다. menu label, window flag, focus target 계약은 Phase 5와 동일하게 유지한다.
 */
class BuildActions {
public:
    using FocusRequester = std::function<void(windows::application::FocusTarget)>;

    static void OpenAddAtoms(
        windows::domain::WindowState& windows,
        const FocusRequester& requestFocus);

    static void OpenBravaisLatticeTemplates(
        windows::domain::WindowState& windows,
        const FocusRequester& requestFocus);

    static void RenderPeriodicTableWindow(bool* openWindow);
    static void RenderCrystalTemplatesWindow(bool* openWindow);

    static bool HasUnitCell(AtomsSceneRuntime* atomsSceneRuntime);

    static build::domain::BuildResult CreateAtom(
        AtomsSceneRuntime* atomsSceneRuntime,
        const char* symbol,
        const atoms::domain::Color4f& color,
        float radius,
        const float position[3]);

    static build::domain::BuildResult ApplyBravaisLattice(
        AtomsSceneRuntime* atomsSceneRuntime,
        const build::domain::BravaisLatticeCommand& command);
};

} // namespace build::application
