/**
 * @file app.h
 * @brief CrystalViewer의 UI 중심 오케스트레이터인 App 클래스를 선언한다.
 *
 * @details App은 main loop에서 호출되는 프레임 진입점, DockSpace/Menu,
 * window visibility flag, layout preset, focus request, progress popup 상태를 관리한다.
 * 실제 Viewer, Model Tree, Mesh Detail, Atoms, FileLoader 렌더링은 각 모듈로 위임한다.
 */
#pragma once

#include "macro/singleton_macro.h"
#include "config/log_config.h"
#include "enum/app_enums.h"

/**
 * @brief CrystalViewer의 ImGui UI 흐름을 총괄하는 singleton 오케스트레이터.
 *
 * @details main.cpp에서 초기화된 뒤 매 프레임 Render()를 통해 DockSpace/Menu를 구성하고,
 * m_bShow... flag에 따라 VtkViewer, ModelTree, MeshDetail, AtomsTemplate, FileLoader로
 * 렌더링을 위임한다.
 *
 * @note 도메인 계산, 파일 파싱, VTK actor 생성은 App의 책임이 아니다.
 * @warning 새 창을 추가하면 표시 flag, menu item, SaveImGuiIniFile(),
 * LoadImGuiIniFile(), renderImGuiWindows(), layout preset을 함께 점검한다.
 */
class App {
    DECLARE_SINGLETON(App)

public:
    /**
     * @brief UI font scale preset.
     *
     * @details localStorage의 App-FontSize 값과 연결되며, setFontSizePreset()에서
     * 실제 ImGui font scale로 변환된다.
     */
    enum class FontSizePreset {
        Small = 0,   ///< 작은 UI scale.
        Medium = 1, ///< 기본 UI scale.
        Large = 2   ///< 큰 UI scale.
    };

    /**
     * @brief ImGui 설정 저장에 사용할 IDBFS 경로를 mount한다.
     *
     * @details Emscripten FS에서 /settings를 IDBFS로 mount한다.
     *
     * @pre Emscripten module과 VtkModule.FS가 초기화되어 있어야 한다.
     * @see SaveImGuiIniFile()
     * @see LoadImGuiIniFile()
     */
    static void InitIdbfs();

    /**
     * @brief ImGui layout과 window visibility 상태를 저장한다.
     *
     * @details ImGui ini 설정은 IMGUI_SETTING_FILE_PATH에 저장하고,
     * App이 소유한 m_bShow... window flag는 WINDOW_SETTING_FILE_PATH에 저장한다.
     *
     * @pre InitIdbfs()로 /settings 경로가 준비되어 있어야 한다.
     * @warning 새 window flag를 추가하면 저장 key도 함께 추가해야 한다.
     */
    static void SaveImGuiIniFile();

    /**
     * @brief ImGui layout과 window visibility 상태를 복원한다.
     *
     * @details legacy group key와 split-window key를 모두 읽어 기존 설정 파일과의
     * 호환성을 유지한다.
     *
     * @pre InitIdbfs()로 /settings 경로가 준비되어 있어야 한다.
     * @post 설정 파일이 없으면 기본 window visibility와 initial layout 적용 상태를 사용한다.
     * @warning 새 창을 추가하면 SaveImGuiIniFile()과 이 함수의 복원 경로를 함께 수정한다.
     */
    static void LoadImGuiIniFile();

    /**
     * @brief localStorage에서 초기 color style을 읽어 적용한다.
     *
     * @pre ImGui context가 생성되어 있어야 한다.
     * @post m_ColorStyle과 ImGui style color가 초기화된다.
     */
    void SetInitColorStyle();

    /**
     * @brief localStorage 또는 build target별 기본값에서 초기 font size preset을 읽어 적용한다.
     *
     * @pre ImGui context가 생성되어 있어야 한다.
     * @post m_FontSizePreset과 m_kUiScale이 초기화된다.
     */
    void SetInitFontSize();

    /**
     * @brief 전역 App singleton의 color style을 변경한다.
     *
     * @param[in] style 적용할 색상 preset.
     * @post m_ColorStyle이 갱신되고 브라우저 localStorage에 저장된다.
     * @see setColorStyle()
     */
    static void SetColorStyle(ColorStyle style) { Instance().setColorStyle(style); }

    /**
     * @brief 현재 color style을 반환한다.
     *
     * @return 현재 App singleton에 저장된 ColorStyle 값.
     */
    static ColorStyle GetColorStyle() { return Instance().getColorStyle(); }

