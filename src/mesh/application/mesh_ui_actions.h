#pragma once

#include "enum/viewer_enums.h"
#include "enum/mesh_group_enum.h"
#include "mesh/domain/volume_render_settings.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mesh::application {

struct MeshUiSnapshot {
    int32_t id { -1 };
    std::string name;
    bool exists { false };
    bool isXsfStructure { false };

    bool hasEdgeMesh { false };
    bool hasFaceMesh { false };
    bool hasVolumeMesh { false };
    bool volumeRenderingAvailable { false };

    bool edgeVisibility { false };
    bool faceVisibility { false };
    bool volumeVisibility { true };

    std::array<double, 3> edgeColor { 0.0, 0.0, 0.0 };
    std::array<double, 3> faceColor { 0.0, 0.0, 0.0 };
    std::array<double, 3> faceEdgeColor { 0.0, 0.0, 0.0 };
    std::array<double, 3> volumeMeshColor { 0.0, 0.0, 0.0 };
    std::array<double, 3> volumeMeshEdgeColor { 0.0, 0.0, 0.0 };

    double edgeOpacity { 0.0 };
    double faceOpacity { 0.0 };
    double volumeMeshOpacity { 1.0 };

    mesh::domain::VolumeRenderMode volumeRenderMode { mesh::domain::VolumeRenderMode::Surface };
    mesh::domain::VolumeColorPreset volumeColorPreset { mesh::domain::VolumeColorPreset::Rainbow };
    mesh::domain::VolumeQuality volumeQuality { mesh::domain::VolumeQuality::High };
    double volumeColorMidpoint { 0.5 };
    double volumeColorSharpness { 0.0 };
    double volumeWindow { 1.0 };
    double volumeLevel { 0.5 };
    double volumeRenderOpacityMin { 0.0 };
    double volumeRenderOpacityMax { 0.8 };
    int volumeSampleDistanceIndex { 2 };
    std::array<double, 2> volumeDataRange { 0.0, 1.0 };
};

struct MeshVolumeDisplaySettingsSnapshot {
    mesh::domain::VolumeRenderMode renderMode { mesh::domain::VolumeRenderMode::Surface };
    bool volumeVisibility { true };
    mesh::domain::VolumeColorPreset colorPreset { mesh::domain::VolumeColorPreset::Rainbow };
    mesh::domain::VolumeQuality quality { mesh::domain::VolumeQuality::High };
    double colorMidpoint { 0.5 };
    double colorSharpness { 0.0 };
    double window { 1.0 };
    double level { 0.5 };
    double opacityMin { 0.0 };
    double opacityMax { 0.8 };
    int sampleDistanceIndex { 2 };
    std::array<double, 3> meshColor { 0.0, 0.0, 0.0 };
    double meshOpacity { 1.0 };
    std::array<double, 3> meshEdgeColor { 0.0, 0.0, 0.0 };
};

struct MeshTreeGridNode {
    int32_t id { -1 };
    std::string name;
};

enum class MeshTreeVisibilityState {
    Hidden = 0,
    Partial = 1,
    Visible = 2
};

struct MeshTreeNodeSnapshot {
    MeshUiSnapshot mesh;
    MeshTreeVisibilityState visibilityState { MeshTreeVisibilityState::Visible };
    bool hiddenInMeshTree { false };
    std::vector<MeshTreeNodeSnapshot> children;
};

struct MeshGroupSnapshot {
    int32_t id { -1 };
    std::string name;
    MeshGroupType type { MeshGroupType::INVALID };
    bool visible { false };
    float pointSize { 0.0f };
    std::array<double, 3> color { 0.0, 0.0, 0.0 };
};

class MeshUiActions {
public:
    static MeshTreeNodeSnapshot GetMeshTreeRootSnapshot();
    static MeshUiSnapshot GetMeshSnapshot(int32_t meshId);
    static std::vector<MeshTreeGridNode> GetChildGridNodes(int32_t structureId);

