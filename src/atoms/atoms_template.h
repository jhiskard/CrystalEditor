/**
 * @file atoms_template.h
 * @brief Atoms 기능의 UI, domain 상태, renderer bridge를 조율하는 최상위 파사드를 선언한다.
 *
 * @details AtomsTemplate은 App 메뉴와 개별 ImGui 창에서 들어오는 명령을 받아
 * atoms::domain 전역 상태, infrastructure renderer, 파일 I/O, ModelTree 표시 상태를
 * 함께 동기화한다. 구조 파일 parser의 세부 문법, VTK pipeline의 저수준 구현, 개별 UI
 * widget 배치는 하위 domain/infrastructure/ui 계층에 위임한다.
 *
 * @warning atom/bond/cell, charge density, BZ plot, measurement 흐름은 같은 structure id와
 * visibility 상태를 공유한다. 새 API를 추가할 때는 domain container, renderer actor,
 * ModelTree 표시 상태, VtkViewer::RequestRender() 호출 필요 여부를 함께 확인해야 한다.
 */
#pragma once

#include "../macro/singleton_macro.h"
#include "../config/log_config.h"
#include "../measurement/domain/measurement_item.h"
#include "../measurement/domain/measurement_mode.h"
#include "../measurement/domain/measurement_style.h"
#include "../measurement/domain/measurement_type.h"

#include "infrastructure/batch_update_system.h"
#include "infrastructure/bond_renderer.h"
#include "infrastructure/vtk_renderer.h"
#include "infrastructure/file_io_manager.h"
#include "infrastructure/chgcar_parser.h"

#include "domain/atom_manager.h"
#include "domain/bond_manager.h"
#include "domain/cell_manager.h"
#include "domain/crystal_structure.h" 
#include "domain/element_database.h"
#include "domain/surrounding_atom_manager.h"

// ImGui
#include <imgui.h>

#include <array>
#include <unordered_map>
#include <unordered_set>


// ============================================================================
// Forward declarations and dependencies
// ============================================================================
class vtkActor;
class vtkActor2D;
class vtkTransform;
class vtkPolyData;
class Mesh;
template<class T> class vtkSmartPointer;

namespace ui::utilities {
    class BZPlotUI;
} // namespace ui::utilities

namespace utilities {
    namespace brillouin_zone {
        class BZPlotController;
        struct BrillouinZoneOptions;
    } // namespace brillouin_zone
    namespace infrastructure {
        class LegacyAtomsTemplateUtilitiesGateway;
    } // namespace infrastructure
} // namespace utilities

namespace atoms {
    namespace domain {
        enum class BravaisLatticeType;
        struct BravaisParameters;
    } // namespace domain
} // namespace atoms

namespace build::infrastructure {
    class LegacyAtomsTemplateBuildGateway;
} // namespace build::infrastructure

namespace edit::infrastructure {
    class LegacyAtomsTemplateEditGateway;
} // namespace edit::infrastructure

namespace ui::build {
    class PeriodicTableUI;
    class BravaisLatticeUI;
} // namespace ui::build

namespace ui::edit {
    class AtomEditorUI;
    class BondUI;
    class CellInfoUI;
} // namespace ui::edit

// ============================================================================
// Atom rendering bridge
// ============================================================================

/**
 * @brief symbol별 instancing atom group과 해당 VTK pipeline을 준비한다.
 *
 * @param[in] symbol 원소 기호. 예: "H", "Si".
 * @param[in] radius group actor를 만들 때 사용할 기준 원자 반지름.
 *
 * @details domain의 atomGroups 생성은 atoms::domain::initializeAtomGroup()에 위임하고,
 * renderer pipeline 생성은 AtomsTemplate singleton의 VTKRenderer로 이어 준다.
 *
 * @post atoms::domain::atomGroups에 symbol group이 보장되고, m_vtkRenderer에 해당 group
 * actor/mapper pipeline이 준비된다.
 */
void initializeAtomGroup(const std::string& symbol, float radius);

/**
 * @brief symbol별 atom group의 instancing transform/color를 renderer에 다시 전달한다.
 *
 * @param[in] symbol 갱신할 atom group의 원소 기호.
 *
 * @details BatchUpdateSystem이 batch 종료 시 호출하는 전역 bridge이다. 실제 필터링과
 * renderer 갱신은 AtomsTemplate::updateUnifiedAtomGroupVTK()가 수행한다.
 *
 * @post structure visibility와 atom visibility가 반영된 인스턴스만 VTKRenderer에 남는다.
 */
void updateUnifiedAtomGroupVTK(const std::string& symbol);

/**
 * @brief domain atom group에서 atom id를 제거하고 renderer 갱신을 예약한다.
 *
 * @param[in] symbol atom이 속한 원소 group.
 * @param[in] atomId 제거할 atom의 고유 id.
 *
 * @details 제거 자체는 atoms::domain::removeAtomFromGroup()에 위임한다. 제거에 성공하면
 * BatchUpdateSystem에 해당 group 갱신을 예약해 CPU domain 상태와 VTK instancing 상태를 맞춘다.
 *
 * @note 현재 활성 호출은 적지만 legacy wrapper로 남아 있으며, batch 경로를 통해 renderer와 연결된다.
 */
void removeAtomFromGroup(const std::string& symbol, uint32_t atomId);


// Charge density UI/renderer는 pointer로만 보관하므로 여기서는 전방 선언한다.
namespace atoms {
namespace ui {
class ChargeDensityUI;
}
namespace infrastructure {
class ChargeDensityRenderer;
}
}

// ============================================================================
// Main atomistic model builder facade
// ============================================================================

/**
 * @brief Crystal Builder/Editor 기능의 최상위 singleton facade.
 *
 * @details App은 창 표시 flag와 메뉴 진입을 관리하고, AtomsTemplate은 실제 atoms UI 내용,
 * 파일 parse 결과 적용, structure registry, atom/bond/cell visibility, measurement actor,
 * charge density bridge를 조율한다. 실제 atom/bond/cell 계산은 atoms::domain에, VTK pipeline
 * 구성은 atoms::infrastructure에, 개별 ImGui control은 atoms::ui에 위임한다.
 *
 * @note AtomsTemplate은 domain 전역 container를 직접 읽고 쓰기 때문에 renderer 상태와 domain
 * 상태를 동시에 갱신해야 한다.
 * @warning structure id가 정해진 import 경로에서는 SetCurrentStructureId(),
 * RegisterStructure(), SetLoadedFileName(), Load...ParsedData() 호출 순서가 어긋나면
 * ModelTree와 visibility 상태가 맞지 않을 수 있다.
 */
class AtomsTemplate {
    DECLARE_SINGLETON(AtomsTemplate)

public:
    // ========================================================================
    // PUBLIC API
    // ========================================================================


    // ========================================================================
    // Hover / selection / tooltip
    // ========================================================================

    /**
     * @brief VTK atom group actor에서 원소 symbol을 찾는다.
     *
     * @param[in] actor VtkViewer picking 결과로 전달된 actor.
     * @return actor가 atom group actor이면 원소 symbol, 아니면 빈 문자열.
     */
    std::string GetSymbolByActor(vtkActor* actor) const;

    /**
     * @brief picking 위치와 actor를 기준으로 hover atom 상태와 tooltip label을 갱신한다.
     *
     * @param[in] actor VTK picking으로 감지된 atom group actor.
     * @param[in] pickPos world 좌표계의 picking 위치.
     *
     * @post m_HoveredAtom에 표시 label과 world 좌표가 저장된다.
     */
    void UpdateHoveredAtomByPicker(vtkActor* actor, double pickPos[3]);

    /// 현재 hover 상태와 표시 label을 비운다.
    void ClearHover();

    /**
     * @brief 현재 hover atom 정보를 Viewer 위 tooltip으로 표시한다.
     *
     * @param[in] mouseX tooltip 기준 mouse x 위치.
     * @param[in] mouseY tooltip 기준 mouse y 위치.
     *
     * @pre ImGui frame 안에서 호출되어야 한다.
     */
    void RenderAtomTooltip(float mouseX, float mouseY);

    /**
     * @brief picking된 atom을 createdAtoms 선택 상태로 토글한다.
     *
     * @details surrounding atom을 선택한 경우 원본 atom으로 역참조한 뒤 선택을 적용한다.
     * 선택 시 VtkViewer에 selection shell actor가 동기화된다.
     */
    void SelectAtomByPicker(vtkActor* actor, double pickPos[3]);

    /**
     * @brief picking된 atom과 같은 원소의 visible original atom을 일괄 선택한다.
     */
    void SelectSameElementAtomsByPicker(vtkActor* actor, double pickPos[3]);

    /// createdAtoms[].selected를 모두 해제하고 selection shell actor를 제거한다.
    void ClearCreatedAtomSelection();

    /// 외부에서 바뀐 createdAtoms[].selected 상태를 Viewer selection shell actor와 맞춘다.
    void SyncCreatedAtomSelectionVisualsFromState();

    /// 현재 measurement mode가 drag rectangle selection을 허용하면 true를 반환한다.
    bool IsMeasurementDragSelectionEnabled() const;

