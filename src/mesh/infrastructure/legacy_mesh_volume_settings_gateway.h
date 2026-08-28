/**
 * @file legacy_mesh_volume_settings_gateway.h
 * @brief Mesh volume settings port를 legacy MeshDetail singleton에 연결한다.
 */
#pragma once

#include "../application/mesh_volume_settings_gateway.h"

namespace mesh::infrastructure {

/**
 * @brief MeshDetail volume controls compatibility gateway.
 */
class LegacyMeshVolumeSettingsGateway final
    : public mesh::application::MeshVolumeSettingsGateway {
public:
    void RenderVolumeControls(int32_t meshId, const char* controlId, bool showHeader) override;
    void SetUiVolumeMeshVisibility(bool visible) override;
};

} // namespace mesh::infrastructure
