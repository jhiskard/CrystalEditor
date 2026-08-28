/**
 * @file vtk_brillouin_zone_plot_session.cpp
 * @brief Brillouin Zone VTK actor lifecycle session을 구현한다.
 */
#include "vtk_brillouin_zone_plot_session.h"

#include "../domain/special_points.h"
#include "../../config/log_config.h"
#include "../../viewer/infrastructure/vtk_scene_gateway_factory.h"

#include <vtkActor.h>
#include <vtkActor2D.h>
#include <vtkArrowSource.h>
#include <vtkCellArray.h>
#include <vtkCoordinate.h>
#include <vtkGlyph3D.h>
#include <vtkIdList.h>
#include <vtkLineSource.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyLine.h>
#include <vtkProperty.h>
#include <vtkSphereSource.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>

#include <algorithm>
#include <cmath>

namespace utilities::infrastructure {
namespace {

viewer::infrastructure::IVtkSceneGateway& SceneGateway() {
    return viewer::infrastructure::DefaultVtkSceneGateway();
}

} // namespace

void VtkBrillouinZonePlotSession::CreateComplete(
    const utilities::brillouin_zone::BZVerticesResult& bzData,
    const utilities::brillouin_zone::BrillouinZoneCellInfo& cellInfo,
    const std::string& pathInput,
    int npoints,
    bool showVectors,
    bool showLabels) {
    Clear();

    if (!bzData.success || bzData.facets.empty()) {
        SPDLOG_WARN("Invalid BZ data, cannot create complete BZ plot");
        return;
    }

    m_scaleFactor = CalculateMaxReciprocalVectorLength(cellInfo.reciprocalCell);
    if (m_scaleFactor < 1e-10) {
        SPDLOG_ERROR("Invalid reciprocal lattice vectors");
        return;
    }

    for (const auto& facet : bzData.facets) {
        const size_t count = facet.vertices.size();
        if (count == 0) {
            continue;
        }
        for (size_t i = 0; i < count; ++i) {
            const auto& v1 = facet.vertices[i];
            const auto& v2 = facet.vertices[(i + 1) % count];
            auto lineSource = vtkSmartPointer<vtkLineSource>::New();
            lineSource->SetPoint1(v1[0], v1[1], v1[2]);
            lineSource->SetPoint2(v2[0], v2[1], v2[2]);
            lineSource->Update();

            auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
            mapper->SetInputConnection(lineSource->GetOutputPort());

            auto actor = vtkSmartPointer<vtkActor>::New();
            actor->SetMapper(mapper);
            actor->GetProperty()->SetColor(0.0, 0.0, 0.0);
            actor->GetProperty()->SetLineWidth(3.0);

            SceneGateway().AddActor(actor);
            m_actors.push_back(actor);
        }
    }

    if (showVectors) {
        RenderReciprocalVectors(cellInfo.reciprocalCell);
    }

    if (!pathInput.empty() && npoints > 0) {
        auto pathSegments = utilities::brillouin_zone::PathParser::parse(pathInput);
        if (!pathSegments.empty()) {
            const std::string latticeType =
                utilities::brillouin_zone::SpecialPointsDatabase::detectLatticeType(cellInfo.cell);
            const auto specialPointsFrac =
                utilities::brillouin_zone::SpecialPointsDatabase::getSpecialPoints(latticeType);

            std::map<std::string, std::array<double, 3>> specialPointsCart;
            for (const auto& [label, fracCoord] : specialPointsFrac) {
                specialPointsCart[label] =
                    utilities::brillouin_zone::SpecialPointsDatabase::fractionalToCartesian(
                        fracCoord,
                        cellInfo.reciprocalCell);
            }

            auto kpoints = utilities::brillouin_zone::KpointsInterpolator::generateKpoints(
                pathSegments,
                specialPointsCart,
                npoints);
            if (!kpoints.empty()) {
                RenderBandpath(kpoints);
                RenderKpoints(kpoints, 0.02 * m_scaleFactor);
            }

            if (showLabels) {
                std::map<std::string, std::array<double, 3>> labelsToShow;
                for (const auto& segment : pathSegments) {
                    for (const auto& label : segment) {
                        auto it = specialPointsCart.find(label);
                        if (it != specialPointsCart.end()) {
                            labelsToShow[label] = it->second;
                        }
                    }
                }
                RenderSpecialPointLabels(labelsToShow);
            }
        }
    }

    m_visible = true;
    SPDLOG_INFO("Complete BZ Plot created with {} actors", m_actors.size());
}

void VtkBrillouinZonePlotSession::Clear() {
    for (auto& actor : m_actors) {
        if (actor) {
            SceneGateway().RemoveActor(actor);
        }
    }
    for (auto& actor : m_actors2D) {
        if (actor) {
            SceneGateway().RemoveActor2D(actor);
        }
    }
    m_actors.clear();
    m_actors2D.clear();
    m_visible = false;
}

void VtkBrillouinZonePlotSession::SetVisible(bool visible) {
    if (m_visible == visible) {
        return;
    }
    for (auto& actor : m_actors) {
        if (actor) {
            actor->SetVisibility(visible ? 1 : 0);
        }
    }
    for (auto& actor : m_actors2D) {
        if (actor) {
            actor->SetVisibility(visible ? 1 : 0);
        }
    }
    m_visible = visible;
}

void VtkBrillouinZonePlotSession::RenderReciprocalVectors(const double icell[3][3]) {
    const double origin[3] = {0.0, 0.0, 0.0};
    const double black[3] = {0.0, 0.0, 0.0};
    const char* labels[3] = {"b1", "b2", "b3"};

    for (int i = 0; i < 3; ++i) {
        const double end[3] = {icell[i][0], icell[i][1], icell[i][2]};
        auto arrowActor = CreateArrowActor(origin, end, black, 0.5 * m_scaleFactor, 0.01 * m_scaleFactor);
        SceneGateway().AddActor(arrowActor);
        m_actors.push_back(arrowActor);

        const double labelPos[3] = {end[0] * 1.01, end[1] * 1.01, end[2] * 1.01};
        auto labelActor = CreateTextActor2D(labels[i], labelPos, 64, black);
        SceneGateway().AddActor2D(labelActor, false);
        m_actors2D.push_back(labelActor);
    }
}

void VtkBrillouinZonePlotSession::RenderBandpath(
    const std::vector<std::array<double, 3>>& kpoints) {
    if (kpoints.size() < 2) {
        return;
    }

    auto points = vtkSmartPointer<vtkPoints>::New();
    for (const auto& kp : kpoints) {
        points->InsertNextPoint(kp[0], kp[1], kp[2]);
    }

    auto polyLine = vtkSmartPointer<vtkPolyLine>::New();
    polyLine->GetPointIds()->SetNumberOfIds(static_cast<vtkIdType>(kpoints.size()));
    for (size_t i = 0; i < kpoints.size(); ++i) {
        polyLine->GetPointIds()->SetId(
            static_cast<vtkIdType>(i),
            static_cast<vtkIdType>(i));
    }

    auto cells = vtkSmartPointer<vtkCellArray>::New();
    cells->InsertNextCell(polyLine);

    auto polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetLines(cells);

    auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);

