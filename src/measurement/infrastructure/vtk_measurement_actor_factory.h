/**
 * @file vtk_measurement_actor_factory.h
 * @brief Measurement overlay용 VTK actor 생성 factory를 선언한다.
 *
 * @details Phase 10-1 책임 분리: AtomsSceneRuntime은 측정 상태와 사용자 흐름만 보관하고,
 * VTK actor 생성과 property 접근은 measurement infrastructure 경계 안에서만 수행한다.
 */
#pragma once

#include "../domain/measurement_geometry.h"
#include "../domain/measurement_style.h"
#include "../../atoms/infrastructure/atom_manager.h"

#include <array>
#include <string>
#include <vector>

class vtkActor;
class vtkActor2D;
class vtkTextProperty;
template <typename T>
class vtkSmartPointer;

namespace measurement::infrastructure {

/**
 * @brief Measurement actor 생성과 style property 접근을 담당하는 VTK factory.
 */
class VtkMeasurementActorFactory {
public:
    static constexpr int kValueBaseFontSize = static_cast<int>(14 * 1.5f);

    static vtkSmartPointer<vtkActor> CreateLineActor(const float lhs[3], const float rhs[3]);
    static vtkSmartPointer<vtkActor> CreateSegmentedDistanceLineActor(const float lhs[3], const float rhs[3]);
    static vtkSmartPointer<vtkActor> CreateAngleArcActor(
        const domain::Vec3& start,
        const domain::Vec3& end,
        const domain::Vec3& center);
    static vtkSmartPointer<vtkActor2D> CreateValueTextActor(
        const std::string& text,
        const domain::Vec3& worldPosition);
    static vtkSmartPointer<vtkActor2D> CreateDistanceTextActor(
        const std::string& text,
        const float lhs[3],
        const float rhs[3]);
    static vtkSmartPointer<vtkActor> CreateDihedralHelperPlaneActor(
        const std::array<domain::Vec3, 4>& quad);
    static vtkSmartPointer<vtkActor> CreateDihedralHelperArcActor(
        const std::vector<domain::Vec3>& arcPoints);
    static vtkSmartPointer<vtkActor2D> CreatePlusTextActor(
        const domain::Vec3& worldPosition,
        double radiusWorld,
        const std::array<double, 3>& color);
    static vtkSmartPointer<vtkActor2D> CreateCircleTextActor(
        const domain::Vec3& worldPosition,
        double radiusWorld,
        const std::array<double, 3>& color,
        double opacity);
    static vtkSmartPointer<vtkActor> CreatePickShellActor(
        const atoms::domain::AtomInfo& atom,
        size_t order);
    static vtkSmartPointer<vtkActor2D> CreateOrderTextActor(
        const atoms::domain::AtomInfo& atom,
        size_t order);

    static double RenderedSelectionSphereRadius(const atoms::domain::AtomInfo& atom);
    static int ScaledFontSize(int baseFontSize, float scale);
    static vtkTextProperty* TextPropertyFromActor2D(vtkActor2D* actor);
    static void ApplyLineStyleToActor(
        vtkActor* actor,
        const std::array<float, 3>& color,
        float lineWidth);
    static void ApplyTextScaleToActor(vtkActor2D* actor, float scale, int baseFontSize);
    static std::array<double, 3> ToDoubleColor(const std::array<float, 3>& color);
};

} // namespace measurement::infrastructure
