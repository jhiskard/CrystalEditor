// atoms/infrastructure/bz_plot_layer.h
/**
 * @file atoms/infrastructure/bz_plot_layer.h
 * @brief BZ Plot actor를 시각화 목적별 group으로 관리하는 layer class를 선언한다.
 *
 * @details BZPlotLayer는 IBZ boundary line, reciprocal vector, band path, k-point, label actor를
 * 별도 ActorGroup으로 나누어 보관한다. 전체 layer visibility와 category별 visibility를 분리해,
 * BZ Plot UI에서 특정 요소만 켜고 끄는 구성을 지원한다.
 *
 * @warning add*Actor()와 clear()는 VtkViewer actor collection에 직접 side effect를 만든다.
 * actor가 다른 renderer나 다른 owner에서도 관리되는 경우 중복 제거를 주의해야 한다.
 */
#pragma once

#include <vtkSmartPointer.h>
#include <vtkActor.h>
#include <vector>

namespace atoms {
namespace infrastructure {

/**
 * @brief Brillouin Zone 시각화 actor의 category별 visibility와 lifetime을 관리한다.
 *
 * @details 이 클래스는 BZ 계산이나 actor geometry 생성을 담당하지 않는다. 외부에서 생성된 vtkActor를
 * add*Actor()로 전달받아 VtkViewer에 등록하고, group별 visible flag와 전체 layer visible flag를 조합해
 * 실제 actor visibility를 제어한다.
 *
 * @note 현재 vtk_renderer.cpp는 BZ Plot actor vector를 직접 보관하는 경로도 가지고 있으므로,
 * 이 layer를 연결할 때는 actor 소유/제거 책임이 중복되지 않도록 하나의 경로로 정리해야 한다.
 */
class BZPlotLayer {
public:
    /**
     * @brief 동일한 BZ 시각화 목적을 가진 actor 목록과 category visibility를 묶는다.
     *
     * @details actors는 VtkViewer에 등록된 actor smart pointer를 보관한다. visible은 category 자체의
     * 표시 의도를 저장하며, BZPlotLayer::show()/hide()의 전체 layer 상태와 함께 최종 표시 상태가 결정된다.
     */
    struct ActorGroup {
        std::vector<vtkSmartPointer<vtkActor>> actors; ///< category에 속한 VTK actor 목록.
        bool visible = true;                           ///< category별 표시 의도.
        
        /**
         * @brief group 내 모든 actor의 VTK visibility를 설정한다.
         *
         * @param[in] vis 적용할 visibility.
         */
        void setVisibility(bool vis);
        
        /**
         * @brief group 내 actor를 VtkViewer에서 제거하고 목록을 비운다.
         *
         * @post actors는 비워지고 visible은 기본값 true로 되돌아간다.
         */
        void clear();
        
        /**
         * @brief group에 보관된 actor 개수를 반환한다.
         */
        size_t size() const { return actors.size(); }
    };
    
private:
    ActorGroup m_ibzLines;           ///< IBZ 경계선 actor group.
    ActorGroup m_reciprocalVectors;  ///< 역격자 벡터 arrow actor group.
    ActorGroup m_bandpaths;          ///< band path polyline actor group.
    ActorGroup m_kpoints;            ///< k-point marker actor group.
    ActorGroup m_labels;             ///< text label actor group.
    
    bool m_isVisible = false; ///< 전체 BZ layer 표시 상태.
    
public:
    /**
     * @brief 비표시 상태의 빈 BZ Plot layer를 생성한다.
     */
    BZPlotLayer() = default;

    /**
     * @brief 보관 중인 모든 actor를 VtkViewer에서 제거한다.
     */
    ~BZPlotLayer();
    
    // 전체 레이어 표시/숨김
    /**
     * @brief 전체 BZ Plot layer를 표시 상태로 전환한다.
     *
     * @details 각 category actor에는 해당 category visible flag가 적용된다.
     */
    void show();
    
