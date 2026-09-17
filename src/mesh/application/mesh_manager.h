/**
 * @file mesh/application/mesh_manager.h
 * @brief Mesh 객체 소유권, Mesh tree, shared volume 표시 설정을 관리하는 MeshManager singleton을 선언한다.
 *
 * @details MeshManager는 전체 Mesh 객체의 유일 소유자이며 id map과 LCRS tree를 함께 유지한다.
 * FileLoader와 AtomsSceneRuntime은 일반 VTK/VTU/UNV mesh 또는 XSF/CHGCAR grid mesh를 mesh_scene_runtime::InsertMesh()
 * 경로로 등록하고, ModelTree/Toolbar/MeshDetail은 이 singleton을 통해 표시, 삭제, display mode,
 * shared volume 설정을 변경한다. 개별 VTK dataset, mapper, actor, volume pipeline은 Mesh가
 * 소유하고, 실제 render window 관리는 VtkViewer로 위임한다.
 *
 * @warning Mesh 축을 수정할 때는 Mesh id와 tree node id 동기화, m_IdToMeshMap 소유권,
 * VtkViewer actor/volume 등록 및 제거, MeshDetail shared volume state, RequestRender() 호출
 * 경로를 함께 확인해야 한다.
 */
#pragma once

#include "macro/singleton_macro.h"
#include "enum/viewer_enums.h"
#include "mesh/domain/lcrs_tree.h"
#include "mesh/domain/volume_render_settings.h"

// Standard library
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class Mesh;


/**
 * @brief CrystalViewer의 일반 Mesh 데이터와 원자 구조 하위 grid Mesh를 총괄하는 singleton.
 *
 * @details 생성 시 root Mesh와 root tree node를 만들고, 이후 RegisterMesh()로 들어오는 Mesh를
 * VtkViewer에 등록한 뒤 m_MeshTree와 m_IdToMeshMap에 저장한다. ShowMesh()/HideMesh()/DeleteMesh()
 * 계열은 선택 node subtree 단위로 Mesh visibility, TreeNode icon state, Mesh 객체 수명을 함께
 * 조정한다.
 *
 * @note 파일 포맷 parsing, 개별 actor/volume pipeline 생성, 상세 UI layout은 각각 FileLoader,
 * Mesh, MeshDetail/ModelTree에 위임한다.
 * @warning root node 삭제, XSF structure placeholder 삭제, shared volume setting 변경은 tree,
 * map, viewer scene, charge density UI 상태가 함께 맞아야 한다.
 */
class MeshManager {
    DECLARE_SINGLETON(MeshManager)

public:
    /**
     * @brief 모든 volume Mesh에 공유 적용할 표시 설정 snapshot.
     *
     * @details MeshDetail의 shared volume control과 Mesh 상태 사이를 연결하는 값 객체이다.
     * 특정 Mesh에서 EnsureSharedVolumeDisplaySettingsFromMesh()로 초기화할 수 있고,
     * ApplySharedVolumeDisplaySettingsToAllMeshes() 또는 새 RegisterMesh() 경로에서 volume Mesh에
     * 동일한 render mode, visibility, color transfer, window/level, opacity, quality, surface 색상을
     * 적용한다.
     *
     * @warning 새 volume 표시 속성을 추가하면 Mesh getter/setter, buildVolumeDisplaySettingsFromMesh(),
     * applyVolumeDisplaySettingsToMesh(), MeshDetail UI state를 함께 확장해야 한다.
     */
    struct VolumeDisplaySettings {
        mesh::domain::VolumeRenderMode renderMode { mesh::domain::VolumeRenderMode::Surface }; ///< Surface actor와 VTK volume actor 중 어떤 표시 mode를 쓸지 지정한다.
        bool volumeVisibility { true }; ///< volume Mesh 전체 표시 여부. surface/volume actor visibility 적용의 기준이다.
        mesh::domain::VolumeColorPreset colorPreset { mesh::domain::VolumeColorPreset::Rainbow }; ///< volume transfer function에 적용할 colormap preset.
        double colorMidpoint { 0.5 }; ///< colormap curve midpoint.
        double colorSharpness { 0.0 }; ///< colormap curve sharpness.
        double window { 1.0 }; ///< scalar 표시 구간 폭. global range 초기화 시 전체 volume range에서 계산된다.
        double level { 0.5 }; ///< scalar 표시 구간 중심값.
        double opacityMin { 0.0 }; ///< volume opacity function의 낮은 scalar 쪽 opacity.
        double opacityMax { 0.8 }; ///< volume opacity function의 높은 scalar 쪽 opacity.
        int sampleDistanceIndex { 2 }; ///< Mesh의 sample distance ratio preset index.
        mesh::domain::VolumeQuality quality { mesh::domain::VolumeQuality::High }; ///< low/medium/high volume dataset 선택값.
        double meshColor[3] { 0.0, 0.0, 0.0 }; ///< volume surface actor diffuse color.
        double meshOpacity { 1.0 }; ///< volume surface actor opacity.
        double meshEdgeColor[3] { 0.0, 0.0, 0.0 }; ///< volume surface actor edge color.
    };