    /// 단일 선택 상태와 actor edge highlight를 초기화한다.
    void ClearSelection();

    /**
     * @brief Viewer picking으로 생성할 measurement workflow 종류.
     *
     * @details Distance/Angle/Dihedral은 고정 개수 atom을 클릭하면 즉시 생성하고,
     * GeometricCenter/CenterOfMass는 여러 atom을 선택한 뒤 overlay의 Apply로 확정한다.
     */
    using MeasurementMode = measurement::domain::MeasurementMode;

    /**
     * @brief 저장된 measurement item의 표시/삭제/visibility 분기 타입.
     */
    using MeasurementType = measurement::domain::MeasurementType;

    /**
     * @brief ModelTree와 measurement list UI에 전달하는 measurement 요약 정보.
     */
    using MeasurementListItem = measurement::domain::MeasurementListItem;

    /**
     * @brief 기존 distance 전용 UI와 호환하기 위한 measurement 요약 정보.
     */
    using DistanceMeasurementListItem = measurement::domain::DistanceMeasurementListItem;

    /**
     * @brief measurement picking 모드로 진입한다.
     *
     * @param[in] mode 새 measurement mode.
     * @post 선택 중인 atom 목록과 일반 atom selection 표시가 정리된다.
     */
    void EnterMeasurementMode(MeasurementMode mode);

    /**
     * @brief measurement picking 모드를 종료하고 임시 pick 표시를 제거한다.
     */
    void ExitMeasurementMode();

    /// measurement mode가 활성 상태이면 true를 반환한다.
    bool IsMeasurementModeActive() const {
        return measurement::domain::IsMeasurementModeActive(m_MeasurementMode);
    }

    /// 현재 measurement mode 값을 반환한다.
    MeasurementMode GetMeasurementMode() const { return m_MeasurementMode; }

    /**
     * @brief Viewer picking 결과를 measurement 선택/생성 workflow에 반영한다.
     *
     * @details 같은 structure의 atom만 하나의 measurement에 포함한다. 고정 개수 measurement는
     * target count에 도달하면 actor를 즉시 만들고, center 계열은 overlay Apply를 기다린다.
     */
    void HandleMeasurementClickByPicker(vtkActor* actor, double pickPos[3]);

    /// 빈 공간 클릭 시 현재 measurement pick list와 임시 visual을 정리한다.
    void HandleMeasurementEmptyClick();

    /**
     * @brief screen rectangle 안의 atom을 수집해 일반 선택 또는 measurement 선택에 적용한다.
     *
     * @param[in] x0 selection rectangle 시작 x.
     * @param[in] y0 selection rectangle 시작 y.
     * @param[in] x1 selection rectangle 끝 x.
     * @param[in] y1 selection rectangle 끝 y.
     * @param[in] renderer world/display 좌표 변환에 사용할 VTK renderer.
     * @param[in] viewportHeight display y 좌표를 화면 y 좌표로 뒤집기 위한 viewport 높이.
     * @param[in] additive true이면 기존 선택을 유지하며 추가한다.
     */
    void HandleDragSelectionInScreenRect(
        int x0,
        int y0,
        int x1,
        int y1,
        class vtkRenderer* renderer,
        int viewportHeight,
        bool additive);

    /**
     * @brief Viewer 위 measurement mode overlay와 style control을 렌더링한다.
     */
    void RenderMeasurementModeOverlay();

    /// structure id에 속한 measurement 목록을 UI 표시용으로 정렬해 반환한다.
    std::vector<MeasurementListItem> GetMeasurementsForStructure(int32_t structureId);

    /// measurement id의 user visibility를 바꾸고 연결된 VTK actor 표시를 갱신한다.
    void SetMeasurementVisible(uint32_t measurementId, bool visible);

    /// measurement id에 연결된 VTK actor들을 제거하고 내부 목록에서 삭제한다.
    void RemoveMeasurement(uint32_t measurementId);

    /// structure id에 속한 모든 measurement actor와 목록 item을 제거한다.
    void RemoveMeasurementsByStructure(int32_t structureId);

    /// distance 전용 legacy UI가 사용할 structure별 distance measurement 목록을 반환한다.
    std::vector<DistanceMeasurementListItem> GetDistanceMeasurementsForStructure(int32_t structureId);

    /// distance 전용 legacy API. 내부적으로 SetMeasurementVisible()을 호출한다.
    void SetDistanceMeasurementVisible(uint32_t measurementId, bool visible);

    /// distance 전용 legacy API. 내부적으로 RemoveMeasurement()를 호출한다.
    void RemoveDistanceMeasurement(uint32_t measurementId);
    // ========================================================================
    // ========================================================================
    // Node info
    // ========================================================================

    /// Viewer hover tooltip 표시 옵션을 반환한다.
    bool IsNodeInfoEnabled() const { return m_NodeInfoEnabled; }

    /// Viewer hover tooltip 표시 옵션을 설정한다.
    void SetNodeInfoEnabled(bool enabled) { m_NodeInfoEnabled = enabled; }
    
    // ========================================================================
    // Charge Density
    // ========================================================================
    
    /**
     * @brief CHGCAR 파일을 parsing하고 atom/cell/grid data를 현재 structure에 적용한다.
     *
     * @param[in] filePath CHGCAR 파일 경로.
     * @return parsing과 적용이 모두 성공하면 true.
     */
    bool LoadChgcarFile(const std::string& filePath);

    /**
     * @brief 이미 parsing된 CHGCAR 결과를 atom/cell/charge density 상태로 적용한다.
     *
     * @param[in] result ChgcarParser가 만든 parsing 결과.
     * @return 적용에 성공하면 true.
     *
     * @post unit cell, createdAtoms, bond group, grid Mesh, ChargeDensityUI가 갱신된다.
     * @warning 중간 실패 시 이미 생성된 atom/cell/grid 상태를 함께 확인해야 한다.
     */
    bool LoadChgcarParsedData(const atoms::infrastructure::ChgcarParser::ParseResult& result);

    /// ChargeDensityUI 상태와 연결된 grid Mesh를 제거한다.
    void ClearChargeDensity();

    /// ChargeDensityUI pointer를 반환한다. 소유권은 AtomsTemplate에 남는다.
    atoms::ui::ChargeDensityUI* chargeDensityUI() { return m_chargeDensityUI.get(); }

    // ========================================================================
    // Charge Density Visibility
    // ========================================================================

    /// charge density data가 로드되어 있으면 true를 반환한다.
    bool HasChargeDensity() const;

    /// simple isosurface 계열 표시 상태를 반환한다.
    bool IsChargeDensityVisible() const;

    /// simple charge density grid/isosurface 표시를 일괄 토글한다.
    void SetChargeDensityVisible(bool visible);

    /// 현재 charge density panel이 simple view인지 반환한다.
    bool IsChargeDensitySimpleViewActive() const;

    /// 현재 view type에 맞는 suppression/visibility 상태를 다시 적용한다.
    void SyncChargeDensityViewTypeState();

    /// advanced grid Mesh의 surface 또는 volume 표시 상태를 반환한다.
    bool IsChargeDensityAdvancedGridVisible(int32_t meshId, bool volumeMode);

    /// advanced grid Mesh의 surface 또는 volume 표시 상태를 저장하고 Mesh에 적용한다.
    void SetChargeDensityAdvancedGridVisible(int32_t meshId, bool volumeMode, bool visible);

    /// structure에 속한 모든 advanced grid Mesh visibility를 일괄 설정한다.
    void SetAllChargeDensityAdvancedGridVisible(int32_t structureId, bool volumeMode, bool visible);

    /// structure의 grid data를 숨기고 advanced visibility 상태를 유지한다.
    void HideChargeDensityGridDataForStructure(int32_t structureId);

    /// structure visibility와 저장된 advanced grid visibility를 Mesh 상태에 반영한다.
    void ApplyChargeDensityAdvancedGridVisibilityForStructure(int32_t structureId);

    /// charge density data가 귀속된 structure id를 설정한다.
    void SetChargeDensityStructureId(int32_t id);
    
    // ========================================================================

    /**
     * @brief ModelTree에 표시할 atomistic structure 요약 상태.
     */
    struct StructureEntry {
        int32_t id = -1; ///< MeshManager structure placeholder id와 같은 id.
        std::string name; ///< 파일명 또는 UI 표시용 structure 이름.
        bool visible = true; ///< structure 전체 visibility.
    };

    /**
     * @brief structure id별 unit cell matrix와 표시 상태.
     */
    struct UnitCellEntry {
        std::array<std::array<float, 3>, 3> matrix{}; ///< 3x3 cell vector matrix.
        bool hasCell = false; ///< 해당 structure에 unit cell이 정의되어 있으면 true.
        bool visible = true; ///< 사용자가 토글한 unit cell visibility.
    };

    /// 이후 생성되는 atom/cell/bond가 귀속될 structure id를 설정한다.
    void SetCurrentStructureId(int32_t id) { m_CurrentStructureId = id; }

