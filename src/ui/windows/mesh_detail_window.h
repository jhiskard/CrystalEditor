/**
 * @file ui/windows/mesh_detail_window.h
 * @brief 선택된 Mesh의 edge/face/volume 표시 속성을 편집하는 MeshDetail singleton을 선언한다.
 *
 * @details MeshDetail은 App::renderImGuiWindows()에서 선택 Mesh id를 기준으로 호출되는 ImGui
 * detail 창이다. 일반 Mesh detail 창에서는 shared volume setting을 기본으로 사용하고,
 * Atoms/ChargeDensity slice viewer에서 호출하는 RenderVolumeControls()는 특정 grid Mesh 하나만
 * 조작하는 inline control로 동작한다.
 *
 * @warning 이 파일은 MeshManager::VolumeDisplaySettings와 Mesh의 volume enum을 UI 상태에 직접
 * 사용한다. volume 표시 속성을 추가하면 Mesh, MeshManager shared setting, MeshDetail UI state,
 * ModelTree/ChargeDensityUI visibility 경로를 함께 확인해야 한다.
 */
#pragma once

#include "macro/singleton_macro.h"
#include "mesh/application/mesh_manager.h"

// Standard library
#include <cstdint>
#include <functional>


/**
 * @brief 선택 Mesh의 표시 속성 table과 volume rendering control을 렌더링하는 singleton.
 *
 * @details Render()는 ModelTree에서 선택된 Mesh의 edge/face/volume actor 속성을 표시하고,
 * 사용자의 편집값을 Mesh setter 또는 MeshManager shared volume setting으로 전달한다.
 * RenderVolumeControls()는 charge density/slice UI에서 재사용되며, m_VolumeUseSharedSettings를
 * false로 전환해 선택 grid Mesh에만 volume 속성을 적용한다.
 *
 * @note Mesh 객체 생성/삭제, tree node 렌더링, VTK scene prop 등록은 MeshDetail의 책임이 아니다.
 * @warning MeshManager::ShowMesh()도 일부 UI visibility 값을 참조하므로, visibility state 변경은
 * MeshDetail, MeshManager, ModelTree 호출 순서를 함께 봐야 한다.
 */
class MeshDetail {
    DECLARE_SINGLETON(MeshDetail)

public:
    /**
     * @brief 선택 Mesh의 상세 ImGui window를 렌더링한다.
     *
     * @param[in] meshId ModelTree에서 선택된 Mesh id. -1이면 렌더링하지 않는다.
     * @param[in,out] openWindow ImGui window 열림 상태 포인터.
     *
     * @details edge/face/volume actor가 존재하는 section만 표시한다. volume Mesh가 있으면
     * MeshManager shared volume setting을 초기화하거나 읽어 UI 상태를 동기화한 뒤 table row들을 그린다.
     *
     * @pre ImGui frame이 시작된 뒤 호출되어야 한다.
     * @post 사용자가 값을 적용하면 Mesh setter 또는 MeshManager shared volume setting이 갱신된다.
     */
    void Render(int32_t meshId, bool* openWindow = nullptr);

    /**
     * @brief 다른 UI 창 내부에서 재사용할 단일 volume Mesh control table을 렌더링한다.
     *
     * @param[in] meshId volume Mesh id.
     * @param[in] tableId ImGui table id. 비어 있으면 기본 id를 사용한다.
     * @param[in] showRenderMode true이면 surface/volume render mode combo를 표시한다.
     *
     * @details ChargeDensity/Slice viewer가 grid Mesh의 volume 표시 속성을 직접 조정할 때 사용한다.
     * 이 경로는 shared volume setting을 사용하지 않고 선택 Mesh 하나에만 setter를 적용한다.
     */
    void RenderVolumeControls(int32_t meshId, const char* tableId, bool showRenderMode = true);

    /// @name Current UI visibility state
    /// @{
    /**
     * @brief edge Mesh visibility UI 값을 반환한다.
     */
    bool GetUiEdgeMeshVisibility() const { return m_UiEdgeMeshVisibility; }
    /**
     * @brief face Mesh visibility UI 값을 반환한다.
     */
    bool GetUiFaceMeshVisibility() const { return m_UiFaceMeshVisibility; }
    /**
     * @brief volume Mesh visibility UI 값을 반환한다.
     */
    bool GetUiVolumeMeshVisibility() const { return m_UiVolumeMeshVisibility; }
    /// @}

