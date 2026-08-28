/**
 * @file data/infrastructure/magnetization_arrow_renderer.cpp
 * @brief MagnetizationArrowRenderer의 VTK geometry 생성 세부를 구현한다.
 *
 * @details public API의 의미와 호출 계약은 header에 기록하고, 이 파일에는 local Y축 기준 arrow geometry를
 * magnetization direction으로 회전시키는 구현 세부만 남긴다.
 */
#include "magnetization_arrow_renderer.h"

#include "../../config/log_config.h"
#include "../../viewer/infrastructure/vtk_scene_gateway_factory.h"

#include <vtkAlgorithmOutput.h>
#include <vtkAppendPolyData.h>
#include <vtkConeSource.h>
#include <vtkCylinderSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace data {
namespace infrastructure {

namespace {

constexpr double kEpsilon = 1.0e-9;
constexpr double kPi = 3.14159265358979323846;

viewer::infrastructure::IVtkSceneGateway& SceneGateway() {
    return viewer::infrastructure::DefaultVtkSceneGateway();
}

/**
 * @brief local +Y 방향 geometry를 target direction으로 돌리는 회전을 transform에 누적한다.
 */
void rotateLocalYAxisToDirection(vtkTransform* transform, const double direction[3]) {
    const double yAxis[3] = {0.0, 1.0, 0.0};
    const double dot = std::clamp(
        yAxis[0] * direction[0] + yAxis[1] * direction[1] + yAxis[2] * direction[2],
        -1.0,
        1.0);

    double rotationAxis[3] = {
        yAxis[1] * direction[2] - yAxis[2] * direction[1],
        yAxis[2] * direction[0] - yAxis[0] * direction[2],
        yAxis[0] * direction[1] - yAxis[1] * direction[0]
    };
    const double axisLength = std::sqrt(
        rotationAxis[0] * rotationAxis[0] +
        rotationAxis[1] * rotationAxis[1] +
        rotationAxis[2] * rotationAxis[2]);

    if (axisLength > kEpsilon) {
        const double angleDeg = std::acos(dot) * 180.0 / kPi;
        transform->RotateWXYZ(
            angleDeg,
            rotationAxis[0] / axisLength,
            rotationAxis[1] / axisLength,
            rotationAxis[2] / axisLength);
        return;
    }

    if (dot < 0.0) {
        transform->RotateWXYZ(180.0, 1.0, 0.0, 0.0);
    }
}

/**
 * @brief source output에 transform filter를 적용하고 update된 filter를 반환한다.
 */
vtkSmartPointer<vtkTransformPolyDataFilter> transformPolyData(
    vtkAlgorithmOutput* input,
    vtkTransform* transform) {
    auto filter = vtkSmartPointer<vtkTransformPolyDataFilter>::New();
    filter->SetInputConnection(input);
    filter->SetTransform(transform);
    filter->Update();
    return filter;
}

} // namespace

MagnetizationArrowRenderer::MagnetizationArrowRenderer() = default;

MagnetizationArrowRenderer::~MagnetizationArrowRenderer() {
    clear();
}

void MagnetizationArrowRenderer::setSamples(std::vector<MagnetizationArrowSample> samples) {
    m_samples = std::move(samples);
}

void MagnetizationArrowRenderer::setVisible(bool visible) {
    m_visible = visible;
    if (m_actor) {
        m_actor->SetVisibility(visible);
    }
    SceneGateway().RequestRender();
}

void MagnetizationArrowRenderer::setArrowScaleFactor(float value) {
    m_arrowScaleFactor = std::clamp(value, 5.0f, 30.0f);
}

void MagnetizationArrowRenderer::setArrowLengthScale(float value) {
    m_arrowLengthScale = std::clamp(value, 0.1f, 10.0f);
}

void MagnetizationArrowRenderer::setHeadScaleFactor(float value) {
    m_headScaleFactor = std::clamp(value, 1.0f, 5.0f);
}

void MagnetizationArrowRenderer::setHeadRadiusFactor(float value) {
    m_headRadiusFactor = std::clamp(value, 1.0f, 5.0f);
}

void MagnetizationArrowRenderer::setHeadHeightFactor(float value) {
    m_headHeightFactor = std::clamp(value, 1.0f, 5.0f);
}

void MagnetizationArrowRenderer::setColor(float r, float g, float b) {
    m_color[0] = std::clamp(r, 0.0f, 1.0f);
    m_color[1] = std::clamp(g, 0.0f, 1.0f);
    m_color[2] = std::clamp(b, 0.0f, 1.0f);
    if (m_actor) {
        m_actor->GetProperty()->SetColor(m_color[0], m_color[1], m_color[2]);
    }
    SceneGateway().RequestRender();
}

double MagnetizationArrowRenderer::maxSampleMagnitude() const {
    double maxMagnitude = 0.0;
    for (const auto& sample : m_samples) {
        maxMagnitude = std::max(maxMagnitude, sample.magnitude);
    }
    return maxMagnitude;
}

void MagnetizationArrowRenderer::rebuild() {
    clear();

    const double maxMagnitude = maxSampleMagnitude();
    if (m_samples.empty() || maxMagnitude <= kEpsilon) {
        return;
    }

    const double shaftRadius = 1.0 / std::max(1.0, static_cast<double>(m_arrowScaleFactor));
    const double baseConeRadius = shaftRadius * 1.5;
    const double baseConeHeight = baseConeRadius * 1.5;
    const double coneRadius = baseConeRadius *
                              static_cast<double>(m_headScaleFactor) *
                              static_cast<double>(m_headRadiusFactor);
    const double coneHeight = baseConeHeight *
                              static_cast<double>(m_headScaleFactor) *
                              static_cast<double>(m_headHeightFactor);

    auto append = vtkSmartPointer<vtkAppendPolyData>::New();
    size_t appendedCount = 0;

    for (const auto& sample : m_samples) {
        // 표시 대상이 아니거나 vector 길이가 없는 sample은 geometry를 만들지 않는다.
        if (!sample.visible) {
            continue;
        }
        if (sample.magnitude <= kEpsilon) {
            continue;
        }

        const double shaftHeight =
            (sample.magnitude / maxMagnitude) * static_cast<double>(m_arrowLengthScale);
        if (shaftHeight <= kEpsilon) {
            continue;
        }

        double direction[3] = {
            sample.vector[0] / sample.magnitude,
            sample.vector[1] / sample.magnitude,
            sample.vector[2] / sample.magnitude
        };

        // Shaft와 head는 local +Y 방향으로 만든 뒤 sample 방향으로 회전한다.
        auto shaft = vtkSmartPointer<vtkCylinderSource>::New();
        shaft->SetRadius(shaftRadius);
        shaft->SetHeight(shaftHeight);
        shaft->SetResolution(20);
        shaft->SetCenter(0.0, shaftHeight * 0.5, 0.0);
        shaft->Update();

        auto cone = vtkSmartPointer<vtkConeSource>::New();
        cone->SetRadius(coneRadius);
        cone->SetHeight(coneHeight);
        cone->SetResolution(20);
        cone->SetDirection(0.0, 1.0, 0.0);
        cone->SetCenter(0.0, shaftHeight + coneHeight * 0.5, 0.0);
        cone->Update();

        auto transform = vtkSmartPointer<vtkTransform>::New();
        transform->Translate(sample.start[0], sample.start[1], sample.start[2]);
        rotateLocalYAxisToDirection(transform, direction);

        // 모든 arrow primitive를 하나의 actor로 묶어 VTK actor 수를 줄인다.
        auto shaftFilter = transformPolyData(shaft->GetOutputPort(), transform);
        auto coneFilter = transformPolyData(cone->GetOutputPort(), transform);
        append->AddInputData(shaftFilter->GetOutput());
        append->AddInputData(coneFilter->GetOutput());
        appendedCount += 2;
    }

    if (appendedCount == 0) {
        return;
    }

    append->Update();
    auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(append->GetOutputPort());

    m_actor = vtkSmartPointer<vtkActor>::New();
    m_actor->SetMapper(mapper);
    m_actor->GetProperty()->SetColor(m_color[0], m_color[1], m_color[2]);
    m_actor->SetVisibility(m_visible);

    SceneGateway().AddActor(m_actor, false);
    SPDLOG_DEBUG("Built {} magnetization arrow primitives", appendedCount / 2);
}

void MagnetizationArrowRenderer::clear() {
    if (m_actor) {
        SceneGateway().RemoveActor(m_actor);
        m_actor = nullptr;
    }
}

} // namespace infrastructure
} // namespace data
