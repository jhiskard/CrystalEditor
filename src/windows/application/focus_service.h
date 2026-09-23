/**
 * @file focus_service.h
 * @brief App menu와 layout에서 요청하는 window focus 재시도 상태를 관리한다.
 *
 * @details Phase 4 책임 분리로 focus target enum, retry count, window title mapping을
 * App 구현부 밖으로 이동한다. Header는 UI toolkit concrete type을 노출하지 않는다.
 */
#pragma once

#include "../domain/window_id.h"
#include "../domain/window_state.h"

namespace windows::application {

/**
 * @brief 지연 focus 이동 대상 window.
 */
enum class FocusTarget {
    None,                         ///< focus 이동 요청 없음.
    ModelTree,                    ///< Model Tree window.
    PeriodicTable,                ///< Periodic Table window.
    CrystalTemplates,             ///< Crystal Templates window.
    BrillouinZonePlot,            ///< Brillouin Zone Plot window.
    LatticePlane,                 ///< Lattice Plane window.
    CreatedAtoms,                 ///< Created Atoms window.
    BondsManagement,              ///< Bonds Management window.
    CellInformation,              ///< Cell Information window.
    ChargeDensityViewer,          ///< Charge Density Viewer window.
    SliceViewer,                  ///< 2D Slice Viewer window.
    MagnetizationArrowViewer,     ///< Magnetization Arrow Viewer window.
};

/**
 * @brief 몇 프레임 동안 재시도할 pending focus 요청 상태.
 */
struct FocusRequestState {
    FocusTarget target { FocusTarget::None }; ///< focus 이동 대상.
    int passesRemaining = 0;                  ///< focus 재시도 남은 frame 수.
};

/**
 * @brief focus target과 ImGui window title mapping을 소유하는 application service.
 */
class FocusService {
public:
    /**
     * @brief target window로 focus 이동을 요청한다.
     *
     * @param[in,out] state 갱신할 pending focus state.
     * @param[in] target focus 이동 대상.
     * @post retry pass가 Phase 3 기준인 2 frame으로 설정된다.
     */
    static void Request(FocusRequestState& state, FocusTarget target);

    /**
     * @brief pending focus 요청을 초기화한다.
     */
    static void Clear(FocusRequestState& state);

    /**
     * @brief WindowId에 대응하는 기존 ImGui window title을 반환한다.
     *
     * @warning 반환 문자열은 layout, focus, window render title 계약과 연결된다.
     */
    static const char* WindowTitle(windows::domain::WindowId id);

    /**
     * @brief FocusTarget에 대응하는 기존 ImGui window title을 반환한다.
     */
    static const char* WindowTitle(FocusTarget target);

    /**
     * @brief target window가 현재 표시 중인지 반환한다.
     */
    static bool IsTargetVisible(
        FocusTarget target,
        const windows::domain::WindowState& windowState);

    /**
     * @brief pending focus 요청이 있으면 기존 retry 규칙대로 focus 대상 title을 소비한다.
     *
     * @return 이번 frame에 focus를 적용할 window title. 없으면 nullptr.
     */
    static const char* ConsumePendingFocusTarget(
        FocusRequestState& state,
        const windows::domain::WindowState& windowState);

    /**
     * @brief layout preset에서 예약한 Model Tree focus 요청 title을 소비한다.
     *
     * @return 이번 frame에 focus를 적용할 window title. 없으면 nullptr.
     */
    static const char* ConsumeModelTreeFocusRequest(
        bool& requestModelTreeFocus,
        const windows::domain::WindowState& windowState);
};

} // namespace windows::application
