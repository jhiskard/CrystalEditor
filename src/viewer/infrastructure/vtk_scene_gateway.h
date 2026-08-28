/**
 * @file vtk_scene_gateway.h
 * @brief VTK actor/volume scene 등록 gateway를 선언한다.
 *
 * @details Phase 10 책임 분리: VTK smart pointer를 다루는 scene port는
 * viewer infrastructure 경계에 둔다. application/domain public header는 이 VTK
 * 타입을 노출하지 않는다.
 */
#pragma once

#include <cstdint>
#include <vector>

template <typename T>
class vtkSmartPointer;

class vtkActor;
class vtkActor2D;
class vtkVolume;

namespace viewer::infrastructure {

/**
 * @brief VTK prop을 등록할 scene layer.
 *
 * @details Phase 10-1 계약 보존: Measurement 전용 public API 이름 대신 일반 layer
 * 선택자를 사용해 기존 기본 scene, 3D overlay, screen 2D 등록 순서를 유지한다.
 */
enum class VtkSceneLayer {
    Main3D,
    Overlay3D,
    Main2D,
    Overlay2D
};

/**
 * @brief VTK scene actor/volume lifecycle port.
 */
class IVtkSceneGateway {
public:
    virtual ~IVtkSceneGateway() = default;

    virtual void AddActor(vtkSmartPointer<vtkActor> actor, bool resetCamera = true) = 0;
    virtual void AddActor(
        vtkSmartPointer<vtkActor> actor,
        VtkSceneLayer layer,
        bool resetCamera = true) = 0;
    virtual void AddActor2D(
        vtkSmartPointer<vtkActor2D> actor2D,
        bool resetCamera = true) = 0;
    virtual void AddActor2D(
        vtkSmartPointer<vtkActor2D> actor2D,
        VtkSceneLayer layer,
        bool resetCamera = true) = 0;
    virtual void AddVolume(vtkSmartPointer<vtkVolume> volume, bool resetCamera = true) = 0;

    virtual void RemoveActor(vtkSmartPointer<vtkActor> actor) = 0;
    virtual void RemoveActor(vtkSmartPointer<vtkActor> actor, VtkSceneLayer layer) = 0;
    virtual void RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D) = 0;
    virtual void RemoveActor2D(vtkSmartPointer<vtkActor2D> actor2D, VtkSceneLayer layer) = 0;
    virtual void RemoveVolume(vtkSmartPointer<vtkVolume> volume) = 0;

    virtual bool CaptureActorImage(
        vtkActor* actor,
        std::vector<uint8_t>& pixels,
        int& width,
        int& height,
        bool transparentBackground = true,
        const double* viewDirection = nullptr,
        const double* viewUp = nullptr,
        const double* backgroundColor = nullptr) = 0;

    /**
     * @brief 다음 frame에서 Viewer scene을 다시 렌더링하도록 요청한다.
     */
    virtual void RequestRender() = 0;
};

} // namespace viewer::infrastructure