    /// 현재 structure id를 반환한다.
    int32_t GetCurrentStructureId() const { return m_CurrentStructureId; }

    /// structure registry에 id/name을 등록하고 현재 structure로 지정한다.
    void RegisterStructure(int32_t id, const std::string& name);

    /// structure id에 속한 atom/bond/cell/measurement/charge density 상태를 제거한다.
    void RemoveStructure(int32_t id);

    /// structure id가 없는 임시 atom/bond/cell/grid 상태를 정리한다.
    void RemoveUnassignedData();

    /// structure id별 visibility를 반환한다. id가 음수이면 legacy 전체 visibility를 따른다.
    bool IsStructureVisible(int32_t id) const;

    /// structure id별 visibility와 연결된 cell/grid/label/measurement actor를 갱신한다.
    void SetStructureVisible(int32_t id, bool visible);

    /// 등록된 structure가 하나 이상 있으면 true를 반환한다.
    bool HasStructures() const { return !m_Structures.empty(); }

    /// ModelTree 표시용 structure 목록을 id 오름차순으로 반환한다.
    std::vector<StructureEntry> GetStructures() const;

    /// structure id에 속한 original atom 개수를 반환한다.
    size_t GetAtomCountForStructure(int32_t id) const;

    /// charge density data가 귀속된 structure id를 반환한다.
    int32_t GetChargeDensityStructureId() const { return m_ChargeDensityStructureId; }

    /// structure id에 unit cell 정보가 있으면 true를 반환한다.
    bool HasUnitCell(int32_t id) const;

    /// structure id의 unit cell user visibility를 반환한다.
    bool IsUnitCellVisible(int32_t id) const;

    /// structure id의 unit cell visibility를 저장하고 VTKRenderer에 적용한다.
    void SetUnitCellVisible(int32_t id, bool visible);


    // File name state
    /// 현재 로드된 structure 파일 이름을 반환한다.
    const std::string& GetLoadedFileName() const { return m_LoadedFileName; }

    /// 현재 로드된 structure 파일 이름을 저장한다.
    void SetLoadedFileName(const std::string& name) { m_LoadedFileName = name; }
    
    // Legacy whole-structure visibility
    /// legacy 전체 structure visibility를 반환한다.
    bool IsStructureVisible() const { return m_StructureVisible; }

    /// legacy 전체 structure visibility를 모든 structure와 renderer group에 적용한다.
    void SetStructureVisible(bool visible);

    /// legacy/current unit cell visibility를 설정한다.
    void setCellVisible(bool visible);
    
    // Atom visibility
    /// symbol별 atom group visibility를 설정한다.
    void SetAtomGroupVisible(const std::string& symbol, bool visible);

    /// symbol별 atom group visibility를 반환한다.
    bool IsAtomGroupVisible(const std::string& symbol) const;

    /// atom id별 sphere visibility를 반환한다.
    bool IsAtomVisibleById(uint32_t atomId) const;

    /// atom id별 sphere visibility를 저장하고 renderer group을 갱신한다.
    void SetAtomVisibleById(uint32_t atomId, bool visible);

    /// 여러 atom id의 sphere visibility를 한 번에 저장하고 renderer group을 갱신한다.
    void SetAtomVisibilityForIds(const std::vector<uint32_t>& atomIds, bool visible);

    /// atom id별 label visibility를 반환한다.
    bool IsAtomLabelVisibleById(uint32_t atomId) const;

    /// atom id별 label visibility를 저장하고 label actor를 갱신한다.
    void SetAtomLabelVisibleById(uint32_t atomId, bool visible);

    /// 여러 atom id의 label visibility를 한 번에 저장하고 label actor를 갱신한다.
    void SetAtomLabelVisibilityForIds(const std::vector<uint32_t>& atomIds, bool visible);

    // Bond visibility
    /// 전체 bond visibility를 설정한다.
    void SetBondsVisible(bool visible);

    /// legacy 전체 bond visibility를 반환한다.
    bool IsBondsVisible() const { return m_BondsVisible; }

    /// structure id별 bond visibility를 설정한다.
    void SetBondsVisible(int32_t id, bool visible);

    /// structure id별 bond visibility를 반환한다.
    bool IsBondsVisible(int32_t id) const;

    /// bond id별 geometry visibility를 반환한다.
    bool IsBondVisibleById(uint32_t bondId) const;

    /// bond id별 geometry visibility를 저장하고 renderer group을 갱신한다.
    void SetBondVisibleById(uint32_t bondId, bool visible);

    /// 여러 bond id의 geometry visibility를 한 번에 저장하고 renderer group을 갱신한다.
    void SetBondVisibilityForIds(const std::vector<uint32_t>& bondIds, bool visible);

    /// bond id별 label visibility를 반환한다.
    bool IsBondLabelVisibleById(uint32_t bondId) const;

    /// bond id별 label visibility를 저장하고 label actor를 갱신한다.
    void SetBondLabelVisibleById(uint32_t bondId, bool visible);

    /// 여러 bond id의 label visibility를 한 번에 저장하고 label actor를 갱신한다.
    void SetBondLabelVisibilityForIds(const std::vector<uint32_t>& bondIds, bool visible);
    


    
    /// symbol별 atom group과 instance 개수를 UI 표시용으로 반환한다.
    std::vector<std::pair<std::string, size_t>> GetAtomGroupSummary() const;

    /**
     * @brief App 메뉴에서 Builder 창의 특정 section을 열도록 요청하는 값.
     */
    enum class BuilderSectionRequest {
        BravaisLatticeTemplates = 0,
        AddAtoms = 1,
        BrillouinZone = 2
    };

    /**
     * @brief App 메뉴에서 Editor 창의 특정 section을 열도록 요청하는 값.
     */
    enum class EditorSectionRequest {
        Atoms = 0,
        Bonds = 1,
        Cell = 2
    };

    /**
     * @brief legacy gateway가 Data menu 요청을 내부 view state로 변환할 때 사용하는 값.
     *
     * @details Phase 8 계약 보존: App/Menu/ModelTree는 data::domain::DataMenuRequest를 사용하고,
     * 이 enum은 data/infrastructure legacy gateway와 AtomsTemplate 내부 호환 경로에만 남긴다.
     */
    enum class DataMenuRequest {
        Isosurface = 0,
        Surface = 1,
        Volumetric = 2,
        Plane = 3,
        MagnetizationArrow = 4
    };

    /// 다음 Render()에서 Builder 창의 특정 section을 펼치도록 예약한다.
    void RequestBuilderSection(BuilderSectionRequest section);

    /// 다음 Render()에서 Editor 창의 특정 section을 펼치도록 예약한다.
    void RequestEditorSection(EditorSectionRequest section);

    /// Data 메뉴 요청을 advanced/simple charge density 표시 상태로 변환한다.
    /// Phase 8 이후 상위 UI는 data::application::DataActions를 통해 이 legacy wrapper에 접근한다.
    void RequestDataMenu(DataMenuRequest request);

    /**
     * @brief 통합 Crystal Builder / Crystal Editor 창을 렌더링한다.
     *
     * @param[in,out] openBuilder Builder 창 open flag. nullptr이면 내부 창을 항상 렌더링한다.
     * @param[in,out] openEditor Editor 창 open flag. nullptr이면 내부 창을 항상 렌더링한다.
     *
     * @details Builder는 Bravais lattice, periodic table, BZ plot UI를 묶고,
     * Editor는 created atoms, bonds, cell information UI를 묶는다. App 메뉴가 개별 창을
     * 직접 열어도 Build/Edit 하위 UI 소유권은 ui/build와 ui/edit 경계에 남는다.
     *
     * @pre ImGui frame 안에서 호출되어야 한다.
     * @post pending section request와 forced window layout request가 소비될 수 있다.
     */
    void Render(bool* openBuilder = nullptr, bool* openEditor = nullptr);

    /**
     * @brief charge density, slice viewer를 묶은 legacy Advanced View 창을 렌더링한다.
     */
    void RenderAdvancedView(bool* openAdvanced = nullptr);

    /// Crystal Templates 단독 창을 렌더링한다.
    void RenderCrystalTemplatesWindow(bool* openWindow = nullptr);

    /// Periodic Table 단독 창을 렌더링한다.
    void RenderPeriodicTableWindow(bool* openWindow = nullptr);

    /// Brillouin Zone Plot 단독 창을 렌더링한다.
    void RenderBrillouinZonePlotWindow(bool* openWindow = nullptr);

    /// Created Atoms 단독 창을 렌더링한다.
    void RenderCreatedAtomsWindow(bool* openWindow = nullptr);

    /// Bonds Management 단독 창을 렌더링한다.
    void RenderBondsManagementWindow(bool* openWindow = nullptr);

    /// Cell Information 단독 창을 렌더링한다.
    void RenderCellInformationWindow(bool* openWindow = nullptr);

    /// Charge Density Viewer 단독 창을 렌더링한다.
    void RenderChargeDensityViewerWindow(bool* openWindow = nullptr);

    /// 2D Slice Viewer 단독 창을 렌더링한다.
    void RenderSliceViewerWindow(bool* openWindow = nullptr);

