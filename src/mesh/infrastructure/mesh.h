/**
 * @file mesh/infrastructure/mesh.h
 * @brief 단일 Mesh dataset과 VTK actor/volume rendering pipeline을 소유하는 Mesh 클래스를 선언한다.
 *
 * @details Mesh는 edge/face/volume 입력 vtkDataSet을 mapper, surface actor, volume actor로 변환한다.
 * 일반 VTK/VTU/UNV mesh뿐 아니라 XSF/CHGCAR 구조 아래에 붙는 grid data도 MeshManager::InsertMesh()
 * 경로로 이 클래스에 저장된다. 원자, 결합, unit cell 자체의 geometry는 atoms infrastructure가
 * 담당하고, Mesh는 grid/volume/scalar field 표시와 MeshGroup actor 수명에 집중한다.
 *
 * @warning volume 표시 속성을 수정할 때는 MeshManager::VolumeDisplaySettings, MeshDetail UI cache,
 * VtkViewer::AddActor()/AddVolume()/Remove...() 경로, quality dataset fallback 정책을 함께 확인해야 한다.
 */
#pragma once

#include "macro/ptr_macro.h"
#include "enum/viewer_enums.h"
#include "mesh/infrastructure/mesh_group.h"
#include "common/colormap.h"

// Standard library
#include <cstdint>
#include <memory>
#include <vector>

// VTK
#include <vtkDataSet.h>

class vtkDataSetMapper;
class vtkActor;
class vtkPolyDataMapper;
class vtkScalarBarActor;
class vtkColorTransferFunction;
class vtkVolume;
class vtkSmartVolumeMapper;
class vtkVolumeProperty;
class vtkPiecewiseFunction;


DECLARE_PTR(Mesh)
/**
 * @brief 하나의 mesh 또는 scalar grid를 VTK surface/volume prop으로 변환해 관리하는 객체.
 *
 * @details MeshManager가 MeshUPtr로 유일 소유하며, Mesh id는 LcrsTree node id와 같은 값으로
 * 유지된다. edge/face/volume surface actor는 vtkDataSetMapper와 vtkActor로 표현하고,
 * volume rendering이 가능한 vtkImageData/vtkRectilinearGrid 입력은 vtkSmartVolumeMapper,
 * vtkVolumeProperty, vtkVolume로 별도 pipeline을 구성한다.
 *
 * @note 파일 parsing, tree 계층 관리, ImGui detail table 렌더링은 각각 FileLoader/AtomsSceneRuntime,
 * MeshManager, MeshDetail에 위임한다.
 * @warning Mesh 소멸자는 VtkViewer singleton에서 actor와 volume을 제거한다. MeshManager 삭제 순서와
 * VtkViewer 수명, MeshGroup actor 제거 정책을 함께 점검해야 한다.
 */
class Mesh {
public:
    /**
     * @brief volume dataset을 surface actor로 볼지 VTK volume rendering으로 볼지 선택한다.
     *
     * @details MeshDetail UI와 MeshManager::VolumeDisplaySettings에 저장되는 값이며,
     * SetVolumeRenderMode()에서 surface visibility와 volume actor visibility를 함께 전환한다.
     */
    enum class VolumeRenderMode {
        Surface = 0, ///< vtkActor surface representation을 표시한다.
        Volume = 1 ///< vtkVolume rendering actor를 표시한다.
    };

    /**
     * @brief volume transfer function에 사용할 colormap preset alias.
     */
    using VolumeColorPreset = common::ColorMapPreset;

    /**
     * @brief volume mesh와 volume rendering에 사용할 quality dataset 선택값.
     *
     * @details XSF/CHGCAR grid import 경로에서 high/medium/low dataset을 SetVolumeQualityDataSets()로
     * 채울 수 있다. 특정 quality dataset이 없으면 high 또는 원본 volume dataset으로 fallback한다.
     */
    enum class VolumeQuality {
        Low = 0, ///< 저해상도 dataset.
        Medium = 1, ///< 중간 해상도 dataset.
        High = 2 ///< 원본 또는 고해상도 dataset.
    };

