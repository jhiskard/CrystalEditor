/**
 * @file vtk_brillouin_zone_plot_session.h
 * @brief Brillouin Zone VTK actor lifecycle session을 선언한다.
 *
 * @details Phase 10 책임 분리: BZ actor 생성, scene 등록/제거, visibility vector ownership은
 * Atoms VTKRenderer가 아니라 Utilities infrastructure session이 소유한다.
 */
#pragma once

#include "../domain/brillouin_zone_calculator.h"
#include "../domain/brillouin_zone_cell_info.h"

#include <array>
#include <map>
#include <string>
#include <vector>

#include <vtkSmartPointer.h>

class vtkActor;
class vtkActor2D;

namespace utilities::infrastructure {

/**
 * @brief BZ plot actor group lifecycle owner.
 */
class VtkBrillouinZonePlotSession {
public:
    void CreateComplete(
        const utilities::brillouin_zone::BZVerticesResult& bzData,
        const utilities::brillouin_zone::BrillouinZoneCellInfo& cellInfo,
        const std::string& pathInput,
        int npoints,
        bool showVectors,
        bool showLabels);

    void Clear();
    void SetVisible(bool visible);
    bool IsVisible() const { return m_visible; }

private:
    void RenderReciprocalVectors(const double icell[3][3]);
    void RenderBandpath(const std::vector<std::array<double, 3>>& kpoints);
    void RenderKpoints(const std::vector<std::array<double, 3>>& kpoints, double radius);
    void RenderSpecialPointLabels(
        const std::map<std::string, std::array<double, 3>>& specialPoints);

    vtkSmartPointer<vtkActor> CreateArrowActor(
        const double start[3],
        const double end[3],
        const double color[3],
        double tipLength,
        double shaftRadius);
    vtkSmartPointer<vtkActor2D> CreateTextActor2D(
        const std::string& text,
        const double position[3],
        int fontSize,
        const double color[3]);
    double CalculateMaxReciprocalVectorLength(const double icell[3][3]) const;

    std::vector<vtkSmartPointer<vtkActor>> m_actors; ///< BZ 3D actor 목록.
    std::vector<vtkSmartPointer<vtkActor2D>> m_actors2D; ///< BZ label actor 목록.
    bool m_visible = false; ///< 전체 BZ plot visibility.
    double m_scaleFactor = 0.1; ///< reciprocal vector 길이 기준 scale.
};

} // namespace utilities::infrastructure