    /// Magnetization Arrow Viewer 단독 창을 렌더링한다.
    void RenderMagnetizationArrowViewerWindow(bool* openWindow = nullptr);

    /// Builder 창 위치/크기를 지정된 frame 수만큼 강제 적용하도록 예약한다.
    void RequestForcedBuilderWindowLayout(const ImVec2& pos, const ImVec2& size, int frames = 1);

    /// Editor 창 위치/크기를 지정된 frame 수만큼 강제 적용하도록 예약한다.
    void RequestForcedEditorWindowLayout(const ImVec2& pos, const ImVec2& size, int frames = 1);

    /// Advanced 계열 창 위치/크기를 지정된 frame 수만큼 강제 적용하도록 예약한다.
    void RequestForcedAdvancedWindowLayout(const ImVec2& pos, const ImVec2& size, int frames = 1);

    /**
     * @brief XSF 파일을 FileIOManager로 parsing하고 현재 structure 상태에 적용한다.
     *
     * @param[in] filePath XSF 파일 경로.
     *
     * @details BatchGuard로 renderer 갱신을 묶고 FileIOManager::initializeStructureFromXSF()에
     * parser와 초기 atom/cell 생성을 위임한다. 새로 생성된 original atom에 대해서만 bond를 만든다.
     *
     * @throws std::runtime_error FileIOManager가 없거나 parsing/apply가 실패한 경우.
     */
    void LoadXSFFile(const std::string& filePath);

    /**
     * @brief 공통 structure parse 결과를 XSF 적용 경로로 atom/cell/bond 상태에 반영한다.
     *
     * @param[in] result FileIOManager가 만든 공통 parse result.
     * @param[in] renderCell false이면 cell actor를 만들지 않고 cell visibility를 끈다.
     * @return 적용에 성공하면 true.
     *
     * @pre structure별 import에서는 호출 전에 SetCurrentStructureId()와 RegisterStructure()가
     * 먼저 호출되어 있어야 한다.
     */
    bool LoadXSFParsedData(const atoms::infrastructure::FileIOManager::ParseResult& result, bool renderCell = true);

    /// POSCAR parse result를 XSF 공통 적용 경로로 전달한다.
    bool LoadPOSCARParsedData(const atoms::infrastructure::FileIOManager::ParseResult& result, bool renderCell = true);

    /// CIF parse result를 POSCAR/XSF 공통 적용 경로로 전달한다.
    bool LoadCIFParsedData(const atoms::infrastructure::FileIOManager::ParseResult& result);

    /// MOL parse result를 POSCAR/XSF 공통 적용 경로로 전달한다.
    bool LoadMOLParsedData(const atoms::infrastructure::FileIOManager::ParseResult& result);


    /**
     * @brief XSF 파일을 parsing result와 structure 초기화 단계로 나누어 적용하는 legacy helper.
     *
     * @param[in] filePath XSF 파일 경로.
     *
     * @note 활성 import 흐름은 주로 FileLoader 또는 LoadXSFFile()을 사용한다.
     */
    void ParseXSFFileWithManager(const std::string& filePath);

    // ========================================================================
    // File I/O layer bridge
    // ========================================================================

    /**
     * @brief 모든 atom group domain data와 연결된 VTK instancing pipeline을 정리한다.
     *
     * @post atoms::domain::atomGroups가 비고, m_vtkRenderer의 atom group/label actor가 제거된다.
     */
    void clearAllUnifiedAtomGroups();

    // ========================================================================
    // State / visibility bridge
    // ========================================================================

    /**
     * @brief 현재 domain unit cell visibility를 반환한다.
     *
     * @return unit cell이 표시 중이면 true.
     */
    bool isCellVisible() const;

    /**
     * @brief cellInfo에 유효한 unit cell이 정의되어 있는지 반환한다.
     *
     * @return unit cell matrix가 정의되어 있으면 true.
     */
    bool hasUnitCell() const;

    /**
     * @brief boundary/surrounding atom 표시 상태를 반환한다.
     *
     * @return surrounding atom이 표시 중이면 true.
     *
     * @note 현재 값은 atoms_template.cpp의 file-static surroundingsVisible에 저장된다.
     */
    bool isSurroundingsVisible() const;

    /**
     * @brief boundary/surrounding atom 표시 flag를 저장한다.
     *
     * @param[in] visible 새 표시 상태.
     */
    void setSurroundingsVisible(bool visible);

    /**
     * @brief boundary atom quick toggle을 적용한다.
     *
     * @details enabled이면 SurroundingAtomManager에 주변 atom 생성을 위임하고, false이면
     * 주변 atom/bond를 숨긴 뒤 Viewer render를 요청한다.
     */
    void SetBoundaryAtomsEnabled(bool enabled);

    /// 현재 BZ plot mode가 활성화되어 있으면 true를 반환한다.
    bool IsBZPlotMode() const;

    /**
     * @brief Bravais lattice parameter로 unit cell을 만들거나 갱신한다.
     *
     * @param[in] type Bravais lattice 종류.
     * @param[in] params lattice parameter 묶음.
     * @param[in] preserveExistingAtoms true이면 existing atom의 fractional 좌표를 유지한 채
     * 새 cell matrix로 Cartesian 위치를 재계산한다. false이면 구조를 초기화한다.
     *
     * @post cellInfo, unit cell actor, atom instancing transform, bond group이 갱신된다.
     * @warning 기존 atom을 보존하는 경로는 surroundings 표시 상태와 bond rebuild를 함께 복구한다.
     */
    void setBravaisLattice(
        atoms::domain::BravaisLatticeType type,
        const atoms::domain::BravaisParameters& params,
        bool preserveExistingAtoms = true
    );

    // ========================================================================
    // Atom rendering system VTK interface
    // ========================================================================

    /**
     * @brief VTKRenderer에 symbol별 atom instancing pipeline 생성을 위임한다.
     */
    void initializeUnifiedAtomGroupVTK(const std::string& symbol, float radius);

    /**
     * @brief domain atomGroups에서 visible instance만 골라 VTKRenderer에 전달한다.
     */
    void updateUnifiedAtomGroupVTK(const std::string& symbol);

    /**
     * @brief BondRenderer 또는 VTKRenderer에 bond group pipeline 생성을 위임한다.
     */
    void initializeBondGroupVTK(const std::string& bondTypeKey, float radius);

    /**
     * @brief domain bondGroups에서 visible bond instance만 골라 renderer에 전달한다.
     */
    void updateBondGroupVTK(const std::string& bondTypeKey);

    /**
     * @brief 모든 bond group renderer pipeline을 제거한다.
     */
    void clearAllBondGroupsVTK();

    /**
     * @brief BatchUpdateSystem이 현재 batch 중인지 반환한다.
     */
    bool isBatchMode() const { 
        return m_batchSystem ? m_batchSystem->isBatchMode() : false; 
    }

    // ========================================================================
    // BatchGuard compatibility
    // ========================================================================

    /**
     * @brief BatchUpdateSystem::BatchGuard 호환 별칭.
     *
     * @details RAII로 begin/end batch를 묶어 atom/bond group renderer 갱신을 한 번에 처리한다.
     */
    using BatchGuard = atoms::infrastructure::BatchUpdateSystem::BatchGuard;

    /**
     * @brief 현재 BatchUpdateSystem에 연결된 BatchGuard를 생성한다.
     *
     * @return 생성된 BatchGuard.
     */
    BatchGuard createBatchGuard() { 
        return BatchGuard(m_batchSystem.get()); 
    }

    // ========================================================================
    // Bond logic bridge
    // ========================================================================

    /**
     * @brief 지정 atom id 범위에 대해 bond domain data와 renderer group을 생성한다.
     *
     * @param[in] atomIds bond 생성 대상 atom id 목록. 비어 있으면 선택한 범위 전체를 대상으로 한다.
     * @param[in] includeOriginal original atom을 포함할지 여부.
     * @param[in] includeSurrounding surrounding atom을 포함할지 여부.
     * @param[in] clearExisting 기존 bond를 먼저 제거할지 여부.
     *
     * @details 실제 거리 판정과 BondInfo 생성은 atoms::domain::createBondsForAtoms()에 위임한다.
     * AtomsTemplate은 bond scaling factor와 ElementDatabase를 넘기고 renderer 갱신 경로를 제공한다.
     */
    void createBondsForAtoms(
        const std::vector<uint32_t>& atomIds,
        bool includeOriginal,
        bool includeSurrounding,
        bool clearExisting
    );

    /**
     * @brief original/surrounding atom 전체에 대해 bond를 재생성한다.
     *
     * @details bond id counter를 초기화한 뒤 createBondsForAtoms({}, true, true, true)를 호출한다.
     */
    void createAllBonds();

    /**
     * @brief 모든 bond domain data, bond renderer group, bond label visibility 상태를 제거한다.
     */
    void clearAllBonds();

