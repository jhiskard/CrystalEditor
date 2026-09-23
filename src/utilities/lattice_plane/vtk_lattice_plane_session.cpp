/**
 * @file vtk_lattice_plane_session.cpp
 * @brief Renders crystallographic lattice plane polygons as VTK actors.
 */
#include "vtk_lattice_plane_session.h"

#include "../../config/log_config.h"
#include "../../viewer/infrastructure/vtk_scene_gateway.h"

#include <vtkActor.h>
#include <vtkArrowSource.h>
#include <vtkCellArray.h>
#include <vtkLineSource.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkType.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace {

constexpr double kMatrixEpsilon = 1e-8;
constexpr double kVectorEpsilon = 1e-8;
constexpr double kPi = 3.14159265358979323846;

bool MatricesEqual(const float a[3][3], const float b[3][3]) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (std::abs(static_cast<double>(a[i][j]) - static_cast<double>(b[i][j])) >
                kMatrixEpsilon) {
                return false;
            }
        }
    }
    return true;
}

double Dot3(const double a[3], const double b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

double Length3(const double value[3]) {
    return std::sqrt(Dot3(value, value));
}

bool Normalize3(double value[3]) {
    const double length = Length3(value);
    if (length <= kVectorEpsilon) {
        return false;
    }
    value[0] /= length;
    value[1] /= length;
    value[2] /= length;
    return true;
}

utilities::lattice_plane::LatticePlanePoint MakeAxisPoint(int axis, double coordinate) {
    utilities::lattice_plane::LatticePlanePoint point;
    switch (axis) {
    case 0:
        point.u = coordinate;
        break;
    case 1:
        point.v = coordinate;
        break;
    default:
        point.w = coordinate;
        break;
    }
    return point;
}

} // namespace

namespace utilities::lattice_plane {

VtkLatticePlaneSession::VtkLatticePlaneSession(
    viewer::infrastructure::IVtkSceneGateway& sceneGateway)
    : m_sceneGateway(sceneGateway) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            m_cellMatrix[i][j] = (i == j) ? 1.0f : 0.0f;
        }
    }
}

VtkLatticePlaneSession::~VtkLatticePlaneSession() {
    Clear();
}

void VtkLatticePlaneSession::SetCellMatrix(const float matrix[3][3]) {
    if (matrix == nullptr) {
        ClearCell();
        return;
    }

    const bool changed = !m_hasCell || !MatricesEqual(m_cellMatrix, matrix);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            m_cellMatrix[i][j] = matrix[i][j];
        }
    }
    m_hasCell = true;

    if (changed) {
        UpdateActors();
    }
}

void VtkLatticePlaneSession::ClearCell() {
    const bool hadCell = m_hasCell;
    const bool hadActors =
        (m_planeActor.GetPointer() != nullptr) ||
        !m_vectorActors.empty() ||
        !m_tickActors.empty();
    m_hasCell = false;
    RemovePlaneActor();
    ClearCrystalVectorActors();
    if (hadCell || hadActors) {
        m_sceneGateway.RequestRender();
    }
}

void VtkLatticePlaneSession::SetSettings(const LatticePlaneSettings& settings) {
    m_settings = SanitizeLatticePlaneSettings(settings);
    UpdateActors();
}

void VtkLatticePlaneSession::SetVisible(bool visible) {
    if (m_settings.visible == visible) {
        return;
    }
    m_settings.visible = visible;
    UpdateActors();
}

void VtkLatticePlaneSession::SetSuppressed(bool suppressed) {
    if (m_suppressed == suppressed) {
        return;
    }
    m_suppressed = suppressed;
    UpdateActors();
}

void VtkLatticePlaneSession::Clear() {
    const bool removedPlane = RemovePlaneActor();
    const bool removedVectors = ClearCrystalVectorActors();
    if (removedPlane || removedVectors) {
        m_sceneGateway.RequestRender();
    }
}

void VtkLatticePlaneSession::UpdateActors() {
    RemovePlaneActor();
    ClearCrystalVectorActors();

    if (!m_hasCell || m_suppressed) {
        m_sceneGateway.RequestRender();
        return;
    }

    UpdatePlaneActor();
    UpdateCrystalVectorActors();
    m_sceneGateway.RequestRender();
}

