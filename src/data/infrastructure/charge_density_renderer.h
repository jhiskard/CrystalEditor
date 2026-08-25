/**
 * @file data/infrastructure/charge_density_renderer.h
 * @brief CHGCAR/ChargeDensity volumetric data를 VTK isosurface와 slice actor로 변환하는 renderer를 선언한다.
 *
 * @details ChargeDensityRenderer는 전하 밀도 grid를 vtkImageData로 보관하고, contour 기반 등치면,
 * Miller/축 정렬 slice, 색상 범위와 colormap 설정을 VtkViewer actor로 반영한다. 데이터 parsing 자체는
 * ChgcarParser 또는 domain::ChargeDensity가 담당하고, 이 클래스는 VTK resource 생성/갱신/제거를 맡는다.
 *
 * @warning VtkViewer actor collection에 직접 actor를 추가/제거하므로 clear/update 경로 수정 시 stale actor,
 * slice capture visibility 복원, grid 좌표계 변환을 함께 확인해야 한다.
 */
#pragma once

#include "../../atoms/infrastructure/chgcar_parser.h"
#include "../../atoms/domain/charge_density.h"
#include "../../atoms/infrastructure/vtk_renderer.h"
#include "../../common/colormap.h"

#include <vtkSmartPointer.h>
#include <vtkImageData.h>
#include <vtkContourFilter.h>
#include <vtkActor.h>
#include <vtkVolume.h>
#include <vtkTransform.h>
#include <vtkColorTransferFunction.h>
#include <vtkPiecewiseFunction.h>
#include <cstdint>
#include <vector>

namespace data {
namespace infrastructure {

using ChgcarParser = atoms::infrastructure::ChgcarParser;
using GridCoordinateConvention = atoms::infrastructure::GridCoordinateConvention;

/**
 * @brief 전하 밀도 volumetric rendering 전용 infrastructure renderer.
 *
 * @details 입력 grid를 분수 좌표계 vtkImageData로 만든 뒤 lattice transform을 적용해 world 좌표의
 * isosurface와 slice plane을 생성한다. UI layer는 이 클래스의 setter를 통해 표시 여부, 등치값,
 * slice plane, 색상 곡선을 제어한다.
 *
 * @note 원자/결합 actor 생성은 VTKRenderer가 담당하고, 이 클래스는 charge-density 전용 actor만 관리한다.
 */
class ChargeDensityRenderer {
public:
    /**
     * @brief charge density renderer를 생성한다.
     *
     * @param[in] vtkRenderer 상위 VTK renderer. 현재 구현은 actor 등록에 VtkViewer::Instance()를 직접 사용한다.
     */
    explicit ChargeDensityRenderer(atoms::infrastructure::VTKRenderer* vtkRenderer);

    /**
     * @brief 보유한 charge-density actor와 vtkImageData를 정리한다.
     */
    ~ChargeDensityRenderer();
    
    // ========================================================================
    // 데이터 로드
    // ========================================================================
    
    /**
     * @brief CHGCAR file을 parse해 renderer data로 적재한다.
     *
     * @param[in] filePath CHGCAR file path.
     * @return parse와 vtkImageData 생성 성공 여부.
     */
    bool loadFromFile(const std::string& filePath);

    /**
     * @brief domain::ChargeDensity 객체를 renderer data로 적재한다.
     *
     * @warning 현재 header에는 선언되어 있지만 cpp 구현이 없으므로 호출 경로를 추가하기 전에 구현 여부를 확인해야 한다.
     */
    bool setData(const atoms::domain::ChargeDensity& data);

    /**
     * @brief isosurface, slice, multi-isosurface actor와 image data를 정리한다.
     */
    void clear();

    // ✅ ParseResult에서 직접 로드
    /**
     * @brief ChgcarParser::ParseResult를 직접 renderer data로 적재한다.
     *
     * @param[in] result 이미 parse된 CHGCAR 결과.
     * @return result가 유효하고 density가 비어 있지 않으면 true.
     */
    bool loadFromParseResult(const ChgcarParser::ParseResult& result);    
    
    // ========================================================================
    // Isosurface 렌더링
    // ========================================================================
    
