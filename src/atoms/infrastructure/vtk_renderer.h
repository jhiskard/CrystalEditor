/**
 * @file atoms/infrastructure/vtk_renderer.h
 * @brief atoms domain data를 VTK actor/mapper/polydata pipeline으로 변환하는 renderer facade를 선언한다.
 *
 * @details VTKRenderer는 AtomsTemplate과 domain layer에서 계산된 원자, 결합, 유닛 셀, BZ Plot 데이터를
 * VtkViewer에 등록 가능한 VTK actor 집합으로 변환한다. 원자/결합 group은 symbol 또는 bond key 단위로
 * 재사용 가능한 geometry pipeline을 유지하고, 유닛 셀과 BZ Plot은 별도 actor 목록으로 수명과 가시성을 관리한다.
 *
 * @warning 이 클래스는 VtkViewer::Instance()를 통해 actor를 직접 추가/제거한다. VTK object 수명,
 * WebGL render context, label actor의 2D overlay renderer 등록 여부를 함께 확인해야 한다.
 */
#pragma once

#include "../../vtk_viewer.h"
#include "../../utilities/brillouin_zone/bz_plot_layer.h"      // 추가
#include "../../utilities/brillouin_zone/bz_plot.h"  // 추가
#include "../domain/color.h" 

#include <vtkSmartPointer.h>
#include <vtkPolyData.h>
#include <vtkActor.h>
#include <vtkActor2D.h>
#include <vtkAppendPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkTransform.h>
#include <vtkLineSource.h>

#include <string>
#include <vector>
#include <map>
#include <memory>  // 추가 (unique_ptr용)
#include <unordered_map>
#include <array>
#include <cstdint>
// #include <imgui.h>

// Forward declarations
class vtkPolyData;
class vtkActor;
class vtkAppendPolyData;
class vtkPolyDataMapper;
class vtkTransform;
class vtkLineSource;

namespace atoms {

namespace infrastructure {

// Forward declarations for data types
enum class AtomType;
enum class BondType;

/**
 * @brief 원자 구조 시각화를 위한 VTK resource manager.
 *
 * @details VTKRenderer는 원자 그룹, 결합 그룹, 유닛 셀, BZ Plot, 원자/결합 label actor를 생성하고
 * VtkViewer에 등록한다. domain 객체의 의미 계산은 담당하지 않고, 전달받은 transform/color/matrix/k-point
 * 데이터를 VTK pipeline으로 변환하는 infrastructure layer 역할을 한다.
 *
 * @note 원자와 결합은 append polydata 기반으로 group 단위 갱신하고, BZ Plot과 유닛 셀은 actor vector를
 * 보관해 clear/visibility 변경 시 VtkViewer에서 제거하거나 표시 상태를 갱신한다.
 */
class VTKRenderer {
public:

    // ========================================================================
    // 원자 그룹 렌더링
    // ========================================================================
    /**
     * @brief 단일 원소 symbol에 대응하는 원자 group VTK pipeline.
     *
     * @details baseGeometry는 sphere 원형 geometry이고, update 시 transform별로 복제된 polydata를
     * appender에 넣어 하나의 mapper/actor로 표시한다. actor는 VtkViewer의 3D renderer에 등록된다.
     */
    struct AtomGroupVTK {
        vtkSmartPointer<vtkPolyData> baseGeometry;           // 기본 구 기하학적 데이터
        vtkSmartPointer<vtkAppendPolyData> appender;         // 인스턴스 결합기
        vtkSmartPointer<vtkPolyDataMapper> mapper;           // VTK 매퍼
        vtkSmartPointer<vtkActor> actor;                     // VTK 액터
        float baseRadius;                                     // 기본 반지름
        
        AtomGroupVTK() : baseRadius(0.5f) {}
        
        /**
         * @brief group pipeline을 구성하는 주요 VTK 객체가 모두 준비되었는지 확인한다.
         */
        bool isInitialized() const {
            return baseGeometry && appender && mapper && actor;
        }
    };

    /**
     * @brief renderer 상태와 기본 렌더링 옵션을 초기화한다.
     */
    VTKRenderer();

    /**
     * @brief VtkViewer에 등록된 VTK resource를 정리한다.
     */
    ~VTKRenderer();
            
    /**
     * @brief 원소 symbol별 원자 group VTK pipeline을 초기화한다.
     *
     * @param[in] symbol 원자 group key로 사용하는 원소 기호.
     * @param[in] radius domain에서 관리하는 원자 반지름.
     */
    void initializeAtomGroupVTK(const std::string& symbol, float radius);
    