    /// @name Mesh ownership and tree management
    /// @{
    /**
     * @brief 새 Mesh를 생성해 Viewer scene, Mesh tree, id map에 등록한다.
     *
     * @param[in] name ModelTree와 Mesh UI에 표시할 Mesh 이름.
     * @param[in] edgeDataSet edge actor 입력 dataset.
     * @param[in] faceDataSet face actor 입력 dataset.
     * @param[in] volumeDataSet volume surface 및 volume rendering 입력 dataset.
     * @param[in] parentId 새 tree node가 붙을 parent node id. 일반 Mesh는 root, grid Mesh는 structure node가 될 수 있다.
     * @return 등록된 Mesh 포인터. 입력 검증이나 parent 검색에 실패하면 nullptr.
     *
     * @details Mesh::New()로 mapper/actor pipeline을 만든 뒤 VtkViewer에 surface actor와 volume actor를
     * 등록한다. 이후 LcrsTree에 node를 추가하고 m_IdToMeshMap에 MeshUPtr 소유권을 저장한다.
     * shared volume 설정이 이미 있으면 새 Mesh에도 같은 표시 설정을 즉시 적용한다.
     *
     * @pre parentId는 0 이상이고 m_MeshTree 안에 존재해야 한다.
     * @post 성공 시 Mesh id와 TreeNode id가 같고, Mesh 객체의 유일 소유권은 m_IdToMeshMap에 있다.
     */
    Mesh* RegisterMesh(std::unique_ptr<Mesh> mesh, int32_t parentId = 0);
    /**
     * @brief ModelTree가 표시할 Mesh 계층 tree를 반환한다.
     *
     * @return MeshManager 생명주기 동안 유지되는 LCRS tree unique pointer 참조.
     */
    const LcrsTreeUPtr& GetMeshTree() const { return m_MeshTree; }
    /**
     * @brief id에 해당하는 Mesh를 읽기 전용으로 조회한다.
     *
     * @param[in] id Mesh id이자 TreeNode id.
     * @return Mesh가 있으면 포인터, 없으면 nullptr.
     */
    const Mesh* GetMeshById(int32_t id) const;
    /**
     * @brief id에 해당하는 Mesh를 수정 가능한 포인터로 조회한다.
     *
     * @param[in] id Mesh id이자 TreeNode id.
     * @return Mesh가 있으면 포인터, 없으면 nullptr.
     */
    Mesh* GetMeshByIdMutable(int32_t id);

