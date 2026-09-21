/**
 * @file atom_scene_actions.cpp
 * @brief Atom scene action facade implementation.
 */
#include "common/atom_scene_actions.h"

#include "atoms/infrastructure/atoms_scene_runtime.h"
#include "atoms/infrastructure/cell_manager.h"

namespace atoms::application {
namespace {

AtomsSceneRuntime& runtime() {
    return AtomsSceneRuntime::Instance();
}

ImVec2 positionOf(const AtomSceneWindowLayout& layout) {
    return ImVec2(layout.x, layout.y);
}

ImVec2 sizeOf(const AtomSceneWindowLayout& layout) {
    return ImVec2(layout.width, layout.height);
}

} // namespace

void AtomSceneActions::EnsureRuntimeInitialized() {
    (void)runtime();
}

bool AtomSceneActions::IsNodeInfoEnabled() {
    return runtime().IsNodeInfoEnabled();
}

void AtomSceneActions::SetNodeInfoEnabled(bool enabled) {
    runtime().SetNodeInfoEnabled(enabled);
}

bool AtomSceneActions::IsBoundaryAtomsEnabled() {
    return runtime().isSurroundingsVisible();
}

void AtomSceneActions::SetBoundaryAtomsEnabled(bool enabled) {
    runtime().SetBoundaryAtomsEnabled(enabled);
}

bool AtomSceneActions::HasUnitCell() {
    return atoms::domain::hasUnitCell();
}

void AtomSceneActions::RequestForcedBuilderWindowLayout(const AtomSceneWindowLayout& layout) {
    runtime().RequestForcedBuilderWindowLayout(positionOf(layout), sizeOf(layout));
}

void AtomSceneActions::RequestForcedEditorWindowLayout(const AtomSceneWindowLayout& layout) {
    runtime().RequestForcedEditorWindowLayout(positionOf(layout), sizeOf(layout));
}

void AtomSceneActions::RequestForcedAdvancedWindowLayout(const AtomSceneWindowLayout& layout) {
    runtime().RequestForcedAdvancedWindowLayout(positionOf(layout), sizeOf(layout));
}

} // namespace atoms::application
