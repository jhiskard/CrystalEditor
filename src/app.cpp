/**
 * @file app.cpp
 * @brief App singleton의 UI orchestration, 설정 저장/복원, DockSpace/Menu 렌더링을 구현한다.
 *
 * @details 이 파일은 CrystalViewer의 중심 UI 허브 구현부이다. App은 Phase 4에서 분리된
 * WindowState, DockSpace shell, menu/dialog renderer, layout/focus service를 조합하고,
 * 실제 Viewer, Model Tree, Mesh Detail, Atoms, FileLoader 렌더링은 각 모듈의 Render 계열 함수로 위임한다.
 */
#include "app.h"
#include "font_manager.h"
#include "file_loader.h"
#include "vtk_viewer.h"
#include "test_window.h"
#include "model_tree.h"
#include "mesh_detail.h"
#include "mesh_manager.h"
#include "mesh_group_detail.h"
#include "settings/application/default_ui_settings_provider.h"
#include "ui/app_shell/dockspace_shell.h"
#include "ui/dialogs/about_dialog.h"
#include "ui/dialogs/progress_popup.h"
#include "ui/menu/main_menu_bar.h"
#include "windows/application/focus_service.h"
#include "windows/application/layout_preset_service.h"
#include "windows/application/window_visibility_store.h"

// Add AtomsTemplate
// #include "atoms_template.h"
#include "atoms/atoms_template.h"

// ImGui
#include <imgui.h>

// Standard library
#include <fstream>
#include <sstream>

// Emscripten
#include <emscripten/emscripten.h>

// Third-party libraries
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>

namespace {
/**
 * @brief font size preset을 ImGui UI scale 값으로 변환한다.
 *
 * @param[in] preset 변환할 font size preset.
 * @return ImGui FontGlobalScale에 적용할 scale 값.
 */
float toUiScale(App::FontSizePreset preset) {
    switch (preset) {
    case App::FontSizePreset::Small:
        return 1.0f;
    case App::FontSizePreset::Medium:
        return 1.2f;
    case App::FontSizePreset::Large:
        return 1.5f;
    }
    return 1.5f;
}

/**
 * @brief localStorage에 저장된 정수 값을 FontSizePreset으로 변환한다.
 *
 * @param[in] value localStorage에서 읽은 정수 값.
 * @return 유효한 FontSizePreset. 알 수 없는 값은 Large로 fallback한다.
 */
App::FontSizePreset fontSizePresetFromInt(int value) {
    switch (value) {
    case 0:
        return App::FontSizePreset::Small;
    case 1:
        return App::FontSizePreset::Medium;
    case 2:
        return App::FontSizePreset::Large;
    default:
        return App::FontSizePreset::Large;
    }
}

/**
 * @brief MainMenuBar font size item을 App font preset으로 변환한다.
 */
App::FontSizePreset toAppFontSizePreset(ui::menu::FontSizeChoice item) {
    switch (item) {
    case ui::menu::FontSizeChoice::Small:
        return App::FontSizePreset::Small;
    case ui::menu::FontSizeChoice::Medium:
        return App::FontSizePreset::Medium;
    case ui::menu::FontSizeChoice::Large:
        return App::FontSizePreset::Large;
    }
    return App::FontSizePreset::Large;
}

/**
 * @brief MainMenuBar measurement item을 AtomsTemplate measurement mode로 변환한다.
 */
AtomsTemplate::MeasurementMode toMeasurementMode(ui::menu::MeasurementCommand item) {
    switch (item) {
    case ui::menu::MeasurementCommand::Distance:
        return AtomsTemplate::MeasurementMode::Distance;
    case ui::menu::MeasurementCommand::Angle:
        return AtomsTemplate::MeasurementMode::Angle;
    case ui::menu::MeasurementCommand::Dihedral:
        return AtomsTemplate::MeasurementMode::Dihedral;
    case ui::menu::MeasurementCommand::GeometricCenter:
        return AtomsTemplate::MeasurementMode::GeometricCenter;
    case ui::menu::MeasurementCommand::CenterOfMass:
        return AtomsTemplate::MeasurementMode::CenterOfMass;
    }
    return AtomsTemplate::MeasurementMode::Distance;
}

/**
 * @brief reset geometry의 위치 값을 ImGui vector로 변환한다.
 */
ImVec2 positionOf(const windows::application::WindowGeometry& geometry) {
    return ImVec2(geometry.x, geometry.y);
}

/**
 * @brief reset geometry의 크기 값을 ImGui vector로 변환한다.
 */
ImVec2 sizeOf(const windows::application::WindowGeometry& geometry) {
    return ImVec2(geometry.width, geometry.height);
}
}


