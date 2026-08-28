/**
 * @file vtk_measurement_actor_factory.cpp
 * @brief Measurement overlay용 VTK actor 생성 factory를 구현한다.
 */
#include "vtk_measurement_actor_factory.h"

#include <algorithm>
#include <cmath>

#include <vtkActor.h>
#include <vtkActor2D.h>
#include <vtkArcSource.h>
#include <vtkCellArray.h>
#include <vtkCoordinate.h>
#include <vtkLine.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyLine.h>
#include <vtkProperty.h>
#include <vtkSmartPointer.h>
#include <vtkSphereSource.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>

namespace measurement::infrastructure {
namespace {

/**
 * @brief measurement pick 순서에 대응하는 기존 overlay 색상을 반환한다.
 */
std::array<double, 3> MeasurementOrderColor(size_t order) {
    switch (order) {
    case 1:
        return { 1.0, 0.92, 0.16 };
    case 2:
        return { 0.2, 0.95, 1.0 };
    case 3:
        return { 1.0, 0.35, 0.85 };
    default:
        return { 0.65, 1.0, 0.4 };
    }
}

/**
 * @brief style index를 반복 palette 색상으로 변환한다.
 */
std::array<double, 3> MeasurementStyleColor(size_t styleIndex) {
    constexpr size_t kPaletteSize = 4;
    return MeasurementOrderColor((styleIndex % kPaletteSize) + 1);
}

/**
 * @brief world radius를 selection marker text size 범위로 변환한다.
 */
int PlusTextFontSizeFromRadius(double radiusWorld) {
    const int raw = static_cast<int>(std::lround(radiusWorld * 36.0));
    return std::clamp(raw, 18, 72);
}

} // namespace

vtkSmartPointer<vtkActor> VtkMeasurementActorFactory::CreateLineActor(
    const float lhs[3],
    const float rhs[3]) {
    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    const vtkIdType id0 = points->InsertNextPoint(lhs[0], lhs[1], lhs[2]);
    const vtkIdType id1 = points->InsertNextPoint(rhs[0], rhs[1], rhs[2]);

    vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
    line->GetPointIds()->SetId(0, id0);
    line->GetPointIds()->SetId(1, id1);

    vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();
    lines->InsertNextCell(line);

    vtkSmartPointer<vtkPolyData> polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetLines(lines);

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    actor->GetProperty()->SetColor(0.1, 0.1, 0.1);
    actor->GetProperty()->SetLineWidth(2.0);
    return actor;
}

vtkSmartPointer<vtkActor> VtkMeasurementActorFactory::CreateSegmentedDistanceLineActor(
    const float lhs[3],
    const float rhs[3]) {
    constexpr int kSegmentCount = 20;
    constexpr double kVisibleRatio = 0.55;

    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();

    const double vx = static_cast<double>(rhs[0]) - static_cast<double>(lhs[0]);
    const double vy = static_cast<double>(rhs[1]) - static_cast<double>(lhs[1]);
    const double vz = static_cast<double>(rhs[2]) - static_cast<double>(lhs[2]);

    for (int i = 0; i < kSegmentCount; ++i) {
        const double t0 = static_cast<double>(i) / static_cast<double>(kSegmentCount);
        const double t1 = std::min(
            1.0,
            (static_cast<double>(i) + kVisibleRatio) / static_cast<double>(kSegmentCount));
        if (t1 <= t0) {
            continue;
        }

        const double p0[3] = {
            static_cast<double>(lhs[0]) + vx * t0,
            static_cast<double>(lhs[1]) + vy * t0,
            static_cast<double>(lhs[2]) + vz * t0
        };
        const double p1[3] = {
            static_cast<double>(lhs[0]) + vx * t1,
            static_cast<double>(lhs[1]) + vy * t1,
            static_cast<double>(lhs[2]) + vz * t1
        };

        const vtkIdType id0 = points->InsertNextPoint(p0);
        const vtkIdType id1 = points->InsertNextPoint(p1);

        vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
        line->GetPointIds()->SetId(0, id0);
        line->GetPointIds()->SetId(1, id1);
        lines->InsertNextCell(line);
    }

    vtkSmartPointer<vtkPolyData> polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetLines(lines);

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    actor->GetProperty()->SetColor(0.1, 0.1, 0.1);
    actor->GetProperty()->SetLineWidth(2.0);

    return actor;
}

vtkSmartPointer<vtkActor> VtkMeasurementActorFactory::CreateAngleArcActor(
    const domain::Vec3& start,
    const domain::Vec3& end,
    const domain::Vec3& center) {
    vtkSmartPointer<vtkArcSource> source = vtkSmartPointer<vtkArcSource>::New();
    source->SetPoint1(start[0], start[1], start[2]);
    source->SetPoint2(end[0], end[1], end[2]);
    source->SetCenter(center[0], center[1], center[2]);
    source->SetResolution(64);
    source->Update();

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(source->GetOutputPort());

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    actor->GetProperty()->SetColor(0.1, 0.1, 0.1);
    actor->GetProperty()->SetLineWidth(2.0);
    return actor;
}

vtkSmartPointer<vtkActor2D> VtkMeasurementActorFactory::CreateValueTextActor(
    const std::string& text,
    const domain::Vec3& worldPosition) {
    vtkSmartPointer<vtkTextActor> actor = vtkSmartPointer<vtkTextActor>::New();
    actor->SetInput(text.c_str());

    vtkTextProperty* property = actor->GetTextProperty();
    if (property) {
        property->SetFontSize(kValueBaseFontSize);
        property->SetColor(0.0, 0.0, 0.0);
        property->SetBackgroundColor(1.0, 1.0, 1.0);
        property->SetBackgroundOpacity(0.7);
        property->SetFrame(true);
        property->SetFrameColor(0.0, 0.0, 0.0);
        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();
    }

    vtkCoordinate* coord = actor->GetPositionCoordinate();
    coord->SetCoordinateSystemToWorld();
    coord->SetValue(worldPosition[0], worldPosition[1], worldPosition[2]);
    actor->SetPickable(false);

    return actor;
}

vtkSmartPointer<vtkActor2D> VtkMeasurementActorFactory::CreateDistanceTextActor(
    const std::string& text,
    const float lhs[3],
    const float rhs[3]) {
    const domain::Vec3 midpoint = {
        (static_cast<double>(lhs[0]) + static_cast<double>(rhs[0])) * 0.5,
        (static_cast<double>(lhs[1]) + static_cast<double>(rhs[1])) * 0.5,
        (static_cast<double>(lhs[2]) + static_cast<double>(rhs[2])) * 0.5
    };
    return CreateValueTextActor(text, midpoint);
}

vtkSmartPointer<vtkActor> VtkMeasurementActorFactory::CreateDihedralHelperPlaneActor(
    const std::array<domain::Vec3, 4>& quad) {
    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    points->SetNumberOfPoints(4);
    for (vtkIdType i = 0; i < 4; ++i) {
        points->SetPoint(i, quad[static_cast<size_t>(i)].data());
    }

    vtkSmartPointer<vtkCellArray> polys = vtkSmartPointer<vtkCellArray>::New();
    vtkIdType quadCell[4] = { 0, 1, 2, 3 };
    polys->InsertNextCell(4, quadCell);

    vtkSmartPointer<vtkPolyData> polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetPolys(polys);

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    vtkProperty* property = actor->GetProperty();
    if (property) {
        property->SetColor(0.2, 0.2, 0.2);
        property->SetOpacity(0.2);
        property->SetRepresentationToSurface();
        property->SetEdgeVisibility(false);
    }
    return actor;
}

vtkSmartPointer<vtkActor> VtkMeasurementActorFactory::CreateDihedralHelperArcActor(
    const std::vector<domain::Vec3>& arcPoints) {
    if (arcPoints.size() < 2) {
        return nullptr;
    }

    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    points->SetNumberOfPoints(static_cast<vtkIdType>(arcPoints.size()));
    for (vtkIdType i = 0; i < static_cast<vtkIdType>(arcPoints.size()); ++i) {
        points->SetPoint(i, arcPoints[static_cast<size_t>(i)].data());
    }

    vtkSmartPointer<vtkPolyLine> polyLine = vtkSmartPointer<vtkPolyLine>::New();
    polyLine->GetPointIds()->SetNumberOfIds(static_cast<vtkIdType>(arcPoints.size()));
    for (vtkIdType i = 0; i < static_cast<vtkIdType>(arcPoints.size()); ++i) {
        polyLine->GetPointIds()->SetId(i, i);
    }

    vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();
    lines->InsertNextCell(polyLine);

    vtkSmartPointer<vtkPolyData> polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetLines(lines);

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(polyData);

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    vtkProperty* property = actor->GetProperty();
    if (property) {
        property->SetColor(0.1, 0.1, 0.1);
        property->SetLineWidth(2.0);
    }
    return actor;
}

vtkSmartPointer<vtkActor2D> VtkMeasurementActorFactory::CreatePlusTextActor(
    const domain::Vec3& worldPosition,
    double radiusWorld,
    const std::array<double, 3>& color) {
    vtkSmartPointer<vtkTextActor> actor = vtkSmartPointer<vtkTextActor>::New();
    actor->SetInput("+");

    vtkTextProperty* property = actor->GetTextProperty();
    if (property) {
        property->SetFontSize(PlusTextFontSizeFromRadius(std::max(0.01, radiusWorld)));
        property->SetBold(true);
        property->SetColor(color[0], color[1], color[2]);
        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();
        property->SetBackgroundOpacity(0.0);
        property->SetFrame(false);
        property->SetShadow(false);
    }

    vtkCoordinate* coord = actor->GetPositionCoordinate();
    coord->SetCoordinateSystemToWorld();
    coord->SetValue(worldPosition[0], worldPosition[1], worldPosition[2]);
    actor->SetPickable(false);
    return actor;
}

vtkSmartPointer<vtkActor2D> VtkMeasurementActorFactory::CreateCircleTextActor(
    const domain::Vec3& worldPosition,
    double radiusWorld,
    const std::array<double, 3>& color,
    double opacity) {
    vtkSmartPointer<vtkTextActor> actor = vtkSmartPointer<vtkTextActor>::New();
    actor->SetInput("○");

    vtkTextProperty* property = actor->GetTextProperty();
    if (property) {
        const int plusFontSize = PlusTextFontSizeFromRadius(std::max(0.01, radiusWorld));
        property->SetFontSize(static_cast<int>(std::lround(static_cast<double>(plusFontSize) * 1.45)));
        property->SetBold(true);
        property->SetColor(color[0], color[1], color[2]);
        property->SetOpacity(opacity);
        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();
        property->SetBackgroundOpacity(0.0);
        property->SetFrame(false);
        property->SetShadow(false);
    }

    vtkCoordinate* coord = actor->GetPositionCoordinate();
    coord->SetCoordinateSystemToWorld();
    coord->SetValue(worldPosition[0], worldPosition[1], worldPosition[2]);
    actor->SetPickable(false);
    return actor;
}

vtkSmartPointer<vtkActor> VtkMeasurementActorFactory::CreatePickShellActor(
    const atoms::domain::AtomInfo& atom,
    size_t order) {
    vtkSmartPointer<vtkSphereSource> source = vtkSmartPointer<vtkSphereSource>::New();
    const double renderedRadius = RenderedSelectionSphereRadius(atom);
    source->SetRadius(renderedRadius);
    source->SetThetaResolution(24);
    source->SetPhiResolution(24);
    source->SetCenter(atom.position[0], atom.position[1], atom.position[2]);
    source->Update();

    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(source->GetOutputPort());

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->SetPickable(false);
    vtkProperty* property = actor->GetProperty();
    if (property) {
        const auto color = MeasurementStyleColor(order > 0 ? (order - 1) : 0);
        property->SetColor(color[0], color[1], color[2]);
        property->SetRepresentationToWireframe();
        property->SetLineWidth(2.0);
        property->SetAmbient(1.0);
        property->SetDiffuse(0.0);
        property->SetSpecular(0.0);
    }
    return actor;
}

vtkSmartPointer<vtkActor2D> VtkMeasurementActorFactory::CreateOrderTextActor(
    const atoms::domain::AtomInfo& atom,
    size_t order) {
    vtkSmartPointer<vtkTextActor> actor = vtkSmartPointer<vtkTextActor>::New();
    const std::string text = "#" + std::to_string(order);
    actor->SetInput(text.c_str());

    vtkTextProperty* property = actor->GetTextProperty();
    if (property) {
        const auto color = MeasurementStyleColor(order > 0 ? (order - 1) : 0);
        property->SetFontSize(32);
        property->SetColor(color[0], color[1], color[2]);
        property->SetBackgroundColor(0.0, 0.0, 0.0);
        property->SetBackgroundOpacity(0.45);
        property->SetFrame(true);
        property->SetFrameColor(color[0], color[1], color[2]);
        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();
    }

    vtkCoordinate* coord = actor->GetPositionCoordinate();
    coord->SetCoordinateSystemToWorld();
    const double renderedRadius = RenderedSelectionSphereRadius(atom);
    coord->SetValue(
        atom.position[0],
        atom.position[1],
        atom.position[2] + std::max(0.02, renderedRadius * 1.25));
    actor->SetPickable(false);
    return actor;
}

double VtkMeasurementActorFactory::RenderedSelectionSphereRadius(
    const atoms::domain::AtomInfo& atom) {
    return std::max(0.01, static_cast<double>(atom.radius) * 0.5 + 0.01);
}

int VtkMeasurementActorFactory::ScaledFontSize(int baseFontSize, float scale) {
    const int scaled = static_cast<int>(
        std::lround(static_cast<double>(baseFontSize) * static_cast<double>(scale)));
    return std::clamp(scaled, 8, 144);
}

vtkTextProperty* VtkMeasurementActorFactory::TextPropertyFromActor2D(vtkActor2D* actor) {
    vtkTextActor* textActor = vtkTextActor::SafeDownCast(actor);
    if (!textActor) {
        return nullptr;
    }
    return textActor->GetTextProperty();
}

void VtkMeasurementActorFactory::ApplyLineStyleToActor(
    vtkActor* actor,
    const std::array<float, 3>& color,
    float lineWidth) {
    if (!actor) {
        return;
    }
    vtkProperty* property = actor->GetProperty();
    if (!property) {
        return;
    }
    property->SetColor(
        static_cast<double>(color[0]),
        static_cast<double>(color[1]),
        static_cast<double>(color[2]));
    property->SetLineWidth(static_cast<double>(lineWidth));
}

void VtkMeasurementActorFactory::ApplyTextScaleToActor(
    vtkActor2D* actor,
    float scale,
    int baseFontSize) {
    vtkTextProperty* property = TextPropertyFromActor2D(actor);
    if (!property) {
        return;
    }
    property->SetFontSize(ScaledFontSize(baseFontSize, scale));
}

std::array<double, 3> VtkMeasurementActorFactory::ToDoubleColor(
    const std::array<float, 3>& color) {
    return {
        static_cast<double>(color[0]),
        static_cast<double>(color[1]),
        static_cast<double>(color[2])
    };
}

} // namespace measurement::infrastructure
