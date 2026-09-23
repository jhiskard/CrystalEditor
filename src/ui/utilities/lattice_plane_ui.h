/**
 * @file lattice_plane_ui.h
 * @brief ImGui controls for crystallographic lattice plane rendering.
 */
#pragma once

#include "../../utilities/lattice_plane/lattice_plane.h"

class AtomsSceneRuntime;

namespace ui::utilities {

class LatticePlaneUI {
public:
    explicit LatticePlaneUI(AtomsSceneRuntime* parent);

    void render();

private:
    void syncSession();
    void clampDistanceToCurrentRange();
    void enforceCurrentTypeRules();
    void resetSettings();

    AtomsSceneRuntime* m_parent = nullptr;
    ::utilities::lattice_plane::LatticePlaneSettings m_settings {};
    int m_lastValidH = 1;
    int m_lastValidK = 1;
    int m_lastValidL = 1;
    bool m_distanceDirectInput = false;
    bool m_distanceDirectInputFocus = false;
};

} // namespace ui::utilities