/**
 * @brief App singleton 생성자.
 *
 * @details App 생명주기 시작 시 logger를 초기화한다.
 */
App::App() {
    initLogger();
}

/**
 * @brief App singleton 소멸자.
 *
 * @details App 생명주기 종료 시 logger를 shutdown한다.
 */
App::~App() {
    shutdownLogger();
}

void App::initLogger(bool useConsole, bool newFile) {
    if (useConsole) {
        auto console = spdlog::stdout_color_mt("console");
        spdlog::set_default_logger(console);
    }
    else {
        auto file_logger = spdlog::basic_logger_mt("file_logger", "logs/vtk-workbench.log", newFile);
        spdlog::set_default_logger(file_logger);
    }
#ifdef DEBUG_BUILD
    spdlog::set_level(spdlog::level::debug);
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%s:%#] %v");
#else
    spdlog::set_level(spdlog::level::info);
    spdlog::set_pattern("[%^%l%$] %v");
#endif
    SPDLOG_DEBUG("Logger initialized");
}

void App::shutdownLogger() {
    spdlog::shutdown();
    SPDLOG_DEBUG("Logger shutdown");
}

void App::InitIdbfs() {
    EM_ASM({
        const path = UTF8ToString($0);
        VtkModule.FS.mkdir(path);
        VtkModule.FS.mount(IDBFS, {}, path);
        console.log(`IDBFS mounted on "${path}"`);
    }, Instance().IDBFS_MOUNT_PATH);
}

void App::SaveImGuiIniFile() {
    // Get ImGui setting data
    size_t dataSize = 0;
    const char* data = ImGui::SaveIniSettingsToMemory(&dataSize);

    std::ofstream iniFile(Instance().IMGUI_SETTING_FILE_PATH, std::ios::out | std::ios::trunc);
    if (!iniFile) {
        SPDLOG_ERROR("Failed to open ImGui setting file for writing: {}",
            Instance().IMGUI_SETTING_FILE_PATH);
        return;
    }
    iniFile.write(data, dataSize);
    iniFile.close();

    // Phase 4 책임 분리: window visibility key 쓰기는 helper로 이동하되 파일 경로와 key 계약은 보존한다.
    if (!windows::application::WindowVisibilityStore::Save(
            Instance().WINDOW_SETTING_FILE_PATH,
            Instance().m_WindowState)) {
        SPDLOG_ERROR("Failed to open window visibility file for writing: {}",
            Instance().WINDOW_SETTING_FILE_PATH);
        return;
    }
}

void App::LoadImGuiIniFile() {
    std::ifstream iniFile(Instance().IMGUI_SETTING_FILE_PATH, std::ifstream::in);
    bool shouldApplyDefaultLayout = false;
    if (!iniFile) {
        SPDLOG_INFO("ImGui setting file not found. Using default layout.");
        shouldApplyDefaultLayout = true;
    }
    else {
        std::ostringstream ss;
        ss << iniFile.rdbuf();
        iniFile.close();
        std::string fileContents = ss.str();

        ImGui::LoadIniSettingsFromMemory(fileContents.c_str(), fileContents.size());
    }

    // Phase 4 책임 분리: window visibility key 읽기와 legacy group key 해석은 helper가 담당한다.
    if (!windows::application::WindowVisibilityStore::Load(
            Instance().WINDOW_SETTING_FILE_PATH,
            Instance().m_WindowState)) {
        SPDLOG_INFO("Window visibility file not found. Using default window visibility.");
        Instance().m_ShouldApplyInitialLayout = true;
        windows::application::WindowVisibilityStore::ApplyDefaultVisibility(Instance().m_WindowState);
        return;
    }
    Instance().m_ShouldApplyInitialLayout = shouldApplyDefaultLayout;

    if (!Instance().m_WindowState.modelTree) {
        Instance().m_RequestModelTreeFocus = false;
    }
}

