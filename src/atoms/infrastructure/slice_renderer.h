/**
 * @file slice_renderer.h
 * @brief 현재 활성 코드 경로에서 참조되지 않는 legacy slice renderer 선언.
 *
 * 2026-07-30 기준 `src` 트리에서 `SliceRenderer` 또는 `slice_renderer` 참조는
 * 이 파일 외에는 발견되지 않았다. 기능 복구 또는 삭제 여부를 결정하기 전까지
 * 보존용 헤더로 남겨 둔다.
 */
class SliceRenderer {
public:
    enum class SlicePlane { XY, XZ, YZ, CUSTOM };
    
    // 단면 설정
    void setSlicePlane(SlicePlane plane, float position);
    void setCustomPlane(float normal[3], float origin[3]);
    
    // 컬러맵
    void setColorMap(ColorMapType type); // Rainbow, Viridis, etc.
    void setValueRange(float min, float max);
    
    // 렌더링
    void render();
    
private:
    vtkSmartPointer<vtkCutter> m_cutter;
    vtkSmartPointer<vtkPlane> m_plane;
    vtkSmartPointer<vtkActor> m_sliceActor;
    vtkSmartPointer<vtkScalarBarActor> m_colorBar;
};