    /**
     * @brief 두 atom 사이의 단일 bond 생성을 domain 계층에 위임한다.
     *
     * @param[in] atom1 첫 번째 atom.
     * @param[in] atom2 두 번째 atom.
     * @param[in] bondType original/surrounding bond 구분.
     */
    void createBond(
        const atoms::domain::AtomInfo& atom1, 
        const atoms::domain::AtomInfo& atom2, 
        atoms::domain::BondType bondType
    );

    /**
     * @brief bond id를 발급하고 counter를 증가시킨다.
     *
     * @return 새 bond id.
     */
    uint32_t generateUniqueBondId();

    /**
     * @brief Reset bond serial counter.
     * @param startId Counter start value (default: 1).
     * @note Use only when all bonds are cleared/rebuilt.
     */
    void resetBondIdCounter(uint32_t startId = 1);

    /**
     * @brief instancing group과 domain 목록 기준의 bond 총량을 계산한다.
     *
     * @return bond count 통계값.
     */
    int getTotalBondCount();

    /**
     * @brief atom index를 기준으로 bond group을 추가 갱신한다.
     */
    void addBondsToGroups(int atomIndex);

    /**
     * @brief 모든 bond group actor에 현재 bondThickness를 적용한다.
     */
    void updateAllBondGroupThickness();

    /**
     * @brief 모든 bond group actor에 현재 bondOpacity를 적용한다.
     */
    void updateAllBondGroupOpacity();

    /**
     * @brief bond renderer batch update 성능 통계.
     */
    struct BondPerfStats {
        float lastUpdateTime = 0.0f; ///< 마지막 batch update 시간(ms).
        float averageUpdateTime = 0.0f; ///< 지수 이동 평균 update 시간(ms).
        int   updateCount = 0; ///< 통계 갱신 횟수.
    };

    /**
     * @brief 현재 bond line/cylinder thickness 값을 반환한다.
     */
    float getBondThickness() const;

    /**
     * @brief bond line/cylinder thickness 값을 저장한다.
     */
    void  setBondThickness(float value);

    /**
     * @brief 현재 bond opacity 값을 반환한다.
     */
    float getBondOpacity() const;

    /**
     * @brief bond opacity 값을 저장한다.
     */
    void  setBondOpacity(float value);

    /**
     * @brief bond 생성 거리 계산에 사용하는 scaling factor를 반환한다.
     */
    float getBondScalingFactor() const;

    /**
     * @brief bond 생성 거리 계산에 사용하는 scaling factor를 저장한다.
     */
    void  setBondScalingFactor(float value);

    /**
     * @brief bond 생성 거리 계산에 사용하는 tolerance factor를 반환한다.
     */
    float getBondToleranceFactor() const;

    /**
     * @brief bond 생성 거리 계산에 사용하는 tolerance factor를 저장한다.
     */
    void  setBondToleranceFactor(float value);

    /**
     * @brief BatchUpdateSystem이 기록한 bond update 성능 통계를 반환한다.
     */
    BondPerfStats getBondPerformanceStats() const;

    // ========================================================================
    // Atom creation bridge
    // ========================================================================

    /**
     * @brief atom 하나를 domain 목록과 symbol별 instancing group에 등록한다.
     *
     * @param[in] symbol 원소 기호.
     * @param[in] color atom 기본 색상.
     * @param[in] radius 원자 반지름.
     * @param[in] position Cartesian world 좌표.
     * @param[in] atomType original/surrounding atom 구분.
     *
     * @post createdAtoms 또는 surroundingAtoms에 AtomInfo가 추가되고,
     * atoms::domain::atomGroups에 transform/color/id가 추가되며 batch 갱신이 예약된다.
     */
    void createAtomSphere(
        const char* symbol, 
        // const ImVec4& color, 
        const atoms::domain::Color4f& color,
        float radius, 
        const float position[3], 
        atoms::domain::AtomType atomType = atoms::domain::AtomType::ORIGINAL
    );

    // ========================================================================
    // Unit cell bridge
    // ========================================================================

    /**
     * @brief 현재 structure의 unit cell actor와 unit cell 상태를 제거한다.
     */
    void clearUnitCell();

    /**
     * @brief 3x3 cell matrix를 domain 상태에 저장하고 VTK unit cell actor를 만든다.
     *
     * @param[in] matrix 3x3 cell vector matrix.
     *
     * @post cellInfo.hasCell과 domain cell visibility가 true가 된다.
     */
    void createUnitCell(const float matrix[3][3]);

    // ========================================================================
    // Surrounding atoms bridge
    // ========================================================================

    /**
     * @brief 현재 unit cell과 original atom 기준으로 surrounding atom/bond를 생성한다.
     */
    void createSurroundingAtoms();

    /**
     * @brief surrounding atom/bond를 제거하고 관련 group renderer 갱신을 예약한다.
     */
    void hideSurroundingAtoms();

    /// 현재 atom/bond/cell/measurement/charge density 상태를 초기 구조 상태로 되돌린다.
    void resetStructure();

    /**
     * @brief VTKRenderer 접근자를 반환한다.
     *
     * @return VTKRenderer pointer. 소유권은 AtomsTemplate에 남는다.
     */
    atoms::infrastructure::VTKRenderer* vtkRenderer() noexcept {
        return m_vtkRenderer.get();
    }

    /**
     * @brief const VTKRenderer 접근자를 반환한다.
     */
    const atoms::infrastructure::VTKRenderer* vtkRenderer() const noexcept {
        return m_vtkRenderer.get();
    }

    /**
     * @brief BondRenderer 접근자를 반환한다.
     *
     * @return BondRenderer pointer. 소유권은 AtomsTemplate에 남는다.
     */
    atoms::infrastructure::BondRenderer* bondRenderer() noexcept {
        return m_bondRenderer.get();
    }

    /**
     * @brief const BondRenderer 접근자를 반환한다.
     */
    const atoms::infrastructure::BondRenderer* bondRenderer() const noexcept {
        return m_bondRenderer.get();
    }

    /**
     * @brief BatchUpdateSystem 접근자를 반환한다.
     *
     * @return BatchUpdateSystem pointer. 소유권은 AtomsTemplate에 남는다.
     */
    atoms::infrastructure::BatchUpdateSystem* batchSystem() noexcept {
        return m_batchSystem.get();
    }

    /**
     * @brief const BatchUpdateSystem 접근자를 반환한다.
     */
    const atoms::infrastructure::BatchUpdateSystem* batchSystem() const noexcept {
        return m_batchSystem.get();
    }

private:
    // ========================================================================
    // Structure, visibility, and file state
    // ========================================================================

    std::string m_LoadedFileName; ///< 현재 로드된 structure 파일 이름.
    bool m_StructureVisible = true; ///< legacy 전체 structure visibility fallback.
    std::map<std::string, bool> m_AtomGroupVisibility; ///< symbol별 atom group visibility fallback.
    std::unordered_map<uint32_t, bool> m_AtomVisibilityById; ///< atom id별 sphere visibility override.
    std::unordered_map<uint32_t, bool> m_AtomLabelVisibilityById; ///< atom id별 label visibility override.
    bool m_BondsVisible = true; ///< legacy 전체 bond visibility fallback.
    std::unordered_map<uint32_t, bool> m_BondVisibilityById; ///< bond id별 geometry visibility override.
    std::unordered_map<uint32_t, bool> m_BondLabelVisibilityById; ///< bond id별 label visibility override.

    int32_t m_CurrentStructureId = -1; ///< 새 atom/cell/bond가 귀속될 현재 structure id.
    std::unordered_map<int32_t, StructureEntry> m_Structures; ///< structure id별 registry와 표시 상태.
    std::unordered_map<std::string, std::unordered_set<int32_t>> m_RenderedAtomGroupIds; ///< symbol별 렌더링된 structure id cache 후보.
    std::unordered_map<std::string, std::unordered_set<int32_t>> m_RenderedBondGroupIds; ///< bond group별 렌더링된 structure id cache 후보.
    int32_t m_ChargeDensityStructureId = -1; ///< charge density가 귀속된 structure id.
    std::unordered_map<int32_t, UnitCellEntry> m_UnitCells; ///< structure id별 unit cell 상태.
    std::unordered_map<int32_t, bool> m_StructureBondsVisible; ///< structure id별 bond visibility.

    // ========================================================================
    // Hover / selection state
    // ========================================================================
    
    struct HoveredAtomInfo {
        bool isHovered = false; ///< 현재 hover 대상이 있으면 true.
        std::string symbol; ///< hover atom의 원소 symbol.
        std::string displayLabel; ///< original/surrounding 구분이 포함된 tooltip label.
        float x = 0.0f, y = 0.0f, z = 0.0f; ///< hover atom world 좌표.
    };
    HoveredAtomInfo m_HoveredAtom;
    
    struct SelectedAtomInfo {
        bool isSelected = false; ///< 단일 선택 대상이 있으면 true.
        std::string symbol; ///< 선택 atom의 원소 symbol.
        float x = 0.0f, y = 0.0f, z = 0.0f; ///< 선택 atom world 좌표.
    };
    SelectedAtomInfo m_SelectedAtom;
    vtkActor* m_SelectedActor = nullptr; ///< legacy edge highlight를 복구하기 위한 actor pointer. 비소유.