void App::setColorStyle(ColorStyle style) {
    m_ColorStyle = style;

    switch (style) {
    case ColorStyle::Dark:
        ImGui::StyleColorsDark();
        break;
    case ColorStyle::Light:
        ImGui::StyleColorsLight();
        break;
    case ColorStyle::Classic:
        ImGui::StyleColorsClassic();
        break;
    }

    // Save viewer style on local storage
    EM_ASM({
        const styleKey = UTF8ToString($0);
        const style = $1;
        localStorage.setItem(styleKey, style);
    }, IMGUI_STYLE_KEY, static_cast<int>(m_ColorStyle));
}

void App::setFontSizePreset(FontSizePreset preset) {
    m_FontSizePreset = preset;
    m_kUiScale = toUiScale(preset);
    applyFontScale();

    // Save font size preset on local storage.
    EM_ASM({
        const fontSizeKey = UTF8ToString($0);
        const fontSizePreset = $1;
        localStorage.setItem(fontSizeKey, fontSizePreset);
    }, IMGUI_FONT_SIZE_KEY, static_cast<int>(m_FontSizePreset));
}

void App::applyFontScale() {
    ImGuiIO& io = ImGui::GetIO();
    io.FontGlobalScale = m_kUiScale;
}

void App::SetDetailedStyle() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Sizes
    style.WindowPadding = ImVec2(6.0f, 6.0f);
    style.FramePadding = ImVec2(5.0f, 3.0f);
    style.ItemSpacing = ImVec2(6.0f, 4.0f);
    style.IndentSpacing = 8.0f;
    style.ScrollbarSize = 9.0f;
    style.GrabMinSize = 8.0f;

    // Borders
    style.FrameBorderSize = 0.5f;
    style.TabBorderSize = 1.0f;

    // Rounding
    style.WindowRounding = 0.0f;
    style.FrameRounding = 4.0f;
    style.TabRounding = 4.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding = 6.0f;

    // Tables
    style.CellPadding = ImVec2(6.0f, 3.0f);

    // Colors
    style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    style.Colors[ImGuiCol_Button].w = 0.2f;
}

void App::SetInitColorStyle() {
    int colorStyle = EM_ASM_INT({
        const styleKey = UTF8ToString($0);
        const style = localStorage.getItem(styleKey);
        if (style) {
            return style;
        }
        else {         // If not found in local storage, set default style.
            return 0;  // 0 is dark style.
        }
    }, IMGUI_STYLE_KEY);

    ColorStyle initColorStyle = static_cast<ColorStyle>(colorStyle);
    setColorStyle(initColorStyle);
}

void App::SetInitFontSize() {

    // VSCode/WebView는 일반 브라우저 workbench보다 canvas 영역이 좁게 쓰이는 경우가 많다.
    // 따라서 extension 빌드에서는 기본 UI scale을 Small로 시작하고,
    // 일반 web 빌드에서는 기존 workbench 가독성을 위해 Large를 기본값으로 둔다.
    // Phase 4 책임 분리: build profile별 기본값은 settings application provider에서 조회한다.
    const int kDefaultFontSize =
        settings::application::DefaultUiSettingsProvider::DefaultFontSizePresetValue();

    int fontSizePreset = EM_ASM_INT({
        const fontSizeKey = UTF8ToString($0);
        const defaultValue = $1;

        const fontSize = localStorage.getItem(fontSizeKey);

        if (fontSize) {
            const parsed = parseInt(fontSize, 10);
            return Number.isNaN(parsed) ? defaultValue : parsed;
        }

        return defaultValue;
    }, IMGUI_FONT_SIZE_KEY, kDefaultFontSize);

    setFontSizePreset(fontSizePresetFromInt(fontSizePreset));
}

