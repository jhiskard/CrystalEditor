/**
 * @file build_windows.h
 * @brief Build feature ImGui content renderer를 선언한다.
 *
 * @details Phase 6 책임 분리로 Periodic Table과 Crystal Templates UI instance 소유권은
 * AtomsTemplate에서 ui/build 경계로 이동한다. 이 header는 ImGui concrete 타입을 노출하지 않는다.
 */
#pragma once

class AtomsTemplate;

namespace ui::build {

/**
 * @brief Build split/legacy window content renderer.
 */
class BuildWindows {
public:
    static void RenderPeriodicTableContent(AtomsTemplate& atomsTemplate);
    static void RenderCrystalTemplatesContent(AtomsTemplate& atomsTemplate);
};

} // namespace ui::build