    /// distance measurement와 연결된 VTK line/text actor 상태.
    struct DistanceMeasurement {
        uint32_t id = 0;
        int32_t structureId = -1;
        uint32_t atomId1 = 0;
        uint32_t atomId2 = 0;
        std::string displayName;
        double distance = 0.0;
        bool visible = true;
        vtkSmartPointer<vtkActor> lineActor;
        vtkSmartPointer<vtkActor2D> textActor;
    };

    /// angle measurement와 연결된 두 line, arc, text actor 상태.
    struct AngleMeasurement {
        uint32_t id = 0;
        int32_t structureId = -1;
        uint32_t atomId1 = 0;
        uint32_t atomId2 = 0;
        uint32_t atomId3 = 0;
        std::string displayName;
        double angleDeg = 0.0;
        bool visible = true;
        vtkSmartPointer<vtkActor> lineActor12;
        vtkSmartPointer<vtkActor> lineActor23;
        vtkSmartPointer<vtkActor> arcActor;
        vtkSmartPointer<vtkActor2D> textActor;
    };

    /// dihedral measurement와 연결된 base lines, helper planes, helper arc, text actor 상태.
    struct DihedralMeasurement {
        uint32_t id = 0;
        int32_t structureId = -1;
        uint32_t atomId1 = 0;
        uint32_t atomId2 = 0;
        uint32_t atomId3 = 0;
        uint32_t atomId4 = 0;
        std::string displayName;
        double dihedralDeg = 0.0;
        bool visible = true;
        vtkSmartPointer<vtkActor> lineActor12;
        vtkSmartPointer<vtkActor> lineActor23;
        vtkSmartPointer<vtkActor> lineActor34;
        vtkSmartPointer<vtkActor> helperPlaneActor1;
        vtkSmartPointer<vtkActor> helperPlaneActor2;
        vtkSmartPointer<vtkActor> helperArcActor;
        vtkSmartPointer<vtkActor2D> textActor;
    };

    /// geometric center/center of mass marker와 선택 atom marker 상태.
    struct CenterMeasurement {
        uint32_t id = 0;
        int32_t structureId = -1;
        MeasurementType type = MeasurementType::GeometricCenter;
        std::vector<uint32_t> atomIds;
        std::array<double, 3> centerPos { 0.0, 0.0, 0.0 };
        std::string displayName;
        bool visible = true;
        size_t styleIndex = 0;
        vtkSmartPointer<vtkActor2D> centerBackgroundCircleActor;
        vtkSmartPointer<vtkActor2D> centerPlusTextActor;
        vtkSmartPointer<vtkActor2D> centerCoordinateTextActor;
        std::vector<vtkSmartPointer<vtkActor2D>> selectedAtomBackgroundCircleActors;
        std::vector<vtkSmartPointer<vtkActor2D>> selectedAtomPlusTextActors;
        int centerPlusBaseFontSize = 0;
        int centerCoordinateBaseFontSize = 0;
        std::vector<int> selectedAtomPlusBaseFontSizes;
    };

    /// measurement 생성 중 선택 순서를 보여 주는 임시 actor 묶음.
    struct MeasurementPickVisual {
        uint32_t atomId = 0;
        size_t order = 0;
        vtkSmartPointer<vtkActor> shellActor;
        vtkSmartPointer<vtkActor2D> orderTextActor;
    };

    /// distance measurement style snapshot.
    using DistanceStyle = measurement::domain::DistanceStyle;

    /// angle measurement style snapshot.
    using AngleStyle = measurement::domain::AngleStyle;

    /// dihedral measurement style snapshot.
    using DihedralStyle = measurement::domain::DihedralStyle;

    /// center measurement marker and label style snapshot.
    using CenterStyle = measurement::domain::CenterStyle;

    /// normal atom selection shell actor state.
    struct CreatedAtomSelectionVisual {
        uint32_t atomId = 0;
        vtkSmartPointer<vtkActor> shellActor;
    };

    MeasurementMode m_MeasurementMode { MeasurementMode::None }; ///< 현재 measurement picking workflow.
    std::vector<uint32_t> m_MeasurementPickedAtomIds; ///< measurement 생성 중 선택된 atom id 목록.
    std::vector<DistanceMeasurement> m_DistanceMeasurements; ///< distance measurement와 actor 소유 상태.
    std::vector<AngleMeasurement> m_AngleMeasurements; ///< angle measurement와 actor 소유 상태.
    std::vector<DihedralMeasurement> m_DihedralMeasurements; ///< dihedral measurement와 actor 소유 상태.
    std::vector<CenterMeasurement> m_CenterMeasurements; ///< center measurement와 actor 소유 상태.
    std::vector<MeasurementPickVisual> m_MeasurementPickVisuals; ///< measurement 생성 중 임시 pick 표시 actor.
    std::vector<CreatedAtomSelectionVisual> m_CreatedAtomSelectionVisuals; ///< 일반 atom selection shell actor.
    uint32_t m_NextMeasurementId = 1; ///< 새 measurement id counter.
    size_t m_NextCenterMarkerStyleIndex = 0; ///< center marker palette 순환용 counter.
    bool m_MeasurementVisibilitySuppressedByBZ = false; ///< BZ plot mode에서 measurement actor를 임시 숨기는 flag.
    DistanceStyle m_DistanceStyle {};
    AngleStyle m_AngleStyle {};
    DihedralStyle m_DihedralStyle {};
    CenterStyle m_GeometricCenterStyle {};
    CenterStyle m_CenterOfMassStyle {};
    bool m_DistanceStylePanelExpanded = false;
    bool m_AngleStylePanelExpanded = false;
    bool m_DihedralStylePanelExpanded = false;
    bool m_GeometricCenterStylePanelExpanded = false;
    bool m_CenterOfMassStylePanelExpanded = false;
    
    // Node info option
    bool m_NodeInfoEnabled = true; ///< hover tooltip 표시 여부.

    // Charge density UI and view state
    // Phase 8 계약 보존: CHGCAR/XSF grid import, BZ suppression, slice preview cache의
    // 기존 동작을 유지하기 위해 Data state host는 AtomsTemplate에 남긴다.
    // 상위 호출자는 data/application facade를 사용하고, 이 상태는 Phase 11에서 축소한다.
    std::unique_ptr<atoms::ui::ChargeDensityUI> m_chargeDensityUI; ///< charge density/slice/magnetization UI 소유.
    enum class PendingBuilderSection {
        None = 0,
        BravaisLatticeTemplates = 1,
        AddAtoms = 2,
        BrillouinZone = 3
    };
    enum class PendingEditorSection {
        None = 0,
        Atoms = 1,
        Bonds = 2,
        Cell = 3
    };
    enum class PendingAdvancedSection {
        None = 0,
        ChargeDensity = 1,
        SliceViewer = 2
    };
    PendingBuilderSection m_PendingBuilderSection { PendingBuilderSection::None };
    PendingEditorSection m_PendingEditorSection { PendingEditorSection::None };
    PendingAdvancedSection m_PendingAdvancedSection { PendingAdvancedSection::None };
    struct WindowLayoutRequest {
        bool enabled = false; ///< layout 강제 적용이 예약되어 있으면 true.
        ImVec2 pos = ImVec2(0.0f, 0.0f); ///< 강제 적용할 window position.
        ImVec2 size = ImVec2(0.0f, 0.0f); ///< 강제 적용할 window size.
        int framesRemaining = 0; ///< docking/layout 안정화를 위해 반복 적용할 남은 frame 수.
    };
    WindowLayoutRequest m_BuilderWindowLayoutRequest {};
    WindowLayoutRequest m_EditorWindowLayoutRequest {};
    WindowLayoutRequest m_AdvancedWindowLayoutRequest {};

    /// charge density UI가 simple controls와 MeshDetail advanced controls 중 어느 경로를 쓰는지 구분한다.
    enum class ChargeDensityViewType {
        Simple = 0,
        Advanced = 1
    };

    ChargeDensityViewType m_ChargeDensityViewType { ChargeDensityViewType::Simple }; ///< 현재 charge density view type.
    ChargeDensityViewType m_LastChargeDensityViewType { ChargeDensityViewType::Simple }; ///< 마지막으로 적용된 view type.
    bool m_ChargeDensityViewTypeInitialized = false; ///< view type 초기 적용 여부.

    /// advanced grid Mesh의 surface/volume visibility snapshot.
    struct ChargeDensityAdvancedGridVisibilityState {
        bool surfaceVisible = true;
        bool volumeVisible = true;
    };

