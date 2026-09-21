#include "mesh/application/mesh_ui_actions.h"

#include "mesh/application/mesh_manager.h"
#include "mesh/application/volume_display_settings_service.h"
#include "mesh/domain/lcrs_tree.h"
#include "mesh/infrastructure/legacy_mesh_volume_settings_gateway.h"
#include "mesh/infrastructure/mesh.h"
#include "mesh/infrastructure/mesh_group.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

namespace mesh::application {
namespace {

std::array<double, 3> copyColor(const double* color, const std::array<double, 3>& fallback = { 0.0, 0.0, 0.0 }) {
    if (color == nullptr) {
        return fallback;
    }
    return { color[0], color[1], color[2] };
}

MeshUiSnapshot makeSnapshot(const Mesh* mesh) {
    MeshUiSnapshot snapshot;
    if (mesh == nullptr) {
        return snapshot;
    }

    snapshot.exists = true;
    snapshot.id = mesh->GetId();
    snapshot.name = mesh->GetName() ? mesh->GetName() : "";
    snapshot.isXsfStructure = mesh->IsXsfStructure();

    snapshot.hasEdgeMesh = mesh->GetEdgeMeshActor() != nullptr;
    snapshot.hasFaceMesh = mesh->GetFaceMeshActor() != nullptr;
    snapshot.hasVolumeMesh = mesh->GetVolumeMeshActor() != nullptr;
    snapshot.volumeRenderingAvailable = mesh->IsVolumeRenderingAvailable();

    if (snapshot.hasEdgeMesh) {
        snapshot.edgeVisibility = mesh->GetEdgeMeshVisibility();
        snapshot.edgeColor = copyColor(mesh->GetEdgeMeshColor());
        snapshot.edgeOpacity = mesh->GetEdgeMeshOpacity();
    }
    if (snapshot.hasFaceMesh) {
        snapshot.faceVisibility = mesh->GetFaceMeshVisibility();
        snapshot.faceColor = copyColor(mesh->GetFaceMeshColor());
        snapshot.faceEdgeColor = copyColor(mesh->GetFaceMeshEdgeColor());
        snapshot.faceOpacity = mesh->GetFaceMeshOpacity();
    }
    if (snapshot.hasVolumeMesh) {
        snapshot.volumeVisibility = mesh->GetVolumeMeshVisibility();
        snapshot.volumeMeshColor = copyColor(mesh->GetVolumeMeshColor());
        snapshot.volumeMeshEdgeColor = copyColor(mesh->GetVolumeMeshEdgeColor());
        snapshot.volumeMeshOpacity = mesh->GetVolumeMeshOpacity();
        snapshot.volumeRenderMode = mesh->GetVolumeRenderMode();
        snapshot.volumeColorPreset = mesh->GetVolumeColorPreset();
        snapshot.volumeQuality = mesh->GetVolumeQuality();
        snapshot.volumeColorMidpoint = mesh->GetVolumeColorMidpoint();
        snapshot.volumeColorSharpness = mesh->GetVolumeColorSharpness();
        snapshot.volumeWindow = mesh->GetVolumeWindow();
        snapshot.volumeLevel = mesh->GetVolumeLevel();
        snapshot.volumeRenderOpacityMin = mesh->GetVolumeRenderOpacityMin();
        snapshot.volumeRenderOpacityMax = mesh->GetVolumeRenderOpacity();
        snapshot.volumeSampleDistanceIndex = mesh->GetVolumeSampleDistanceIndex();
        const double* range = mesh->GetVolumeDataRange();
        if (range != nullptr) {
            snapshot.volumeDataRange = { range[0], range[1] };
        }
    }

    return snapshot;
}

MeshVolumeDisplaySettingsSnapshot makeSettingsSnapshot(const MeshManager::VolumeDisplaySettings& settings) {
    MeshVolumeDisplaySettingsSnapshot snapshot;
    snapshot.renderMode = settings.renderMode;
    snapshot.volumeVisibility = settings.volumeVisibility;
    snapshot.colorPreset = settings.colorPreset;
    snapshot.quality = settings.quality;
    snapshot.colorMidpoint = settings.colorMidpoint;
    snapshot.colorSharpness = settings.colorSharpness;
    snapshot.window = settings.window;
    snapshot.level = settings.level;
    snapshot.opacityMin = settings.opacityMin;
    snapshot.opacityMax = settings.opacityMax;
    snapshot.sampleDistanceIndex = settings.sampleDistanceIndex;
    snapshot.meshColor = { settings.meshColor[0], settings.meshColor[1], settings.meshColor[2] };
    snapshot.meshOpacity = settings.meshOpacity;
    snapshot.meshEdgeColor = { settings.meshEdgeColor[0], settings.meshEdgeColor[1], settings.meshEdgeColor[2] };
    return snapshot;
}

MeshManager::VolumeDisplaySettings makeManagerSettings(const MeshVolumeDisplaySettingsSnapshot& snapshot) {
    MeshManager::VolumeDisplaySettings settings;
    settings.renderMode = snapshot.renderMode;
    settings.volumeVisibility = snapshot.volumeVisibility;
    settings.colorPreset = snapshot.colorPreset;
    settings.quality = snapshot.quality;
    settings.colorMidpoint = snapshot.colorMidpoint;
    settings.colorSharpness = snapshot.colorSharpness;
    settings.window = snapshot.window;
    settings.level = snapshot.level;
    settings.opacityMin = snapshot.opacityMin;
    settings.opacityMax = snapshot.opacityMax;
    settings.sampleDistanceIndex = snapshot.sampleDistanceIndex;
    settings.meshColor[0] = snapshot.meshColor[0];
    settings.meshColor[1] = snapshot.meshColor[1];
    settings.meshColor[2] = snapshot.meshColor[2];
    settings.meshOpacity = snapshot.meshOpacity;
    settings.meshEdgeColor[0] = snapshot.meshEdgeColor[0];
    settings.meshEdgeColor[1] = snapshot.meshEdgeColor[1];
    settings.meshEdgeColor[2] = snapshot.meshEdgeColor[2];
    return settings;
}

void applyToTargetVolumeMeshes(
    int32_t meshId,
    bool useSharedTargets,
    const std::function<void(Mesh&)>& callback) {
    MeshManager& meshManager = MeshManager::Instance();
    if (useSharedTargets) {
        meshManager.GetMeshTree()->TraverseTree([&](const TreeNode* node, void*) {
            Mesh* mesh = meshManager.GetMeshByIdMutable(node->GetId());
            if (mesh == nullptr || mesh->GetVolumeMeshActor() == nullptr) {
                return;
            }
            callback(*mesh);
        });
        return;
    }

    Mesh* mesh = meshManager.GetMeshByIdMutable(meshId);
    if (mesh == nullptr || mesh->GetVolumeMeshActor() == nullptr) {
        return;
    }
    callback(*mesh);
}

MeshGroupSnapshot makeGroupSnapshot(const MeshGroup& group) {
    MeshGroupSnapshot snapshot;
    snapshot.id = group.GetId();
    snapshot.name = group.GetName() ? group.GetName() : "";
    snapshot.type = group.GetGroupType();
    snapshot.visible = group.GetVisibility();
    snapshot.pointSize = group.GetPointSize();
    snapshot.color = copyColor(group.GetGroupColor());
    return snapshot;
}

MeshTreeVisibilityState toTreeVisibilityState(IconState state) {
    switch (state) {
        case IconState::HIDDEN:
            return MeshTreeVisibilityState::Hidden;
        case IconState::PARTIAL:
            return MeshTreeVisibilityState::Partial;
        case IconState::VISIBLE:
            return MeshTreeVisibilityState::Visible;
        case IconState::INVALID:
        default:
            return MeshTreeVisibilityState::Hidden;
    }
}

MeshTreeNodeSnapshot makeTreeNodeSnapshot(const TreeNode* node, bool parentIsXsfStructure) {
    MeshTreeNodeSnapshot snapshot;
    if (node == nullptr) {
        return snapshot;
    }

    snapshot.mesh = makeSnapshot(MeshManager::Instance().GetMeshById(node->GetId()));
    if (!snapshot.mesh.exists) {
        return snapshot;
    }

    snapshot.visibilityState = toTreeVisibilityState(node->GetIconState());
    snapshot.hiddenInMeshTree = parentIsXsfStructure && !snapshot.mesh.isXsfStructure;

    const TreeNode* child = node->GetLeftChild();
    while (child != nullptr) {
        MeshTreeNodeSnapshot childSnapshot = makeTreeNodeSnapshot(child, snapshot.mesh.isXsfStructure);
        if (childSnapshot.mesh.exists) {
            snapshot.children.push_back(std::move(childSnapshot));
        }
        child = child->GetRightSibling();
    }

    return snapshot;
}

}  // namespace

MeshTreeNodeSnapshot MeshUiActions::GetMeshTreeRootSnapshot() {
    const LcrsTreeUPtr& tree = MeshManager::Instance().GetMeshTree();
    return tree ? makeTreeNodeSnapshot(tree->GetRoot(), false) : MeshTreeNodeSnapshot {};
}

MeshUiSnapshot MeshUiActions::GetMeshSnapshot(int32_t meshId) {
    return makeSnapshot(MeshManager::Instance().GetMeshById(meshId));
}

std::vector<MeshTreeGridNode> MeshUiActions::GetChildGridNodes(int32_t structureId) {
    std::vector<MeshTreeGridNode> nodes;
    const LcrsTreeUPtr& tree = MeshManager::Instance().GetMeshTree();
    if (!tree) {
        return nodes;
    }

    const TreeNode* structureNode = tree->GetTreeNodeById(structureId);
    if (structureNode == nullptr) {
        return nodes;
    }

    const TreeNode* child = structureNode->GetLeftChild();
    while (child != nullptr) {
        MeshUiSnapshot snapshot = GetMeshSnapshot(child->GetId());
        if (snapshot.exists && !snapshot.isXsfStructure) {
            nodes.push_back(MeshTreeGridNode { child->GetId(), snapshot.name });
        }
        child = child->GetRightSibling();
    }
    return nodes;
}

void MeshUiActions::ShowMesh(int32_t meshId) {
    MeshManager::Instance().ShowMesh(meshId);
}

void MeshUiActions::HideMesh(int32_t meshId) {
    MeshManager::Instance().HideMesh(meshId);
}

void MeshUiActions::DeleteMesh(int32_t meshId) {
    MeshManager::Instance().DeleteMesh(meshId);
}

void MeshUiActions::DeleteXsfStructure(int32_t structureId) {
    MeshManager::Instance().DeleteXsfStructure(structureId);
}

void MeshUiActions::SetAllDisplayMode(MeshDisplayMode mode) {
    MeshManager::Instance().SetAllDisplayMode(mode);
}

void MeshUiActions::SetUiVolumeMeshVisibility(bool visible) {
    mesh::infrastructure::LegacyMeshVolumeSettingsGateway volumeGateway;
    VolumeDisplaySettingsService::SetUiVolumeMeshVisibility(volumeGateway, visible);
}

bool MeshUiActions::HasSharedVolumeDisplaySettings() {
    return MeshManager::Instance().HasSharedVolumeDisplaySettings();
}

void MeshUiActions::EnsureSharedVolumeDisplaySettingsFromMesh(int32_t meshId) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh == nullptr) {
        return;
    }
    MeshManager::Instance().EnsureSharedVolumeDisplaySettingsFromMesh(*mesh);
}