    static void ShowMesh(int32_t meshId);
    static void HideMesh(int32_t meshId);
    static void DeleteMesh(int32_t meshId);
    static void DeleteXsfStructure(int32_t structureId);
    static void SetAllDisplayMode(MeshDisplayMode mode);
    static void SetUiVolumeMeshVisibility(bool visible);

    static bool HasSharedVolumeDisplaySettings();
    static void EnsureSharedVolumeDisplaySettingsFromMesh(int32_t meshId);
    static MeshVolumeDisplaySettingsSnapshot GetSharedVolumeDisplaySettings();
    static void SetSharedVolumeDisplaySettings(const MeshVolumeDisplaySettingsSnapshot& settings);
    static bool GetGlobalVolumeDataRange(double& minOut, double& maxOut);
    static bool GetVolumeDataRange(int32_t meshId, double& minOut, double& maxOut);
    static double FindNearestTargetVolumeDataValue(
        int32_t meshId,
        bool useSharedTargets,
        double target,
        double fallback,
        double rangeMin,
        double rangeMax);

    static void SetEdgeMeshVisibility(int32_t meshId, bool visible);
    static void SetEdgeMeshColor(int32_t meshId, float r, float g, float b);
    static void SetEdgeMeshOpacity(int32_t meshId, float opacity);
    static void SetFaceMeshVisibility(int32_t meshId, bool visible);
    static void SetFaceMeshColor(int32_t meshId, float r, float g, float b);
    static void SetFaceMeshOpacity(int32_t meshId, float opacity);
    static void SetFaceMeshEdgeColor(int32_t meshId, float r, float g, float b);

    static void SetTargetVolumeMeshVisibility(int32_t meshId, bool useSharedTargets, bool visible);
    static void SetTargetVolumeMeshColor(int32_t meshId, bool useSharedTargets, float r, float g, float b);
    static void SetTargetVolumeMeshOpacity(int32_t meshId, bool useSharedTargets, float opacity);
    static void SetTargetVolumeMeshEdgeColor(int32_t meshId, bool useSharedTargets, float r, float g, float b);
    static void SetTargetVolumeRenderMode(
        int32_t meshId,
        bool useSharedTargets,
        mesh::domain::VolumeRenderMode mode);
    static void SetTargetVolumeColorPreset(
        int32_t meshId,
        bool useSharedTargets,
        mesh::domain::VolumeColorPreset preset);
    static void SetTargetVolumeColorCurve(
        int32_t meshId,
        bool useSharedTargets,
        double midpoint,
        double sharpness);
    static void SetTargetVolumeWindowLevel(int32_t meshId, bool useSharedTargets, double window, double level);
    static void SetTargetVolumeQuality(
        int32_t meshId,
        bool useSharedTargets,
        mesh::domain::VolumeQuality quality);
    static void SetTargetVolumeSampleDistanceIndex(int32_t meshId, bool useSharedTargets, int index);
    static void SetTargetVolumeRenderOpacityMin(int32_t meshId, bool useSharedTargets, float opacity);
    static void SetTargetVolumeRenderOpacity(int32_t meshId, bool useSharedTargets, float opacity);

    static std::vector<MeshGroupSnapshot> GetMeshGroups(int32_t meshId);
    static std::optional<MeshGroupSnapshot> GetMeshGroup(int32_t meshId, int32_t groupId);
    static const char* GetMeshGroupTypeLabel(MeshGroupType type);
    static void SetMeshGroupVisibility(int32_t meshId, int32_t groupId, bool visible);
    static void SetMeshGroupPointSize(int32_t meshId, int32_t groupId, float size);
    static void SetMeshGroupColor(int32_t meshId, int32_t groupId, float r, float g, float b);
    static void DeleteMeshGroup(int32_t meshId, int32_t groupId);
};

}  // namespace mesh::application