    /**
     * @brief Mesh 객체를 생성하고 입력 dataset별 mapper/actor pipeline을 초기화한다.
     *
     * @param[in] name ModelTree와 detail UI에 표시할 이름. nullptr이면 nullptr를 반환한다.
     * @param[in] edgeDataSet edge actor 입력 dataset.
     * @param[in] faceDataSet face actor 입력 dataset.
     * @param[in] volumeDataSet volume surface 및 scalar field 입력 dataset.
     * @return 생성된 Mesh unique pointer. 입력 이름이 없으면 nullptr.
     *
     * @post 새 id가 발급되고, 존재하는 dataset마다 mapper/actor가 준비된다. volumeDataSet이 있으면
     * high quality slot에 원본 dataset을 저장한다.
     */
    static MeshUPtr New(const char* name,
        vtkSmartPointer<vtkDataSet> edgeDataSet = nullptr,
        vtkSmartPointer<vtkDataSet> faceDataSet = nullptr,
        vtkSmartPointer<vtkDataSet> volumeDataSet = nullptr);
    /**
     * @brief VtkViewer에 등록된 actor/volume/scalar bar를 제거한다.
     */
    ~Mesh();

    /// @name Identity and VTK prop access
    /// @{
    /**
     * @brief Mesh id를 반환한다. MeshManager tree node id와 같아야 한다.
     */
    int32_t GetId() const { return m_Id; }
    /**
     * @brief UI에 표시할 Mesh 이름을 반환한다.
     */
    const char* GetName() const { return m_Name.c_str(); }
    /**
     * @brief edge surface actor를 반환한다.
     */
    vtkSmartPointer<vtkActor> GetEdgeMeshActor() const { return m_EdgeMeshActor; }
    /**
     * @brief face surface actor를 반환한다.
     */
    vtkSmartPointer<vtkActor> GetFaceMeshActor() const { return m_FaceMeshActor; }
    /**
     * @brief volume surface actor를 반환한다.
     */
    vtkSmartPointer<vtkActor> GetVolumeMeshActor() const { return m_VolumeMeshActor; }
    /**
     * @brief true volume rendering actor를 반환한다.
     */
    vtkSmartPointer<vtkVolume> GetVolumeRenderActor() const { return m_VolumeRenderActor; }
    /**
     * @brief VtkViewer::AddVolume() 등록 완료 상태를 기록한다.
     */
    void MarkVolumeRenderAdded() { m_VolumeRenderAdded = true; }
    /**
     * @brief 실험/비활성 streamline actor를 반환한다.
     */
    vtkSmartPointer<vtkActor> GetStreamLineActor() const { return m_StreamLineActor; }
    /**
     * @brief 실험/비활성 scalar bar actor를 반환한다.
     */
    vtkSmartPointer<vtkScalarBarActor> GetScalarBarActor() const { return m_ScalarBarActor; }
    /// @}

    /// @name Edge surface properties
    /// @{
    /**
     * @brief edge actor 색상을 반환한다.
     */
    const double* GetEdgeMeshColor() const;
    /**
     * @brief edge actor opacity를 반환한다.
     */
    double GetEdgeMeshOpacity() const;
    /**
     * @brief edge actor visibility를 반환한다.
     */
    bool GetEdgeMeshVisibility() const;
    /// @}

    /// @name Face surface properties
    /// @{
    /**
     * @brief face actor 색상을 반환한다.
     */
    const double* GetFaceMeshColor() const;
    /**
     * @brief face actor opacity를 반환한다.
     */
    double GetFaceMeshOpacity() const;
    /**
     * @brief face actor edge color를 반환한다.
     */
    const double* GetFaceMeshEdgeColor() const;
    /**
     * @brief face actor visibility를 반환한다.
     */
    bool GetFaceMeshVisibility() const;
    /// @}

    /// @name Volume surface and rendering properties
    /// @{
    /**
     * @brief volume surface actor 색상을 반환한다.
     */
    const double* GetVolumeMeshColor() const;
    /**
     * @brief volume surface actor opacity를 반환한다.
     */
    double GetVolumeMeshOpacity() const;
    /**
     * @brief volume surface actor edge color를 반환한다.
     */
    const double* GetVolumeMeshEdgeColor() const;
    /**
     * @brief volume Mesh 전체 visibility를 반환한다.
     */
    bool GetVolumeMeshVisibility() const;
    /**
     * @brief surface actor visibility flag를 반환한다.
     */
    bool GetVolumeSurfaceVisibility() const { return m_VolumeSurfaceVisibility; }
    /**
     * @brief volume actor visibility flag를 반환한다.
     */
    bool GetVolumeRenderVisibility() const { return m_VolumeRenderVisibility; }