    /**
     * @brief 단일 isosurface의 등치값을 설정하고 actor를 갱신한다.
     */
    void setIsosurfaceValue(float value);

    /**
     * @brief 단일 isosurface actor의 RGBA 색상을 설정한다.
     */
    void setIsosurfaceColor(float r, float g, float b, float alpha = 0.7f);

    /**
     * @brief 단일 isosurface actor 표시 여부를 설정한다.
     */
    void setIsosurfaceVisible(bool visible);

    /**
     * @brief 단일 isosurface 표시 상태를 반환한다.
     */
    bool isIsosurfaceVisible() const { return m_isosurfaceVisible; }
    
    // 다중 등치면
    /**
     * @brief 추가 등치면 actor를 생성해 multi-isosurface 목록에 등록한다.
     */
    void addIsosurface(float value, float r, float g, float b, float alpha = 0.7f);

    /**
     * @brief 특정 등치값을 가진 multi-isosurface actor 색상을 변경한다.
     */
    void setIsosurfaceColorForValue(float value, float r, float g, float b, float alpha = 0.7f);

    /**
     * @brief 모든 multi-isosurface actor를 제거한다.
     */
    void clearIsosurfaces();
    
    // ========================================================================
    // 2D 슬라이스
    // ========================================================================
    
    /**
     * @brief slice plane 종류.
     *
     * @details XY/XZ/YZ는 grid 축 정렬 plane이고, Miller는 h/k/l index 기반 임의 plane이다.
     */
    enum class SlicePlane { XY = 0, XZ = 1, YZ = 2, Miller = 3 };
    
    /**
     * @brief 표시할 slice plane을 설정한다.
     */
    void setSlicePlane(SlicePlane plane);

    /**
     * @brief slice 위치를 0.0~1.0 범위로 설정한다.
     */
    void setSlicePosition(float position);  // 0.0 ~ 1.0

    /**
     * @brief Miller slice에 사용할 h/k/l index를 설정한다.
     */
    void setSliceMillerIndices(int h, int k, int l);

    /**
     * @brief slice actor 표시 여부를 설정한다.
     */
    void setSliceVisible(bool visible);

    /**
     * @brief slice 표시 상태를 반환한다.
     */
    bool isSliceVisible() const { return m_sliceVisible; }

    /**
     * @brief 현재 slice plane의 scalar 값을 2D 배열로 추출한다.
     *
     * @param[out] values row-major slice scalar values.
     * @param[out] width 추출된 slice width.
     * @param[out] height 추출된 slice height.
     * @param[in] millerMaxResolution Miller plane sampling 최대 해상도.
     * @return 추출 성공 여부.
     */
    bool getSliceValues(std::vector<float>& values,
                        int& width,
                        int& height,
                        int millerMaxResolution = 1024) const;

    /**
     * @brief 현재 slice actor를 offscreen capture해 RGBA image pixel로 반환한다.
     */
    bool captureRenderedSliceImage(std::vector<uint8_t>& pixels,
                                   int& width,
                                   int& height);
    
    // 컬러맵
    /**
     * @brief slice rendering에 사용할 colormap preset type.
     */
    using ColorMap = common::ColorMapPreset;

    /**
     * @brief slice colormap preset을 설정한다.
     */
    void setColorMap(ColorMap colorMap);

    /**
     * @brief slice scalar color mapping range를 설정한다.
     */
    void setValueRange(float min, float max);

    /**
     * @brief colormap curve midpoint와 sharpness를 설정한다.
     */
    void setColorCurve(float midpoint, float sharpness);
    
    // ========================================================================
    // 정보 조회
    // ========================================================================
    
    /**
     * @brief vtkImageData가 적재되어 있는지 반환한다.
     */
    bool hasData() const { return m_imageData != nullptr; }

    /**
     * @brief 현재 scalar 최소값을 반환한다.
     */
    float getMinValue() const { return m_minValue; }

    /**
     * @brief 현재 scalar 최대값을 반환한다.
     */
    float getMaxValue() const { return m_maxValue; }