    std::unordered_map<int32_t, ChargeDensityAdvancedGridVisibilityState> m_ChargeDensityAdvancedGridVisibility; ///< grid Mesh id별 advanced visibility.
    bool m_ChargeDensitySimpleIsosurfaceVisible = false; ///< BZ suppression 전 simple isosurface visibility snapshot.
    bool m_ChargeDensitySimpleMultipleIsosurfacesVisible = false; ///< BZ suppression 전 multi-isosurface visibility snapshot.
    bool m_ChargeDensitySimpleSliceVisible = false; ///< BZ suppression 전 slice visibility snapshot.
    bool m_ChargeDensitySimpleStateCaptured = false; ///< simple visibility snapshot을 이미 보관했는지 여부.
    int32_t m_ChargeDensityVolumeMeshId = -1; ///< simple view가 대표로 쓰는 volume Mesh id.
    int32_t m_ActiveChargeDensityGridMeshId = -1; ///< advanced/slice view에서 현재 선택된 grid Mesh id.
    bool m_ChargeDensityGridDataSuppressedByBZ = false; ///< BZ plot mode에서 grid data를 임시 숨기는 flag.
    bool m_ChargeDensityGridVisibilityCaptured = false; ///< BZ suppression 전 grid visibility snapshot 여부.
    std::unordered_map<int32_t, bool> m_ChargeDensityGridVisibilityCache; ///< BZ suppression 전 Mesh visibility cache.

    /// 예약된 window layout request를 현재 ImGui window에 적용한다.
    void applyForcedWindowLayout(WindowLayoutRequest& request);

    /// Charge Density Viewer 창 내부 content를 렌더링한다.
    void renderChargeDensityViewerContent();

    /// Slice Viewer 창 내부 content를 렌더링한다.
    void renderSliceViewerContent();

    /// Magnetization Arrow Viewer 창 내부 content를 렌더링한다.
    void renderMagnetizationArrowViewerContent();

    /// atom/bond/label/measurement/selection renderer state를 domain visibility와 다시 맞춘다.
    void refreshRenderedGroups();

    /// atom/bond label actor spec을 재생성해 VTKRenderer에 전달한다.
    void refreshLabelActors();

    /// advanced grid Mesh visibility state를 찾거나 기본값으로 생성한다.
    ChargeDensityAdvancedGridVisibilityState& ensureChargeDensityAdvancedGridVisibilityState(int32_t meshId);

    /// surface/volume mode에 맞는 advanced grid visibility 값을 읽는다.
    static bool getChargeDensityAdvancedGridVisibilityValue(
        const ChargeDensityAdvancedGridVisibilityState& state, bool volumeMode);

    /// surface/volume mode에 맞는 advanced grid visibility 값을 저장한다.
    static void setChargeDensityAdvancedGridVisibilityValue(
        ChargeDensityAdvancedGridVisibilityState& state, bool volumeMode, bool visible);

    /// Mesh의 현재 surface/volume visibility를 advanced grid state로 캡처한다.
    void captureChargeDensityAdvancedGridVisibilityFromMesh(int32_t meshId, Mesh* mesh);

    /// 저장된 advanced grid visibility를 Mesh actor 상태에 적용한다.
    void applyChargeDensityAdvancedGridVisibilityToMesh(int32_t meshId, Mesh* mesh);

    /// MeshManager를 우회하지 않고 특정 grid Mesh의 surface/volume visibility를 즉시 적용한다.
    void setChargeDensityGridMeshVisibilityImmediate(
        int32_t meshId, bool surfaceVisible, bool volumeVisible);

    /// 현재 structure에 속한 grid Mesh의 render mode를 surface 또는 volume 기준으로 맞춘다.
    void setCurrentStructureGridRenderMode(bool volumeMode);

    /// advanced Mesh 선택 상태를 ChargeDensityUI slice/data control에 동기화한다.
    void syncChargeDensityUiToAdvancedMesh(int32_t meshId);

    /// charge density view type과 BZ suppression 상태를 반영한다.
    void applyChargeDensityViewType();

    /// simple 대표 charge density volume Mesh를 임시 suppress한다.
    void setChargeDensityVolumeSuppressed(bool suppressed);

    /// 모든 grid charge density Mesh를 임시 suppress한다.
    void setGridChargeDensitySuppressed(bool suppressed);

    /// structure에 현재 표시 중인 charge density grid data가 있는지 확인한다.
    bool isChargeDensityGridDataVisibleForStructure(int32_t structureId);

    /// BZ plot mode 진입/종료 시 grid data visibility를 suppress 또는 복원한다.
    void setChargeDensityGridDataSuppressedForBZ(int32_t structureId, bool suppressed);

    /// structure id를 포함한 안정적인 UI/cache key를 만든다.
    static std::string makeStructureKey(const std::string& baseKey, int32_t structureId);

    /// atom id에서 structure id를 역조회한다.
    static bool getAtomStructureId(uint32_t atomId, int32_t& structureId);

    /// bond id에서 structure id를 역조회한다.
    static bool getBondStructureId(uint32_t bondId, int32_t& structureId);

    /// domain atom 목록에서 atom id를 찾는다.
    const atoms::domain::AtomInfo* findAtomById(uint32_t atomId) const;

    /// 현재 measurement mode가 geometric center 또는 center of mass이면 true를 반환한다.
    bool isCenterMeasurementMode() const;

    /// picking actor/position에서 실제 atom id와 structure id를 해석한다.
    bool resolvePickedAtom(
        vtkActor* actor,
        const double pickPos[3],
        uint32_t& atomId,
        int32_t& structureId,
        std::array<double, 3>& atomPosition) const;

    /// measurement 표시 이름에 사용할 atom label을 만든다.
    std::string buildMeasurementAtomLabel(const atoms::domain::AtomInfo* atom) const;

    /// 현재 measurement mode가 요구하는 fixed pick count를 반환한다.
    size_t measurementTargetPickCount() const;

    /// m_MeasurementPickedAtomIds와 현재 mode에 맞는 measurement를 생성한다.
    void createMeasurementFromPickedAtoms();

    /// distance measurement actor와 state를 생성한다.
    void createDistanceMeasurement(uint32_t atomId1, uint32_t atomId2);

    /// angle measurement actor와 state를 생성한다.
    void createAngleMeasurement(uint32_t atomId1, uint32_t atomId2, uint32_t atomId3);

    /// dihedral measurement actor와 state를 생성한다.
    void createDihedralMeasurement(
        uint32_t atomId1,
        uint32_t atomId2,
        uint32_t atomId3,
        uint32_t atomId4);

    /// center 계열 pick 목록을 measurement로 확정한다.
    bool commitCenterMeasurementFromPickedAtoms();

    /// geometric center measurement를 생성한다.
    bool createGeometricCenterMeasurement(const std::vector<uint32_t>& atomIds);

    /// center of mass measurement를 생성한다.
    bool createCenterOfMassMeasurement(const std::vector<uint32_t>& atomIds);

    /// center 계열 measurement actor와 state를 생성한다.
    bool createCenterMeasurement(MeasurementType type, const std::vector<uint32_t>& atomIds);

    /// measurement style 값을 허용 범위로 clamp한다.
    void clampMeasurementStyles();

    /// measurement overlay 안의 style control을 렌더링한다.
    void renderMeasurementStyleOptionsOverlay();

    /// distance measurement에 현재 style을 적용한다.
    void applyDistanceStyleToMeasurement(DistanceMeasurement& measurement);

    /// angle measurement에 현재 style을 적용한다.
    void applyAngleStyleToMeasurement(AngleMeasurement& measurement);

    /// dihedral measurement에 현재 style을 적용한다.
    void applyDihedralStyleToMeasurement(DihedralMeasurement& measurement);

    /// center measurement에 현재 style을 적용한다.
    void applyCenterStyleToMeasurement(CenterMeasurement& measurement);

    /// 모든 distance measurement style과 visibility를 갱신한다.
    void applyDistanceStyleToAllMeasurements();

    /// 모든 angle measurement style과 visibility를 갱신하고 필요하면 arc geometry를 재생성한다.
    void applyAngleStyleToAllMeasurements(bool rebuildGeometry);

    /// 모든 dihedral measurement style과 visibility를 갱신한다.
    void applyDihedralStyleToAllMeasurements();

    /// 모든 center measurement style과 visibility를 갱신한다.
    void applyCenterStyleToAllMeasurements();

    /// angle arc radius 변경 시 geometry actor를 재생성한다.
    bool rebuildAngleMeasurementGeometry(AngleMeasurement& measurement);

    /// center measurement display name을 만든다.
    std::string buildCenterMeasurementDisplayName(
        MeasurementType type,
        const std::vector<uint32_t>& atomIds) const;

    /// distance measurement의 effective visibility를 actor에 적용한다.
    void applyDistanceMeasurementVisibility(DistanceMeasurement& measurement);

    /// angle measurement의 effective visibility를 actor에 적용한다.
    void applyAngleMeasurementVisibility(AngleMeasurement& measurement);

    /// dihedral measurement의 effective visibility를 actor에 적용한다.
    void applyDihedralMeasurementVisibility(DihedralMeasurement& measurement);

    /// center measurement의 effective visibility를 actor에 적용한다.
    void applyCenterMeasurementVisibility(CenterMeasurement& measurement);

    /// distance measurement actor를 Viewer에서 제거한다.
    void removeDistanceMeasurementActors(DistanceMeasurement& measurement);

    /// angle measurement actor를 Viewer에서 제거한다.
    void removeAngleMeasurementActors(AngleMeasurement& measurement);

