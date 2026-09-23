/**
 * @file utilities_menu_request.h
 * @brief Utilities menu에서 요청할 수 있는 feature entry를 선언한다.
 */
#pragma once

namespace utilities::domain {

/**
 * @brief MainMenuBar와 Utilities application facade 사이의 menu request 계약.
 *
 * @details Phase 9 책임 분리: 상위 UI는 Brillouin Zone concrete window나 AtomsSceneRuntime section enum을
 * 직접 알지 않고 이 enum을 통해 Utilities feature 진입만 요청한다.
 */
enum class UtilitiesMenuRequest {
    BrillouinZone = 0, ///< `Utilities > Brillouin Zone` 진입 요청.
    LatticePlane = 1   ///< `Utilities > Lattice Plane` 진입 요청.
};

} // namespace utilities::domain
