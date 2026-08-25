/**
 * @file volume_display_settings_service.h
 * @brief Data viewer volume display setting service를 선언한다.
 */
#pragma once

#include "data_mesh_gateway.h"

namespace data::application {

/**
 * @brief MeshDetail shared volume controls 접근을 감싸는 service.
 */
class VolumeDisplaySettingsService {
public:
    static void RenderVolumeControls(
        DataMeshGateway& gateway,
        int32_t meshId,
        const char* controlId,
        bool showHeader);

    static void SetUiVolumeMeshVisibility(DataMeshGateway& gateway, bool visible);
};

} // namespace data::application