    /**
     * @brief 전역 App singleton의 font size preset을 변경한다.
     *
     * @param[in] preset 적용할 font size preset.
     * @post m_FontSizePreset과 m_kUiScale이 갱신되고 브라우저 localStorage에 저장된다.
     * @see setFontSizePreset()
     */
    static void SetFontSizePreset(FontSizePreset preset) { Instance().setFontSizePreset(preset); }

    /**
     * @brief 현재 font size preset을 반환한다.
     *
     * @return 현재 App singleton에 저장된 FontSizePreset 값.
     */
    static FontSizePreset GetFontSizePreset() { return Instance().getFontSizePreset(); }

    /**
     * @brief 현재 UI scale 값을 반환한다.
     *
     * @return FontSizePreset에서 변환된 ImGui font global scale 값.
     */
    static float UiScale() { return Instance().m_kUiScale; }

    /**
     * @brief CrystalViewer가 사용하는 상세 ImGui style 값을 적용한다.
     *
     * @pre ImGui context가 생성되어 있어야 한다.
     * @post padding, rounding, border, color alpha 등 ImGui style 값이 갱신된다.
     */
    void SetDetailedStyle();

    /**
     * @brief App이 매 프레임 렌더링할 주요 window singleton을 초기화한다.
     *
     * @details VtkViewer, TestWindow, ModelTree, MeshDetail, MeshGroupDetail,
     * FileLoader, AtomsTemplate singleton 생성을 보장한다.
     *
     * @pre ImGui context와 backend가 초기화되어 있어야 한다.
     */
    void InitImGuiWindows();

    /**
     * @brief 매 프레임 App UI 렌더링을 수행한다.
     *
     * @details main.cpp의 Emscripten frame callback에서 호출되며,
     * renderDockSpaceAndMenu() 후 renderImGuiWindows()로 실제 창 렌더링을 위임한다.
     *
     * @pre ImGui::NewFrame() 호출 이후.
     * @post ImGui draw command 생성에 필요한 window/menu 상태가 갱신된다.
     * @see renderDockSpaceAndMenu()
     * @see renderImGuiWindows()
     */
    void Render();

    /**
     * @brief m_bShow... flag에 따라 실제 ImGui window 렌더링을 각 모듈로 위임한다.
     *
     * @details VtkViewer, ModelTree, AtomsTemplate, MeshDetail, MeshGroupDetail,
     * FileLoader popup 등을 호출하고 pending focus request를 처리한다.
     *
     * @note FileLoader에서 호출 가능하도록 public으로 열려 있다.
     * @warning 새 window flag를 추가하면 이 함수의 렌더링 분기도 함께 추가한다.
     */
    void renderImGuiWindows();

    /**
     * @brief 현재 browser device pixel ratio를 반환한다.
     *
     * @return emscripten_get_device_pixel_ratio()가 반환한 배율.
     */
    static double DevicePixelRatio();

    /**
     * @brief 현재 ImGui font 기준의 기본 문자 폭을 반환한다.
     *
     * @return "A" 한 글자의 ImGui 계산 폭.
     */
    static float TextBaseWidth();

    /**
     * @brief 현재 ImGui text line height를 반환한다.
     *
     * @return ImGui::GetTextLineHeight() 값.
     */
    static float TextBaseHeight();

    /**
     * @brief 현재 ImGui text line height와 spacing을 포함한 값을 반환한다.
     *
     * @return ImGui::GetTextLineHeightWithSpacing() 값.
     */
    static float TextBaseHeightWithSpacing();

    /**
     * @brief title bar 또는 frame 높이 계산에 사용할 기준 높이를 반환한다.
     *
     * @return ImGui::GetFrameHeight() 값.
     */
    static float TitleBarHeight();

    /**
     * @brief 직전 ImGui item에 hover tooltip을 붙인다.
     *
     * @param[in] label tooltip의 기본 제목.
     * @param[in] desc 선택적 상세 설명. nullptr이면 제목만 표시한다.
     *
     * @pre tooltip을 붙일 ImGui item을 그린 직후 호출해야 한다.
     */
    static void AddTooltip(const char* label, const char* desc = nullptr);

    /**
     * @brief progress popup의 진행률을 갱신한다.
     *
     * @param[in] progress 0.0f에서 1.0f 사이의 진행률 값.
     * @post m_Progress가 갱신된다.
     */
    void SetProgress(float progress) { m_Progress = progress; }