void App::InitImGuiWindows() {
    // ImGui::LoadIniSettingsFromMemory("", 0); // 저장된 레이아웃 무시
    VtkViewer& viewer = VtkViewer::Instance();
    // VtkViewer& viewer2 = VtkViewer::Instance();
    TestWindow& testWindow = TestWindow::Instance();
    ModelTree& modelTree = ModelTree::Instance();
    MeshDetail& meshDetail = MeshDetail::Instance();
    MeshGroupDetail& meshGroupDetail = MeshGroupDetail::Instance();

    // Add AtomsTemplate
    AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();
}

void App::Render() {
    renderDockSpaceAndMenu();
    renderImGuiWindows();
}

void App::renderDockSpaceAndMenu() {
    using windows::application::FocusTarget;
    using windows::application::LayoutPreset;

    // Phase 4 책임 분리: DockSpace 생성과 layout preset 적용을 각각 shell/service로 위임한다.
    const ui::app_shell::DockspaceFrame dockspaceFrame =
        ui::app_shell::DockspaceShell::Begin(m_bFullDockSpace);
    windows::application::LayoutPresetService::ApplyPendingLayout(
        dockspaceFrame.dockspaceId,
        dockspaceFrame.dockspaceFlags,
        m_PendingLayoutPreset,
        m_WindowState,
        m_ShouldApplyInitialLayout,
        m_RequestModelTreeFocus,
        m_FocusRequestState,
        m_ResetWindowGeometryPassesRemaining);
    ui::app_shell::DockspaceShell::SubmitDockspace(dockspaceFrame);

    ui::menu::MainMenuBarState menuState {
        m_bShowAboutPopup,
        m_bShowBgColorPopup,
        m_bFullDockSpace,
        m_WindowState
#ifdef SHOW_FONT_ICONS
        , m_bShowFontIcons
#endif
    };

    ui::menu::MainMenuBarActions actions {};
    actions.openStructureFile = []() {
        FileLoader::Instance().RequestOpenStructureImport();
    };
    actions.exportXsf = []() {
        FileLoader::Instance().ExportStructure(FileLoader::ExportFormat::XSF);
    };
    actions.exportCif = []() {
        FileLoader::Instance().ExportStructure(FileLoader::ExportFormat::CIF);
    };
    actions.exportMol = []() {
        FileLoader::Instance().ExportStructure(FileLoader::ExportFormat::MOL);
    };

    actions.openEditAtoms = [this]() {
        m_WindowState.createdAtoms = true;
        requestFocus(FocusTarget::CreatedAtoms);
        AtomsTemplate::Instance().RequestEditorSection(AtomsTemplate::EditorSectionRequest::Atoms);
    };
    actions.openEditBonds = [this]() {
        m_WindowState.bondsManagement = true;
        requestFocus(FocusTarget::BondsManagement);
        AtomsTemplate::Instance().RequestEditorSection(AtomsTemplate::EditorSectionRequest::Bonds);
    };
    actions.openEditCell = [this]() {
        m_WindowState.cellInformation = true;
        requestFocus(FocusTarget::CellInformation);
        AtomsTemplate::Instance().RequestEditorSection(AtomsTemplate::EditorSectionRequest::Cell);
    };
    actions.openBuildAddAtoms = [this]() {
        m_WindowState.periodicTable = true;
        requestFocus(FocusTarget::PeriodicTable);
        AtomsTemplate::Instance().RequestBuilderSection(AtomsTemplate::BuilderSectionRequest::AddAtoms);
    };
    actions.openBuildBravais = [this]() {
        m_WindowState.crystalTemplates = true;
        requestFocus(FocusTarget::CrystalTemplates);
        AtomsTemplate::Instance().RequestBuilderSection(
            AtomsTemplate::BuilderSectionRequest::BravaisLatticeTemplates);
    };

    actions.isMeasurementModeActive = [](ui::menu::MeasurementCommand item) {
        return AtomsTemplate::Instance().GetMeasurementMode() == toMeasurementMode(item);
    };
    actions.enterMeasurementMode = [](ui::menu::MeasurementCommand item) {
        AtomsTemplate::Instance().EnterMeasurementMode(toMeasurementMode(item));
    };

    actions.openDataIsosurface = [this]() {
        m_WindowState.modelTree = true;
        m_WindowState.chargeDensityViewer = true;
        requestFocus(FocusTarget::ChargeDensityViewer);
        AtomsTemplate::Instance().RequestDataMenu(AtomsTemplate::DataMenuRequest::Isosurface);
    };
    actions.openDataSurface = [this]() {
        m_WindowState.modelTree = true;
        m_WindowState.chargeDensityViewer = true;
        requestFocus(FocusTarget::ChargeDensityViewer);
        AtomsTemplate::Instance().RequestDataMenu(AtomsTemplate::DataMenuRequest::Surface);
    };
    actions.openDataVolumetric = [this]() {
        m_WindowState.modelTree = true;
        m_WindowState.chargeDensityViewer = true;
        requestFocus(FocusTarget::ChargeDensityViewer);
        AtomsTemplate::Instance().RequestDataMenu(AtomsTemplate::DataMenuRequest::Volumetric);
    };
    actions.openDataPlane = [this]() {
        m_WindowState.modelTree = true;
        m_WindowState.sliceViewer = true;
        requestFocus(FocusTarget::SliceViewer);
        AtomsTemplate::Instance().RequestDataMenu(AtomsTemplate::DataMenuRequest::Plane);
    };
    actions.openDataMagnetizationArrow = [this]() {
        m_WindowState.modelTree = true;
        m_WindowState.magnetizationArrowViewer = true;
        requestFocus(FocusTarget::MagnetizationArrowViewer);
        AtomsTemplate::Instance().RequestDataMenu(AtomsTemplate::DataMenuRequest::MagnetizationArrow);
    };
    actions.openUtilitiesBrillouinZone = [this]() {
        m_WindowState.brillouinZonePlot = true;
        requestFocus(FocusTarget::BrillouinZonePlot);
        AtomsTemplate::Instance().RequestBuilderSection(AtomsTemplate::BuilderSectionRequest::BrillouinZone);
    };

    actions.getNodeTooltipEnabled = []() {
        return AtomsTemplate::Instance().IsNodeInfoEnabled();
    };
    actions.setNodeTooltipEnabled = [](bool enabled) {
        AtomsTemplate::Instance().SetNodeInfoEnabled(enabled);
    };
    actions.getViewerFpsOverlayEnabled = []() {
        return VtkViewer::Instance().IsPerformanceOverlayEnabled();
    };
    actions.setViewerFpsOverlayEnabled = [](bool enabled) {
        VtkViewer::Instance().SetPerformanceOverlayEnabled(enabled);
    };
    actions.getColorStyle = []() {
        return App::GetColorStyle();
    };
    actions.setColorStyle = [](ColorStyle style) {
        App::SetColorStyle(style);
    };
    actions.isFontSizeActive = [](ui::menu::FontSizeChoice item) {
        return App::GetFontSizePreset() == toAppFontSizePreset(item);
    };
    actions.setFontSize = [](ui::menu::FontSizeChoice item) {
        App::SetFontSizePreset(toAppFontSizePreset(item));
    };
    actions.requestFullscreen = []() {
        EM_ASM({
            const canvas = document.getElementById("canvas");
            canvas.requestFullscreen();
        });
    };
    actions.requestLayout = [this](LayoutPreset preset) {
        windows::application::LayoutPresetService::Request(m_PendingLayoutPreset, preset);
    };

    ui::menu::MainMenuBar::Render(menuState, actions);
    ui::app_shell::DockspaceShell::End();
}

