/**
 * @file toolbar.h
 * @brief Viewer overlay toolbar의 상태와 렌더링 API를 선언한다.
 *
 * @details Toolbar는 Viewer host render path 안에서 호출되는 즉시 실행형 ImGui UI이다.
 * mesh display mode, projection mode, camera reset/alignment, boundary atoms toggle,
 * charge density animation, arrow-key camera rotation step을 버튼/입력 위젯으로 제공한다.
 * 실제 mesh actor property 변경, camera 계산, charge density 데이터 갱신은 MeshManager,
 * ViewerActions, AtomsTemplate, DataActions에 위임한다.
 *
 * @warning 버튼을 추가하거나 mode enum을 확장할 때는 icon resource, Texture 생성,
 * tooltip, 고정 버튼 크기, 작은 Viewer 창에서의 겹침 여부, 호출 대상의 RequestRender()
 * 경로를 함께 확인해야 한다.
 */
#pragma once

#include "../../macro/singleton_macro.h"
#include "../../enum/toolbar_enums.h"
#include "../../enum/viewer_enums.h"
#include "../../texture.h"

// Standard library
#include <cstdint>
#include <unordered_map>

struct ImVec2;

/**
 * @brief Viewer 창 내부에 표시되는 singleton overlay toolbar.
 *
 * @details Viewer host init에서 singleton 생성이 보장되고, Viewer host render path에서 매 frame
 * Render()가 호출된다. m_MeshDisplayMode와 m_ProjectionMode는 현재 toolbar 선택 상태를 저장하며,
 * 선택 변경 시 각각 MeshManager::SetAllDisplayMode(), ViewerActions::SetProjectionMode()로 즉시 전달된다.
 *
 * @note Toolbar는 VTK camera 내부 계산이나 mesh/charge-density 데이터 계산을 직접 수행하지 않는다.
 * @warning icon texture는 OpenGL context가 준비된 뒤 생성되어야 하므로 초기화 시점을 Viewer host와
 * 분리할 때는 Texture resource 생성 순서를 함께 점검한다.
 */
class Toolbar {
    DECLARE_SINGLETON(Toolbar)

public:
    //void Render(const ImVec2& windowPos, const ImVec2& windowSize);
    /**
     * @brief Viewer content 영역 위에 toolbar UI를 렌더링한다.
     *
     * @param[in] viewerContentSize Viewer host가 전달하는 Viewer content 크기.
     *
     * @details 현재 위치 계산은 ImGui::GetWindowContentRegionMin()/Max()를 기준으로 하며,
     * 상단 main toolbar와 하단 arrow rotation step toolbar를 별도 child window로 그린다.
     *
     * @pre Viewer window 내부에서 호출되어 ImGui current window가 Viewer여야 한다.
     * @post 버튼 클릭에 따라 MeshManager, ViewerActions, AtomsTemplate, DataActions 상태가
     * 즉시 변경될 수 있다.
     */
    void Render(const ImVec2& viewerContentSize);

    /**
     * @brief 현재 toolbar mesh display mode를 반환한다.
     *
     * @return WIREFRAME, SHADED, WIRESHADED 중 현재 선택값.
     *
     * @note Mesh 생성 시 기본 display mode를 맞추기 위해 Mesh 쪽에서 참조한다.
     */
    MeshDisplayMode GetMeshDisplayMode() const { return m_MeshDisplayMode; }

    /**
     * @brief 현재 toolbar projection mode를 반환한다.
     *
     * @return PERSPECTIVE 또는 PARALLEL 중 현재 선택값.
     */
    ProjectionMode GetProjectionMode() const { return m_ProjectionMode; }

private:
    /// @name Layout state
    /// @{
    Anchor m_Anchor { Anchor::TOP }; ///< main toolbar를 Viewer content 상단 또는 하단에 배치하는 기준.
    int32_t m_Padding;               ///< device pixel ratio를 반영한 toolbar margin.
    /// @}

    /// @name Mesh display mode state
    /// @{
    MeshDisplayMode m_MeshDisplayMode { MeshDisplayMode::WIRESHADED }; ///< 전체 Mesh에 적용할 현재 display mode.
    std::unordered_map<MeshDisplayMode, TextureUPtr> m_MeshDisplayIconMap; ///< display mode별 toolbar icon texture.
    /// @}

    /// @name Projection mode state
    /// @{
    ProjectionMode m_ProjectionMode { ProjectionMode::PERSPECTIVE }; ///< Viewer active camera에 적용할 projection mode.
    std::unordered_map<ProjectionMode, TextureUPtr> m_ProjectionIconMap; ///< projection mode별 toolbar icon texture.
    /// @}

    /**
     * @brief toolbar icon image를 로드하고 Texture resource를 생성한다.
     *
     * @pre OpenGL context가 준비되어 있어야 Texture::New()가 유효하다.
     * @warning image path 변경 시 Image::New() 실패와 Texture 생성 실패 처리를 함께 확인한다.
     */
    void init();

    /**
     * @brief boundary atoms 표시 상태를 즉시 토글하는 quick button을 렌더링한다.
     *
     * @post AtomsTemplate::SetBoundaryAtomsEnabled()가 호출될 수 있다.
     */
    void renderBoundaryAtomsQuickButton();

    /**
     * @brief mesh display mode popup button을 렌더링한다.
     *
     * @post 선택 변경 시 m_MeshDisplayMode가 갱신되고 MeshManager::SetAllDisplayMode()가 호출된다.
     */
    void renderMeshDisplayModeButtons();

    /**
     * @brief perspective/parallel projection mode popup button을 렌더링한다.
     *
     * @post 선택 변경 시 m_ProjectionMode가 갱신되고 ViewerActions::SetProjectionMode()가 호출된다.
     */
    void renderProjectionModeButtons();

    /**
     * @brief camera reset button을 렌더링한다.
     *
     * @post 클릭 시 ViewerActions::ResetView()가 호출된다.
     */
    void renderResetViewButton();

    /**
     * @brief unit cell 또는 reciprocal cell 축 방향 camera align button을 렌더링한다.
     *
     * @pre atoms::domain::hasUnitCell()이 true인 frame에서 호출된다.
     * @post 클릭 시 ViewerActions::AlignCameraToCellAxis() 또는 AlignCameraToIcellAxis()가 호출된다.
     */
    void renderCellAlignButtons();

    /**
     * @brief charge density simple view의 play/restart/level control을 렌더링한다.
     *
     * @pre DataActions 기준으로 simple charge density toolbar 상태가 available이어야 호출된다.
     */
    void renderChargeDensityControls();

    /**
     * @brief keyboard arrow camera rotation step 입력 UI를 렌더링한다.
     *
     * @post 값 변경 시 ViewerActions::SetArrowRotateStepDeg()가 호출된다.
     */
    void renderArrowRotationStepInput();

};