void VtkLatticePlaneSession::UpdatePlaneActor() {
    if (!m_settings.visible) {
        return;
    }

    const auto geometry = BuildLatticePlaneGeometry(m_settings);
    if (geometry.vertices.size() < 3) {
        SPDLOG_DEBUG(
            "Lattice plane geometry is degenerate for hkl=({},{},{})",
            m_settings.h,
            m_settings.k,
            m_settings.l);
        return;
    }

    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    for (const auto& fractional : geometry.vertices) {
        double cartesian[3] = {0.0, 0.0, 0.0};
        FractionalToCartesian(fractional, cartesian);
        points->InsertNextPoint(cartesian);
    }

    vtkSmartPointer<vtkCellArray> polygons = vtkSmartPointer<vtkCellArray>::New();
    for (vtkIdType i = 1; i + 1 < static_cast<vtkIdType>(geometry.vertices.size()); ++i) {
        vtkIdType triangle[3] = {0, i, i + 1};
        polygons->InsertNextCell(3, triangle);
    }

    vtkSmartPointer<vtkPolyData> polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetPolys(polygons);

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);

    m_planeActor = vtkSmartPointer<vtkActor>::New();
    m_planeActor->SetMapper(mapper);
    m_planeActor->SetPickable(false);

    vtkProperty* property = m_planeActor->GetProperty();
    if (property != nullptr) {
        property->SetColor(m_settings.color[0], m_settings.color[1], m_settings.color[2]);
        property->SetOpacity(m_settings.opacity);
        property->SetAmbient(0.35);
        property->SetDiffuse(0.65);
        property->SetSpecular(0.05);
        property->BackfaceCullingOff();
    }

    m_sceneGateway.AddActor(m_planeActor, false);
}

bool VtkLatticePlaneSession::RemovePlaneActor() {
    if (m_planeActor) {
        m_sceneGateway.RemoveActor(m_planeActor);
        m_planeActor = nullptr;
        return true;
    }
    return false;
}

bool VtkLatticePlaneSession::ClearCrystalVectorActors() {
    bool removed = false;
    for (auto& actor : m_vectorActors) {
        if (actor) {
            m_sceneGateway.RemoveActor(actor);
            removed = true;
        }
    }
    for (auto& actor : m_tickActors) {
        if (actor) {
            m_sceneGateway.RemoveActor(actor);
            removed = true;
        }
    }
    m_vectorActors.clear();
    m_tickActors.clear();
    return removed;
}

void VtkLatticePlaneSession::UpdateCrystalVectorActors() {
    if (!m_settings.showCrystalVectors ||
        !IsValidMillerIndices(m_settings.h, m_settings.k, m_settings.l)) {
        return;
    }

    std::array<double, 3> axisLengths = {2.0, 2.0, 2.0};
    if (m_settings.type == LatticePlaneType::Abc &&
        IsAbcPlaneTypeAllowed(m_settings.h, m_settings.k, m_settings.l)) {
        axisLengths = {0.0, 0.0, 0.0};
        const std::array<int, 3> indices = {m_settings.h, m_settings.k, m_settings.l};
        const double offset = std::max(0.0, 1.0 + static_cast<double>(m_settings.distanceFromOrigin));
        for (int axis = 0; axis < 3; ++axis) {
            if (indices[axis] == 0) {
                axisLengths[axis] = 1.0;
            } else {
                axisLengths[axis] = offset / static_cast<double>(indices[axis]);
            }
        }
    }

    constexpr double kAxisColors[3][3] = {
        {0.9, 0.15, 0.12},
        {0.1, 0.65, 0.2},
        {0.12, 0.25, 0.95}
    };

    const double referenceLength = CalculateAverageCellVectorLength();
    const double shaftRadius = std::max(referenceLength * 0.01, 1e-4);
    const double tickHalfLength = std::max(referenceLength * 0.05, 5e-4);

    const double origin[3] = {0.0, 0.0, 0.0};
    for (int axis = 0; axis < 3; ++axis) {
        const double fractionalLength = std::max(0.0, axisLengths[axis]);
        if (fractionalLength <= kVectorEpsilon ||
            CalculateCellVectorLength(axis) <= kVectorEpsilon) {
            continue;
        }

        double end[3] = {0.0, 0.0, 0.0};
        FractionalToCartesian(MakeAxisPoint(axis, fractionalLength), end);
        auto vectorActor = CreateArrowActor(origin, end, kAxisColors[axis], shaftRadius);
        if (vectorActor) {
            m_sceneGateway.AddActor(vectorActor, false);
            m_vectorActors.push_back(vectorActor);
        }

        double tickDirection[3] = {0.0, 0.0, 0.0};
        if (!CalculateTickDirection(axis, tickDirection)) {
            continue;
        }

        const int tickCount = static_cast<int>(std::floor(fractionalLength + kVectorEpsilon));
        for (int tick = 1; tick <= tickCount; ++tick) {
            double tickCenter[3] = {0.0, 0.0, 0.0};
            FractionalToCartesian(MakeAxisPoint(axis, static_cast<double>(tick)), tickCenter);

            double tickStart[3] = {
                tickCenter[0] - tickDirection[0] * tickHalfLength,
                tickCenter[1] - tickDirection[1] * tickHalfLength,
                tickCenter[2] - tickDirection[2] * tickHalfLength
            };
            double tickEnd[3] = {
                tickCenter[0] + tickDirection[0] * tickHalfLength,
                tickCenter[1] + tickDirection[1] * tickHalfLength,
                tickCenter[2] + tickDirection[2] * tickHalfLength
            };

            auto tickActor = CreateLineActor(tickStart, tickEnd, kAxisColors[axis], 2.0);
            if (tickActor) {
                m_sceneGateway.AddActor(tickActor, false);
                m_tickActors.push_back(tickActor);
            }
        }
    }
}

