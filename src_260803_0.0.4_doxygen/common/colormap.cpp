/**
 * @file colormap.cpp
 * @brief 공통 colormap preset의 보간과 VTK lookup/transfer function 적용을 구현한다.
 *
 * @details 이 파일은 preset별 color stop을 anonymous namespace에 숨기고,
 * 외부에는 common::ColorMapPreset과 public 함수만 노출한다. Mesh volume, charge density slice,
 * histogram preview 등 호출부가 전달한 VTK 객체에 색상 값만 기록하며 객체 생성/소유와 렌더링 pipeline
 * 구성은 호출부가 담당한다.
 */
#include "colormap.h"

#include <vtkColorTransferFunction.h>
#include <vtkLookupTable.h>
#include <vtkSmartPointer.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace common {
namespace {

/**
 * @brief colormap 보간 stop 하나를 나타낸다.
 *
 * @details t는 0.0~1.0 범위의 정규화 위치이고, r/g/b는 VTK에 전달할 선형 RGB 성분이다.
 */
struct ColorStop {
    float t; ///< 정규화 위치.
    float r; ///< red 성분.
    float g; ///< green 성분.
    float b; ///< blue 성분.
};

/**
 * @brief UI 표시용 colormap label 목록.
 *
 * @warning 배열 순서는 ColorMapPreset의 숫자 값과 일치해야 한다.
 */
constexpr std::array<const char*, kColorMapPresetCount> kColorMapLabels = {
    "Grayscale",
    "Rainbow",
    "Cool to Warm",
    "Viridis",
    "Plasma"
};

/// @name Preset color stop tables
/// ColorMapPreset별 정규화 위치와 RGB stop 정의. 새 preset을 추가하면 enum, label, switch 문도 함께 갱신한다.
/// @{
constexpr std::array<ColorStop, 5> kViridisStops = {{
    {0.00f, 0.267004f, 0.004874f, 0.329415f},
    {0.25f, 0.229739f, 0.322361f, 0.545706f},
    {0.50f, 0.127568f, 0.566949f, 0.550556f},
    {0.75f, 0.369214f, 0.788888f, 0.382914f},
    {1.00f, 0.993248f, 0.906157f, 0.143936f}
}};

constexpr std::array<ColorStop, 5> kPlasmaStops = {{
    {0.00f, 0.050383f, 0.029803f, 0.527975f},
    {0.25f, 0.494877f, 0.011990f, 0.657865f},
    {0.50f, 0.798216f, 0.280197f, 0.469538f},
    {0.75f, 0.973416f, 0.585761f, 0.251540f},
    {1.00f, 0.940015f, 0.975158f, 0.131326f}
}};

constexpr std::array<ColorStop, 3> kRainbowStops = {{
    {0.00f, 0.0f, 0.0f, 1.0f},
    {0.50f, 0.0f, 1.0f, 0.0f},
    {1.00f, 1.0f, 0.0f, 0.0f}
}};

constexpr std::array<ColorStop, 3> kCoolToWarmStops = {{
    {0.00f, 0.0f, 0.0f, 1.0f},
    {0.50f, 1.0f, 1.0f, 1.0f},
    {1.00f, 1.0f, 0.0f, 0.0f}
}};

constexpr std::array<ColorStop, 2> kGrayscaleStops = {{
    {0.00f, 0.0f, 0.0f, 0.0f},
    {1.00f, 1.0f, 1.0f, 1.0f}
}};
/// @}

/**
 * @brief stop 배열에서 t 위치의 RGB 값을 선형 보간한다.
 *
 * @tparam N stop 개수.
 * @param[in] stops 정렬된 color stop 배열.
 * @param[in] t 0.0~1.0 정규화 위치. 내부에서 clamp된다.
 * @param[out] r red 성분.
 * @param[out] g green 성분.
 * @param[out] b blue 성분.
 *
 * @note N == 0 경로는 template 일반성을 위한 방어 코드이며 현재 preset 배열은 모두 비어 있지 않다.
 */
template <size_t N>
void sampleStops(const std::array<ColorStop, N>& stops, float t, float& r, float& g, float& b) {
    if (N == 0) {
        r = g = b = t;
        return;
    }

    t = std::clamp(t, 0.0f, 1.0f);
    if (t <= stops.front().t) {
        r = stops.front().r;
        g = stops.front().g;
        b = stops.front().b;
        return;
    }
    if (t >= stops.back().t) {
        r = stops.back().r;
        g = stops.back().g;
        b = stops.back().b;
        return;
    }

    for (size_t i = 1; i < N; ++i) {
        if (t > stops[i].t) {
            continue;
        }

        const ColorStop& a = stops[i - 1];
        const ColorStop& c = stops[i];
        const float span = std::max(1e-6f, c.t - a.t);
        const float localT = (t - a.t) / span;
        r = a.r + (c.r - a.r) * localT;
        g = a.g + (c.g - a.g) * localT;
        b = a.b + (c.b - a.b) * localT;
        return;
    }

    r = stops.back().r;
    g = stops.back().g;
    b = stops.back().b;
}

/**
 * @brief preset stop을 vtkColorTransferFunction point로 등록한다.
 *
 * @tparam N stop 개수.
 * @param[in,out] ctf point를 추가할 transfer function. 호출부가 nullptr가 아님을 보장해야 한다.
 * @param[in] stops ColorStop 배열.
 * @param[in] rangeMin scalar 범위 최소값.
 * @param[in] rangeMax scalar 범위 최대값.
 * @param[in] midpoint VTK AddRGBPoint midpoint 인자.
 * @param[in] sharpness VTK AddRGBPoint sharpness 인자.
 */
template <size_t N>
void addStopsToTransferFunction(vtkColorTransferFunction* ctf,
                                const std::array<ColorStop, N>& stops,
                                double rangeMin,
                                double rangeMax,
                                double midpoint,
                                double sharpness) {
    for (const auto& stop : stops) {
        const double x = rangeMin + static_cast<double>(stop.t) * (rangeMax - rangeMin);
        ctf->AddRGBPoint(x, stop.r, stop.g, stop.b, midpoint, sharpness);
    }
}

}  // namespace