    /**
     * @brief 원자 group의 transform/color 목록을 VTK polydata로 반영한다.
     *
     * @param[in] symbol 갱신할 원자 group key.
     * @param[in] transforms 원자 instance별 위치/스케일 transform.
     * @param[in] colors 원자 instance별 RGB color.
     *
     * @warning transforms와 colors 크기가 다르면 갱신하지 않고 return한다.
     */
    void updateAtomGroupVTK(
        const std::string& symbol,
        const std::vector<vtkSmartPointer<vtkTransform>>& transforms,
        // const std::vector<ImVec4>& colors
        const std::vector<atoms::domain::Color4f>& colors
    );
    
    /**
     * @brief 특정 원자 group actor와 pipeline 객체를 제거한다.
     */
    void clearAtomGroupVTK(const std::string& symbol);
    
    /**
     * @brief 모든 원자 group pipeline과 원자 label actor를 제거한다.
     */
    void clearAllAtomGroupsVTK();
    
    /**
     * @brief 특정 원자 group pipeline이 준비되어 있는지 반환한다.
     */
    bool isAtomGroupInitialized(const std::string& symbol) const;
    
    // ⭐ 원자 그룹 가시성 제어 (추가)
    /**
     * @brief 특정 원자 symbol group actor의 가시성을 변경한다.
     */
    void setAtomGroupVisible(const std::string& symbol, bool visible);

    /**
     * @brief 모든 원자 group actor의 가시성을 한 번에 변경한다.
     */
    void setAllAtomGroupsVisible(bool visible);

    /**
     * @brief 모든 결합 group actor의 가시성을 한 번에 변경한다.
     */
    void setAllBondGroupsVisible(bool visible);

    /**
     * @brief world position에 배치할 2D label actor의 동기화 입력.
     *
     * @details id는 label actor map의 key로 사용된다. 같은 id가 다시 들어오면 text, position, visibility를
     * 갱신하고, 입력에서 사라진 id는 actor를 제거한다.
     */
    struct LabelActorSpec {
        uint32_t id = 0;
        std::string text;
        std::array<double, 3> worldPosition { 0.0, 0.0, 0.0 };
        bool visible = true;
    };

    /**
     * @brief 원자 label actor 집합을 labels 입력과 동기화한다.
     */
    void syncAtomLabelActors(const std::vector<LabelActorSpec>& labels);

    /**
     * @brief 결합 label actor 집합을 labels 입력과 동기화한다.
     */
    void syncBondLabelActors(const std::vector<LabelActorSpec>& labels);

    /**
     * @brief 모든 원자 label actor를 제거한다.
     */
    void clearAllAtomLabelActors();

    /**
     * @brief 모든 결합 label actor를 제거한다.
     */
    void clearAllBondLabelActors();

    /**
     * @brief 원자/결합 label actor를 모두 제거한다.
     */
    void clearAllStructureLabelActors();

    // ========================================================================
    // 결합 그룹 렌더링
    // ========================================================================
    
    /**
     * @brief 결합 type key별 2-color bond group pipeline을 초기화한다.
     *
     * @param[in] bondTypeKey 결합 group key.
     * @param[in] radius 기본 cylinder radius.
     */
    void initializeBondGroup(const std::string& bondTypeKey, float radius);
    
    /**
     * @brief 결합 group의 양쪽 segment transform/color 목록을 VTK actor 두 벌에 반영한다.
     *
     * @warning transforms1, transforms2, colors1, colors2 크기가 모두 같아야 한다.
     */
    void updateBondGroup(
        const std::string& bondTypeKey,
        const std::vector<vtkSmartPointer<vtkTransform>>& transforms1,
        const std::vector<vtkSmartPointer<vtkTransform>>& transforms2,
        // const std::vector<ImVec4>& colors1, const std::vector<ImVec4>& colors2
        const std::vector<atoms::domain::Color4f>& colors1, 
        const std::vector<atoms::domain::Color4f>& colors2
    );
    
    /**
     * @brief 특정 결합 group actor와 pipeline 객체를 제거한다.
     */
    void clearBondGroup(const std::string& bondTypeKey);
    
    /**
     * @brief 모든 결합 group pipeline과 결합 label actor를 제거한다.
     */
    void clearAllBondGroups();
    
    /**
     * @brief 모든 결합 group의 두께 계수를 갱신하고 geometry 재생성을 예약한다.
     */
    void updateAllBondGroupThickness(float thickness);
    
