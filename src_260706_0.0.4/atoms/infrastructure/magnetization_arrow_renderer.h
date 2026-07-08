#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <vtkActor.h>
#include <vtkSmartPointer.h>

namespace atoms {
namespace infrastructure {

struct MagnetizationArrowSample {
    std::array<double, 3> start = {0.0, 0.0, 0.0};
    std::array<double, 3> vector = {0.0, 0.0, 0.0};
    double magnitude = 0.0;
    uint32_t atomId = 0;
    std::string element;
    std::string label;
    bool visible = true;
    bool isSurrounding = false;
    uint32_t originalAtomId = 0;
};

class MagnetizationArrowRenderer {
public:
    MagnetizationArrowRenderer();
    ~MagnetizationArrowRenderer();

    void setSamples(std::vector<MagnetizationArrowSample> samples);
    void setVisible(bool visible);
    bool isVisible() const { return m_visible; }

    void setArrowScaleFactor(float value);
    void setArrowLengthScale(float value);
    void setHeadScaleFactor(float value);
    void setHeadRadiusFactor(float value);
    void setHeadHeightFactor(float value);
    void setColor(float r, float g, float b);
    void rebuild();
    void clear();

private:
    double maxSampleMagnitude() const;

    std::vector<MagnetizationArrowSample> m_samples;
    vtkSmartPointer<vtkActor> m_actor;
    bool m_visible = false;
    float m_arrowScaleFactor = 10.0f;
    float m_arrowLengthScale = 1.0f;
    float m_headScaleFactor = 1.0f;
    float m_headRadiusFactor = 1.0f;
    float m_headHeightFactor = 1.0f;
    float m_color[3] = {0.95f, 0.25f, 0.15f};
};

} // namespace infrastructure
} // namespace atoms