    /// @name Current volume UI state
    /// @{
    /**
     * @brief 현재 UI에서 선택된 volume render mode index를 반환한다.
     */
    int GetUiVolumeRenderMode() const { return m_UiVolumeRenderMode; }
    /**
     * @brief 현재 UI에서 선택된 colormap preset index를 반환한다.
     */
    int GetUiVolumeColorPreset() const { return m_UiVolumeColorPreset; }
    /// @}

    /// @name Edge Mesh UI state setters
    /// @{
    /**
     * @brief edge color UI cache를 Mesh 상태와 동기화한다.
     *
     * @param[in] color RGB double[3] color. nullptr이면 변경하지 않는다.
     */
    void SetUiEdgeMeshColor(const double* color);
    /**
     * @brief edge opacity UI cache를 Mesh 상태와 동기화한다.
     */
    void SetUiEdgeMeshOpacity(double opacity);
    /**
     * @brief edge visibility UI cache를 설정한다.
     */
    void SetUiEdgeMeshVisibility(bool visibility) { m_UiEdgeMeshVisibility = visibility; }
    /// @}

    /// @name Face Mesh UI state setters
    /// @{
    /**
     * @brief face color UI cache를 Mesh 상태와 동기화한다.
     */
    void SetUiFaceMeshColor(const double* color);
    /**
     * @brief face opacity UI cache를 Mesh 상태와 동기화한다.
     */
    void SetUiFaceMeshOpacity(double opacity);
    /**
     * @brief face edge color UI cache를 Mesh 상태와 동기화한다.
     */
    void SetUiFaceMeshEdgeColor(const double* color);
    /**
     * @brief face visibility UI cache를 설정한다.
     */
    void SetUiFaceMeshVisibility(bool visibility) { m_UiFaceMeshVisibility = visibility; }
    /// @}

    /// @name Volume Mesh UI state setters
    /// @{
    /**
     * @brief volume surface color UI cache를 Mesh 상태와 동기화한다.
     */
    void SetUiVolumeMeshColor(const double* color);
    /**
     * @brief volume surface opacity UI cache를 Mesh 상태와 동기화한다.
     */
    void SetUiVolumeMeshOpacity(double opacity);
    /**
     * @brief volume surface edge color UI cache를 Mesh 상태와 동기화한다.
     */
    void SetUiVolumeMeshEdgeColor(const double* color);
    /**
     * @brief volume visibility UI cache를 설정한다.
     */
    void SetUiVolumeMeshVisibility(bool visibility) { m_UiVolumeMeshVisibility = visibility; }
    /**
     * @brief volume window/level UI cache를 설정한다.
     */
    void SetUiVolumeWindowLevel(double window, double level);
    /**
     * @brief 낮은 scalar 쪽 volume opacity UI cache를 설정한다.
     */
    void SetUiVolumeRenderOpacityMin(double opacity);
    /**
     * @brief 높은 scalar 쪽 volume opacity UI cache를 설정한다.
     */
    void SetUiVolumeRenderOpacity(double opacity);
    /**
     * @brief volume render mode UI index를 설정한다.
     */
    void SetUiVolumeRenderMode(int mode) { m_UiVolumeRenderMode = mode; }
    /**
     * @brief colormap preset UI index를 설정한다.
     */
    void SetUiVolumeColorPreset(int preset) { m_UiVolumeColorPreset = preset; }
    /**
     * @brief volume colormap curve UI cache를 설정한다.
     */
    void SetUiVolumeColorCurve(double midpoint, double sharpness);
    /**
     * @brief volume sample distance preset UI index를 설정한다.
     */
    void SetUiVolumeSampleDistanceIndex(int index) { m_UiVolumeSampleDistanceIndex = index; }
    /**
     * @brief volume quality UI index를 설정한다.
     */
    void SetUiVolumeQuality(int quality) { m_UiVolumeQuality = quality; }
    /// @}

