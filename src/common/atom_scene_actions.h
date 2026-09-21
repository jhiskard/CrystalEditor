/**
 * @file atom_scene_actions.h
 * @brief UI-facing atom scene commands.
 */
#pragma once

namespace atoms::application {

/**
 * @brief Window layout DTO without exposing ImGui or runtime types.
 */
struct AtomSceneWindowLayout {
    float x { 0.0f };
    float y { 0.0f };
    float width { 0.0f };
    float height { 0.0f };
};

/**
 * @brief Atom scene commands used by app shell and viewer UI facades.
 */
class AtomSceneActions {
public:
    static void EnsureRuntimeInitialized();

    static bool IsNodeInfoEnabled();
    static void SetNodeInfoEnabled(bool enabled);

    static bool IsBoundaryAtomsEnabled();
    static void SetBoundaryAtomsEnabled(bool enabled);

    static bool HasUnitCell();

    static void RequestForcedBuilderWindowLayout(const AtomSceneWindowLayout& layout);
    static void RequestForcedEditorWindowLayout(const AtomSceneWindowLayout& layout);
    static void RequestForcedAdvancedWindowLayout(const AtomSceneWindowLayout& layout);
};

} // namespace atoms::application