    /**
     * @brief true volume rendering actor 사용 가능 여부를 반환한다.
     */
    bool IsVolumeRenderingAvailable() const { return m_VolumeRenderActor != nullptr; }
    /**
     * @brief 현재 volume render mode를 반환한다.
     */
    VolumeRenderMode GetVolumeRenderMode() const { return m_VolumeRenderMode; }
    /**
     * @brief 현재 colormap preset을 반환한다.
     */
    VolumeColorPreset GetVolumeColorPreset() const { return m_VolumeColorPreset; }
    /**
     * @brief colormap curve midpoint를 반환한다.
     */
    double GetVolumeColorMidpoint() const { return m_VolumeColorMidpoint; }
    /**
     * @brief colormap curve sharpness를 반환한다.
     */
    double GetVolumeColorSharpness() const { return m_VolumeColorSharpness; }
    /**
     * @brief scalar window 폭을 반환한다.
     */
    double GetVolumeWindow() const { return m_VolumeWindow; }
    /**
     * @brief scalar level 중심값을 반환한다.
     */
    double GetVolumeLevel() const { return m_VolumeLevel; }
    /**
     * @brief 낮은 scalar 쪽 volume opacity를 반환한다.
     */
    double GetVolumeRenderOpacityMin() const { return m_VolumeRenderOpacityMin; }
    /**
     * @brief 높은 scalar 쪽 volume opacity를 반환한다.
     */
    double GetVolumeRenderOpacity() const { return m_VolumeRenderOpacityMax; }
    /**
     * @brief sample distance ratio preset index를 반환한다.
     */
    int GetVolumeSampleDistanceIndex() const { return m_VolumeSampleDistanceIndex; }
    /**
     * @brief 현재 volume quality 선택값을 반환한다.
     */
    VolumeQuality GetVolumeQuality() const { return m_VolumeQuality; }
    /**
     * @brief 현재 scalar data range double[2]를 반환한다.
     */
    const double* GetVolumeDataRange() const { return m_VolumeDataRange; }
    /**
     * @brief target과 가장 가까운 실제 scalar 값을 찾는다.
     *
     * @param[in] target 찾을 기준 scalar 값.
     * @param[out] nearestOut 가장 가까운 scalar 값.
     * @return 유효한 scalar tuple을 찾았으면 true.
     *
     * @details MeshDetail의 window/level 직접 입력에서 실제 grid 값 주변으로 level을 맞추는 데 사용한다.
     */
    bool FindNearestVolumeDataValue(double target, double& nearestOut) const;
    /**
     * @brief volume mapper auto sample distance 상태를 반환한다.
     */
    bool IsVolumeAutoAdjustSampleDistances() const;
    /**
     * @brief volume mapper interactive sample distance 상태를 반환한다.
     */
    bool IsVolumeInteractiveAdjustSampleDistances() const;
    /// @}

    /// @name Mesh group access
    /// @{
    /**
     * @brief MeshGroup 목록을 반환한다.
     */
    const std::vector<MeshGroupUPtr>& GetMeshGroups() const { return m_MeshGroups; }
    /**
     * @brief MeshGroup 개수를 반환한다.
     */
    size_t GetMeshGroupCount() const { return m_MeshGroups.size(); }

    /**
     * @brief group id로 MeshGroup을 읽기 전용 조회한다.
     */
    const MeshGroup* GetMeshGroupById(int32_t groupId) const;
    /**
     * @brief group id로 MeshGroup을 수정 가능한 포인터로 조회한다.
     */
    MeshGroup* GetMeshGroupByIdMutable(int32_t groupId);
    /// @}

    /// @name Edge surface setters
    /// @{
    /**
     * @brief edge actor 색상을 설정하고 render를 요청한다.
     */
    void SetEdgeMeshColor(double r, double g, double b);
    /**
     * @brief edge actor opacity를 설정하고 render를 요청한다.
     */
    void SetEdgeMeshOpacity(double opacity);
    /**
     * @brief edge actor visibility를 설정하고 render를 요청한다.
     */
    void SetEdgeMeshVisibility(bool visibility);
    /// @}