    /// @name Deferred apply flag setters
    /// @{
    /**
     * @brief edge color Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasEdgeMeshColorChanged(bool hasChanged) { s_HasEdgeMeshColorChanged = hasChanged; }
    /**
     * @brief edge opacity Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasEdgeMeshOpacityChanged(bool hasChanged) { s_HasEdgeMeshOpacityChanged = hasChanged; }

    /**
     * @brief face color Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasFaceMeshColorChanged(bool hasChanged) { s_HasFaceMeshColorChanged = hasChanged; }
    /**
     * @brief face opacity Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasFaceMeshOpacityChanged(bool hasChanged) { s_HasFaceMeshOpacityChanged = hasChanged; }
    /**
     * @brief face edge color Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasFaceMeshEdgeColorChanged(bool hasChanged) { s_HasFaceMeshEdgeColorChanged = hasChanged; }

    /**
     * @brief volume surface color Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasVolumeMeshColorChanged(bool hasChanged) { s_HasVolumeMeshColorChanged = hasChanged; }
    /**
     * @brief volume surface opacity Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasVolumeMeshOpacityChanged(bool hasChanged) { s_HasVolumeMeshOpacityChanged = hasChanged; }
    /**
     * @brief volume surface edge color Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasVolumeMeshEdgeColorChanged(bool hasChanged) { s_HasVolumeMeshEdgeColorChanged = hasChanged; }

    /**
     * @brief 낮은 scalar 쪽 volume opacity Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasVolumeRenderOpacityMinChanged(bool hasChanged) { s_HasVolumeRenderOpacityMinChanged = hasChanged; }
    /**
     * @brief 높은 scalar 쪽 volume opacity Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasVolumeRenderOpacityMaxChanged(bool hasChanged) { s_HasVolumeRenderOpacityMaxChanged = hasChanged; }
    /**
     * @brief window/level Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasVolumeWindowLevelChanged(bool hasChanged) { s_HasVolumeWindowLevelChanged = hasChanged; }
    /**
     * @brief color curve Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasVolumeColorCurveChanged(bool hasChanged) { s_HasVolumeColorCurveChanged = hasChanged; }
    /**
     * @brief sample distance Apply 버튼 표시 여부를 갱신한다.
     */
    void SetHasVolumeSampleDistanceChanged(bool hasChanged) { s_HasVolumeSampleDistanceChanged = hasChanged; }
    /// @}

private:
    /**
     * @brief 현재 volume editing mode에 맞는 대상 Mesh들에 callback을 적용한다.
     *
     * @param[in] meshId 단일 적용 mode에서 사용할 Mesh id.
     * @param[in] func 대상 Mesh에 실행할 callback.
     *
     * @details shared mode에서는 모든 volume Mesh를 순회하고, 단일 control mode에서는 meshId 하나만
     * 조회한다.
     */
    void forEachTargetVolumeMesh(int32_t meshId, const std::function<void(Mesh*)>& func);

    /**
     * @brief 단일 Mesh의 volume 상태를 UI cache로 복사한다.
     *
     * @param[in] mesh 동기화할 source Mesh.
     * @details 사용자가 아직 Apply하지 않은 변경 flag가 있으면 해당 UI cache는 덮어쓰지 않는다.
     */
    void syncVolumeUiFromMesh(const Mesh& mesh);

    /// @name Edge Mesh UI State
    /// @{
    float m_UiEdgeMeshColor[3] { 0.0f, 0.0f, 0.0f }; ///< edge color editor cache.
    float m_UiEdgeMeshOpacity { 0.0f }; ///< edge opacity editor cache.
    bool m_UiEdgeMeshVisibility { false }; ///< edge visibility checkbox cache.
    /// @}

    /// @name Face Mesh UI State
    /// @{
    float m_UiFaceMeshColor[3] { 0.0f, 0.0f, 0.0f }; ///< face color editor cache.
    float m_UiFaceMeshOpacity { 0.0f }; ///< face opacity editor cache.
    float m_UiFaceMeshEdgeColor[3] { 0.0f, 0.0f, 0.0f }; ///< face edge color editor cache.
    bool m_UiFaceMeshVisibility { false }; ///< face visibility checkbox cache.
    /// @}

    /// @name Volume Mesh UI State
    /// @{
    float m_UiVolumeMeshColor[3] { 0.0f, 0.0f, 0.0f }; ///< volume surface color editor cache.
    float m_UiVolumeMeshOpacity { 0.0f }; ///< volume surface opacity editor cache.
    float m_UiVolumeMeshEdgeColor[3] { 0.0f, 0.0f, 0.0f }; ///< volume surface edge color editor cache.
    bool m_UiVolumeMeshVisibility { true }; ///< volume visibility checkbox cache.
    bool m_UiVolumeDirectApply { true }; ///< true이면 slider/edit 변경 즉시 Mesh setter를 호출한다.
    bool m_VolumeUseSharedSettings { true }; ///< true이면 일반 Mesh Detail 창에서 모든 volume Mesh에 shared setting을 적용한다.
    int32_t m_LastVolumeControlMeshId { -1 }; ///< 단일 volume control 대상이 바뀌었는지 감지하는 이전 Mesh id.