int ClampColorMapPresetIndex(int index, ColorMapPreset fallback) {
    if (index >= 0 && index < kColorMapPresetCount) {
        return index;
    }
    return ColorMapPresetToIndex(fallback);
}

ColorMapPreset ColorMapPresetFromIndex(int index, ColorMapPreset fallback) {
    const int clamped = ClampColorMapPresetIndex(index, fallback);
    return static_cast<ColorMapPreset>(clamped);
}

int ColorMapPresetToIndex(ColorMapPreset preset) {
    const int index = static_cast<int>(preset);
    if (index >= 0 && index < kColorMapPresetCount) {
        return index;
    }
    return static_cast<int>(ColorMapPreset::Grayscale);
}

const char* GetColorMapPresetLabel(ColorMapPreset preset) {
    return kColorMapLabels[ColorMapPresetToIndex(preset)];
}

const char* const* GetColorMapPresetLabels() {
    return kColorMapLabels.data();
}

void EvaluateColorMap(ColorMapPreset preset, float t, float& r, float& g, float& b) {
    t = std::clamp(t, 0.0f, 1.0f);

    switch (preset) {
    case ColorMapPreset::Grayscale:
        r = g = b = t;
        break;
    case ColorMapPreset::Rainbow:
        sampleStops(kRainbowStops, t, r, g, b);
        break;
    case ColorMapPreset::CoolToWarm:
        sampleStops(kCoolToWarmStops, t, r, g, b);
        break;
    case ColorMapPreset::Viridis:
        sampleStops(kViridisStops, t, r, g, b);
        break;
    case ColorMapPreset::Plasma:
        sampleStops(kPlasmaStops, t, r, g, b);
        break;
    case ColorMapPreset::Count:
    default:
        r = g = b = t;
        break;
    }
}

