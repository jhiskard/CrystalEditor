/**
 * @file camera_command.h
 * @brief Viewer camera command DTO를 선언한다.
 *
 * @details Phase 10 책임 분리: Toolbar와 feature UI는 VTK camera 객체를 알지 않고,
 * cell/reciprocal-cell 축 정렬 의도만 application 경계로 전달한다. 실제 VTK camera
 * 조작과 render invalidation 순서는 legacy viewer adapter가 보존한다.
 */
#pragma once

namespace viewer::domain {

/**
 * @brief camera align 기준 좌표계를 구분한다.
 */
enum class CameraAxisSpace {
    Cell,
    ReciprocalCell,
};

/**
 * @brief 특정 cell 축 방향으로 camera를 정렬하라는 command DTO.
 */
struct CameraAxisCommand {
    CameraAxisSpace space = CameraAxisSpace::Cell; ///< cell 또는 reciprocal cell 기준.
    int axisIndex = 0; ///< 0, 1, 2 중 하나이며 legacy viewer와 같은 index 계약을 쓴다.
};

} // namespace viewer::domain