    auto actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->GetProperty()->SetColor(1.0, 0.0, 0.0);
    actor->GetProperty()->SetLineWidth(5.0);

    SceneGateway().AddActor(actor);
    m_actors.push_back(actor);
}

void VtkBrillouinZonePlotSession::RenderKpoints(
    const std::vector<std::array<double, 3>>& kpoints,
    double radius) {
    if (kpoints.empty()) {
        return;
    }

    auto points = vtkSmartPointer<vtkPoints>::New();
    for (const auto& kp : kpoints) {
        points->InsertNextPoint(kp[0], kp[1], kp[2]);
    }

    auto pointsPolyData = vtkSmartPointer<vtkPolyData>::New();
    pointsPolyData->SetPoints(points);

    auto sphereSource = vtkSmartPointer<vtkSphereSource>::New();
    sphereSource->SetRadius(radius);
    sphereSource->SetThetaResolution(16);
    sphereSource->SetPhiResolution(16);

    auto glyph3D = vtkSmartPointer<vtkGlyph3D>::New();
    glyph3D->SetInputData(pointsPolyData);
    glyph3D->SetSourceConnection(sphereSource->GetOutputPort());
    glyph3D->Update();

    auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(glyph3D->GetOutputPort());

    auto actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->GetProperty()->SetColor(1.0, 0.0, 0.0);

    SceneGateway().AddActor(actor);
    m_actors.push_back(actor);
}

void VtkBrillouinZonePlotSession::RenderSpecialPointLabels(
    const std::map<std::string, std::array<double, 3>>& specialPoints) {
    const double black[3] = {0.0, 0.0, 0.0};
    for (const auto& [name, position] : specialPoints) {
        const double labelPos[3] = {position[0] * 1.01, position[1] * 1.01, position[2] * 1.01};
        const std::string displayName = (name == "Gamma") ? "G" : name;
        auto labelActor = CreateTextActor2D(displayName, labelPos, 64, black);
        SceneGateway().AddActor2D(labelActor, false);
        m_actors2D.push_back(labelActor);
    }
}