MeshVolumeDisplaySettingsSnapshot MeshUiActions::GetSharedVolumeDisplaySettings() {
    return makeSettingsSnapshot(MeshManager::Instance().GetSharedVolumeDisplaySettings());
}

void MeshUiActions::SetSharedVolumeDisplaySettings(const MeshVolumeDisplaySettingsSnapshot& settings) {
    MeshManager::Instance().SetSharedVolumeDisplaySettings(makeManagerSettings(settings));
}

bool MeshUiActions::GetGlobalVolumeDataRange(double& minOut, double& maxOut) {
    return MeshManager::Instance().GetGlobalVolumeDataRange(minOut, maxOut);
}

bool MeshUiActions::GetVolumeDataRange(int32_t meshId, double& minOut, double& maxOut) {
    const Mesh* mesh = MeshManager::Instance().GetMeshById(meshId);
    if (mesh == nullptr || mesh->GetVolumeMeshActor() == nullptr) {
        minOut = 0.0;
        maxOut = 1.0;
        return false;
    }

    const double* range = mesh->GetVolumeDataRange();
    if (range == nullptr) {
        minOut = 0.0;
        maxOut = 1.0;
        return false;
    }

    minOut = range[0];
    maxOut = range[1];
    return true;
}

double MeshUiActions::FindNearestTargetVolumeDataValue(
    int32_t meshId,
    bool useSharedTargets,
    double target,
    double fallback,
    double rangeMin,
    double rangeMax) {
    bool found = false;
    double nearest = std::clamp(fallback, rangeMin, rangeMax);
    double nearestDistance = 0.0;
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [&](Mesh& mesh) {
        double candidate = 0.0;
        if (!mesh.FindNearestVolumeDataValue(target, candidate)) {
            return;
        }
        candidate = std::clamp(candidate, rangeMin, rangeMax);
        const double distance = std::abs(candidate - target);
        if (!found || distance < nearestDistance) {
            found = true;
            nearest = candidate;
            nearestDistance = distance;
        }
    });
    return nearest;
}

