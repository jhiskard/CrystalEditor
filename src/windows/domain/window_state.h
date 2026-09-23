/**
 * @file window_state.h
 * @brief App shell에서 사용하는 주요 window visibility 상태를 한 곳에 모은다.
 *
 * @details Phase 4 책임 분리로 `App`에 흩어져 있던 persistent window 표시 flag를
 * 명시적인 상태 object로 옮긴다. 저장 key, menu toggle, layout preset은 이 구조체를
 * 통해 같은 값을 바라보며 기존 사용자-visible window 의미를 보존한다.
 */
#pragma once

#include "window_id.h"

namespace windows::domain {

/**
 * @brief 주요 ImGui window의 표시 여부 aggregate.
 *
 * @details UI popup/debug flag가 아니라 `/settings/window_visibility.ini`에 저장되는
 * 사용자-visible 주요 창 상태만 보관한다.
 */
struct WindowState {
    bool viewer = true;                         ///< Viewer 창 표시 여부.
    bool modelTree = false;                     ///< Model Tree 창 표시 여부.
    bool periodicTable = false;                 ///< Periodic Table 창 표시 여부.
    bool crystalTemplates = false;              ///< Crystal Templates 창 표시 여부.
    bool brillouinZonePlot = false;             ///< Brillouin Zone Plot 창 표시 여부.
    bool latticePlane = false;                  ///< Lattice Plane 창 표시 여부.
    bool createdAtoms = false;                  ///< Created Atoms 창 표시 여부.
    bool bondsManagement = false;               ///< Bonds Management 창 표시 여부.
    bool cellInformation = false;               ///< Cell Information 창 표시 여부.
    bool chargeDensityViewer = false;           ///< Charge Density Viewer 창 표시 여부.
    bool sliceViewer = false;                   ///< 2D Slice Viewer 창 표시 여부.
    bool magnetizationArrowViewer = false;      ///< Magnetization Arrow Viewer 창 표시 여부.

    /**
     * @brief 설정 파일이 없을 때 쓰는 Phase 3 기준 기본 표시 상태로 되돌린다.
     *
     * @post Viewer만 표시하고 저장 대상 보조 window는 모두 숨긴다.
     */
    void ResetToDefaultVisibility() {
        viewer = true;
        modelTree = false;
        periodicTable = false;
        crystalTemplates = false;
        brillouinZonePlot = false;
        latticePlane = false;
        createdAtoms = false;
        bondsManagement = false;
        cellInformation = false;
        chargeDensityViewer = false;
        sliceViewer = false;
        magnetizationArrowViewer = false;
    }

    /**
     * @brief 지정 window의 visibility flag를 반환한다.
     *
     * @param[in] id 조회할 window identifier.
     * @return id에 연결된 visibility 값.
     */
    bool IsVisible(WindowId id) const {
        switch (id) {
        case WindowId::Viewer:
            return viewer;
        case WindowId::ModelTree:
            return modelTree;
        case WindowId::PeriodicTable:
            return periodicTable;
        case WindowId::CrystalTemplates:
            return crystalTemplates;
        case WindowId::BrillouinZonePlot:
            return brillouinZonePlot;
        case WindowId::LatticePlane:
            return latticePlane;
        case WindowId::CreatedAtoms:
            return createdAtoms;
        case WindowId::BondsManagement:
            return bondsManagement;
        case WindowId::CellInformation:
            return cellInformation;
        case WindowId::ChargeDensityViewer:
            return chargeDensityViewer;
        case WindowId::SliceViewer:
            return sliceViewer;
        case WindowId::MagnetizationArrowViewer:
            return magnetizationArrowViewer;
        }
        return false;
    }

    /**
     * @brief 지정 window의 visibility flag를 갱신한다.
     *
     * @param[in] id 갱신할 window identifier.
     * @param[in] show 표시 여부.
     */
    void SetVisible(WindowId id, bool show) {
        switch (id) {
        case WindowId::Viewer:
            viewer = show;
            break;
        case WindowId::ModelTree:
            modelTree = show;
            break;
        case WindowId::PeriodicTable:
            periodicTable = show;
            break;
        case WindowId::CrystalTemplates:
            crystalTemplates = show;
            break;
        case WindowId::BrillouinZonePlot:
            brillouinZonePlot = show;
            break;
        case WindowId::LatticePlane:
            latticePlane = show;
            break;
        case WindowId::CreatedAtoms:
            createdAtoms = show;
            break;
        case WindowId::BondsManagement:
            bondsManagement = show;
            break;
        case WindowId::CellInformation:
            cellInformation = show;
            break;
        case WindowId::ChargeDensityViewer:
            chargeDensityViewer = show;
            break;
        case WindowId::SliceViewer:
            sliceViewer = show;
            break;
        case WindowId::MagnetizationArrowViewer:
            magnetizationArrowViewer = show;
            break;
        }
    }

    /**
     * @brief Builder legacy group에 해당하는 창이 하나라도 열려 있는지 반환한다.
     */
    bool AnyBuilderWindowVisible() const {
        return periodicTable || crystalTemplates || brillouinZonePlot;
    }

    /**
     * @brief Editor legacy group에 해당하는 창이 하나라도 열려 있는지 반환한다.
     */
    bool AnyEditorWindowVisible() const {
        return createdAtoms || bondsManagement || cellInformation;
    }

    /**
     * @brief Advanced/Data legacy group에 해당하는 창이 하나라도 열려 있는지 반환한다.
     */
    bool AnyDataWindowVisible() const {
        return chargeDensityViewer || sliceViewer;
    }
};

} // namespace windows::domain