    /**
     * @brief loading progress popup 표시 여부를 변경한다.
     *
     * @param[in] show true이면 popup을 표시하고 viewer render를 일시 정지한다.
     * @post m_bShowProgressPopup과 VtkViewer render pause 상태가 갱신된다.
     */
    static void ShowProgressPopup(bool show) { Instance().showProgressPopup(show); }

    /**
     * @brief loading progress popup에 표시할 title/text를 설정한다.
     *
     * @param[in] title popup title.
     * @param[in] text popup body text.
     */
    static void SetProgressPopupText(const std::string& title, const std::string& text);

    /**
     * @brief legacy Crystal Builder group 요청을 Periodic Table window 표시로 연결한다.
     *
     * @param[in] show 표시 여부.
     * @note split-window 구조로 바뀐 뒤에도 기존 호출 이름과 호환되도록 유지한다.
     */
    static void ShowCrystalBuilderWindow(bool show = true) { Instance().m_bShowPeriodicTableWindow = show; }

    /**
     * @brief legacy Crystal Editor group 요청을 Created Atoms window 표시로 연결한다.
     *
     * @param[in] show 표시 여부.
     */
    static void ShowCrystalEditorWindow(bool show = true) { Instance().m_bShowCreatedAtomsWindow = show; }

    /**
     * @brief legacy Advanced View group 요청을 Charge Density Viewer window 표시로 연결한다.
     *
     * @param[in] show 표시 여부.
     */
    static void ShowAdvancedViewWindow(bool show = true) { Instance().m_bShowChargeDensityViewerWindow = show; }

    /**
     * @brief 2D Slice Viewer window 표시 여부를 변경한다.
     *
     * @param[in] show 표시 여부.
     */
    static void ShowSliceViewerWindow(bool show = true) { Instance().m_bShowSliceViewerWindow = show; }

    /**
     * @brief Magnetization Arrow Viewer window 표시 여부를 변경한다.
     *
     * @param[in] show 표시 여부.
     */
    static void ShowMagnetizationArrowViewerWindow(bool show = true) { Instance().m_bShowMagnetizationArrowViewerWindow = show; }

    /**
     * @brief Charge Density Viewer window로 focus 이동을 요청한다.
     *
     * @post requestFocus(FocusTarget::ChargeDensityViewer)가 예약된다.
     */
    static void FocusChargeDensityViewerWindow();

    /**
     * @brief 2D Slice Viewer window로 focus 이동을 요청한다.
     *
     * @post requestFocus(FocusTarget::SliceViewer)가 예약된다.
     */
    static void FocusSliceViewerWindow();

    /**
     * @brief Magnetization Arrow Viewer window로 focus 이동을 요청한다.
     *
     * @post requestFocus(FocusTarget::MagnetizationArrowViewer)가 예약된다.
     */
    static void FocusMagnetizationArrowViewerWindow();

    /**
     * @brief 예전 Atomistic Model Builder 이름을 Periodic Table window 표시로 연결한다.
     *
     * @param[in] show 표시 여부.
     * @note 기존 외부 호출과의 호환성을 위한 wrapper이다.
     */
    static void ShowAtomsTemplateWindow(bool show = true) { Instance().m_bShowPeriodicTableWindow = show; }

    /**
     * @brief 기본 floating layout preset 적용을 요청한다.
     *
     * @post m_PendingLayoutPreset이 DefaultFloating으로 설정되고 pending focus가 초기화된다.
     */
    static void RequestLayout1();

private:
    /**
     * @brief DockBuilder layout preset 요청 상태.
     *
     * @details renderDockSpaceAndMenu()에서 한 프레임 이상 대기 중인 layout 요청을 처리한다.
     */
    enum class LayoutPreset {
        None,            ///< 적용 대기 중인 layout이 없다.
        DefaultFloating, ///< Viewer 중심의 기본 floating layout.
        DockRight,       ///< 좌측 도구/우측 data panel/중앙 viewer layout.
        DockBottom,      ///< 상단 viewer/하단 도구 panel layout.
        ResetDocking,    ///< docking node와 window geometry reset 요청.
    };

