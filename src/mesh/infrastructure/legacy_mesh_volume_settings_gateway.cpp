/**
 * @file legacy_mesh_volume_settings_gateway.cpp
 * @brief Mesh volume settings legacy adapter를 구현한다.
 */
#include "legacy_mesh_volume_settings_gateway.h"

#include "ui/windows/mesh_detail_window.h"

namespace mesh::infrastructure {

void LegacyMeshVolumeSettingsGateway::RenderVolumeControls(
    int32_t meshId,
    const char* controlId,
    bool showHeader) {
    MeshDetail::Instance().RenderVolumeControls(meshId, controlId, showHeader);
}

void LegacyMeshVolumeSettingsGateway::SetUiVolumeMeshVisibility(bool visible) {
    MeshDetail::Instance().SetUiVolumeMeshVisibility(visible);
}

} // namespace mesh::infrastructure