    /// @name Face surface setters
    /// @{
    /**
     * @brief face actor 색상을 설정하고 render를 요청한다.
     */
    void SetFaceMeshColor(double r, double g, double b);
    /**
     * @brief face actor opacity를 설정하고 render를 요청한다.
     */
    void SetFaceMeshOpacity(double opacity);
    /**
     * @brief face actor edge color를 설정하고 render를 요청한다.
     */
    void SetFaceMeshEdgeColor(double r, double g, double b);
    /**
     * @brief face actor visibility를 설정하고 render를 요청한다.
     */
    void SetFaceMeshVisibility(bool visibility);
    /// @}

    /// @name Volume surface and rendering setters
    /// @{
    /**
     * @brief volume surface actor 색상을 설정하고 render를 요청한다.
     */
    void SetVolumeMeshColor(double r, double g, double b);
    /**
     * @brief volume surface actor opacity를 설정하고 render를 요청한다.
     */
    void SetVolumeMeshOpacity(double opacity);
    /**
     * @brief volume surface actor edge color를 설정하고 render를 요청한다.
     */
    void SetVolumeMeshEdgeColor(double r, double g, double b);
    /**
     * @brief volume Mesh 전체 visibility를 설정한다.
     *
     * @details surface actor와 volume actor의 실제 visibility는 render mode, surface/render visibility,
     * suppress flag와 함께 updateVolumeRenderVisibility()에서 결정된다.
     */
    void SetVolumeMeshVisibility(bool visibility);
    /**
     * @brief volume surface actor visibility flag를 설정한다.
     */
    void SetVolumeSurfaceVisibility(bool visibility);
    /**
     * @brief volume actor visibility flag를 설정한다.
     */
    void SetVolumeRenderVisibility(bool visibility);
    /**
     * @brief 외부 UI가 volume Mesh를 임시로 숨기는 suppress flag를 설정한다.
     */
    void SetVolumeMeshSuppressed(bool suppressed);
    /**
     * @brief volume Mesh suppress 상태를 반환한다.
     */
    bool IsVolumeMeshSuppressed() const { return m_VolumeMeshSuppressed; }

    /**
     * @brief surface/volume rendering mode를 변경한다.
     *
     * @details Volume mode가 요청되면 필요 시 volume rendering pipeline을 생성한다. 실패하면 surface
     * mode로 되돌리고, mode에 맞추어 surface/volume visibility flag를 갱신한다.
     */
    void SetVolumeRenderMode(VolumeRenderMode mode);
    /**
     * @brief colormap preset을 변경하고 transfer function을 갱신한다.
     */
    void SetVolumeColorPreset(VolumeColorPreset preset);
    /**
     * @brief colormap curve midpoint/sharpness를 변경한다.
     */
    void SetVolumeColorCurve(double midpoint, double sharpness);
    /**
     * @brief scalar window/level을 설정하고 color/opacity transfer function을 갱신한다.
     */
    void SetVolumeWindowLevel(double window, double level);
    /**
     * @brief 낮은 scalar 쪽 volume opacity를 설정한다.
     */
    void SetVolumeRenderOpacityMin(double opacity);
    /**
     * @brief 높은 scalar 쪽 volume opacity를 설정한다.
     */
    void SetVolumeRenderOpacity(double opacity);
    /**
     * @brief sample distance ratio preset index를 설정한다.
     */
    void SetVolumeSampleDistanceIndex(int index);
    /**
     * @brief VTK volume mapper의 sample distance 자동 조정 mode를 설정한다.
     */
    void SetVolumeSampleDistanceAutoMode(bool autoAdjust, bool interactiveAdjust);
    /**
     * @brief surface/volume dataset quality를 변경한다.
     *
     * @details 선택한 quality dataset이 없으면 원본 또는 high dataset으로 fallback하며, mapper 입력과
     * scalar range, transfer function, sample distance를 함께 갱신한다.
     */
    void SetVolumeQuality(VolumeQuality quality);
    /**
     * @brief high/medium/low quality용 surface와 volume rendering dataset을 등록한다.
     *
     * @details XSF/CHGCAR grid import 경로에서 downsampled dataset을 연결하는 API이다.
     */
    void SetVolumeQualityDataSets(vtkSmartPointer<vtkDataSet> highSurface,
        vtkSmartPointer<vtkDataSet> mediumSurface,
        vtkSmartPointer<vtkDataSet> lowSurface,
        vtkSmartPointer<vtkDataSet> highVolume,
        vtkSmartPointer<vtkDataSet> mediumVolume,
        vtkSmartPointer<vtkDataSet> lowVolume);
    /// @}

    /**
     * @brief toolbar의 mesh display mode를 face/volume surface actor에 적용한다.
     */
    void SetDisplayMode(MeshDisplayMode mode);

