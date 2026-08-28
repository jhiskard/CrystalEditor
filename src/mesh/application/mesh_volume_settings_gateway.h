/**
 * @file mesh_volume_settings_gateway.h
 * @brief Mesh volume display control gateway를 선언한다.
 *
 * @details Phase 10 책임 분리: Data feature가 MeshDetail singleton state를 직접 소유하지
 * 않도록 Mesh application 경계에서 volume control rendering과 visibility snapshot을 맡는다.
 */
#pragma once

#include <cstdint>

namespace mesh::application {

/**
 * @brief Mesh volume display UI/state에 접근하는 port.
 */
class MeshVolumeSettingsGateway {
public:
    virtual ~MeshVolumeSettingsGateway() = default;

    virtual void RenderVolumeControls(int32_t meshId, const char* controlId, bool showHeader) = 0;
    virtual void SetUiVolumeMeshVisibility(bool visible) = 0;
};

} // namespace mesh::application