    float m_UiVolumeWindow { 1.0f }; ///< volume scalar window UI 값.
    float m_UiVolumeLevel { 0.5f }; ///< volume scalar level UI 값.
    bool m_UiVolumeWindowLevelUsePercent { true }; ///< window/level slider를 percent mode로 표시할지 여부.
    int m_UiVolumeWindowLevelDirectInputTarget { 0 }; ///< Enter로 열린 직접 입력 대상. 0=none, 1=level, 2=window.
    bool m_UiVolumeWindowLevelDirectInputFocus { false }; ///< 다음 frame에서 직접 입력 widget에 keyboard focus를 줄지 여부.
    float m_UiVolumeRenderOpacityMin { 0.0f }; ///< low scalar opacity editor cache.
    float m_UiVolumeRenderOpacity { 0.0f }; ///< high scalar opacity editor cache.
    int m_UiVolumeRenderMode { 0 }; ///< Mesh::VolumeRenderMode UI index. 0=surface, 1=volume.
    int m_UiVolumeColorPreset { static_cast<int>(Mesh::VolumeColorPreset::Rainbow) }; ///< colormap preset UI index.
    float m_UiVolumeColorMidpoint { 0.5f }; ///< colormap curve midpoint editor cache.
    float m_UiVolumeColorSharpness { 0.0f }; ///< colormap curve sharpness editor cache.
    int m_UiVolumeSampleDistanceIndex { 2 }; ///< sample distance ratio preset UI index.
    int m_UiVolumeQuality { 2 }; ///< Mesh::VolumeQuality UI index. 0=low, 1=medium, 2=high.
    /// @}

    /// @name Deferred apply flags
    /// @{
    static bool s_HasEdgeMeshColorChanged; ///< edge color edit이 Mesh에 아직 적용되지 않았는지 여부.
    static bool s_HasEdgeMeshOpacityChanged; ///< edge opacity edit이 Mesh에 아직 적용되지 않았는지 여부.

    static bool s_HasFaceMeshColorChanged; ///< face color edit이 Mesh에 아직 적용되지 않았는지 여부.
    static bool s_HasFaceMeshOpacityChanged; ///< face opacity edit이 Mesh에 아직 적용되지 않았는지 여부.
    static bool s_HasFaceMeshEdgeColorChanged; ///< face edge color edit이 Mesh에 아직 적용되지 않았는지 여부.

    static bool s_HasVolumeMeshColorChanged; ///< volume surface color edit이 Mesh에 아직 적용되지 않았는지 여부.
    static bool s_HasVolumeMeshOpacityChanged; ///< volume surface opacity edit이 Mesh에 아직 적용되지 않았는지 여부.
    static bool s_HasVolumeMeshEdgeColorChanged; ///< volume surface edge color edit이 Mesh에 아직 적용되지 않았는지 여부.

    static bool s_HasVolumeRenderOpacityMinChanged; ///< low scalar opacity edit이 아직 적용되지 않았는지 여부.
    static bool s_HasVolumeRenderOpacityMaxChanged; ///< high scalar opacity edit이 아직 적용되지 않았는지 여부.
    static bool s_HasVolumeWindowLevelChanged; ///< window/level edit이 아직 적용되지 않았는지 여부.
    static bool s_HasVolumeColorCurveChanged; ///< color curve edit이 아직 적용되지 않았는지 여부.
    static bool s_HasVolumeSampleDistanceChanged; ///< sample distance edit이 아직 적용되지 않았는지 여부.
    /// @}

    /// @name Basic table row rendering
    /// @{
    /**
     * @brief 정수 값을 표시하는 기본 table row를 렌더링한다.
     */
    void renderTableRow(const char* item, int32_t value);
    /**
     * @brief 문자열 값을 표시하는 기본 table row를 렌더링한다.
     */
    void renderTableRow(const char* item, const char* value = nullptr);
    /**
     * @brief 실수 값을 표시하는 기본 table row를 렌더링한다.
     */
    void renderTableRow(const char* item, double value);
    /// @}