    /**
     * @brief 모든 결합 group actor의 opacity를 갱신한다.
     */
    void updateAllBondGroupOpacity(float opacity);
    
    // ========================================================================
    // 유닛 셀 렌더링
    // ========================================================================
    
    /**
     * @brief 기본 structure id(-1)에 대한 유닛 셀 edge actor를 생성한다.
     */
    void createUnitCell(const float matrix[3][3]);

    /**
     * @brief 지정한 structure id에 대한 유닛 셀 edge actor를 생성한다.
     *
     * @param[in] structureId 유닛 셀 actor group key.
     * @param[in] matrix cell vector 3x3 matrix.
     */
    void createUnitCell(int32_t structureId, const float matrix[3][3]);
    
    /**
     * @brief 모든 structure의 유닛 셀 actor를 제거한다.
     */
    void clearUnitCell();

    /**
     * @brief 특정 structure id의 유닛 셀 actor를 제거한다.
     */
    void clearUnitCell(int32_t structureId);
    
    /**
     * @brief 모든 유닛 셀 actor의 가시성을 변경한다.
     */
    void setUnitCellVisible(bool visible);

    /**
     * @brief 특정 structure id의 유닛 셀 actor 가시성을 변경한다.
     */
    void setUnitCellVisible(int32_t structureId, bool visible);

    /**
     * @brief 특정 structure id에 유닛 셀 actor가 존재하는지 확인한다.
     */
    bool hasUnitCell(int32_t structureId) const;

    /**
     * @brief 특정 structure id의 유닛 셀 가시성 상태를 반환한다.
     */
    bool isUnitCellVisible(int32_t structureId) const;

    // ========================================================================
    // ⭐ BZ Plot 렌더링 (신규 추가)
    // ========================================================================
    
    /**
     * @brief BZ facet edge만 사용해 기본 BZ Plot actor를 생성한다.
     */
    void createBZPlot(const utilities::brillouin_zone::BZVerticesResult& bzData);
    
    /**
     * @brief BZ Plot의 3D/2D actor를 모두 제거한다.
     */
    void clearBZPlot();
    
    /**
     * @brief BZ Plot actor들의 가시성을 변경한다.
     */
    void setBZPlotVisible(bool visible);
    
    /**
     * @brief 현재 BZ Plot 표시 상태를 반환한다.
     */
    bool isBZPlotVisible() const;

    /**
     * @brief BZ edge, reciprocal vector, band path, k-point, special point label을 함께 생성한다.
     */
    void createCompleteBZPlot(
        const utilities::brillouin_zone::BZVerticesResult& bzData,
        const double cell[3][3], 
        const double icell[3][3],
        bool showVectors = true,
        bool showLabels = true,
        const std::string& pathInput = "",
        int npoints = 50
    );
    
    /**
     * @brief reciprocal basis vector b1, b2, b3를 arrow와 label로 렌더링한다.
     */
    void renderReciprocalVectors(const double icell[3][3]);
    
    /**
     * @brief k-point sequence를 polyline actor로 렌더링한다.
     */
    void renderBandpath(const std::vector<std::array<double, 3>>& kpoints);
    
    /**
     * @brief k-point 위치를 glyph sphere actor로 렌더링한다.
     */
    void renderKpoints(
        const std::vector<std::array<double, 3>>& kpoints,
        double radius = 0.05
    );
    
    /**
     * @brief special point 이름을 2D text actor로 렌더링한다.
     */
    void renderSpecialPointLabels(
        const std::map<std::string, std::array<double, 3>>& specialPoints
    );
    
    // ========================================================================
    // 렌더링 설정
    // ========================================================================
    
    /**
     * @brief 원자 sphere source 해상도를 설정한다.
     */
    void setSphereResolution(int resolution) { m_sphereResolution = resolution; }
    
    /**
     * @brief 현재 원자 sphere source 해상도를 반환한다.
     */
    int getSphereResolution() const { return m_sphereResolution; }

    // ========== Getter 추가 ==========
    /**
     * @brief 원자 group VTK pipeline map을 읽기 전용으로 반환한다.
     */
    const std::map<std::string, AtomGroupVTK>& getAtomGroups() const { 
        return m_atomGroups; 
    }
    // =================================    
    
private:
    // ========================================================================
    // 내부 데이터 구조
    // ========================================================================
    