    /// @name Mesh group management
    /// @{
    /**
     * @brief UNV reader 등에서 만든 MeshGroup 목록을 소유하고 각 group actor를 Viewer에 등록한다.
     */
    void SetMeshGroups(std::vector<MeshGroupUPtr>&& meshGroups);
    /**
     * @brief group id에 해당하는 MeshGroup actor를 Viewer에서 제거하고 목록에서 삭제한다.
     */
    void DeleteMeshGroup(int32_t groupId);
    /// @}

    /// @name XSF structure placeholder state
    /// @{
    /**
     * @brief actor 없는 XSF/POSCAR/CHGCAR structure placeholder인지 반환한다.
     */
    bool IsXsfStructure() const { return m_IsXsfStructure; }
    /**
     * @brief actor 없는 structure placeholder flag를 설정한다.
     */
    void SetIsXsfStructure(bool isXsf) { m_IsXsfStructure = isXsf; }
    /// @}

    /**
     * @brief 새 Mesh id를 발급한다.
     */
    static int32_t GenerateNewId() { return ++m_LastId; }

private:
    /// @name Identity state
    /// @{
    int32_t m_Id { -1 }; ///< Mesh id. MeshManager tree node id와 같은 값으로 사용된다.
    std::string m_Name; ///< ModelTree와 detail UI에 표시할 이름.
    bool m_IsXsfStructure = false; ///< true이면 actor 없는 원자 구조 placeholder Mesh이다.
    /// @}

    /// @name Edge surface pipeline
    /// @{
    vtkSmartPointer<vtkDataSet> m_EdgeDataSet { nullptr }; ///< edge surface 입력 dataset.
    vtkSmartPointer<vtkDataSetMapper> m_EdgeMeshMapper { nullptr }; ///< edge actor mapper.
    vtkSmartPointer<vtkActor> m_EdgeMeshActor { nullptr }; ///< Viewer에 등록되는 edge actor.
    /// @}

    /// @name Face surface pipeline
    /// @{
    vtkSmartPointer<vtkDataSet> m_FaceDataSet { nullptr }; ///< face surface 입력 dataset.
    vtkSmartPointer<vtkDataSetMapper> m_FaceMeshMapper { nullptr }; ///< face actor mapper.
    vtkSmartPointer<vtkActor> m_FaceMeshActor { nullptr }; ///< Viewer에 등록되는 face actor.
    /// @}

    /// @name Volume surface and rendering pipeline
    /// @{
    vtkSmartPointer<vtkDataSet> m_VolumeDataSet { nullptr }; ///< 현재 quality의 volume surface 입력 dataset.
    vtkSmartPointer<vtkDataSetMapper> m_VolumeMeshMapper { nullptr }; ///< volume surface actor mapper.
    vtkSmartPointer<vtkActor> m_VolumeMeshActor { nullptr }; ///< surface mode에서 표시하는 volume mesh actor.
    vtkSmartPointer<vtkDataSet> m_VolumeMeshQualityDataSets[3] { nullptr, nullptr, nullptr }; ///< low/medium/high surface dataset slots.
    vtkSmartPointer<vtkDataSet> m_VolumeRenderQualityDataSets[3] { nullptr, nullptr, nullptr }; ///< low/medium/high volume rendering dataset slots.
    vtkSmartPointer<vtkSmartVolumeMapper> m_VolumeRenderMapper { nullptr }; ///< true volume rendering mapper.
    vtkSmartPointer<vtkVolumeProperty> m_VolumeRenderProperty { nullptr }; ///< volume interpolation/color/opacity property.
    vtkSmartPointer<vtkColorTransferFunction> m_VolumeRenderColor { nullptr }; ///< scalar-to-color transfer function.
    vtkSmartPointer<vtkPiecewiseFunction> m_VolumeRenderOpacity { nullptr }; ///< scalar-to-opacity transfer function.
    vtkSmartPointer<vtkVolume> m_VolumeRenderActor { nullptr }; ///< Viewer에 등록되는 true volume actor.
    bool m_VolumeRenderAdded { false }; ///< true이면 m_VolumeRenderActor가 VtkViewer에 이미 AddVolume() 되었다.