    /// dihedral measurement actor를 Viewer에서 제거한다.
    void removeDihedralMeasurementActors(DihedralMeasurement& measurement);

    /// center measurement actor를 Viewer에서 제거한다.
    void removeCenterMeasurementActors(CenterMeasurement& measurement);

    /// 모든 distance measurement와 actor를 제거한다.
    void clearAllDistanceMeasurements();

    /// 모든 angle measurement와 actor를 제거한다.
    void clearAllAngleMeasurements();

    /// 모든 dihedral measurement와 actor를 제거한다.
    void clearAllDihedralMeasurements();

    /// 모든 center measurement와 actor를 제거한다.
    void clearAllCenterMeasurements();

    /// 특정 structure의 distance measurement를 제거한다.
    void removeDistanceMeasurementsByStructure(int32_t structureId);

    /// 특정 structure의 angle measurement를 제거한다.
    void removeAngleMeasurementsByStructure(int32_t structureId);

    /// 특정 structure의 dihedral measurement를 제거한다.
    void removeDihedralMeasurementsByStructure(int32_t structureId);

    /// 특정 structure의 center measurement를 제거한다.
    void removeCenterMeasurementsByStructure(int32_t structureId);

    /// atom 참조가 깨진 distance measurement를 제거한다.
    void pruneInvalidDistanceMeasurements();

    /// atom 참조가 깨진 angle measurement를 제거한다.
    void pruneInvalidAngleMeasurements();

    /// atom 참조가 깨진 dihedral measurement를 제거한다.
    void pruneInvalidDihedralMeasurements();

    /// atom 참조가 깨진 center measurement를 제거한다.
    void pruneInvalidCenterMeasurements();

    /// BZ plot mode에서 measurement actor 표시를 임시 suppress한다.
    void setMeasurementVisibilitySuppressedByBZ(bool suppressed);

    /// measurement 생성 중인 pick visual actor를 제거한다.
    void clearMeasurementPickVisuals();

    /// measurement pick 목록을 임시 visual actor와 동기화한다.
    void syncMeasurementPickVisuals();

    /// 일반 atom selection shell actor를 제거한다.
    void clearCreatedAtomSelectionVisuals();

    /// createdAtoms[].selected 상태를 selection shell actor와 동기화한다.
    void syncCreatedAtomSelectionVisuals();

    /// screen rectangle 안에 있는 atom id를 수집한다.
    std::vector<uint32_t> collectAtomIdsInScreenRect(
        int x0,
        int y0,
        int x1,
        int y1,
        class vtkRenderer* renderer,
        int viewportHeight,
        bool includeSurrounding) const;

    /// drag selection 결과를 measurement pick 목록에 적용한다.
    void applyDragSelectionToMeasurement(const std::vector<uint32_t>& atomIds, bool additive);

    /// drag selection 결과를 created atom selection 상태에 적용한다.
    void applyDragSelectionToCreatedAtoms(const std::vector<uint32_t>& atomIds, bool additive);

    /**
     * @brief BatchUpdateSystem::beginBatch()를 호출한다.
     */
    void beginBatch() { 
        if (m_batchSystem) m_batchSystem->beginBatch(); 
    }

    /**
     * @brief BatchUpdateSystem::endBatch()를 호출해 pending renderer update를 처리한다.
     */
    void endBatch() { 
        if (m_batchSystem) m_batchSystem->endBatch(); 
    }

    /**
     * @brief 특정 atom group renderer update를 batch queue에 등록한다.
     */
    void scheduleAtomGroupUpdate(const std::string& symbol) { 
        if (m_batchSystem) m_batchSystem->scheduleAtomGroupUpdate(symbol); 
    }

    /**
     * @brief 특정 bond group renderer update를 batch queue에 등록한다.
     */
    void scheduleBondGroupUpdate(const std::string& bondKey) { 
        if (m_batchSystem) m_batchSystem->scheduleBondGroupUpdate(bondKey); 
    }

    /**
     * @brief batch mode를 강제 종료하고 pending update를 처리한다.
     */
    void forceBatchEnd() { 
        if (m_batchSystem) m_batchSystem->forceBatchEnd(); 
    }

    // ========================================================================
    // Internal orchestration helpers
    // ========================================================================

    /**
     * @brief 현재 구조(atom/bond/cell)를 초기 상태로 정리하는 private helper 후보.
     *
     * @note 실제 resetStructure()는 현재 public API로 노출되어 있다.
     */
    //void resetStructure();

    /**
     * @brief AtomEditorUI의 atom 변경 내용을 domain에 적용하고 bond를 재생성한다.
     */
    void applyAtomChanges();

    /**
     * @brief CellInfoUI의 cell matrix 변경 내용을 domain과 renderer에 적용한다.
     */
    void applyCellChanges();

    /**
     * @brief BZ plot mode로 진입하고 기존 grid/measurement 표시를 임시 suppress한다.
     *
     * @param[in] path band path 문자열.
     * @param[in] npoints path 보간 point 수.
     * @param[in] showVectors reciprocal vector 표시 여부.
     * @param[in] showLabels special point label 표시 여부.
     * @param[out] outErrorMessage 실패 시 사용자 표시용 오류 메시지.
     * @return 진입에 성공하면 true.
     */
    bool enterBZPlotMode(const std::string& path,
                         int npoints,
                         bool showVectors,
                         bool showLabels,
                         std::string& outErrorMessage);

    /**
     * @brief BZ plot mode를 종료하고 suppress했던 grid/measurement 표시를 복원한다.
     */
    void exitBZPlotMode();

    /**
     * @brief Utilities gateway가 호출하는 BZ scene-only 진입 helper.
     *
     * @details Phase 9 계약 보존: BZ 계산, crystal actor hide, BZ actor 생성, camera 저장은
     * 기존 controller 경로를 유지하고, Data/Measurement suppression은 Utilities application service가 담당한다.
     */
    bool EnterBrillouinZoneSceneMode(
        const utilities::brillouin_zone::BrillouinZoneOptions& options,
        std::string& outErrorMessage);

    /**
     * @brief Utilities gateway가 호출하는 BZ scene-only 종료 helper.
     *
     * @details BZ actor 제거와 crystal/camera 복원만 수행하며, cross-feature restore는 service가 담당한다.
     */
    void ExitBrillouinZoneSceneMode();

    /**
     * @brief batch renderer update 성능 통계를 갱신한다.
     *
     * @param[in] duration batch update 시간(ms).
     * @param[in] atomGroupCount 이번 batch의 atom group 수.
     * @param[in] bondGroupCount 이번 batch의 bond group 수.
     */
    void updatePerformanceStatsInternal(float duration, 
                                       size_t atomGroupCount, 
                                       size_t bondGroupCount);

    /**
     * @brief pending group 수를 BatchUpdateSystem에서 조회해 성능 통계를 갱신한다.
     */
    void updatePerformanceStats(float duration);

    // ========================================================================
    // Infrastructure Layer
    // ========================================================================
    std::unique_ptr<atoms::infrastructure::BatchUpdateSystem> m_batchSystem; ///< atom/bond group update를 묶어 처리하는 batch system 소유.
    std::unique_ptr<atoms::infrastructure::BondRenderer> m_bondRenderer; ///< bond instancing renderer 소유.
    std::unique_ptr<atoms::infrastructure::VTKRenderer> m_vtkRenderer; ///< atom, label, unit cell VTKRenderer 소유.
    std::unique_ptr<atoms::infrastructure::FileIOManager> m_fileIOManager; ///< XSF 등 atoms 파일 I/O helper 소유.

    // ========================================================================
    // Domain and UI collaborators
    // ========================================================================
    atoms::domain::ElementDatabase* m_elementDB; ///< ElementDatabase singleton raw pointer cache. 비소유.
    std::unique_ptr<utilities::brillouin_zone::BZPlotController> m_bzPlotController; ///< BZ plot mode controller 소유.
    std::unique_ptr<atoms::domain::SurroundingAtomManager> m_surroundingAtomManager; ///< surrounding atom manager 소유.

    std::unique_ptr<ui::utilities::BZPlotUI> m_bzPlotUI; ///< Brillouin Zone Plot UI 소유.

    // ========================================================================
    // FRIENDS
    // ========================================================================
    friend class atoms::infrastructure::BatchUpdateSystem;
    friend class atoms::infrastructure::VTKRenderer;
    friend class atoms::infrastructure::FileIOManager;  ///< FileIOManager가 structure 초기화 helper에 접근한다.
    friend class build::infrastructure::LegacyAtomsTemplateBuildGateway; ///< Phase 6 Build gateway가 legacy 적용 API를 위임한다.
    friend class edit::infrastructure::LegacyAtomsTemplateEditGateway; ///< Phase 6 Edit gateway가 legacy apply API를 위임한다.
    friend class ui::build::PeriodicTableUI;
    friend class ui::build::BravaisLatticeUI;
    friend class ui::edit::AtomEditorUI;
    friend class ui::edit::BondUI;
    friend class ui::edit::CellInfoUI;
    friend class utilities::infrastructure::LegacyAtomsTemplateUtilitiesGateway;
};
