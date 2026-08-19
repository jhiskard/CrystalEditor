/**
 * @file main_menu_bar.h
 * @brief CrystalViewer main menu bar renderer를 선언한다.
 *
 * @details Phase 4 책임 분리로 `App::renderDockSpaceAndMenu()` 안의 ImGui menu 렌더링을
 * UI menu 경계로 이동한다. 기능 실행은 callback action으로 주입받아 기존 App/legacy singleton
 * 호출 의미를 보존한다.
 */
#pragma once

#include "../../enum/app_enums.h"
#include "../../windows/application/focus_service.h"
#include "../../windows/application/layout_preset_service.h"
#include "../../windows/domain/window_state.h"

#include <functional>

namespace ui::menu {

/**
 * @brief Measurement menu item 식별자.
 */
enum class MeasurementCommand {
    Distance,        ///< Distance mode.
    Angle,           ///< Angle mode.
    Dihedral,        ///< Dihedral mode.
    GeometricCenter, ///< Geometric Center mode.
    CenterOfMass,    ///< Center of Mass mode.
};

/**
 * @brief Font Size submenu item 식별자.
 */
enum class FontSizeChoice {
    Small = 0,  ///< small preset.
    Medium = 1, ///< medium preset.
    Large = 2,  ///< large preset.
};

/**
 * @brief menu renderer가 직접 토글할 UI state reference 묶음.
 */
struct MainMenuBarState {
    bool& showAboutPopup;                         ///< About popup 표시 flag.
    bool& showBackgroundColorPopup;               ///< background color popup 표시 flag.
    bool& fullDockSpace;                          ///< full dockspace debug flag.
    windows::domain::WindowState& windows;        ///< 주요 window visibility state.
#ifdef SHOW_FONT_ICONS
    bool& showFontIcons;                          ///< icon font debug window flag.
#endif
};

/**
 * @brief menu item이 호출할 기능 action 묶음.
 */
struct MainMenuBarActions {
    std::function<void()> openStructureFile;      ///< browser structure import 요청.
    std::function<void()> exportXsf;              ///< XSF export 요청.
    std::function<void()> exportCif;              ///< CIF export 요청.
    std::function<void()> exportMol;              ///< MOL export 요청.

    std::function<void()> openEditAtoms;          ///< Created Atoms 창/section 요청.
    std::function<void()> openEditBonds;          ///< Bonds 창/section 요청.
    std::function<void()> openEditCell;           ///< Cell 창/section 요청.
    std::function<void()> openBuildAddAtoms;      ///< Periodic Table 창/section 요청.
    std::function<void()> openBuildBravais;       ///< Crystal Templates 창/section 요청.

    std::function<bool(MeasurementCommand)> isMeasurementModeActive; ///< measurement checked state 조회.
    std::function<void(MeasurementCommand)> enterMeasurementMode;    ///< measurement mode 진입.

    std::function<void()> openDataIsosurface;     ///< Isosurface data menu 요청.
    std::function<void()> openDataSurface;        ///< Surface data menu 요청.
    std::function<void()> openDataVolumetric;     ///< Volumetric data menu 요청.
    std::function<void()> openDataPlane;          ///< Plane data menu 요청.
    std::function<void()> openDataMagnetizationArrow; ///< Magnetization Arrow data menu 요청.
    std::function<void()> openUtilitiesBrillouinZone; ///< Brillouin Zone builder section 요청.

    std::function<bool()> getNodeTooltipEnabled;  ///< Node Tooltip 설정 조회.
    std::function<void(bool)> setNodeTooltipEnabled; ///< Node Tooltip 설정 저장.
    std::function<bool()> getViewerFpsOverlayEnabled; ///< Viewer FPS overlay 설정 조회.
    std::function<void(bool)> setViewerFpsOverlayEnabled; ///< Viewer FPS overlay 설정 저장.
    std::function<ColorStyle()> getColorStyle;    ///< 현재 color style 조회.
    std::function<void(ColorStyle)> setColorStyle; ///< color style 변경.
    std::function<bool(FontSizeChoice)> isFontSizeActive; ///< font preset checked state 조회.
    std::function<void(FontSizeChoice)> setFontSize;      ///< font preset 변경.
    std::function<void()> requestFullscreen;      ///< canvas fullscreen 요청.

    std::function<void(windows::application::LayoutPreset)> requestLayout; ///< layout preset 요청.
};

/**
 * @brief CrystalViewer main menu bar renderer.
 */
class MainMenuBar {
public:
    /**
     * @brief 기존 menu label/action 계약을 유지하며 main menu bar를 렌더링한다.
     */
    static void Render(MainMenuBarState state, const MainMenuBarActions& actions);
};

} // namespace ui::menu
