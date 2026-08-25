/**
 * @file legacy_mesh_volume_settings_gateway.cpp
 * @brief Data Mesh volume settings legacy adapter 구현.
 */
#include "legacy_mesh_volume_settings_gateway.h"

#include "../../mesh_detail.h"

namespace data::infrastructure {

void LegacyMeshVolumeSettingsGateway::RenderVolumeControls(
    int32_t meshId,
    const char* controlId,
    bool showHeader) {
    MeshDetail::Instance().RenderVolumeControls(meshId, controlId, showHeader);
}

void LegacyMeshVolumeSettingsGateway::SetUiVolumeMeshVisibility(bool visible) {
    MeshDetail::Instance().SetUiVolumeMeshVisibility(visible);
}

} // namespace data::infrastructure