    /// @name Edge Mesh table row rendering
    /// @{
    /**
     * @brief edge color editor row를 렌더링하고 Apply 시 Mesh edge color를 갱신한다.
     */
    void renderTableRowEdgeMeshColor(int32_t meshId, const double* color);
    /**
     * @brief edge opacity editor row를 렌더링하고 Apply 시 Mesh edge opacity를 갱신한다.
     */
    void renderTableRowEdgeMeshOpacity(int32_t meshId, double opacity);
    /**
     * @brief edge visibility checkbox row를 렌더링하고 Mesh edge actor visibility를 갱신한다.
     */
    void renderTableRowEdgeMeshVisibility(int32_t meshId, bool visibility);
    /// @}

    /// @name Face Mesh table row rendering
    /// @{
    /**
     * @brief face color editor row를 렌더링하고 Apply 시 Mesh face color를 갱신한다.
     */
    void renderTableRowFaceMeshColor(int32_t meshId, const double* color);
    /**
     * @brief face opacity editor row를 렌더링하고 Apply 시 Mesh face opacity를 갱신한다.
     */
    void renderTableRowFaceMeshOpacity(int32_t meshId, double opacity);
    /**
     * @brief face edge color editor row를 렌더링하고 Apply 시 Mesh face edge color를 갱신한다.
     */
    void renderTableRowFaceMeshEdgeColor(int32_t meshId, const double* color);
    /**
     * @brief face visibility checkbox row를 렌더링하고 Mesh face actor visibility를 갱신한다.
     */
    void renderTableRowFaceMeshVisibility(int32_t meshId, bool visibility);
    /// @}

    /// @name Volume Mesh table row rendering
    /// @{
    /**
     * @brief volume surface color editor row를 렌더링한다.
     */
    void renderTableRowVolumeMeshColor(int32_t meshId, const double* color);
    /**
     * @brief volume surface opacity editor row를 렌더링한다.
     */
    void renderTableRowVolumeMeshOpacity(int32_t meshId, double opacity);
    /**
     * @brief volume surface edge color editor row를 렌더링한다.
     */
    void renderTableRowVolumeMeshEdgeColor(int32_t meshId, const double* color);
    /**
     * @brief volume visibility checkbox row를 렌더링한다.
     *
     * @param[in] linkToTree true이면 MeshManager::ShowMesh()/HideMesh()로 tree icon state까지 연동한다.
     */
    void renderTableRowVolumeMeshVisibility(int32_t meshId, bool visibility, bool linkToTree);
    /**
     * @brief direct apply checkbox row를 렌더링하고 deferred apply flag를 정리한다.
     */
    void renderTableRowVolumeDirectApply();
    /**
     * @brief surface/volume rendering mode combo row를 렌더링한다.
     */
    void renderTableRowVolumeRenderMode(int32_t meshId, bool volumeAvailable);
    /**
     * @brief scalar window/level editor row를 렌더링한다.
     */
    void renderTableRowVolumeWindowLevel(int32_t meshId);
    /**
     * @brief 낮은 scalar 쪽 volume opacity editor row를 렌더링한다.
     */
    void renderTableRowVolumeRenderOpacityMin(int32_t meshId, double opacity);
    /**
     * @brief 높은 scalar 쪽 volume opacity editor row를 렌더링한다.
     */
    void renderTableRowVolumeRenderOpacity(int32_t meshId, double opacity);
    /**
     * @brief colormap preset combo row를 렌더링한다.
     */
    void renderTableRowVolumeColorPreset(int32_t meshId, bool volumeAvailable);
    /**
     * @brief colormap curve midpoint/sharpness row를 렌더링한다.
     */
    void renderTableRowVolumeColorCurve(int32_t meshId);
    /**
     * @brief volume sample distance preset row를 렌더링한다.
     */
    void renderTableRowVolumeSampleDistance(int32_t meshId);
    /**
     * @brief volume quality preset row를 렌더링한다.
     */
    void renderTableRowVolumeQuality(int32_t meshId);
    /// @}

    /**
     * @brief MeshManager shared volume setting snapshot을 MeshDetail UI cache로 복사한다.
     *
     * @param[in] settings shared volume setting snapshot.
     * @details deferred apply 상태인 UI 값은 덮어쓰지 않아 편집 중인 slider 값을 보존한다.
     */
    void syncSharedVolumeUiFromSettings(const MeshManager::VolumeDisplaySettings& settings);
};