vtkSmartPointer<vtkActor> VtkLatticePlaneSession::CreateArrowActor(
    const double start[3],
    const double end[3],
    const double color[3],
    double shaftRadius) const {
    double direction[3] = {
        end[0] - start[0],
        end[1] - start[1],
        end[2] - start[2]
    };
    const double length = Length3(direction);
    vtkSmartPointer<vtkActor> actor;
    if (length <= kVectorEpsilon) {
        return actor;
    }

    vtkSmartPointer<vtkArrowSource> arrowSource = vtkSmartPointer<vtkArrowSource>::New();
    arrowSource->SetTipLength(0.12);
    arrowSource->SetTipRadius(shaftRadius * 3.0);
    arrowSource->SetShaftRadius(shaftRadius);
    arrowSource->SetShaftResolution(16);
    arrowSource->SetTipResolution(16);

    vtkSmartPointer<vtkTransform> transform = vtkSmartPointer<vtkTransform>::New();
    transform->Translate(start[0], start[1], start[2]);

    double normalizedDir[3] = {
        direction[0] / length,
        direction[1] / length,
        direction[2] / length
    };
    const double xAxis[3] = {1.0, 0.0, 0.0};
    double rotationAxis[3] = {
        xAxis[1] * normalizedDir[2] - xAxis[2] * normalizedDir[1],
        xAxis[2] * normalizedDir[0] - xAxis[0] * normalizedDir[2],
        xAxis[0] * normalizedDir[1] - xAxis[1] * normalizedDir[0]
    };
    const double rotationAxisLength = Length3(rotationAxis);
    const double dotProduct = std::clamp(Dot3(xAxis, normalizedDir), -1.0, 1.0);

    if (rotationAxisLength > kVectorEpsilon) {
        const double angle = std::acos(dotProduct) * 180.0 / kPi;
        transform->RotateWXYZ(
            angle,
            rotationAxis[0] / rotationAxisLength,
            rotationAxis[1] / rotationAxisLength,
            rotationAxis[2] / rotationAxisLength);
    } else if (dotProduct < 0.0) {
        transform->RotateY(180.0);
    }
    transform->Scale(length, 1.0, 1.0);

    vtkSmartPointer<vtkTransformPolyDataFilter> transformFilter =
        vtkSmartPointer<vtkTransformPolyDataFilter>::New();
    transformFilter->SetInputConnection(arrowSource->GetOutputPort());
    transformFilter->SetTransform(transform);
    transformFilter->Update();

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(transformFilter->GetOutputPort());

    actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    actor->GetProperty()->SetColor(color[0], color[1], color[2]);
    actor->GetProperty()->SetAmbient(0.3);
    actor->GetProperty()->SetDiffuse(0.7);
    return actor;
}

