#include "edit/application/bond_edit_view_model.h"

#include "atoms/infrastructure/atoms_scene_runtime.h"

namespace edit::application {

bool BondEditViewModel::IsConnected(AtomsSceneRuntime* atomsSceneRuntime) {
    return atomsSceneRuntime != nullptr;
}

bool BondEditViewModel::IsBatchMode(AtomsSceneRuntime* atomsSceneRuntime) {
    return atomsSceneRuntime != nullptr && atomsSceneRuntime->isBatchMode();
}

void BondEditViewModel::CreateAllBonds(AtomsSceneRuntime* atomsSceneRuntime) {
    if (atomsSceneRuntime == nullptr) {
        return;
    }
    auto guard = atomsSceneRuntime->createBatchGuard();
    atomsSceneRuntime->createAllBonds();
}

void BondEditViewModel::ClearAllBonds(AtomsSceneRuntime* atomsSceneRuntime) {
    if (atomsSceneRuntime == nullptr) {
        return;
    }
    auto guard = atomsSceneRuntime->createBatchGuard();
    atomsSceneRuntime->clearAllBonds();
}

float BondEditViewModel::GetBondThickness(AtomsSceneRuntime* atomsSceneRuntime) {
    return atomsSceneRuntime == nullptr ? 1.0f : atomsSceneRuntime->getBondThickness();
}

void BondEditViewModel::SetBondThickness(AtomsSceneRuntime* atomsSceneRuntime, float thickness) {
    if (atomsSceneRuntime == nullptr) {
        return;
    }
    atomsSceneRuntime->setBondThickness(thickness);
    atomsSceneRuntime->updateAllBondGroupThickness();
}

float BondEditViewModel::GetBondOpacity(AtomsSceneRuntime* atomsSceneRuntime) {
    return atomsSceneRuntime == nullptr ? 1.0f : atomsSceneRuntime->getBondOpacity();
}

void BondEditViewModel::SetBondOpacity(AtomsSceneRuntime* atomsSceneRuntime, float opacity) {
    if (atomsSceneRuntime == nullptr) {
        return;
    }
    atomsSceneRuntime->setBondOpacity(opacity);
    atomsSceneRuntime->updateAllBondGroupOpacity();
}

float BondEditViewModel::GetBondScalingFactor(AtomsSceneRuntime* atomsSceneRuntime) {
    return atomsSceneRuntime == nullptr ? 1.0f : atomsSceneRuntime->getBondScalingFactor();
}

void BondEditViewModel::SetBondScalingFactorAndRebuild(
    AtomsSceneRuntime* atomsSceneRuntime,
    float scalingFactor) {
    if (atomsSceneRuntime == nullptr) {
        return;
    }
    atomsSceneRuntime->setBondScalingFactor(scalingFactor);
    auto guard = atomsSceneRuntime->createBatchGuard();
    atomsSceneRuntime->createAllBonds();
}

float BondEditViewModel::GetBondToleranceFactor(AtomsSceneRuntime* atomsSceneRuntime) {
    return atomsSceneRuntime == nullptr ? 0.10f : atomsSceneRuntime->getBondToleranceFactor();
}

void BondEditViewModel::SetBondToleranceFactorAndRebuild(
    AtomsSceneRuntime* atomsSceneRuntime,
    float toleranceFactor) {
    if (atomsSceneRuntime == nullptr) {
        return;
    }
    atomsSceneRuntime->setBondToleranceFactor(toleranceFactor);
    auto guard = atomsSceneRuntime->createBatchGuard();
    atomsSceneRuntime->createAllBonds();
}

BondPerformanceSnapshot BondEditViewModel::GetPerformanceStats(AtomsSceneRuntime* atomsSceneRuntime) {
    BondPerformanceSnapshot snapshot;
    if (atomsSceneRuntime == nullptr) {
        return snapshot;
    }

    const auto stats = atomsSceneRuntime->getBondPerformanceStats();
    snapshot.lastUpdateTime = stats.lastUpdateTime;
    snapshot.averageUpdateTime = stats.averageUpdateTime;
    snapshot.updateCount = stats.updateCount;
    return snapshot;
}

} // namespace edit::application
