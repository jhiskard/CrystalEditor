/**
 * @file vtk_measurement_overlay_session.h
 * @brief Measurement overlay actor 세션을 선언한다.
 *
 * @details Phase 10-1 책임 분리: AtomsSceneRuntime에 남아 있던 measurement actor lifecycle을
 * id 기반 세션으로 옮겨, 측정 도메인 상태와 VTK actor 소유권을 분리한다.
 */
#pragma once

#include "../domain/measurement_geometry.h"
#include "../domain/measurement_style.h"
#include "../domain/measurement_type.h"
#include "../../atoms/infrastructure/atom_manager.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <vtkSmartPointer.h>

class vtkActor;
class vtkActor2D;

namespace measurement::infrastructure {

/**
 * @brief Center measurement의 selected atom marker 생성 입력.
 */
struct CenterAtomMarkerSpec {
    atoms::domain::AtomInfo atom; ///< marker를 놓을 atom snapshot.
    double markerRadius = 0.0; ///< 기존 화면 marker radius 계산값.
};

/**
 * @brief Center measurement overlay 생성 입력.
 */
struct CenterMeasurementOverlaySpec {
    uint32_t id = 0;
    domain::MeasurementType type = domain::MeasurementType::GeometricCenter;
    domain::Vec3 centerPos {};
    std::string coordinateText;
    double markerRadius = 0.0;
    std::vector<CenterAtomMarkerSpec> selectedAtoms;
};

/**
 * @brief Pending pick visual 생성 입력.
 */
struct PendingPickOverlaySpec {
    uint32_t atomId = 0;
    size_t order = 0;
    atoms::domain::AtomInfo atom; ///< shell/text 배치를 위한 atom snapshot.
    bool visible = true;
    bool showOrderText = true;
};

/**
 * @brief Measurement overlay actor의 생성, 등록, 제거, style 반영 세션.
 */
class VtkMeasurementOverlaySession {
public:
    void UpsertDistance(
        uint32_t id,
        const float lhs[3],
        const float rhs[3],
        const std::string& valueText);
    void UpsertAngle(
        uint32_t id,
        const float point1[3],
        const float point2[3],
        const float point3[3],
        const domain::AngleMeasurementGeometry& geometry,
        const std::string& valueText);
    void RebuildAngleArcAndText(
        uint32_t id,
        const domain::AngleMeasurementGeometry& geometry,
        const std::string& valueText);
    void UpsertDihedral(
        uint32_t id,
        const float point1[3],
        const float point2[3],
        const float point3[3],
        const float point4[3],
        const domain::DihedralMeasurementGeometry& geometry,
        const std::string& valueText);
    void UpsertCenter(
        const CenterMeasurementOverlaySpec& spec,
        const domain::CenterStyle& style);

    void ApplyDistanceStyle(uint32_t id, const domain::DistanceStyle& style);
    void ApplyAngleStyle(uint32_t id, const domain::AngleStyle& style);
    void ApplyDihedralStyle(uint32_t id, const domain::DihedralStyle& style);
    void ApplyCenterStyle(uint32_t id, domain::MeasurementType type, const domain::CenterStyle& style);

    void SetDistanceVisible(uint32_t id, bool visible);
    void SetAngleVisible(uint32_t id, bool visible);
    void SetDihedralVisible(uint32_t id, bool visible);
    void SetCenterVisible(uint32_t id, bool visible);

    void RemoveDistance(uint32_t id);
    void RemoveAngle(uint32_t id);
    void RemoveDihedral(uint32_t id);
    void RemoveCenter(uint32_t id);

    void ClearPickVisuals();
    void SyncPickVisuals(const std::vector<PendingPickOverlaySpec>& specs);

private:
    struct DistanceActors {
        vtkSmartPointer<vtkActor> lineActor;
        vtkSmartPointer<vtkActor2D> textActor;
    };

    struct AngleActors {
        vtkSmartPointer<vtkActor> lineActor12;
        vtkSmartPointer<vtkActor> lineActor23;
        vtkSmartPointer<vtkActor> arcActor;
        vtkSmartPointer<vtkActor2D> textActor;
    };

    struct DihedralActors {
        vtkSmartPointer<vtkActor> lineActor12;
        vtkSmartPointer<vtkActor> lineActor23;
        vtkSmartPointer<vtkActor> lineActor34;
        vtkSmartPointer<vtkActor> helperPlaneActor1;
        vtkSmartPointer<vtkActor> helperPlaneActor2;
        vtkSmartPointer<vtkActor> helperArcActor;
        vtkSmartPointer<vtkActor2D> textActor;
    };

    struct CenterActors {
        vtkSmartPointer<vtkActor2D> centerBackgroundCircleActor;
        vtkSmartPointer<vtkActor2D> centerPlusTextActor;
        vtkSmartPointer<vtkActor2D> centerCoordinateTextActor;
        std::vector<vtkSmartPointer<vtkActor2D>> selectedAtomBackgroundCircleActors;
        std::vector<vtkSmartPointer<vtkActor2D>> selectedAtomPlusTextActors;
        int centerPlusBaseFontSize = 0;
        int centerCoordinateBaseFontSize = 0;
        std::vector<int> selectedAtomPlusBaseFontSizes;
    };

    struct PickVisualActors {
        vtkSmartPointer<vtkActor> shellActor;
        vtkSmartPointer<vtkActor2D> orderTextActor;
    };

    static void SetVisible(vtkSmartPointer<vtkActor> actor, bool visible);
    static void SetVisible(vtkSmartPointer<vtkActor2D> actor, bool visible);
    void RemoveDistanceActors(DistanceActors& actors);
    void RemoveAngleActors(AngleActors& actors);
    void RemoveDihedralActors(DihedralActors& actors);
    void RemoveCenterActors(CenterActors& actors);

    std::unordered_map<uint32_t, DistanceActors> m_distances;
    std::unordered_map<uint32_t, AngleActors> m_angles;
    std::unordered_map<uint32_t, DihedralActors> m_dihedrals;
    std::unordered_map<uint32_t, CenterActors> m_centers;
    std::vector<PickVisualActors> m_pickVisuals;
};

} // namespace measurement::infrastructure