    /**
     * @brief 선택 node subtree의 Mesh 표시 상태를 visible로 복원한다.
     *
     * @param[in] id 표시할 subtree root node id.
     * @details MeshDetail의 edge/face/volume UI visibility 값을 기준으로 각 Mesh actor visibility를
     * 복원하고 TreeNode icon state를 갱신한다.
     * @post parent node의 icon state가 children 상태에 맞게 재계산된다.
     */
    void ShowMesh(int32_t id);
    /**
     * @brief 선택 node subtree의 Mesh 표시 상태를 hidden으로 바꾼다.
     *
     * @param[in] id 숨길 subtree root node id.
     * @post subtree Mesh actor visibility와 TreeNode icon state가 hidden으로 갱신된다.
     */
    void HideMesh(int32_t id);
    /**
     * @brief root가 아닌 Mesh subtree를 id map과 tree에서 제거한다.
     *
     * @param[in] id 삭제할 subtree root node id.
     * @details m_IdToMeshMap에서 MeshUPtr를 erase하면 Mesh 소멸자가 VtkViewer actor/volume 제거를
     * 담당하고, 이어서 LcrsTree::DeleteItem()이 node link와 subtree node를 정리한다.
     *
     * @warning MeshGroup actor가 붙은 Mesh 삭제 경로는 Mesh 소멸자와 MeshGroup actor 제거 정책을 함께
     * 확인해야 한다.
     */
    void DeleteMesh(int32_t id);
    /**
     * @brief 단일 Mesh의 surface display mode를 변경한다.
     *
     * @param[in] id 대상 Mesh id.
     * @param[in] mode wireframe/shaded/wire-shaded 표시 mode.
     * @post Mesh::SetDisplayMode()가 actor property를 갱신하고 render를 요청할 수 있다.
     */
    void SetDisplayMode(int32_t id, MeshDisplayMode mode);
    /**
     * @brief 모든 Mesh에 동일한 surface display mode를 적용한다.
     *
     * @param[in] mode Toolbar에서 선택한 전체 Mesh 표시 mode.
     * @warning 새 MeshDisplayMode를 추가하면 viewer_enums.h, Toolbar popup, Mesh::SetDisplayMode()와
     * 이 전체 적용 경로를 함께 점검해야 한다.
     */
    void SetAllDisplayMode(MeshDisplayMode mode);
    /// @}

    /// @name Shared volume display settings
    /// @{
    /**
     * @brief shared volume 설정이 초기화되었는지 반환한다.
     *
     * @return true이면 m_SharedVolumeDisplaySettings가 전체 volume Mesh 적용 기준으로 사용된다.
     */
    bool HasSharedVolumeDisplaySettings() const { return m_HasSharedVolumeDisplaySettings; }
    /**
     * @brief 현재 shared volume 설정 snapshot을 반환한다.
     *
     * @return MeshDetail shared control과 새 RegisterMesh()에 적용할 설정 참조.
     * @pre HasSharedVolumeDisplaySettings()가 true일 때 의미 있는 값이다.
     */
    const VolumeDisplaySettings& GetSharedVolumeDisplaySettings() const { return m_SharedVolumeDisplaySettings; }
    /**
     * @brief shared volume 설정 snapshot을 저장한다.
     *
     * @param[in] settings 모든 volume Mesh에 적용할 새 표시 설정.
     * @post m_HasSharedVolumeDisplaySettings가 true가 된다. 기존 Mesh 적용은 호출자가
     * ApplySharedVolumeDisplaySettingsToAllMeshes()로 명시해야 한다.
     */
    void SetSharedVolumeDisplaySettings(const VolumeDisplaySettings& settings);
    /**
     * @brief shared volume 설정이 없을 때 기준 Mesh 상태로 초기화하고 전체 Mesh에 적용한다.
     *
     * @param[in] mesh 초기 snapshot을 만들 기준 Mesh.
     * @details Mesh의 volume 표시 상태를 복사하되, window/level은 가능한 경우 전체 volume Mesh의
     * global scalar range에서 다시 계산한다.
     * @post shared 설정이 초기화되고 ApplySharedVolumeDisplaySettingsToAllMeshes()가 실행된다.
     */
    void EnsureSharedVolumeDisplaySettingsFromMesh(const Mesh& mesh);
    /**
     * @brief 저장된 shared volume 설정을 모든 Mesh tree node에 적용한다.
     *
     * @post volume actor가 있는 Mesh는 render mode, visibility, colormap, window/level, opacity,
     * quality, surface 색상 설정이 m_SharedVolumeDisplaySettings와 동기화된다.
     */
    void ApplySharedVolumeDisplaySettingsToAllMeshes();
    /**
     * @brief 현재 등록된 volume Mesh들의 전체 scalar range를 계산한다.
     *
     * @param[out] minOut range가 있으면 최솟값, 없으면 0.0.
     * @param[out] maxOut range가 있으면 최댓값, 없으면 1.0.
     * @return 하나 이상의 volume range를 찾았으면 true.
     */
    bool GetGlobalVolumeDataRange(double& minOut, double& maxOut) const;
    /// @}