    /**
     * @brief charge density grid shape [nx, ny, nz]를 반환한다.
     */
    const std::array<int, 3>& getGridShape() const { return m_gridShape; }
    
private:
    atoms::infrastructure::VTKRenderer* m_vtkRenderer; ///< 상위 VTKRenderer 참조. 현재 구현에서는 주로 lifetime 연결 용도로 보관한다.
    
    // 데이터
    vtkSmartPointer<vtkImageData> m_imageData; ///< 분수 좌표계에 배치된 scalar volume data.
    std::array<int, 3> m_gridShape = {0, 0, 0}; ///< grid shape [nx, ny, nz].
    float m_minValue = 0.0f; ///< scalar value range minimum.
    float m_maxValue = 0.0f; ///< scalar value range maximum.
    float m_lattice[3][3] = {}; ///< fractional coordinate를 world coordinate로 변환하는 lattice vectors.
    float m_gridOrigin[3] = {0.0f, 0.0f, 0.0f}; ///< grid origin offset.
    GridCoordinateConvention m_coordinateConvention =
        GridCoordinateConvention::PeriodicPoint; ///< CHGCAR grid sample coordinate convention.
    
    // Isosurface
    vtkSmartPointer<vtkContourFilter> m_contourFilter; ///< 단일 isosurface contour filter.
    vtkSmartPointer<vtkActor> m_isosurfaceActor; ///< 단일 isosurface actor.
    float m_isosurfaceValue = 0.0f; ///< 단일 isosurface 등치값.
    bool m_isosurfaceVisible = false; ///< 단일 isosurface 표시 상태.
    
    // 다중 등치면
    /**
     * @brief multi-isosurface actor와 등치값을 묶어 보관하는 entry.
     */
    struct IsosurfaceInfo {
        float value;
        vtkSmartPointer<vtkActor> actor;
    };
    std::vector<IsosurfaceInfo> m_isosurfaces;
    
    // 슬라이스
    vtkSmartPointer<vtkActor> m_sliceActor; ///< 현재 slice plane actor.
    SlicePlane m_slicePlane = SlicePlane::XY; ///< 현재 slice plane mode.
    int m_sliceMillerH = 1; ///< Miller plane h index.
    int m_sliceMillerK = 1; ///< Miller plane k index.
    int m_sliceMillerL = 1; ///< Miller plane l index.
    float m_slicePosition = 0.5f; ///< normalized slice position, 0.0~1.0.
    bool m_sliceVisible = false; ///< slice actor 표시 상태.
    ColorMap m_colorMap = ColorMap::Rainbow; ///< slice scalar colormap preset.
    float m_colorCurveMidpoint = 0.5f; ///< colormap nonlinear curve midpoint.
    float m_colorCurveSharpness = 0.0f; ///< colormap nonlinear curve sharpness.
    
    // 컬러바
    vtkSmartPointer<vtkActor2D> m_colorBarActor; ///< color bar actor placeholder. 현재 구현에서는 생성/등록하지 않는다.
    float m_isoColor[4] = {0.0f, 0.5f, 1.0f, 0.7f};  // RGBA

    // 내부 함수
    /**
     * @brief scalar vector를 vtkImageData로 복사한다.
     */
    void createVTKImageData(const std::vector<float>& data);

    /**
     * @brief 분수 grid 좌표를 world 좌표로 변환하는 VTK transform을 생성한다.
     */
    vtkSmartPointer<vtkTransform> createGridToWorldTransform() const;

    /**
     * @brief 단일 isosurface actor를 재생성한다.
     */
    void updateIsosurface();

    /**
     * @brief 현재 slice 설정에 맞춰 slice actor를 재생성한다.
     */
    void updateSlice();

    /**
     * @brief color transfer function을 현재 colormap 설정으로 구성한다.
     *
     * @warning 현재 header에는 선언되어 있지만 cpp 구현이 없으므로 사용 전 구현 여부를 확인해야 한다.
     */
    void setupColorMap(vtkSmartPointer<vtkColorTransferFunction> ctf);

    /**
     * @brief Miller h/k/l 설정을 vtkImageData 좌표계의 plane normal과 offset으로 변환한다.
     */
    bool resolveMillerPlaneInDataCoords(double normal[3], double& offset) const;
};

} // namespace infrastructure
} // namespace data
