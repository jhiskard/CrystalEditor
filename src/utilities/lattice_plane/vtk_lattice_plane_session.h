/**
 * @file vtk_lattice_plane_session.h
 * @brief VTK actor lifecycle owner for crystallographic lattice planes.
 */
#pragma once

#include "lattice_plane.h"

#include <vtkSmartPointer.h>

#include <vector>

class vtkActor;

namespace viewer::infrastructure {
class IVtkSceneGateway;
} // namespace viewer::infrastructure

namespace utilities::lattice_plane {

class VtkLatticePlaneSession {
public:
    explicit VtkLatticePlaneSession(viewer::infrastructure::IVtkSceneGateway& sceneGateway);
    ~VtkLatticePlaneSession();

    VtkLatticePlaneSession(const VtkLatticePlaneSession&) = delete;
    VtkLatticePlaneSession& operator=(const VtkLatticePlaneSession&) = delete;

    void SetCellMatrix(const float matrix[3][3]);
    void ClearCell();
    void SetSettings(const LatticePlaneSettings& settings);
    void SetVisible(bool visible);
    void SetSuppressed(bool suppressed);
    void Clear();

    const LatticePlaneSettings& Settings() const { return m_settings; }
    bool HasCell() const { return m_hasCell; }
    bool IsSuppressed() const { return m_suppressed; }

private:
    void UpdateActors();
    void UpdatePlaneActor();
    void UpdateCrystalVectorActors();
    bool RemovePlaneActor();
    bool ClearCrystalVectorActors();
    vtkSmartPointer<vtkActor> CreateArrowActor(
        const double start[3],
        const double end[3],
        const double color[3],
        double shaftRadius) const;
    vtkSmartPointer<vtkActor> CreateLineActor(
        const double start[3],
        const double end[3],
        const double color[3],
        double lineWidth) const;
    double CalculateAverageCellVectorLength() const;
    double CalculateCellVectorLength(int axis) const;
    bool CalculateTickDirection(int axis, double direction[3]) const;
    void FractionalToCartesian(const LatticePlanePoint& fractional, double cartesian[3]) const;

    viewer::infrastructure::IVtkSceneGateway& m_sceneGateway;
    float m_cellMatrix[3][3] = {};
    bool m_hasCell = false;
    bool m_suppressed = false;
    LatticePlaneSettings m_settings {};
    vtkSmartPointer<vtkActor> m_planeActor;
    std::vector<vtkSmartPointer<vtkActor>> m_vectorActors;
    std::vector<vtkSmartPointer<vtkActor>> m_tickActors;
};

} // namespace utilities::lattice_plane