void MeshUiActions::SetEdgeMeshVisibility(int32_t meshId, bool visible) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh != nullptr) {
        mesh->SetEdgeMeshVisibility(visible);
    }
}

void MeshUiActions::SetEdgeMeshColor(int32_t meshId, float r, float g, float b) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh != nullptr) {
        mesh->SetEdgeMeshColor(r, g, b);
    }
}

void MeshUiActions::SetEdgeMeshOpacity(int32_t meshId, float opacity) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh != nullptr) {
        mesh->SetEdgeMeshOpacity(opacity);
    }
}

void MeshUiActions::SetFaceMeshVisibility(int32_t meshId, bool visible) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh != nullptr) {
        mesh->SetFaceMeshVisibility(visible);
    }
}

void MeshUiActions::SetFaceMeshColor(int32_t meshId, float r, float g, float b) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh != nullptr) {
        mesh->SetFaceMeshColor(r, g, b);
    }
}

void MeshUiActions::SetFaceMeshOpacity(int32_t meshId, float opacity) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh != nullptr) {
        mesh->SetFaceMeshOpacity(opacity);
    }
}

void MeshUiActions::SetFaceMeshEdgeColor(int32_t meshId, float r, float g, float b) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh != nullptr) {
        mesh->SetFaceMeshEdgeColor(r, g, b);
    }
}

