/**
 * @file atoms_scene_edit_gateway.cpp
 * @brief Implements the Edit adapter for legacy AtomsSceneRuntime.
 */
#include "atoms_scene_edit_gateway.h"

#include "atoms/infrastructure/atoms_scene_runtime.h"

namespace atoms::infrastructure {

AtomsSceneEditGateway::AtomsSceneEditGateway(AtomsSceneRuntime* atomsSceneRuntime)
    : m_atomsSceneRuntime(atomsSceneRuntime) {}

AtomsSceneRuntime& AtomsSceneEditGateway::atomsSceneRuntime() const {
    return m_atomsSceneRuntime != nullptr ? *m_atomsSceneRuntime : AtomsSceneRuntime::Instance();
}

void AtomsSceneEditGateway::RequestSection(edit::domain::EditSection section) {
    switch (section) {
    case edit::domain::EditSection::Atoms:
        atomsSceneRuntime().RequestEditorSection(AtomsSceneRuntime::EditorSectionRequest::Atoms);
        return;
    case edit::domain::EditSection::Bonds:
        atomsSceneRuntime().RequestEditorSection(AtomsSceneRuntime::EditorSectionRequest::Bonds);
        return;
    case edit::domain::EditSection::Cell:
        atomsSceneRuntime().RequestEditorSection(AtomsSceneRuntime::EditorSectionRequest::Cell);
        return;
    }
}

void AtomsSceneEditGateway::RenderCreatedAtomsWindow(bool* openWindow) {
    atomsSceneRuntime().RenderCreatedAtomsWindow(openWindow);
}

void AtomsSceneEditGateway::RenderBondsManagementWindow(bool* openWindow) {
    atomsSceneRuntime().RenderBondsManagementWindow(openWindow);
}

void AtomsSceneEditGateway::RenderCellInformationWindow(bool* openWindow) {
    atomsSceneRuntime().RenderCellInformationWindow(openWindow);
}

void AtomsSceneEditGateway::ApplyAtomChanges() {
    atomsSceneRuntime().applyAtomChanges();
}

void AtomsSceneEditGateway::ApplyCellChanges() {
    atomsSceneRuntime().applyCellChanges();
}

} // namespace atoms::infrastructure