void App::renderImGuiWindows() {
    // About 팝업 렌더링
    if (m_bShowAboutPopup) {
        renderAboutPopup();
    }

    const bool applyResetLayoutThisFrame = m_ResetWindowGeometryPassesRemaining > 0;
    bool hasResetLayout = false;
    windows::application::ResetWindowLayout resetLayout {};
    if (applyResetLayoutThisFrame) {
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        if (viewport != nullptr) {
            resetLayout = windows::application::LayoutPresetService::BuildResetWindowLayout(
                viewport->WorkPos.x,
                viewport->WorkPos.y,
                viewport->WorkSize.x,
                viewport->WorkSize.y);
            hasResetLayout = true;

            VtkViewer::Instance().RequestForcedWindowLayout(
                positionOf(resetLayout.viewer),
                sizeOf(resetLayout.viewer));

            AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();
            atomsTemplate.RequestForcedBuilderWindowLayout(
                positionOf(resetLayout.crystalBuilder),
                sizeOf(resetLayout.panel));
            atomsTemplate.RequestForcedEditorWindowLayout(
                positionOf(resetLayout.crystalEditor),
                sizeOf(resetLayout.panel));
            atomsTemplate.RequestForcedAdvancedWindowLayout(
                positionOf(resetLayout.advancedView),
                sizeOf(resetLayout.panel));
        }
    }

    if (m_WindowState.viewer) {
        VtkViewer::Instance().Render();
    }

    // 2개의 viewer 사용 불가
    // if (m_bShowVtkViewer2) {
    //     VtkViewer::Instance().Render();
    // }

    const bool requestModelTreeFocus = m_RequestModelTreeFocus;

    if (m_WindowState.modelTree) {
        if (hasResetLayout) {
            ImGui::SetNextWindowDockID(0, ImGuiCond_Always);
            ImGui::SetNextWindowPos(positionOf(resetLayout.modelTree), ImGuiCond_Always);
            ImGui::SetNextWindowSize(sizeOf(resetLayout.panel), ImGuiCond_Always);
        }
        if (requestModelTreeFocus) {
            ImGui::SetNextWindowFocus();
        }
        ModelTree::Instance().Render(&m_WindowState.modelTree);
    }

    AtomsTemplate& atomsTemplate = AtomsTemplate::Instance();
    if (m_WindowState.periodicTable) {
        atomsTemplate.RenderPeriodicTableWindow(&m_WindowState.periodicTable);
    }
    if (m_WindowState.crystalTemplates) {
        atomsTemplate.RenderCrystalTemplatesWindow(&m_WindowState.crystalTemplates);
    }
    if (m_WindowState.brillouinZonePlot) {
        atomsTemplate.RenderBrillouinZonePlotWindow(&m_WindowState.brillouinZonePlot);
    }
    if (m_WindowState.createdAtoms) {
        atomsTemplate.RenderCreatedAtomsWindow(&m_WindowState.createdAtoms);
    }
    if (m_WindowState.bondsManagement) {
        atomsTemplate.RenderBondsManagementWindow(&m_WindowState.bondsManagement);
    }
    if (m_WindowState.cellInformation) {
        atomsTemplate.RenderCellInformationWindow(&m_WindowState.cellInformation);
    }
    if (m_WindowState.chargeDensityViewer) {
        atomsTemplate.RenderChargeDensityViewerWindow(&m_WindowState.chargeDensityViewer);
    }
    if (m_WindowState.sliceViewer) {
        atomsTemplate.RenderSliceViewerWindow(&m_WindowState.sliceViewer);
    }
    if (m_WindowState.magnetizationArrowViewer) {
        atomsTemplate.RenderMagnetizationArrowViewerWindow(&m_WindowState.magnetizationArrowViewer);
    }

    const int32_t selectedMeshId = ModelTree::Instance().GetSelectedMeshId();
    if (selectedMeshId != -1 && m_bShowMeshDetail) {
        MeshDetail::Instance().Render(selectedMeshId, &m_bShowMeshDetail);
    }
    const Mesh* mesh = MeshManager::Instance().GetMeshById(selectedMeshId);
    if (mesh != nullptr) {
        if (mesh->GetMeshGroupCount() > 0) {
            MeshGroupDetail::Instance().Render(selectedMeshId);
        }
    }
    // if (m_bShowTestWindow) {
    //     TestWindow::Instance().Render(&m_bShowTestWindow);
    // }
#ifdef SHOW_IMGUI_DEMO
    if (m_bShowDemoWindow) {
        ImGui::ShowDemoWindow(&m_bShowDemoWindow);
    }
#endif
#ifdef SHOW_FONT_ICONS
    if (m_bShowFontIcons) {
        FontManager::Instance().Render();
    }
#endif
    if (m_bShowBgColorPopup) {
        VtkViewer::Instance().RenderBgColorPopup(&m_bShowBgColorPopup);
    }
    if (m_ProgressPopupState.show) {
        renderProgressPopup();
    }
    FileLoader::Instance().RenderXsfGridImportPopups();
    FileLoader::Instance().RenderExportWarningPopup();

    if (hasResetLayout) {
        ImGui::MarkIniSettingsDirty();
        --m_ResetWindowGeometryPassesRemaining;
    }

    windows::application::FocusService::ApplyModelTreeFocusRequest(
        m_RequestModelTreeFocus,
        m_WindowState);
    windows::application::FocusService::ApplyPendingFocus(
        m_FocusRequestState,
        m_WindowState);
}