void MeshUiActions::SetTargetVolumeMeshVisibility(int32_t meshId, bool useSharedTargets, bool visible) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.volumeVisibility = visible;
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [visible](Mesh& mesh) {
        mesh.SetVolumeMeshVisibility(visible);
    });
}

void MeshUiActions::SetTargetVolumeMeshColor(int32_t meshId, bool useSharedTargets, float r, float g, float b) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.meshColor = { r, g, b };
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [r, g, b](Mesh& mesh) {
        mesh.SetVolumeMeshColor(r, g, b);
    });
}

void MeshUiActions::SetTargetVolumeMeshOpacity(int32_t meshId, bool useSharedTargets, float opacity) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.meshOpacity = opacity;
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [opacity](Mesh& mesh) {
        mesh.SetVolumeMeshOpacity(opacity);
    });
}

void MeshUiActions::SetTargetVolumeMeshEdgeColor(int32_t meshId, bool useSharedTargets, float r, float g, float b) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.meshEdgeColor = { r, g, b };
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [r, g, b](Mesh& mesh) {
        mesh.SetVolumeMeshEdgeColor(r, g, b);
    });
}

void MeshUiActions::SetTargetVolumeRenderMode(
    int32_t meshId,
    bool useSharedTargets,
    mesh::domain::VolumeRenderMode mode) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.renderMode = mode;
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [mode](Mesh& mesh) {
        mesh.SetVolumeRenderMode(mode);
    });
}

void MeshUiActions::SetTargetVolumeColorPreset(
    int32_t meshId,
    bool useSharedTargets,
    mesh::domain::VolumeColorPreset preset) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.colorPreset = preset;
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [preset](Mesh& mesh) {
        mesh.SetVolumeColorPreset(preset);
    });
}

void MeshUiActions::SetTargetVolumeColorCurve(
    int32_t meshId,
    bool useSharedTargets,
    double midpoint,
    double sharpness) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.colorMidpoint = midpoint;
        settings.colorSharpness = sharpness;
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [midpoint, sharpness](Mesh& mesh) {
        mesh.SetVolumeColorCurve(midpoint, sharpness);
    });
}

