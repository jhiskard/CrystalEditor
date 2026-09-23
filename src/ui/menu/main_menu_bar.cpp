/**
 * @file main_menu_bar.cpp
 * @brief CrystalViewer main menu bar renderer 구현.
 */

#include "main_menu_bar.h"

#include "../app_shell/layout_bar.h"
#include "../data/data_menu_mapper.h"
#include "../utilities/utilities_menu_mapper.h"
#include "menu_visibility_policy.h"
#include "../icons/FontAwesome6.h"

#include <imgui.h>

namespace ui::menu {
namespace {

void AddTooltip(const char* label, const char* desc) {
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
        ImGui::TextUnformatted(label);
        if (desc) {
            ImGui::Separator();
            ImGui::TextDisabled("%s", desc);
        }
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

bool IsMeasurementActive(
    const MainMenuBarActions& actions,
    MeasurementCommand item) {
    return actions.isMeasurementModeActive && actions.isMeasurementModeActive(item);
}

void EnterMeasurement(
    const MainMenuBarActions& actions,
    MeasurementCommand item) {
    if (actions.enterMeasurementMode) {
        actions.enterMeasurementMode(item);
    }
}

bool IsFontSizeActive(
    const MainMenuBarActions& actions,
    FontSizeChoice item) {
    return actions.isFontSizeActive && actions.isFontSizeActive(item);
}

void SetFontSize(
    const MainMenuBarActions& actions,
    FontSizeChoice item) {
    if (actions.setFontSize) {
        actions.setFontSize(item);
    }
}

void RenderCrystalViewerMenu(MainMenuBarState state) {
    if (ImGui::BeginMenu("  Crystal Viewer")) {
        if (ImGui::MenuItem(ICON_FA6_CIRCLE_INFO "  About")) {
            state.showAboutPopup = true;
        }
        ImGui::EndMenu();
    }
}

void RenderFileMenu(const MainMenuBarActions& actions) {
    if (ImGui::BeginMenu(ICON_FA6_FILE_IMPORT "  File")) {
        // Phase 4 계약 보존: VSCode/WebView build에서는 browser import menu를 숨긴다.
        if (MenuVisibilityPolicy::ShouldShowBrowserStructureImport()) {
            if (ImGui::MenuItem("Open Structure File")) {
                if (actions.openStructureFile) {
                    actions.openStructureFile();
                }
            }
            AddTooltip("Open Structure File", "Import XSF, XSF(Grid), CIF, Mol, CHGCAR, POSCAR, CONTCAR, or FDF");
            ImGui::Separator();
        }

        if (ImGui::BeginMenu(ICON_FA6_FILE_EXPORT "  Export Structure")) {
            if (ImGui::MenuItem("Export XSF")) {
                if (actions.exportXsf) {
                    actions.exportXsf();
                }
            }
            if (ImGui::MenuItem("Export CIF")) {
                if (actions.exportCif) {
                    actions.exportCif();
                }
            }
            if (ImGui::MenuItem("Export MOL")) {
                if (actions.exportMol) {
                    actions.exportMol();
                }
            }

            ImGui::EndMenu();
        }

        // XSF integration은 web shell의 /api/integrate-xsf bridge를 전제로 하는 메뉴이다.
        // VSCode/WebView 빌드에서는 extension host와의 export 전달 경로가 다르므로
        // 되살릴 경우 MenuVisibilityPolicy 같은 host-aware helper를 통해 노출 조건을 둔다.
        ImGui::EndMenu();
    }
}

void RenderEditMenu(const MainMenuBarActions& actions) {
    if (ImGui::BeginMenu("  Edit")) {
        if (ImGui::MenuItem("Atoms")) {
            if (actions.openEditAtoms) {
                actions.openEditAtoms();
            }
        }
        if (ImGui::MenuItem("Bonds")) {
            if (actions.openEditBonds) {
                actions.openEditBonds();
            }
        }
        if (ImGui::MenuItem("Cell")) {
            if (actions.openEditCell) {
                actions.openEditCell();
            }
        }
        ImGui::EndMenu();
    }
}

void RenderBuildMenu(const MainMenuBarActions& actions) {
    if (ImGui::BeginMenu("  Build")) {
        if (ImGui::MenuItem("Add atoms")) {
            if (actions.openBuildAddAtoms) {
                actions.openBuildAddAtoms();
            }
        }
        if (ImGui::MenuItem("Bravais Lattice Templates")) {
            if (actions.openBuildBravais) {
                actions.openBuildBravais();
            }
        }
        ImGui::EndMenu();
    }
}

void RenderMeasurementMenu(const MainMenuBarActions& actions) {
    if (ImGui::BeginMenu("  Measurement")) {
        if (ImGui::MenuItem("Distance", nullptr, IsMeasurementActive(actions, MeasurementCommand::Distance))) {
            EnterMeasurement(actions, MeasurementCommand::Distance);
        }
        if (ImGui::MenuItem("Angle", nullptr, IsMeasurementActive(actions, MeasurementCommand::Angle))) {
            EnterMeasurement(actions, MeasurementCommand::Angle);
        }
        if (ImGui::MenuItem("Dihedral", nullptr, IsMeasurementActive(actions, MeasurementCommand::Dihedral))) {
            EnterMeasurement(actions, MeasurementCommand::Dihedral);
        }
        if (ImGui::MenuItem("Geometric Center", nullptr, IsMeasurementActive(actions, MeasurementCommand::GeometricCenter))) {
            EnterMeasurement(actions, MeasurementCommand::GeometricCenter);
        }
        if (ImGui::MenuItem("Center of Mass", nullptr, IsMeasurementActive(actions, MeasurementCommand::CenterOfMass))) {
            EnterMeasurement(actions, MeasurementCommand::CenterOfMass);
        }
        ImGui::EndMenu();
    }
}

void RenderDataMenu(const MainMenuBarActions& actions) {
    if (ImGui::BeginMenu("  Data")) {
        auto renderDataItem = [&](::data::domain::DataMenuRequest request) {
            if (ImGui::MenuItem(ui::data::DataMenuLabel(request))) {
                if (actions.openDataMenu) {
                    actions.openDataMenu(request);
                }
            }
        };

        renderDataItem(::data::domain::DataMenuRequest::Isosurface);
        renderDataItem(::data::domain::DataMenuRequest::Surface);
        renderDataItem(::data::domain::DataMenuRequest::Volumetric);
        renderDataItem(::data::domain::DataMenuRequest::Plane);
        renderDataItem(::data::domain::DataMenuRequest::MagnetizationArrow);
        ImGui::EndMenu();
    }
}

void RenderUtilitiesMenu(const MainMenuBarActions& actions) {
    if (ImGui::BeginMenu("  Utilities")) {
        auto renderUtilitiesItem = [&](::utilities::domain::UtilitiesMenuRequest request) {
            if (ImGui::MenuItem(ui::utilities::UtilitiesMenuLabel(request))) {
                if (actions.openUtilitiesMenu) {
                    actions.openUtilitiesMenu(request);
                }
            }
        };

        renderUtilitiesItem(::utilities::domain::UtilitiesMenuRequest::BrillouinZone);
        renderUtilitiesItem(::utilities::domain::UtilitiesMenuRequest::LatticePlane);
        ImGui::EndMenu();
    }
}

void RenderSettingsMenu(MainMenuBarState state, const MainMenuBarActions& actions) {
    bool openSettings = ImGui::BeginMenu(ICON_FA6_GEAR "  Settings");
    if (!openSettings) {
        return;
    }

    bool nodeInfoEnabled = actions.getNodeTooltipEnabled ? actions.getNodeTooltipEnabled() : false;
    bool viewerFpsOverlayEnabled =
        actions.getViewerFpsOverlayEnabled ? actions.getViewerFpsOverlayEnabled() : false;

    if (ImGui::MenuItem("Node Tooltip", nullptr, &nodeInfoEnabled)) {
        if (actions.setNodeTooltipEnabled) {
            actions.setNodeTooltipEnabled(nodeInfoEnabled);
        }
    }
    if (ImGui::MenuItem("Viewer FPS Overlay", nullptr, &viewerFpsOverlayEnabled)) {
        if (actions.setViewerFpsOverlayEnabled) {
            actions.setViewerFpsOverlayEnabled(viewerFpsOverlayEnabled);
        }
    }
    ImGui::Separator();
    if (ImGui::BeginMenu("Style")) {
        const ColorStyle currentStyle =
            actions.getColorStyle ? actions.getColorStyle() : ColorStyle::Dark;
        if (ImGui::MenuItem("Dark", nullptr, currentStyle == ColorStyle::Dark)) {
            if (actions.setColorStyle) {
                actions.setColorStyle(ColorStyle::Dark);
            }
        }
        if (ImGui::MenuItem("Light", nullptr, currentStyle == ColorStyle::Light)) {
            if (actions.setColorStyle) {
                actions.setColorStyle(ColorStyle::Light);
            }
        }
        if (ImGui::MenuItem("Classic", nullptr, currentStyle == ColorStyle::Classic)) {
            if (actions.setColorStyle) {
                actions.setColorStyle(ColorStyle::Classic);
            }
        }
        ImGui::EndMenu();
    }
    ImGui::MenuItem("Background Color", nullptr, &state.showBackgroundColorPopup);
    if (ImGui::BeginMenu("Font Size")) {
        if (ImGui::MenuItem("small", nullptr, IsFontSizeActive(actions, FontSizeChoice::Small))) {
            SetFontSize(actions, FontSizeChoice::Small);
        }
        if (ImGui::MenuItem("medium", nullptr, IsFontSizeActive(actions, FontSizeChoice::Medium))) {
            SetFontSize(actions, FontSizeChoice::Medium);
        }
        if (ImGui::MenuItem("large", nullptr, IsFontSizeActive(actions, FontSizeChoice::Large))) {
            SetFontSize(actions, FontSizeChoice::Large);
        }
        ImGui::EndMenu();
    }
    ImGui::Separator();
    if (ImGui::MenuItem(ICON_FA6_EXPAND "  Full Screen")) {
        if (actions.requestFullscreen) {
            actions.requestFullscreen();
        }
    }
    ImGui::EndMenu();
}

void RenderWindowsMenu(MainMenuBarState state) {
    bool openWindows = ImGui::BeginMenu(ICON_FA6_WINDOW_RESTORE "  Windows");
    if (!openWindows) {
        return;
    }

    ImGui::MenuItem(ICON_FA6_DISPLAY "  Viewer", nullptr, &state.windows.viewer);
    ImGui::MenuItem(ICON_FA6_FOLDER_TREE "  Model Tree", nullptr, &state.windows.modelTree);
    ImGui::Separator();
    ImGui::MenuItem("Created Atoms", nullptr, &state.windows.createdAtoms);
    ImGui::MenuItem("Bonds Management", nullptr, &state.windows.bondsManagement);
    ImGui::MenuItem("Cell Information", nullptr, &state.windows.cellInformation);
    ImGui::Separator();
    ImGui::MenuItem("Periodic Table", nullptr, &state.windows.periodicTable);
    ImGui::MenuItem("Crystal Templates", nullptr, &state.windows.crystalTemplates);
    ImGui::MenuItem("Brillouin Zone Plot", nullptr, &state.windows.brillouinZonePlot);
    ImGui::MenuItem("Lattice Plane", nullptr, &state.windows.latticePlane);
    ImGui::Separator();
    ImGui::MenuItem("Charge Density Viewer", nullptr, &state.windows.chargeDensityViewer);
    ImGui::MenuItem("2D Slice Viewer", nullptr, &state.windows.sliceViewer);
    ImGui::MenuItem("Magnetization Arrow Viewer", nullptr, &state.windows.magnetizationArrowViewer);

#ifdef DEBUG_BUILD
    ImGui::MenuItem("Full Dockspace", nullptr, &state.fullDockSpace);
#endif
#ifdef SHOW_FONT_ICONS
    ImGui::MenuItem("Show Font Icons", nullptr, &state.showFontIcons);
#endif
    ImGui::EndMenu();
}

} // namespace

void MainMenuBar::Render(MainMenuBarState state, const MainMenuBarActions& actions) {
    if (!ImGui::BeginMenuBar()) {
        return;
    }

    RenderCrystalViewerMenu(state);
    RenderFileMenu(actions);
    RenderEditMenu(actions);
    RenderBuildMenu(actions);
    RenderMeasurementMenu(actions);
    RenderDataMenu(actions);
    RenderUtilitiesMenu(actions);
    RenderSettingsMenu(state, actions);
    RenderWindowsMenu(state);

    ui::app_shell::LayoutBarActions layoutActions {};
    layoutActions.requestLayout = actions.requestLayout;
    ui::app_shell::LayoutBar::Render(layoutActions);

    ImGui::EndMenuBar();
}

} // namespace ui::menu
