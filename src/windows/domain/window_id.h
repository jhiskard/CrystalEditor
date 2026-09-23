/**
 * @file window_id.h
 * @brief window application service에서 사용할 안정적인 window 식별자를 정의한다.
 *
 * @details Phase 2에서는 window title과 ImGui 저장 key를 App이 계속 소유한다.
 * 이후 세부 구현을 이동하기 전에 window를 domain identifier로 표현하기 위한
 * 전환기 enum이다.
 */
#pragma once

namespace windows::domain {

enum class WindowId {
    Viewer,
    ModelTree,
    PeriodicTable,
    CrystalTemplates,
    BrillouinZonePlot,
    LatticePlane,
    CreatedAtoms,
    BondsManagement,
    CellInformation,
    ChargeDensityViewer,
    SliceViewer,
    MagnetizationArrowViewer
};

} // namespace windows::domain
