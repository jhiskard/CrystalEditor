/**
 * @file volume_display_settings_service.cpp
 * @brief Mesh volume display setting service를 구현한다.
 */
#include "volume_display_settings_service.h"

namespace mesh::application {

void VolumeDisplaySettingsService::RenderVolumeControls(
    MeshVolumeSettingsGateway& gateway,
    int32_t meshId,
    const char* controlId,
    bool showHeader) {
    gateway.RenderVolumeControls(meshId, controlId, showHeader);
}

void VolumeDisplaySettingsService::SetUiVolumeMeshVisibility(
    MeshVolumeSettingsGateway& gateway,
    bool visible) {
    gateway.SetUiVolumeMeshVisibility(visible);
}

} // namespace mesh::application