    VolumeRenderMode m_VolumeRenderMode { VolumeRenderMode::Surface }; ///< 현재 surface/volume 표시 mode.
    VolumeColorPreset m_VolumeColorPreset { VolumeColorPreset::Rainbow }; ///< 현재 colormap preset.
    VolumeQuality m_VolumeQuality { VolumeQuality::High }; ///< 현재 quality dataset 선택값.
    double m_VolumeColorMidpoint { 0.5 }; ///< colormap curve midpoint.
    double m_VolumeColorSharpness { 0.0 }; ///< colormap curve sharpness.
    double m_VolumeWindow { 1.0 }; ///< scalar 표시 window 폭.
    double m_VolumeLevel { 0.5 }; ///< scalar 표시 level 중심값.
    bool m_VolumeWindowLevelAuto { true }; ///< true이면 data range 변경 시 window/level을 range 전체로 자동 설정한다.
    double m_VolumeRenderOpacityMin { 0.0 }; ///< 낮은 scalar 쪽 opacity.
    double m_VolumeRenderOpacityMax { 0.8 }; ///< 높은 scalar 쪽 opacity.
    int m_VolumeSampleDistanceIndex { 2 }; ///< sample distance ratio preset index.
    double m_VolumeDataRange[2] { 0.0, 1.0 }; ///< 현재 mapper 입력 scalar range.
    bool m_VolumeMeshVisibility { true }; ///< volume Mesh 전체 표시 여부.
    bool m_VolumeSurfaceVisibility { true }; ///< surface actor 표시 여부.
    bool m_VolumeRenderVisibility { false }; ///< volume actor 표시 여부.
    bool m_VolumeMeshSuppressed { false }; ///< true이면 surface/volume actor를 모두 임시로 숨긴다.
    /// @}

    /// @name Experimental streamline/scalar bar pipeline
    /// @{
    vtkSmartPointer<vtkPolyDataMapper> m_StreamLineMapper { nullptr }; ///< 비활성 streamline mapper.
    vtkSmartPointer<vtkActor> m_StreamLineActor { nullptr }; ///< 비활성 streamline actor.
    vtkSmartPointer<vtkScalarBarActor> m_ScalarBarActor { nullptr }; ///< 비활성 scalar bar actor.
    vtkSmartPointer<vtkColorTransferFunction> m_ColorTransferFunction { nullptr }; ///< streamline/scalar bar용 legacy transfer function.
    /// @}

    std::vector<MeshGroupUPtr> m_MeshGroups; ///< UNV group 등 MeshGroup 객체 목록. Mesh가 소유한다.

    static int32_t m_LastId; ///< Mesh id 발급 counter.

    Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&&) = delete;
    Mesh& operator=(Mesh&&) = delete;

    /**
     * @brief 존재하는 edge/face/volume dataset으로 vtkDataSetMapper를 만든다.
     */
    void createMeshMapper();
    /**
     * @brief mapper가 준비된 surface actor들을 만들고 기본 표시 속성을 적용한다.
     */
    void createMeshActor();
    /**
     * @brief 비활성 streamline mapper를 만든다.
     */
    void createStreamLineMapper();
    /**
     * @brief 비활성 streamline actor를 만든다.
     */
    void createStreamLineActor();
    /**
     * @brief 비활성 scalar bar actor를 만든다.
     */
    void createScalarBarActor();

    /**
     * @brief volume surface actor pipeline을 필요 시 생성한다.
     */
    void ensureVolumeMeshPipeline();
    /**
     * @brief vtkImageData/vtkRectilinearGrid 입력으로 true volume rendering pipeline을 필요 시 생성한다.
     */
    void ensureVolumeRenderPipeline(vtkSmartPointer<vtkDataSet> dataSet);
    /**
     * @brief 현재 volume mapper 입력 scalar range와 auto window/level을 갱신한다.
     */
    void updateVolumeDataRange(vtkSmartPointer<vtkDataSet> dataSet);
    /**
     * @brief colormap preset/window/level/curve를 surface mapper와 volume property에 적용한다.
     */
    void updateVolumeColorTransfer();
    /**
     * @brief opacity min/max와 window/level을 volume opacity function에 적용한다.
     */
    void updateVolumeOpacityFunction();
    /**
     * @brief quality dataset spacing과 sample distance index로 volume mapper sample distance를 갱신한다.
     */
    void updateVolumeSampleDistance();
    /**
     * @brief volume 전체 visibility, surface/render mode, suppress flag를 actor visibility에 반영한다.
     */
    void updateVolumeRenderVisibility();
};
