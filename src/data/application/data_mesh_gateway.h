/**
 * @file data_mesh_gateway.h
 * @brief Data application layer가 MeshDetail volume control에 접근하기 위한 port를 선언한다.
 */
#pragma once

#include <cstdint>

namespace data::application {

/**
 * @brief volume/surface/plane control 중 Data viewer가 재사용하는 legacy mesh UI port.
 */
class DataMeshGateway {
public:
    virtual ~DataMeshGateway() = default;

    /**
     * @brief legacy MeshDetail volume controls 렌더링을 위임한다.
     *
     * @details ImGui 타입을 application header에 노출하지 않고 기존 label/id 계약만 전달한다.
     */
    virtual void RenderVolumeControls(int32_t meshId, const char* controlId, bool showHeader) = 0;

    /**
     * @brief volume mesh visibility UI snapshot을 legacy MeshDetail에 반영한다.
     */
    virtual void SetUiVolumeMeshVisibility(bool visible) = 0;
};

} // namespace data::application