void App::renderAboutPopup() {
    // Phase 4 책임 분리: About popup UI는 dialogs renderer가 담당한다.
    ui::dialogs::AboutDialog::Render(m_bShowAboutPopup);
}

double App::DevicePixelRatio() {
    return emscripten_get_device_pixel_ratio();
}

float App::TextBaseWidth() {
    return ImGui::CalcTextSize("A").x;
}

float App::TextBaseHeight() {
    return ImGui::GetTextLineHeight();
}

float App::TextBaseHeightWithSpacing() {
    return ImGui::GetTextLineHeightWithSpacing();
}

float App::TitleBarHeight() {
    return ImGui::GetFrameHeight();
}

void App::AddTooltip(const char* label, const char* desc) {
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

void App::renderProgressPopup() {
    // Phase 4 책임 분리: popup UI는 dialogs renderer가 담당한다.
    ui::dialogs::ProgressPopup::Render(m_ProgressPopupState);
}

void App::showProgressPopup(bool show) {
    m_ProgressPopupState.show = show;
    VtkViewer::Instance().SetRenderPaused(show);
    if (show) {
        ui::dialogs::ProgressPopup::ResetForShow(m_ProgressPopupState);
    }
    else {
        ui::dialogs::ProgressPopup::ResetForHide(m_ProgressPopupState);
    }
}

void App::SetProgressPopupText(const std::string& title, const std::string& text) {
    Instance().setProgressPopupText(title, text);
}

void App::FocusChargeDensityViewerWindow() {
    Instance().requestFocus(windows::application::FocusTarget::ChargeDensityViewer);
}

void App::FocusSliceViewerWindow() {
    Instance().requestFocus(windows::application::FocusTarget::SliceViewer);
}

void App::FocusMagnetizationArrowViewerWindow() {
    Instance().requestFocus(windows::application::FocusTarget::MagnetizationArrowViewer);
}

void App::RequestLayout1() {
    Instance().m_PendingLayoutPreset = windows::application::LayoutPreset::DefaultFloating;
    Instance().m_RequestModelTreeFocus = false;
    windows::application::FocusService::Clear(Instance().m_FocusRequestState);
}

void App::setProgressPopupText(const std::string& title, const std::string& text) {
    m_ProgressPopupState.title = title;
    m_ProgressPopupState.text = text;
}

void App::requestFocus(windows::application::FocusTarget target) {
    windows::application::FocusService::Request(m_FocusRequestState, target);
}