void MeshUiActions::SetTargetVolumeWindowLevel(
    int32_t meshId,
    bool useSharedTargets,
    double window,
    double level) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.window = window;
        settings.level = level;
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [window, level](Mesh& mesh) {
        mesh.SetVolumeWindowLevel(window, level);
    });
}

void MeshUiActions::SetTargetVolumeQuality(
    int32_t meshId,
    bool useSharedTargets,
    mesh::domain::VolumeQuality quality) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.quality = quality;
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [quality](Mesh& mesh) {
        mesh.SetVolumeQuality(quality);
    });
}

void MeshUiActions::SetTargetVolumeSampleDistanceIndex(int32_t meshId, bool useSharedTargets, int index) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.sampleDistanceIndex = index;
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [index](Mesh& mesh) {
        mesh.SetVolumeSampleDistanceIndex(index);
    });
}

void MeshUiActions::SetTargetVolumeRenderOpacityMin(int32_t meshId, bool useSharedTargets, float opacity) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.opacityMin = opacity;
        if (settings.opacityMin > settings.opacityMax) {
            settings.opacityMin = settings.opacityMax;
        }
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [opacity](Mesh& mesh) {
        mesh.SetVolumeRenderOpacityMin(opacity);
    });
}

void MeshUiActions::SetTargetVolumeRenderOpacity(int32_t meshId, bool useSharedTargets, float opacity) {
    if (useSharedTargets) {
        MeshVolumeDisplaySettingsSnapshot settings = GetSharedVolumeDisplaySettings();
        settings.opacityMax = opacity;
        if (settings.opacityMax < settings.opacityMin) {
            settings.opacityMin = settings.opacityMax;
        }
        SetSharedVolumeDisplaySettings(settings);
    }
    applyToTargetVolumeMeshes(meshId, useSharedTargets, [opacity](Mesh& mesh) {
        mesh.SetVolumeRenderOpacity(opacity);
    });
}

std::vector<MeshGroupSnapshot> MeshUiActions::GetMeshGroups(int32_t meshId) {
    std::vector<MeshGroupSnapshot> groups;
    const Mesh* mesh = MeshManager::Instance().GetMeshById(meshId);
    if (mesh == nullptr) {
        return groups;
    }

    for (const MeshGroupUPtr& group : mesh->GetMeshGroups()) {
        if (group != nullptr) {
            groups.push_back(makeGroupSnapshot(*group));
        }
    }
    return groups;
}

std::optional<MeshGroupSnapshot> MeshUiActions::GetMeshGroup(int32_t meshId, int32_t groupId) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh == nullptr) {
        return std::nullopt;
    }

    MeshGroup* group = mesh->GetMeshGroupByIdMutable(groupId);
    if (group == nullptr) {
        return std::nullopt;
    }
    return makeGroupSnapshot(*group);
}

const char* MeshUiActions::GetMeshGroupTypeLabel(MeshGroupType type) {
    return MeshGroup::GetMeshGroupTypeStr(type);
}

void MeshUiActions::SetMeshGroupVisibility(int32_t meshId, int32_t groupId, bool visible) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh == nullptr) {
        return;
    }
    MeshGroup* group = mesh->GetMeshGroupByIdMutable(groupId);
    if (group != nullptr) {
        group->SetVisibility(visible);
    }
}

void MeshUiActions::SetMeshGroupPointSize(int32_t meshId, int32_t groupId, float size) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh == nullptr) {
        return;
    }
    MeshGroup* group = mesh->GetMeshGroupByIdMutable(groupId);
    if (group != nullptr) {
        group->SetPointSize(size);
    }
}

void MeshUiActions::SetMeshGroupColor(int32_t meshId, int32_t groupId, float r, float g, float b) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh == nullptr) {
        return;
    }
    MeshGroup* group = mesh->GetMeshGroupByIdMutable(groupId);
    if (group != nullptr) {
        group->SetGroupColor(r, g, b);
    }
}

void MeshUiActions::DeleteMeshGroup(int32_t meshId, int32_t groupId) {
    Mesh* mesh = MeshManager::Instance().GetMeshByIdMutable(meshId);
    if (mesh != nullptr) {
        mesh->DeleteMeshGroup(groupId);
    }
}

}  // namespace mesh::application