    /**
     * @brief 지연 focus 이동 대상 window.
     *
     * @details DockBuilder 직후 window가 아직 생성되지 않았을 수 있어
     * requestFocus()가 몇 프레임 동안 focus 재시도를 예약한다.
     */
    enum class FocusTarget {
        None,                         ///< focus 이동 요청 없음.
        ModelTree,                    ///< Model Tree window.
        PeriodicTable,                ///< Periodic Table window.
        CrystalTemplates,             ///< Crystal Templates window.
        BrillouinZonePlot,            ///< Brillouin Zone Plot window.
        CreatedAtoms,                 ///< Created Atoms window.
        BondsManagement,              ///< Bonds Management window.
        CellInformation,              ///< Cell Information window.
        ChargeDensityViewer,          ///< Charge Density Viewer window.
        SliceViewer,                  ///< 2D Slice Viewer window.
        MagnetizationArrowViewer,     ///< Magnetization Arrow Viewer window.
    };

    /// @name Persistent settings paths and keys
    /// @{
    const char* IDBFS_MOUNT_PATH { "/settings" };                      ///< IDBFS mount 경로.
    const char* IMGUI_SETTING_FILE_PATH { "/settings/imgui.ini" };      ///< ImGui layout ini 저장 경로.
    const char* WINDOW_SETTING_FILE_PATH { "/settings/window_visibility.ini" }; ///< window visibility 저장 경로.
    const char* IMGUI_STYLE_KEY { "App-ColorStyle" };                  ///< localStorage color style key.
    const char* IMGUI_FONT_SIZE_KEY { "App-FontSize" };                ///< localStorage font size key.
    /// @}

    /// @name Style state
    /// @{
    ColorStyle m_ColorStyle { ColorStyle::Dark };                      ///< 현재 ImGui color style.
    FontSizePreset m_FontSizePreset { FontSizePreset::Large };         ///< 현재 UI font scale preset.
    float m_kUiScale { 1.5f };                                         ///< ImGui FontGlobalScale에 적용할 실제 scale 값.
    /// @}

    /// @name Window visibility flags
    /// @{
    bool m_bShowAboutPopup = false;                                    ///< About modal 표시 여부.
    bool m_bFullDockSpace = true;                                      ///< DockSpace parent window를 viewport 전체로 확장할지 여부.
#ifdef SHOW_IMGUI_DEMO
    bool m_bShowDemoWindow = false;                                    ///< ImGui demo window 표시 여부.
#endif
#ifdef SHOW_FONT_ICONS
    bool m_bShowFontIcons = false;                                     ///< FontManager debug icon window 표시 여부.
#endif
    bool m_bShowVtkViewer = true;                                      ///< Viewer 창 표시 여부. true이면 VtkViewer::Render()를 호출한다.
    // bool m_bShowVtkViewer2 = true;
    bool m_bShowModelTree = false;                                     ///< Model Tree 창 표시 여부.
    bool m_bShowTestWindow = false;                                    ///< TestWindow 표시 여부. 현재 렌더링 경로는 비활성 후보이다.
    bool m_bShowPeriodicTableWindow = false;                           ///< Periodic Table 창 표시 여부.
    bool m_bShowCrystalTemplatesWindow = false;                        ///< Crystal Templates 창 표시 여부.
    bool m_bShowBrillouinZonePlotWindow = false;                       ///< Brillouin Zone Plot 창 표시 여부.
    bool m_bShowCreatedAtomsWindow = false;                            ///< Created Atoms 창 표시 여부.
    bool m_bShowBondsManagementWindow = false;                         ///< Bonds Management 창 표시 여부.
    bool m_bShowCellInformationWindow = false;                         ///< Cell Information 창 표시 여부.
    bool m_bShowChargeDensityViewerWindow = false;                     ///< Charge Density Viewer 창 표시 여부.
    bool m_bShowSliceViewerWindow = false;                             ///< 2D Slice Viewer 창 표시 여부.
    bool m_bShowMagnetizationArrowViewerWindow = false;                ///< Magnetization Arrow Viewer 창 표시 여부.
    bool m_bShowBgColorPopup = false;                                  ///< Viewer background color popup 표시 여부.
    bool m_bShowProgressPopup = false;                                 ///< loading progress popup 표시 여부.
    bool m_bShowMeshDetail = false;                                    ///< 선택 mesh 상세 창 표시 여부.
    /// @}

