/**
 * @file picking_result.h
 * @brief Viewer picking 결과 DTO를 선언한다.
 *
 * @details Phase 10 책임 분리: VtkViewer는 VTK picker 결과를 이 DTO로 변환하고,
 * Measurement application public API는 `vtkActor*`를 노출하지 않는다. `actorHandle`은
 * legacy infrastructure adapter 내부에서만 VTK pointer로 복원한다.
 */
#pragma once

#include <array>

namespace viewer::domain {

/**
 * @brief feature input dispatcher로 전달되는 picking 결과.
 */
struct PickingResult {
    bool hit = false; ///< true이면 actorHandle/worldPosition이 유효하다.
    void* actorHandle = nullptr; ///< VTK를 노출하지 않는 opaque scene actor handle.
    std::array<double, 3> worldPosition {0.0, 0.0, 0.0}; ///< picker world position.
    bool ctrlDown = false; ///< host input modifier 보존용.
    bool shiftDown = false; ///< host input modifier 보존용.
    bool superDown = false; ///< host input modifier 보존용.
};

} // namespace viewer::domain
