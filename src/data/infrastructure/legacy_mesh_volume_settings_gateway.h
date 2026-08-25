/**
 * @file legacy_mesh_volume_settings_gateway.h
 * @brief Data Mesh volume settings port를 legacy MeshDetail singleton에 연결하는 adapter를 선언한다.
 */
#pragma once

#include "../application/data_mesh_gateway.h"

namespace data::infrastructure {

/**
 * @brief Data viewer volume controls와 MeshDetail 사이의 compatibility gateway.
 */
class LegacyMeshVolumeSettingsGateway final : public data::application::DataMeshGateway {
public:
    void RenderVolumeControls(int32_t meshId, const char* controlId, bool showHeader) override;
    void SetUiVolumeMeshVisibility(bool visible) override;
};

} // namespace data::infrastructure
