/**
 * @file vtk_measurement_overlay_session.cpp
 * @brief Measurement overlay actor 세션을 구현한다.
 */
#include "vtk_measurement_overlay_session.h"

#include "vtk_measurement_actor_factory.h"
#include "vtk_measurement_overlay_renderer.h"
#include "../../viewer/infrastructure/vtk_scene_gateway.h"

#include <algorithm>

#include <vtkActor.h>
#include <vtkActor2D.h>
#include <vtkProperty.h>
#include <vtkTextProperty.h>

namespace measurement::infrastructure {
namespace {

constexpr std::array<double, 3> kCenterCircleColor { 1.0, 0.0, 0.0 };
constexpr std::array<double, 3> kSelectedCircleColor { 0.55, 0.55, 0.55 };
constexpr double kCenterCircleOpacity = 0.4;
constexpr double kSelectedCircleOpacity = 0.35;

} // namespace

void VtkMeasurementOverlaySession::UpsertDistance(
    uint32_t id,
    const float lhs[3],
    const float rhs[3],
    const std::string& valueText) {
    RemoveDistance(id);

    DistanceActors actors;
    actors.lineActor = VtkMeasurementActorFactory::CreateSegmentedDistanceLineActor(lhs, rhs);
    actors.textActor = VtkMeasurementActorFactory::CreateDistanceTextActor(valueText, lhs, rhs);

    if (actors.lineActor) {
        VtkMeasurementOverlayRenderer::AddOverlayActor(actors.lineActor, false);
    }
    if (actors.textActor) {
        VtkMeasurementOverlayRenderer::AddScreenActor(
            actors.textActor,
            false,
            viewer::infrastructure::VtkSceneLayer::Overlay2D);
    }
    m_distances[id] = std::move(actors);
}

void VtkMeasurementOverlaySession::UpsertAngle(
    uint32_t id,
    const float point1[3],
    const float point2[3],
    const float point3[3],
    const domain::AngleMeasurementGeometry& geometry,
    const std::string& valueText) {
    RemoveAngle(id);

    AngleActors actors;
    actors.lineActor12 = VtkMeasurementActorFactory::CreateLineActor(point1, point2);
    actors.lineActor23 = VtkMeasurementActorFactory::CreateLineActor(point2, point3);
    actors.arcActor = VtkMeasurementActorFactory::CreateAngleArcActor(
        geometry.arcStart,
        geometry.arcEnd,
        geometry.arcCenter);
    actors.textActor = VtkMeasurementActorFactory::CreateValueTextActor(valueText, geometry.textPos);

    if (actors.lineActor12) {
        VtkMeasurementOverlayRenderer::AddOverlayActor(actors.lineActor12, false);
    }
    if (actors.lineActor23) {
        VtkMeasurementOverlayRenderer::AddOverlayActor(actors.lineActor23, false);
    }
    if (actors.arcActor) {
        VtkMeasurementOverlayRenderer::AddOverlayActor(actors.arcActor, false);
    }
    if (actors.textActor) {
        VtkMeasurementOverlayRenderer::AddScreenActor(
            actors.textActor,
            false,
            viewer::infrastructure::VtkSceneLayer::Overlay2D);
    }
    m_angles[id] = std::move(actors);
}

void VtkMeasurementOverlaySession::RebuildAngleArcAndText(
    uint32_t id,
    const domain::AngleMeasurementGeometry& geometry,
    const std::string& valueText) {
    auto it = m_angles.find(id);
    if (it == m_angles.end()) {
        return;
    }

    AngleActors& actors = it->second;
    if (actors.arcActor) {
        VtkMeasurementOverlayRenderer::RemoveOverlayActor(actors.arcActor);
    }
    if (actors.textActor) {
        VtkMeasurementOverlayRenderer::RemoveScreenActor(actors.textActor);
    }

    actors.arcActor = VtkMeasurementActorFactory::CreateAngleArcActor(
        geometry.arcStart,
        geometry.arcEnd,
        geometry.arcCenter);
    actors.textActor = VtkMeasurementActorFactory::CreateValueTextActor(valueText, geometry.textPos);

    if (actors.arcActor) {
        VtkMeasurementOverlayRenderer::AddOverlayActor(actors.arcActor, false);
    }
    if (actors.textActor) {
        VtkMeasurementOverlayRenderer::AddScreenActor(
            actors.textActor,
            false,
            viewer::infrastructure::VtkSceneLayer::Overlay2D);
    }
}

void VtkMeasurementOverlaySession::UpsertDihedral(
    uint32_t id,
    const float point1[3],
    const float point2[3],
    const float point3[3],
    const float point4[3],
    const domain::DihedralMeasurementGeometry& geometry,
    const std::string& valueText) {
    RemoveDihedral(id);

    DihedralActors actors;
    actors.lineActor12 = VtkMeasurementActorFactory::CreateLineActor(point1, point2);
    actors.lineActor23 = VtkMeasurementActorFactory::CreateLineActor(point2, point3);
    actors.lineActor34 = VtkMeasurementActorFactory::CreateLineActor(point3, point4);
    actors.helperPlaneActor1 = VtkMeasurementActorFactory::CreateDihedralHelperPlaneActor(
        geometry.helperPlaneQuadA);
    actors.helperPlaneActor2 = VtkMeasurementActorFactory::CreateDihedralHelperPlaneActor(
        geometry.helperPlaneQuadB);
    actors.helperArcActor = VtkMeasurementActorFactory::CreateDihedralHelperArcActor(
        geometry.helperArcPoints);
    actors.textActor = VtkMeasurementActorFactory::CreateValueTextActor(valueText, geometry.textPos);

    if (actors.lineActor12) {
        VtkMeasurementOverlayRenderer::AddOverlayActor(actors.lineActor12, false);
    }
    if (actors.lineActor23) {
        VtkMeasurementOverlayRenderer::AddOverlayActor(actors.lineActor23, false);
    }
    if (actors.lineActor34) {
        VtkMeasurementOverlayRenderer::AddOverlayActor(actors.lineActor34, false);
    }
    if (actors.helperPlaneActor1) {
        VtkMeasurementOverlayRenderer::AddSceneActor(actors.helperPlaneActor1, false);
    }
    if (actors.helperPlaneActor2) {
        VtkMeasurementOverlayRenderer::AddSceneActor(actors.helperPlaneActor2, false);
    }
    if (actors.helperArcActor) {
        VtkMeasurementOverlayRenderer::AddOverlayActor(actors.helperArcActor, false);
    }
    if (actors.textActor) {
        VtkMeasurementOverlayRenderer::AddScreenActor(
            actors.textActor,
            false,
            viewer::infrastructure::VtkSceneLayer::Overlay2D);
    }
    m_dihedrals[id] = std::move(actors);
}

void VtkMeasurementOverlaySession::UpsertCenter(
    const CenterMeasurementOverlaySpec& spec,
    const domain::CenterStyle& style) {
    RemoveCenter(spec.id);

    CenterActors actors;
    const std::array<double, 3> centerPlusColor =
        VtkMeasurementActorFactory::ToDoubleColor(style.centerPlusColor);
    const std::array<double, 3> selectedPlusColor =
        VtkMeasurementActorFactory::ToDoubleColor(style.selectedPlusColor);
    const domain::Vec3 centerTextPos = {
        spec.centerPos[0],
        spec.centerPos[1],
        spec.centerPos[2] - std::max(0.04, spec.markerRadius * 1.35)
    };

    actors.centerBackgroundCircleActor = VtkMeasurementActorFactory::CreateCircleTextActor(
        spec.centerPos,
        spec.markerRadius,
        kCenterCircleColor,
        kCenterCircleOpacity);
    actors.centerPlusTextActor = VtkMeasurementActorFactory::CreatePlusTextActor(
        spec.centerPos,
        spec.markerRadius,
        centerPlusColor);
    actors.centerCoordinateTextActor = VtkMeasurementActorFactory::CreateValueTextActor(
        spec.coordinateText,
        centerTextPos);

    if (auto* property = VtkMeasurementActorFactory::TextPropertyFromActor2D(
            actors.centerPlusTextActor)) {
        actors.centerPlusBaseFontSize = property->GetFontSize();
    }
    if (auto* property = VtkMeasurementActorFactory::TextPropertyFromActor2D(
            actors.centerCoordinateTextActor)) {
        actors.centerCoordinateBaseFontSize = property->GetFontSize();
    }

    for (const auto& marker : spec.selectedAtoms) {
        const domain::Vec3 atomPos = {
            static_cast<double>(marker.atom.position[0]),
            static_cast<double>(marker.atom.position[1]),
            static_cast<double>(marker.atom.position[2])
        };

        vtkSmartPointer<vtkActor2D> backgroundCircle =
            VtkMeasurementActorFactory::CreateCircleTextActor(
                atomPos,
                marker.markerRadius,
                kSelectedCircleColor,
                kSelectedCircleOpacity);
        if (backgroundCircle) {
            VtkMeasurementOverlayRenderer::AddScreenActor(backgroundCircle, false);
            actors.selectedAtomBackgroundCircleActors.push_back(std::move(backgroundCircle));
        }

        vtkSmartPointer<vtkActor2D> plusText =
            VtkMeasurementActorFactory::CreatePlusTextActor(
                atomPos,
                marker.markerRadius,
                selectedPlusColor);
        if (plusText) {
            if (auto* property = VtkMeasurementActorFactory::TextPropertyFromActor2D(plusText)) {
                actors.selectedAtomPlusBaseFontSizes.push_back(property->GetFontSize());
            } else {
                actors.selectedAtomPlusBaseFontSizes.push_back(0);
            }
            VtkMeasurementOverlayRenderer::AddScreenActor(plusText, false);
            actors.selectedAtomPlusTextActors.push_back(std::move(plusText));
        }
    }

    if (actors.centerBackgroundCircleActor) {
        VtkMeasurementOverlayRenderer::AddScreenActor(actors.centerBackgroundCircleActor, false);
    }
    if (actors.centerPlusTextActor) {
        VtkMeasurementOverlayRenderer::AddScreenActor(actors.centerPlusTextActor, false);
    }
    if (actors.centerCoordinateTextActor) {
        VtkMeasurementOverlayRenderer::AddScreenActor(
            actors.centerCoordinateTextActor,
            false,
            viewer::infrastructure::VtkSceneLayer::Overlay2D);
    }

    m_centers[spec.id] = std::move(actors);
    ApplyCenterStyle(spec.id, spec.type, style);
}

void VtkMeasurementOverlaySession::ApplyDistanceStyle(
    uint32_t id,
    const domain::DistanceStyle& style) {
    auto it = m_distances.find(id);
    if (it == m_distances.end()) {
        return;
    }
    VtkMeasurementActorFactory::ApplyLineStyleToActor(
        it->second.lineActor,
        style.lineColor,
        style.lineWidth);
    VtkMeasurementActorFactory::ApplyTextScaleToActor(
        it->second.textActor,
        style.labelScale,
        VtkMeasurementActorFactory::kValueBaseFontSize);
}

void VtkMeasurementOverlaySession::ApplyAngleStyle(
    uint32_t id,
    const domain::AngleStyle& style) {
    auto it = m_angles.find(id);
    if (it == m_angles.end()) {
        return;
    }
    VtkMeasurementActorFactory::ApplyLineStyleToActor(
        it->second.lineActor12,
        style.lineColor,
        style.lineWidth);
    VtkMeasurementActorFactory::ApplyLineStyleToActor(
        it->second.lineActor23,
        style.lineColor,
        style.lineWidth);
    VtkMeasurementActorFactory::ApplyLineStyleToActor(
        it->second.arcActor,
        style.lineColor,
        style.lineWidth);
    VtkMeasurementActorFactory::ApplyTextScaleToActor(
        it->second.textActor,
        style.labelScale,
        VtkMeasurementActorFactory::kValueBaseFontSize);
}

void VtkMeasurementOverlaySession::ApplyDihedralStyle(
    uint32_t id,
    const domain::DihedralStyle& style) {
    auto it = m_dihedrals.find(id);
    if (it == m_dihedrals.end()) {
        return;
    }
    DihedralActors& actors = it->second;
    VtkMeasurementActorFactory::ApplyLineStyleToActor(
        actors.lineActor12,
        style.baseLineColor,
        style.baseLineWidth);
    VtkMeasurementActorFactory::ApplyLineStyleToActor(
        actors.lineActor23,
        style.baseLineColor,
        style.baseLineWidth);
    VtkMeasurementActorFactory::ApplyLineStyleToActor(
        actors.lineActor34,
        style.baseLineColor,
        style.baseLineWidth);

    auto applyPlaneStyle = [](
        vtkSmartPointer<vtkActor> actor,
        const std::array<float, 3>& color,
        float opacity) {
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
        property->SetOpacity(static_cast<double>(opacity));
        property->SetRepresentationToSurface();
        property->SetEdgeVisibility(false);
    };
    applyPlaneStyle(actors.helperPlaneActor1, style.helperPlane1Color, style.helperPlane1Opacity);
    applyPlaneStyle(actors.helperPlaneActor2, style.helperPlane2Color, style.helperPlane2Opacity);

    VtkMeasurementActorFactory::ApplyTextScaleToActor(
        actors.textActor,
        style.labelScale,
        VtkMeasurementActorFactory::kValueBaseFontSize);
}

void VtkMeasurementOverlaySession::ApplyCenterStyle(
    uint32_t id,
    domain::MeasurementType type,
    const domain::CenterStyle& style) {
    (void)type;
    auto it = m_centers.find(id);
    if (it == m_centers.end()) {
        return;
    }
    CenterActors& actors = it->second;

    if (auto* property = VtkMeasurementActorFactory::TextPropertyFromActor2D(
            actors.centerPlusTextActor)) {
        property->SetColor(
            static_cast<double>(style.centerPlusColor[0]),
            static_cast<double>(style.centerPlusColor[1]),
            static_cast<double>(style.centerPlusColor[2]));
        const int baseFontSize = actors.centerPlusBaseFontSize > 0
            ? actors.centerPlusBaseFontSize
            : property->GetFontSize();
        property->SetFontSize(VtkMeasurementActorFactory::ScaledFontSize(
            baseFontSize,
            style.centerPlusScale));
    }

    for (size_t i = 0; i < actors.selectedAtomPlusTextActors.size(); ++i) {
        vtkSmartPointer<vtkActor2D>& actor = actors.selectedAtomPlusTextActors[i];
        vtkTextProperty* property = VtkMeasurementActorFactory::TextPropertyFromActor2D(actor);
        if (!property) {
            continue;
        }
        property->SetColor(
            static_cast<double>(style.selectedPlusColor[0]),
            static_cast<double>(style.selectedPlusColor[1]),
            static_cast<double>(style.selectedPlusColor[2]));
        const int baseFontSize =
            (i < actors.selectedAtomPlusBaseFontSizes.size() &&
             actors.selectedAtomPlusBaseFontSizes[i] > 0)
            ? actors.selectedAtomPlusBaseFontSizes[i]
            : property->GetFontSize();
        property->SetFontSize(VtkMeasurementActorFactory::ScaledFontSize(
            baseFontSize,
            style.selectedPlusScale));
    }

    if (auto* property = VtkMeasurementActorFactory::TextPropertyFromActor2D(
            actors.centerCoordinateTextActor)) {
        const int baseFontSize = actors.centerCoordinateBaseFontSize > 0
            ? actors.centerCoordinateBaseFontSize
            : VtkMeasurementActorFactory::kValueBaseFontSize;
        property->SetFontSize(VtkMeasurementActorFactory::ScaledFontSize(
            baseFontSize,
            style.coordinateLabelScale));
    }
}

void VtkMeasurementOverlaySession::SetDistanceVisible(uint32_t id, bool visible) {
    auto it = m_distances.find(id);
    if (it == m_distances.end()) {
        return;
    }
    SetVisible(it->second.lineActor, visible);
    SetVisible(it->second.textActor, visible);
}

void VtkMeasurementOverlaySession::SetAngleVisible(uint32_t id, bool visible) {
    auto it = m_angles.find(id);
    if (it == m_angles.end()) {
        return;
    }
    SetVisible(it->second.lineActor12, visible);
    SetVisible(it->second.lineActor23, visible);
    SetVisible(it->second.arcActor, visible);
    SetVisible(it->second.textActor, visible);
}

void VtkMeasurementOverlaySession::SetDihedralVisible(uint32_t id, bool visible) {
    auto it = m_dihedrals.find(id);
    if (it == m_dihedrals.end()) {
        return;
    }
    SetVisible(it->second.lineActor12, visible);
    SetVisible(it->second.lineActor23, visible);
    SetVisible(it->second.lineActor34, visible);
    SetVisible(it->second.helperPlaneActor1, visible);
    SetVisible(it->second.helperPlaneActor2, visible);
    SetVisible(it->second.helperArcActor, visible);
    SetVisible(it->second.textActor, visible);
}

void VtkMeasurementOverlaySession::SetCenterVisible(uint32_t id, bool visible) {
    auto it = m_centers.find(id);
    if (it == m_centers.end()) {
        return;
    }
    CenterActors& actors = it->second;
    SetVisible(actors.centerBackgroundCircleActor, visible);
    SetVisible(actors.centerPlusTextActor, visible);
    SetVisible(actors.centerCoordinateTextActor, visible);
    for (auto& actor : actors.selectedAtomBackgroundCircleActors) {
        SetVisible(actor, visible);
    }
    for (auto& actor : actors.selectedAtomPlusTextActors) {
        SetVisible(actor, visible);
    }
}

void VtkMeasurementOverlaySession::RemoveDistance(uint32_t id) {
    auto it = m_distances.find(id);
    if (it == m_distances.end()) {
        return;
    }
    RemoveDistanceActors(it->second);
    m_distances.erase(it);
}

void VtkMeasurementOverlaySession::RemoveAngle(uint32_t id) {
    auto it = m_angles.find(id);
    if (it == m_angles.end()) {
        return;
    }
    RemoveAngleActors(it->second);
    m_angles.erase(it);
}

void VtkMeasurementOverlaySession::RemoveDihedral(uint32_t id) {
    auto it = m_dihedrals.find(id);
    if (it == m_dihedrals.end()) {
        return;
    }
    RemoveDihedralActors(it->second);
    m_dihedrals.erase(it);
}

void VtkMeasurementOverlaySession::RemoveCenter(uint32_t id) {
    auto it = m_centers.find(id);
    if (it == m_centers.end()) {
        return;
    }
    RemoveCenterActors(it->second);
    m_centers.erase(it);
}

void VtkMeasurementOverlaySession::ClearPickVisuals() {
    for (auto& visual : m_pickVisuals) {
        if (visual.shellActor) {
            VtkMeasurementOverlayRenderer::RemoveSceneActor(visual.shellActor);
            visual.shellActor = nullptr;
        }
        if (visual.orderTextActor) {
            VtkMeasurementOverlayRenderer::RemoveScreenActor(visual.orderTextActor);
            visual.orderTextActor = nullptr;
        }
    }
    m_pickVisuals.clear();
}

void VtkMeasurementOverlaySession::SyncPickVisuals(
    const std::vector<PendingPickOverlaySpec>& specs) {
    ClearPickVisuals();

    for (const auto& spec : specs) {
        PickVisualActors actors;
        actors.shellActor = VtkMeasurementActorFactory::CreatePickShellActor(spec.atom, spec.order);
        if (spec.showOrderText) {
            actors.orderTextActor = VtkMeasurementActorFactory::CreateOrderTextActor(
                spec.atom,
                spec.order);
        }

        if (actors.shellActor) {
            actors.shellActor->SetVisibility(spec.visible ? 1 : 0);
            VtkMeasurementOverlayRenderer::AddSceneActor(actors.shellActor, false);
        }
        if (actors.orderTextActor) {
            actors.orderTextActor->SetVisibility(spec.visible ? 1 : 0);
            VtkMeasurementOverlayRenderer::AddScreenActor(actors.orderTextActor, false);
        }
        m_pickVisuals.push_back(std::move(actors));
    }
}

void VtkMeasurementOverlaySession::SetVisible(vtkSmartPointer<vtkActor> actor, bool visible) {
    if (actor) {
        actor->SetVisibility(visible ? 1 : 0);
    }
}

void VtkMeasurementOverlaySession::SetVisible(vtkSmartPointer<vtkActor2D> actor, bool visible) {
    if (actor) {
        actor->SetVisibility(visible ? 1 : 0);
    }
}

void VtkMeasurementOverlaySession::RemoveDistanceActors(DistanceActors& actors) {
    if (actors.lineActor) {
        VtkMeasurementOverlayRenderer::RemoveOverlayActor(actors.lineActor);
        actors.lineActor = nullptr;
    }
    if (actors.textActor) {
        VtkMeasurementOverlayRenderer::RemoveScreenActor(actors.textActor);
        actors.textActor = nullptr;
    }
}

void VtkMeasurementOverlaySession::RemoveAngleActors(AngleActors& actors) {
    if (actors.lineActor12) {
        VtkMeasurementOverlayRenderer::RemoveOverlayActor(actors.lineActor12);
        actors.lineActor12 = nullptr;
    }
    if (actors.lineActor23) {
        VtkMeasurementOverlayRenderer::RemoveOverlayActor(actors.lineActor23);
        actors.lineActor23 = nullptr;
    }
    if (actors.arcActor) {
        VtkMeasurementOverlayRenderer::RemoveOverlayActor(actors.arcActor);
        actors.arcActor = nullptr;
    }
    if (actors.textActor) {
        VtkMeasurementOverlayRenderer::RemoveScreenActor(actors.textActor);
        actors.textActor = nullptr;
    }
}

void VtkMeasurementOverlaySession::RemoveDihedralActors(DihedralActors& actors) {
    if (actors.lineActor12) {
        VtkMeasurementOverlayRenderer::RemoveOverlayActor(actors.lineActor12);
        actors.lineActor12 = nullptr;
    }
    if (actors.lineActor23) {
        VtkMeasurementOverlayRenderer::RemoveOverlayActor(actors.lineActor23);
        actors.lineActor23 = nullptr;
    }
    if (actors.lineActor34) {
        VtkMeasurementOverlayRenderer::RemoveOverlayActor(actors.lineActor34);
        actors.lineActor34 = nullptr;
    }
    if (actors.helperPlaneActor1) {
        VtkMeasurementOverlayRenderer::RemoveSceneActor(actors.helperPlaneActor1);
        actors.helperPlaneActor1 = nullptr;
    }
    if (actors.helperPlaneActor2) {
        VtkMeasurementOverlayRenderer::RemoveSceneActor(actors.helperPlaneActor2);
        actors.helperPlaneActor2 = nullptr;
    }
    if (actors.helperArcActor) {
        VtkMeasurementOverlayRenderer::RemoveOverlayActor(actors.helperArcActor);
        actors.helperArcActor = nullptr;
    }
    if (actors.textActor) {
        VtkMeasurementOverlayRenderer::RemoveScreenActor(actors.textActor);
        actors.textActor = nullptr;
    }
}

void VtkMeasurementOverlaySession::RemoveCenterActors(CenterActors& actors) {
    if (actors.centerBackgroundCircleActor) {
        VtkMeasurementOverlayRenderer::RemoveScreenActor(actors.centerBackgroundCircleActor);
        actors.centerBackgroundCircleActor = nullptr;
    }
    if (actors.centerPlusTextActor) {
        VtkMeasurementOverlayRenderer::RemoveScreenActor(actors.centerPlusTextActor);
        actors.centerPlusTextActor = nullptr;
    }
    if (actors.centerCoordinateTextActor) {
        VtkMeasurementOverlayRenderer::RemoveScreenActor(actors.centerCoordinateTextActor);
        actors.centerCoordinateTextActor = nullptr;
    }
    for (auto& actor : actors.selectedAtomBackgroundCircleActors) {
        if (actor) {
            VtkMeasurementOverlayRenderer::RemoveScreenActor(actor);
            actor = nullptr;
        }
    }
    actors.selectedAtomBackgroundCircleActors.clear();
    for (auto& actor : actors.selectedAtomPlusTextActors) {
        if (actor) {
            VtkMeasurementOverlayRenderer::RemoveScreenActor(actor);
            actor = nullptr;
        }
    }
    actors.selectedAtomPlusTextActors.clear();
    actors.selectedAtomPlusBaseFontSizes.clear();
}

} // namespace measurement::infrastructure
