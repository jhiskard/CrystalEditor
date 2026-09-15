/**
 * @file vtk_measurement_overlay_renderer.h
 * @brief Measurement VTK actor 등록/삭제 adapter를 선언한다.
 */
#pragma once

#include "../../viewer/infrastructure/vtk_scene_gateway.h"

template <typename T>
class vtkSmartPointer;

class vtkActor;
class vtkActor2D;

namespace measurement::infrastructure {

/**
 * @brief Measurement overlay actor를 Viewer gateway에 등록/삭제하는 infrastructure adapter.
 *
 * @details Phase 7 책임 분리: AtomsSceneRuntime measurement workflow가 VtkViewer singleton을
 * 직접 호출하지 않도록 actor layer 선택과 render request를 이 adapter로 모은다.
 */
class VtkMeasurementOverlayRenderer {
public:
    static void AddSceneActor(vtkSmartPointer<vtkActor> actor, bool resetCamera = false);
    static void AddOverlayActor(vtkSmartPointer<vtkActor> actor, bool resetCamera = false);
    static void AddScreenActor(
        vtkSmartPointer<vtkActor2D> actor,
        bool resetCamera = false,
        viewer::infrastructure::VtkSceneLayer layer = viewer::infrastructure::VtkSceneLayer::Main2D);
    static void RemoveSceneActor(vtkSmartPointer<vtkActor> actor);
    static void RemoveOverlayActor(vtkSmartPointer<vtkActor> actor);
    static void RemoveScreenActor(vtkSmartPointer<vtkActor2D> actor);
    static void RequestRender();
};

} // namespace measurement::infrastructure