    /// @name Tree visibility utilities
    /// @{
    /**
     * @brief parent node의 직접 child icon state를 합산해 visibility 상태를 판정한다.
     *
     * @param[in] parentNode 검사할 parent node.
     * @return 모든 child가 visible이면 VISIBLE, 모두 hidden이면 HIDDEN, 섞여 있으면 PARTIAL.
     */
    IconState GetChildrenVisibility(const TreeNode* parentNode) const;
    /**
     * @brief node의 조상 icon state를 child visibility에 맞게 재귀적으로 갱신한다.
     *
     * @param[in,out] node visibility 변경이 시작된 node.
     * @post root까지 올라가며 parent icon state가 VISIBLE/HIDDEN/PARTIAL 중 하나로 정리된다.
     */
    static void SetParentIconState(TreeNode* node);
    /// @}

    /// @name XSF structure placeholder management
    /// @{
    /**
     * @brief 원자 구조를 ModelTree에 표시하기 위한 actor 없는 placeholder Mesh node를 등록한다.
     *
     * @param[in] fileName structure node label로 사용할 파일 이름.
     * @return 새 structure Mesh id. 실패하면 -1.
     *
     * @details XSF/CHGCAR grid Mesh는 이후 이 id를 parentId로 사용해 structure node 아래에 붙는다.
     * 등록된 id는 DeleteAllXsfStructures()에서 일괄 삭제할 수 있도록 m_XsfStructureIds에 저장된다.
     */
    int32_t RegisterXsfStructure(const std::string& fileName);
    /**
     * @brief XSF structure placeholder와 그 하위 grid Mesh subtree를 삭제한다.
     *
     * @param[in] id RegisterXsfStructure()로 만든 structure Mesh id.
     * @post subtree Mesh 객체와 tree node가 삭제되고 m_XsfStructureIds에서 id가 제거된다.
     * @warning AtomsSceneRuntime, ChargeDensityUI, renderer cache가 이 structure id와 별도 상태를 갖는 경우
     * 호출 순서를 함께 맞추어야 한다.
     */
    void DeleteXsfStructure(int32_t id);
    /**
     * @brief 등록된 모든 XSF structure placeholder를 삭제한다.
     *
     * @post m_XsfStructureIds가 비고 각 structure subtree가 DeleteXsfStructure() 경로로 정리된다.
     */
    void DeleteAllXsfStructures();
    /**
     * @brief XSF/POSCAR/CHGCAR structure placeholder가 하나 이상 등록되어 있는지 반환한다.
     *
     * @return 등록된 structure id가 있으면 true.
     */
    bool HasXsfStructures() const { return !m_XsfStructureIds.empty(); }
    /// @}

#ifdef DEBUG_BUILD
    /**
     * @brief DEBUG_BUILD에서 현재 Mesh tree를 stdout에 출력한다.
     */
    static void PrintMeshTree();
#endif

private:
    /// @name Mesh ownership state
    /// @{
    LcrsTreeUPtr m_MeshTree; ///< ModelTree 표시와 subtree 순회의 기준 tree. root node는 생성자에서 만들어진다.
    std::vector<int32_t> m_XsfStructureIds; ///< 로드된 XSF/POSCAR/CHGCAR structure placeholder Mesh id 목록.

    std::unordered_map<int32_t, std::unique_ptr<Mesh>> m_IdToMeshMap; ///< Mesh id와 Mesh 객체 매핑. Mesh 객체의 유일 소유권을 가진다.
    /// @}

    /// @name Shared volume display state
    /// @{
    bool m_HasSharedVolumeDisplaySettings { false }; ///< shared volume 설정 snapshot이 초기화되었는지 여부.
    VolumeDisplaySettings m_SharedVolumeDisplaySettings; ///< 모든 volume Mesh와 새 RegisterMesh()에 적용할 shared 표시 설정.
    /// @}

#ifdef DEBUG_BUILD
    /**
     * @brief DEBUG_BUILD에서 tree traversal과 parent/child/sibling link 확인용 test Mesh를 만든다.
     */
    void createTestMeshItems();
#endif

    /**
     * @brief shared volume 표시 설정을 단일 Mesh에 적용한다.
     *
     * @param[in,out] mesh 적용 대상 Mesh. nullptr이거나 volume actor가 없으면 건너뛴다.
     * @param[in] settings 적용할 shared volume 설정 snapshot.
     * @post 대상 Mesh의 volume render mode, visibility, color, window/level, opacity, quality,
     * sample distance, surface 색상이 settings와 동기화된다.
     */
    void applyVolumeDisplaySettingsToMesh(Mesh* mesh, const VolumeDisplaySettings& settings);
};