void ApplyColorMapToLookupTable(vtkLookupTable* lut, ColorMapPreset preset) {
    if (!lut) {
        return;
    }

    int tableSize = lut->GetNumberOfTableValues();
    if (tableSize <= 0) {
        tableSize = 256;
    }
    lut->SetNumberOfTableValues(tableSize);

    for (int i = 0; i < tableSize; ++i) {
        const float t = (tableSize <= 1)
            ? 0.0f
            : static_cast<float>(i) / static_cast<float>(tableSize - 1);
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        EvaluateColorMap(preset, t, r, g, b);
        lut->SetTableValue(i, r, g, b, 1.0);
    }
    lut->Build();
}

void ApplyColorMapToTransferFunction(vtkColorTransferFunction* ctf,
                                     ColorMapPreset preset,
                                     double rangeMin,
                                     double midValue,
                                     double rangeMax,
                                     double midpoint,
                                     double sharpness) {
    if (!ctf) {
        return;
    }

    if (rangeMax <= rangeMin) {
        rangeMax = rangeMin + 1.0;
    }
    if (midValue < rangeMin || midValue > rangeMax) {
        midValue = (rangeMin + rangeMax) * 0.5;
    }
    (void)midValue;

    ctf->RemoveAllPoints();
    switch (preset) {
    case ColorMapPreset::Grayscale:
        addStopsToTransferFunction(ctf, kGrayscaleStops, rangeMin, rangeMax, midpoint, sharpness);
        break;
    case ColorMapPreset::Rainbow:
        addStopsToTransferFunction(ctf, kRainbowStops, rangeMin, rangeMax, midpoint, sharpness);
        break;
    case ColorMapPreset::CoolToWarm:
        addStopsToTransferFunction(ctf, kCoolToWarmStops, rangeMin, rangeMax, midpoint, sharpness);
        break;
    case ColorMapPreset::Viridis:
        addStopsToTransferFunction(ctf, kViridisStops, rangeMin, rangeMax, midpoint, sharpness);
        break;
    case ColorMapPreset::Plasma:
        addStopsToTransferFunction(ctf, kPlasmaStops, rangeMin, rangeMax, midpoint, sharpness);
        break;
    case ColorMapPreset::Count:
    default:
        addStopsToTransferFunction(ctf, kGrayscaleStops, rangeMin, rangeMax, midpoint, sharpness);
        break;
    }
}

std::array<float, 4> SampleColorMap(ColorMapPreset preset,
                                    double value,
                                    double rangeMin,
                                    double rangeMax,
                                    double midpoint,
                                    double sharpness,
                                    float alpha) {
    if (!std::isfinite(rangeMin) || !std::isfinite(rangeMax)) {
        rangeMin = 0.0;
        rangeMax = 1.0;
    }
    if (rangeMax <= rangeMin) {
        rangeMax = rangeMin + 1.0;
    }
    if (!std::isfinite(value)) {
        value = rangeMin;
    }

    vtkSmartPointer<vtkColorTransferFunction> ctf =
        vtkSmartPointer<vtkColorTransferFunction>::New();
    ApplyColorMapToTransferFunction(
        ctf,
        preset,
        rangeMin,
        (rangeMin + rangeMax) * 0.5,
        rangeMax,
        midpoint,
        sharpness);

    double rgb[3] = {0.0, 0.0, 0.0};
    ctf->GetColor(std::clamp(value, rangeMin, rangeMax), rgb);
    return {
        static_cast<float>(std::clamp(rgb[0], 0.0, 1.0)),
        static_cast<float>(std::clamp(rgb[1], 0.0, 1.0)),
        static_cast<float>(std::clamp(rgb[2], 0.0, 1.0)),
        std::clamp(alpha, 0.0f, 1.0f)
    };
}

}  // namespace common