    /// @name Pending layout and focus requests
    /// @{
    bool m_RequestModelTreeFocus = false;                              ///< Model Tree focus를 다음 렌더링 경로에서 요청할지 여부.
    FocusTarget m_PendingFocusTarget { FocusTarget::None };            ///< 몇 프레임 동안 재시도할 focus 대상.
    int m_PendingFocusPassesRemaining = 0;                             ///< focus 재시도 남은 frame 수.
    int m_ResetWindowGeometryPassesRemaining = 0;                      ///< reset geometry 강제 적용 남은 frame 수.
    bool m_ShouldApplyInitialLayout = true;                            ///< 저장된 layout이 없을 때 initial layout을 적용할지 여부.
    LayoutPreset m_PendingLayoutPreset { LayoutPreset::None };         ///< 적용 대기 중인 DockBuilder layout preset.
    /// @}

    /// @name Progress popup state
    /// @{
    float m_Progress { 0.0f };                                         ///< progress popup에 표시할 진행률.
    std::string m_PopupTitle { "Loading..." };                         ///< progress popup title.
    std::string m_PopupText { "Loading..." };                          ///< progress popup body text.
    /// @}

    /**
     * @brief spdlog logger를 초기화한다.
     *
     * @param[in] useConsole true이면 console logger, false이면 file logger를 사용한다.
     * @param[in] newFile file logger 사용 시 새 로그 파일 생성 여부.
     *
     * @post default logger, log level, log pattern이 설정된다.
     */
    void initLogger(bool useConsole = true, bool newFile = true);

    /**
     * @brief spdlog logger를 종료한다.
     *
     * @post spdlog::shutdown()이 호출된다.
     */
    void shutdownLogger();

    /**
     * @brief color style을 실제 ImGui style과 localStorage에 적용한다.
     *
     * @param[in] style 적용할 color style.
     * @pre ImGui context가 생성되어 있어야 한다.
     * @post m_ColorStyle과 localStorage App-ColorStyle 값이 갱신된다.
     */
    void setColorStyle(ColorStyle style);

    /**
     * @brief 현재 color style 상태를 반환한다.
     *
     * @return m_ColorStyle.
     */
    ColorStyle getColorStyle() const { return m_ColorStyle; }

    /**
     * @brief font size preset을 실제 scale과 localStorage에 적용한다.
     *
     * @param[in] preset 적용할 font size preset.
     * @post m_FontSizePreset, m_kUiScale, ImGui FontGlobalScale이 갱신된다.
     */
    void setFontSizePreset(FontSizePreset preset);

    /**
     * @brief 현재 font size preset 상태를 반환한다.
     *
     * @return m_FontSizePreset.
     */
    FontSizePreset getFontSizePreset() const { return m_FontSizePreset; }

    /**
     * @brief m_kUiScale 값을 ImGui font global scale에 반영한다.
     *
     * @pre ImGui context가 생성되어 있어야 한다.
     */
    void applyFontScale();

    /**
     * @brief DockSpace, menu bar, layout preset 요청을 처리한다.
     *
     * @details menu item 클릭으로 m_bShow... flag를 변경하고,
     * m_PendingLayoutPreset이 있으면 DockBuilder layout을 재구성한다.
     * AtomsTemplate의 section request와 focus request도 여기서 연결된다.
     *
     * @warning menu에서 새 창을 열면 renderImGuiWindows()와 저장/복원 key도 함께 추가한다.
     */
    void renderDockSpaceAndMenu();

    /**
     * @brief loading progress modal popup을 렌더링한다.
     *
     * @pre m_bShowProgressPopup이 true인 frame에서 호출한다.
     */
    void renderProgressPopup();

    /**
     * @brief progress popup 표시 여부와 viewer render pause 상태를 갱신한다.
     *
     * @param[in] show true이면 popup을 표시하고 VtkViewer 렌더링을 일시 정지한다.
     */
    void showProgressPopup(bool show);

    /**
     * @brief progress popup title/text 상태를 갱신한다.
     *
     * @param[in] title popup title.
     * @param[in] text popup body text.
     */
    void setProgressPopupText(const std::string& title, const std::string& text);

    /**
     * @brief About Crystal Viewer modal popup을 렌더링한다.
     */
    void renderAboutPopup();

    /**
     * @brief 특정 window로 focus 이동을 몇 프레임 동안 예약한다.
     *
     * @param[in] target focus를 이동할 window 대상.
     * @post m_PendingFocusTarget과 m_PendingFocusPassesRemaining이 갱신된다.
     */
    void requestFocus(FocusTarget target);

};