vtkSmartPointer<vtkActor> VtkLatticePlaneSession::CreateLineActor(
    const double start[3],
    const double end[3],
    const double color[3],
    double lineWidth) const {
    double direction[3] = {
        end[0] - start[0],
        end[1] - start[1],
        end[2] - start[2]
    };
    vtkSmartPointer<vtkActor> actor;
    if (Length3(direction) <= kVectorEpsilon) {
        return actor;
    }

    vtkSmartPointer<vtkLineSource> lineSource = vtkSmartPointer<vtkLineSource>::New();
    lineSource->SetPoint1(start);
    lineSource->SetPoint2(end);

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(lineSource->GetOutputPort());

    actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    actor->GetProperty()->SetColor(color[0], color[1], color[2]);
    actor->GetProperty()->SetLineWidth(lineWidth);
    return actor;
}

double VtkLatticePlaneSession::CalculateAverageCellVectorLength() const {
    double total = 0.0;
    int count = 0;
    for (int axis = 0; axis < 3; ++axis) {
        const double length = CalculateCellVectorLength(axis);
        if (length > kVectorEpsilon) {
            total += length;
            ++count;
        }
    }
    return count > 0 ? total / static_cast<double>(count) : 1.0;
}

double VtkLatticePlaneSession::CalculateCellVectorLength(int axis) const {
    if (axis < 0 || axis > 2) {
        return 0.0;
    }
    const double vector[3] = {
        static_cast<double>(m_cellMatrix[axis][0]),
        static_cast<double>(m_cellMatrix[axis][1]),
        static_cast<double>(m_cellMatrix[axis][2])
    };
    return Length3(vector);
}

bool VtkLatticePlaneSession::CalculateTickDirection(int axis, double direction[3]) const {
    if (axis < 0 || axis > 2) {
        return false;
    }

    double axisDirection[3] = {
        static_cast<double>(m_cellMatrix[axis][0]),
        static_cast<double>(m_cellMatrix[axis][1]),
        static_cast<double>(m_cellMatrix[axis][2])
    };
    if (!Normalize3(axisDirection)) {
        return false;
    }

    for (int offset = 1; offset <= 3; ++offset) {
        const int candidateAxis = (axis + offset) % 3;
        double candidate[3] = {
            static_cast<double>(m_cellMatrix[candidateAxis][0]),
            static_cast<double>(m_cellMatrix[candidateAxis][1]),
            static_cast<double>(m_cellMatrix[candidateAxis][2])
        };
        const double projection = Dot3(candidate, axisDirection);
        direction[0] = candidate[0] - projection * axisDirection[0];
        direction[1] = candidate[1] - projection * axisDirection[1];
        direction[2] = candidate[2] - projection * axisDirection[2];
        if (Normalize3(direction)) {
            return true;
        }
    }

    constexpr double fallbackDirections[3][3] = {
        {1.0, 0.0, 0.0},
        {0.0, 1.0, 0.0},
        {0.0, 0.0, 1.0}
    };
    for (const auto& fallback : fallbackDirections) {
        const double projection = Dot3(fallback, axisDirection);
        direction[0] = fallback[0] - projection * axisDirection[0];
        direction[1] = fallback[1] - projection * axisDirection[1];
        direction[2] = fallback[2] - projection * axisDirection[2];
        if (Normalize3(direction)) {
            return true;
        }
    }

    return false;
}

void VtkLatticePlaneSession::FractionalToCartesian(
    const LatticePlanePoint& fractional,
    double cartesian[3]) const {
    cartesian[0] =
        fractional.u * static_cast<double>(m_cellMatrix[0][0]) +
        fractional.v * static_cast<double>(m_cellMatrix[1][0]) +
        fractional.w * static_cast<double>(m_cellMatrix[2][0]);
    cartesian[1] =
        fractional.u * static_cast<double>(m_cellMatrix[0][1]) +
        fractional.v * static_cast<double>(m_cellMatrix[1][1]) +
        fractional.w * static_cast<double>(m_cellMatrix[2][1]);
    cartesian[2] =
        fractional.u * static_cast<double>(m_cellMatrix[0][2]) +
        fractional.v * static_cast<double>(m_cellMatrix[1][2]) +
        fractional.w * static_cast<double>(m_cellMatrix[2][2]);
}

} // namespace utilities::lattice_plane