vtkSmartPointer<vtkActor> VtkBrillouinZonePlotSession::CreateArrowActor(
    const double start[3],
    const double end[3],
    const double color[3],
    double tipLength,
    double shaftRadius) {
    // Phase 10 계약 보존: 기존 BZ arrow 비율은 유지하고 signature는 renderer 이전 계약과 맞춘다.
    (void)tipLength;

    const double direction[3] = {end[0] - start[0], end[1] - start[1], end[2] - start[2]};
    const double length =
        std::sqrt(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]);

    auto arrowSource = vtkSmartPointer<vtkArrowSource>::New();
    arrowSource->SetTipLength(0.1);
    arrowSource->SetTipRadius(shaftRadius * 3.0);
    arrowSource->SetShaftRadius(shaftRadius);
    arrowSource->SetShaftResolution(16);
    arrowSource->SetTipResolution(16);

    auto transform = vtkSmartPointer<vtkTransform>::New();
    transform->Translate(start[0], start[1], start[2]);
    if (length > 1e-6) {
        const double xAxis[3] = {1.0, 0.0, 0.0};
        const double normalizedDir[3] = {direction[0] / length, direction[1] / length, direction[2] / length};
        const double rotationAxis[3] = {
            xAxis[1] * normalizedDir[2] - xAxis[2] * normalizedDir[1],
            xAxis[2] * normalizedDir[0] - xAxis[0] * normalizedDir[2],
            xAxis[0] * normalizedDir[1] - xAxis[1] * normalizedDir[0]};
        const double rotationAxisLength =
            std::sqrt(rotationAxis[0] * rotationAxis[0] +
                      rotationAxis[1] * rotationAxis[1] +
                      rotationAxis[2] * rotationAxis[2]);
        const double dotProduct =
            xAxis[0] * normalizedDir[0] +
            xAxis[1] * normalizedDir[1] +
            xAxis[2] * normalizedDir[2];
        if (rotationAxisLength > 1e-6) {
            const double angle =
                std::acos(std::clamp(dotProduct, -1.0, 1.0)) * 180.0 / 3.14159265358979323846;
            transform->RotateWXYZ(
                angle,
                rotationAxis[0] / rotationAxisLength,
                rotationAxis[1] / rotationAxisLength,
                rotationAxis[2] / rotationAxisLength);
        } else if (dotProduct < 0.0) {
            transform->RotateY(180.0);
        }
        transform->Scale(length, 1.0, 1.0);
    }

    auto transformFilter = vtkSmartPointer<vtkTransformPolyDataFilter>::New();
    transformFilter->SetInputConnection(arrowSource->GetOutputPort());
    transformFilter->SetTransform(transform);
    transformFilter->Update();

    auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(transformFilter->GetOutputPort());

    auto actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->GetProperty()->SetColor(color[0], color[1], color[2]);
    return actor;
}

vtkSmartPointer<vtkActor2D> VtkBrillouinZonePlotSession::CreateTextActor2D(
    const std::string& text,
    const double position[3],
    int fontSize,
    const double color[3]) {
    auto actor = vtkSmartPointer<vtkTextActor>::New();
    actor->SetInput(text.c_str());

    vtkTextProperty* property = actor->GetTextProperty();
    if (property) {
        property->SetFontSize(fontSize * 1.5);
        property->SetColor(color[0], color[1], color[2]);
        property->SetBackgroundColor(1.0, 1.0, 1.0);
        property->SetBackgroundOpacity(0.7);
        property->SetFrame(true);
        property->SetFrameColor(0.0, 0.0, 0.0);
        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();
    }

    vtkCoordinate* coord = actor->GetPositionCoordinate();
    coord->SetCoordinateSystemToWorld();
    coord->SetValue(position[0], position[1], position[2]);
    return actor;
}

double VtkBrillouinZonePlotSession::CalculateMaxReciprocalVectorLength(const double icell[3][3]) const {
    double maxLength = 0.0;
    for (int i = 0; i < 3; ++i) {
        const double len =
            std::sqrt(icell[i][0] * icell[i][0] +
                      icell[i][1] * icell[i][1] +
                      icell[i][2] * icell[i][2]);
        maxLength = std::max(maxLength, len);
    }
    return maxLength;
}

} // namespace utilities::infrastructure