    /**
     * @brief 전체 BZ Plot layer를 숨김 상태로 전환한다.
     *
     * @details category별 visible flag는 유지하면서 실제 actor visibility만 false로 설정한다.
     */
    void hide();
    
    /**
     * @brief 전체 BZ Plot layer 표시 상태를 반환한다.
     */
    bool isVisible() const { return m_isVisible; }
    
    // 카테고리별 토글
    /**
     * @brief IBZ 경계선 category visibility를 설정한다.
     */
    void setIBZLinesVisible(bool visible);
    
    /**
     * @brief reciprocal vector category visibility를 설정한다.
     */
    void setReciprocalVectorsVisible(bool visible);
    
    /**
     * @brief band path category visibility를 설정한다.
     */
    void setBandpathVisible(bool visible);
    
    /**
     * @brief k-point category visibility를 설정한다.
     */
    void setKpointsVisible(bool visible);
    
    /**
     * @brief label category visibility를 설정한다.
     */
    void setLabelsVisible(bool visible);
    
    // 카테고리별 가시성 조회
    /**
     * @brief IBZ 경계선 category visibility를 반환한다.
     */
    bool isIBZLinesVisible() const { return m_ibzLines.visible; }

    /**
     * @brief reciprocal vector category visibility를 반환한다.
     */
    bool isReciprocalVectorsVisible() const { return m_reciprocalVectors.visible; }

    /**
     * @brief band path category visibility를 반환한다.
     */
    bool isBandpathVisible() const { return m_bandpaths.visible; }

    /**
     * @brief k-point category visibility를 반환한다.
     */
    bool isKpointsVisible() const { return m_kpoints.visible; }

    /**
     * @brief label category visibility를 반환한다.
     */
    bool isLabelsVisible() const { return m_labels.visible; }
    
    // Actor 추가 메서드
    /**
     * @brief IBZ 경계선 actor를 추가하고 현재 layer/category visibility를 적용한다.
     */
    void addIBZLineActor(vtkSmartPointer<vtkActor> actor);
    
    /**
     * @brief reciprocal vector actor를 추가하고 현재 layer/category visibility를 적용한다.
     */
    void addReciprocalVectorActor(vtkSmartPointer<vtkActor> actor);
    
    /**
     * @brief band path actor를 추가하고 현재 layer/category visibility를 적용한다.
     */
    void addBandpathActor(vtkSmartPointer<vtkActor> actor);
    
    /**
     * @brief k-point actor를 추가하고 현재 layer/category visibility를 적용한다.
     */
    void addKpointActor(vtkSmartPointer<vtkActor> actor);
    
    /**
     * @brief text label actor를 추가하고 현재 layer/category visibility를 적용한다.
     */
    void addLabelActor(vtkSmartPointer<vtkActor> actor);
    
    // 전체 정리
    /**
     * @brief 모든 category actor를 제거하고 layer를 숨김 상태로 초기화한다.
     */
    void clear();
    
    // 통계
    /**
     * @brief 모든 category에 등록된 actor 개수 합계를 반환한다.
     */
    size_t getTotalActorCount() const;
    
    // 카테고리별 Actor 개수
    /**
     * @brief IBZ 경계선 actor 개수를 반환한다.
     */
    size_t getIBZLineCount() const { return m_ibzLines.size(); }

    /**
     * @brief reciprocal vector actor 개수를 반환한다.
     */
    size_t getReciprocalVectorCount() const { return m_reciprocalVectors.size(); }

    /**
     * @brief band path actor 개수를 반환한다.
     */
    size_t getBandpathCount() const { return m_bandpaths.size(); }

    /**
     * @brief k-point actor 개수를 반환한다.
     */
    size_t getKpointCount() const { return m_kpoints.size(); }

    /**
     * @brief label actor 개수를 반환한다.
     */
    size_t getLabelCount() const { return m_labels.size(); }
};

} // namespace infrastructure
} // namespace atoms