    /**
     * @brief 결합 하나를 두 색상 segment로 표현하기 위한 VTK pipeline.
     *
     * @details 결합의 양 끝 색상을 다르게 표시하기 위해 appender/mapper/actor를 두 벌 유지한다.
     * updateBondGroup()은 transforms1/colors1과 transforms2/colors2를 각각 actor1, actor2에 반영한다.
     */
    struct BondGroupVTK {
        vtkSmartPointer<vtkPolyData> baseGeometry;           // 기본 실린더 기하학
        vtkSmartPointer<vtkAppendPolyData> appender1;        // 첫 번째 색상 결합기
        vtkSmartPointer<vtkAppendPolyData> appender2;        // 두 번째 색상 결합기
        vtkSmartPointer<vtkPolyDataMapper> mapper1;          // 첫 번째 색상 매퍼
        vtkSmartPointer<vtkPolyDataMapper> mapper2;          // 두 번째 색상 매퍼
        vtkSmartPointer<vtkActor> actor1;                    // 첫 번째 색상 액터
        vtkSmartPointer<vtkActor> actor2;                    // 두 번째 색상 액터
        float baseRadius;                                     // 기본 반지름
        
        BondGroupVTK() : baseRadius(0.1f) {}
        
        /**
         * @brief 두 색상 segment pipeline이 모두 준비되었는지 확인한다.
         */
        bool isInitialized() const {
            return baseGeometry && appender1 && appender2 && 
                   mapper1 && mapper2 && actor1 && actor2;
        }
    };
    
    // ========================================================================
    // 내부 헬퍼 함수
    // ========================================================================
    
    /**
     * @brief 원자 group에서 재사용할 sphere base geometry를 생성한다.
     */
    vtkSmartPointer<vtkPolyData> createSphereGeometry(float radius);
    
    /**
     * @brief 결합 group에서 재사용할 cylinder base geometry를 생성한다.
     */
    vtkSmartPointer<vtkPolyData> createCylinderGeometry(float radius, float height);
    
    /**
     * @brief 원자/결합 actor의 기본 material, pickable, opacity 속성을 설정한다.
     */
    void setupActorProperties(vtkSmartPointer<vtkActor> actor, bool isBond = false);
    
    // ========================================================================
    // 멤버 변수
    // ========================================================================
    
    // 원자 그룹 맵
    std::map<std::string, AtomGroupVTK> m_atomGroups;
    
    // 결합 그룹 맵
    std::map<std::string, BondGroupVTK> m_bondGroups;
    
    // 구조별 유닛 셀 액터들
    std::unordered_map<int32_t, std::vector<vtkSmartPointer<vtkActor>>> m_cellEdgeActorsByStructure;
    std::unordered_map<int32_t, bool> m_unitCellVisibleByStructure;
    bool m_unitCellGlobalHidden = false;

    // BZ Plot 레이어 (신규 추가)
    std::vector<vtkSmartPointer<vtkActor>> m_bzPlotActors;
    std::vector<vtkSmartPointer<vtkActor2D>> m_bzPlotActors2D;
    bool m_bzPlotVisible;
    std::unordered_map<uint32_t, vtkSmartPointer<vtkActor2D>> m_atomLabelActors2D;
    std::unordered_map<uint32_t, vtkSmartPointer<vtkActor2D>> m_bondLabelActors2D;
    
    // 렌더링 설정
    int m_sphereResolution;
    float m_bondThickness;
    float m_bondOpacity;
    

    double m_bzScaleFactor = 0.1;  // BZ Plot 스케일 팩터

    /**
     * @brief start-end 구간을 향하는 arrow actor를 생성한다.
     */
    vtkSmartPointer<vtkActor> createArrowActor(
        const double start[3],
        const double end[3],
        const double color[3] = nullptr,
        double tipLength = 0.2,
        double shaftRadius = 0.02
    );

    /**
     * @brief 3D vector text actor를 생성한다.
     */
    vtkSmartPointer<vtkActor> createTextActor(
        const std::string& text,
        const double position[3],
        int fontSize = 18,
        const double color[3] = nullptr
    );

    /**
     * @brief world coordinate를 따르는 2D text actor를 생성한다.
     */
    vtkSmartPointer<vtkActor2D> createTextActor2D(
        const std::string& text,
        const double position[3],
        int fontSize = 14,
        const double color[3] = nullptr
    );

    /**
     * @brief reciprocal vector 3개 중 가장 긴 길이를 계산한다.
     */
    double calculateMaxReciprocalVectorLength(const double icell[3][3]);
};

} // namespace infrastructure
} // namespace atoms
