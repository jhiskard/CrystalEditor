/**
 * @file data_menu_request.h
 * @brief Data menu에서 실행할 표시 workflow 요청 DTO를 선언한다.
 *
 * @details Phase 8 책임 분리: App/Menu/ModelTree는 legacy AtomsSceneRuntime enum 대신
 * 이 domain 값을 사용한다. 문자열 label과 ImGui 렌더링은 UI 경계가 담당하고,
 * legacy enum 변환은 data/infrastructure gateway가 담당한다.
 */
#pragma once

namespace data::domain {

/**
 * @brief Data menu가 제공하는 기존 5개 workflow.
 */
enum class DataMenuRequest {
    Isosurface = 0,          ///< simple charge density isosurface workflow.
    Surface = 1,             ///< advanced grid surface workflow.
    Volumetric = 2,          ///< advanced grid volume workflow.
    Plane = 3,               ///< 2D slice plane workflow.
    MagnetizationArrow = 4   ///< magnetization arrow workflow.
};

} // namespace data::domain
