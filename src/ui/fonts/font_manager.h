/**
 * @file ui/fonts/font_manager.h
 * @brief ImGui 기본 글꼴과 icon font 병합을 관리하는 FontManager singleton을 선언한다.
 *
 * @details FontManager는 ImGui font atlas에 NotoSansKR 기본 글꼴과 선택된 icon font range를
 * 병합하고, UI code가 FontIcon enum으로 PushFont/PopFont를 수행할 수 있게 한다.
 * 현재 런타임 기본 경로는 FontAwesome6 Solid만 로드하며, 다른 icon family는 후보 API와
 * debug preview code를 유지하되 init()에서 비활성화되어 있다.
 *
 * @warning SetFontIcon()은 m_FontIcons에 로드된 FontIcon만 사용할 수 있다. init()에서 새 font를
 * 활성화하면 load 함수, FontIcon enum, SetFontIcon() switch, SHOW_FONT_ICONS preview 경로를
 * 함께 맞춰야 한다.
 */
#pragma once

#include "macro/singleton_macro.h"
#include "enum/font_icon_enums.h"

// Font icons
#include "ui/icons/FontAwesome6.h"
#include "ui/icons/FontAwesome6Brands.h"
#include "ui/icons/FontAwesome5.h"
#include "ui/icons/FontAwesome5Brands.h"
#include "ui/icons/FontAwesome4.h"
#include "ui/icons/CodIcons.h"
#include "ui/icons/FontAudio.h"
#include "ui/icons/ForkAwesome.h"
#include "ui/icons/Kenney.h"
#include "ui/icons/Lucide.h"
#include "ui/icons/MaterialDesign.h"
#include "ui/icons/MaterialDesignIcons.h"
#include "ui/icons/MaterialSymbols.h"

// Standard library
#include <unordered_map>

// Dependencies
#include <imgui.h>

// Forward declarations
class ImFont;


/**
 * @brief CrystalViewer UI에서 사용하는 ImGui font atlas와 icon font 선택을 관리한다.
 *
 * @details 생성 시 init()을 호출해 font atlas에 NotoSansKR와 icon glyph range를 등록한다.
 * m_FontIcons는 FontIcon enum에서 ImGui::PushFont()에 넘길 ImFont pointer로 가는 lookup table이다.
 * ImFont pointer의 실제 수명은 ImGui의 ImFontAtlas가 소유하므로 FontManager는 mapping만 보관한다.
 *
 * @note 일반 UI text, docking layout, renderer 상태는 FontManager 책임이 아니다.
 * @warning icon font를 추가하거나 크기를 바꾸면 App::DevicePixelRatio(), glyph range,
 * m_DefaultFontConfig.MergeMode, PushFont/PopFont 짝을 함께 확인해야 한다.
 */
class FontManager {
    DECLARE_SINGLETON(FontManager)

public:
    /**
     * @brief 지정한 icon font를 ImGui font stack에 push한다.
     *
     * @param[in] fontIcon 사용할 icon font family.
     *
     * @pre fontIcon에 대응하는 loader가 init()에서 호출되어 m_FontIcons에 등록되어 있어야 한다.
     * @post 이후 ImGui text/icon 출력은 SetDefaultFontIcon()이 호출될 때까지 해당 font를 사용한다.
     * @warning 로드되지 않은 FontIcon을 넘기면 unordered_map::at() 예외 또는 assert 경로로 이어진다.
     */
    void SetFontIcon(FontIcon fontIcon);

    /**
     * @brief 마지막에 push한 icon font를 ImGui font stack에서 제거한다.
     *
     * @pre SetFontIcon() 호출 뒤 짝을 맞춰 호출해야 한다.
     * @post ImGui font stack이 이전 font로 복원된다.
     */
    void SetDefaultFontIcon();

#ifdef SHOW_FONT_ICONS
    /**
     * @brief icon font preview window들을 렌더링한다.
     *
     * @param[in,out] openWindow preview window 열림 상태 포인터.
     *
     * @details SHOW_FONT_ICONS가 정의된 debug build에서만 선언된다. 실제 preview 대상은
     * cpp의 Render()에서 호출한 draw* 함수 목록에 의해 결정된다.
     */
    void Render(bool* openWindow = nullptr);
#endif

private:
    /// @name Font atlas state
    /// @{
    std::unordered_map<FontIcon, ImFont*> m_FontIcons; ///< FontIcon별 기본 text font pointer. pointer 수명은 ImFontAtlas가 소유한다.
    ImFontConfig m_DefaultFontConfig; ///< icon glyph를 직전 text font에 병합할 때 공유하는 ImGui font 설정.
    /// @}

    /**
     * @brief font merge 공통 설정을 만들고 현재 활성 icon font family를 atlas에 등록한다.
     *
     * @post m_FontIcons에 init()에서 호출한 load* 함수의 FontIcon entry가 추가된다.
     */
    void init();

    /// @name Font atlas loader
    /// @{
    void loadFontAwesome6S();
    void loadFontAwesome6R();
    void loadFontAwesome6B();
    void loadFontAwesome5S();
    void loadFontAwesome5R();
    void loadFontAwesome5B();
    void loadFontAwesome4();
    void loadCodIcons();
    void loadFontAudio();
    void loadForkAwesome();
    void loadKenney();
    void loadLucide();
    void loadMaterialDesign();
    // loadMaterialDesignIcons()는 cpp에 보존된 비활성 후보이다. glyph 표시 실패가 확인되어 기본 빌드에서 제외한다.
    // void loadMaterialDesignIcons();
    void loadMaterialSymbolsO();
    // Rounded/Sharp variants는 Outlined와 시각 차이가 작고 cpp 비활성 block이 독립 설정을 갖추지 못해 제외한다.
    // void loadMaterialSymbolsR();
    // void loadMaterialSymbolsS();
    /// @}

#ifdef SHOW_FONT_ICONS
    /// @name Debug icon preview renderer
    /// @{
    void drawFontAwesome6S(bool* openWindow);
    void drawFontAwesome6R(bool* openWindow);
    void drawFontAwesome6B(bool* openWindow);
    void drawFontAwesome5S(bool* openWindow);
    void drawFontAwesome5R(bool* openWindow);
    void drawFontAwesome5B(bool* openWindow);
    void drawFontAwesome4(bool* openWindow);
    void drawCodIcons(bool* openWindow);
    void drawFontAudio(bool* openWindow);
    void drawForkAwesome(bool* openWindow);
    void drawKenney(bool* openWindow);
    void drawLucide(bool* openWindow);
    void drawMaterialDesign(bool* openWindow);
    // drawMaterialDesignIcons()는 cpp에 대용량 비활성 preview block으로 보존되어 있다.
    // void drawMaterialDesignIcons(bool* openWindow);
    void drawMaterialSymbolsO(bool* openWindow);
    // Rounded/Sharp preview도 loader가 비활성인 동안 함께 제외한다.
    // void drawMaterialSymbolsR(bool* openWindow);
    // void drawMaterialSymbolsS(bool* openWindow);
    /// @}
#endif
};
