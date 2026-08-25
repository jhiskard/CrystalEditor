/**
 * @file volume_display_settings_service.cpp
 * @brief Data viewer volume display setting service 구현.
 */
#include "volume_display_settings_service.h"

namespace data::application {

void VolumeDisplaySettingsService::RenderVolumeControls(
    DataMeshGateway& gateway,
    int32_t meshId,
    const char* controlId,
    bool showHeader) {
    gateway.RenderVolumeControls(meshId, controlId, showHeader);
}

void VolumeDisplaySettingsService::SetUiVolumeMeshVisibility(
    DataMeshGateway& gateway,
    bool visible) {
    gateway.SetUiVolumeMeshVisibility(visible);
}

} // namespace data::application
