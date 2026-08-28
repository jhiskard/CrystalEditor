/**
 * @file volume_display_settings_service.h
 * @brief Mesh volume display setting service를 선언한다.
 */
#pragma once

#include "mesh_volume_settings_gateway.h"

namespace mesh::application {

/**
 * @brief MeshDetail shared volume controls 접근을 감싸는 Mesh-owned service.
 */
class VolumeDisplaySettingsService {
public:
    static void RenderVolumeControls(
        MeshVolumeSettingsGateway& gateway,
        int32_t meshId,
        const char* controlId,
        bool showHeader);

    static void SetUiVolumeMeshVisibility(MeshVolumeSettingsGateway& gateway, bool visible);
};

} // namespace mesh::application
