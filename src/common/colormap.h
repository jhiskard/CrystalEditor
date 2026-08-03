/**
 * @file colormap.h
 * @brief Mesh volume과 charge density 계열 렌더링이 공유하는 colormap public API를 선언한다.
 *
 * @details 이 헤더는 preset enum, UI combo용 label 접근자, 정규화 색상 샘플링,
 * VTK lookup table/transfer function 적용 함수를 제공한다. VTK 객체 생성과 소유,
 * 실제 volume/slice pipeline 구성, UI widget 렌더링은 호출부의 책임이다.
 *
 * @note VTK 타입은 포인터 인자로만 사용하므로 forward declaration으로 include 비용을 낮춘다.
 * @warning ColorMapPreset의 숫자 값은 UI index와 저장값으로 쓰일 수 있다.
 * 새 preset은 기존 값을 재정렬하지 말고 Count 앞에 추가한 뒤 label 배열과 switch 문을 함께 갱신한다.
 */

#pragma once

#include <array>
#include <cstddef>

class vtkColorTransferFunction;
class vtkLookupTable;

namespace common {

/**
 * @brief 프로젝트 공통 colormap preset 식별자.
 *
 * @details Mesh volume, charge density slice/isosurface UI가 같은 enum 값을 공유한다.
 * 정수 변환 함수는 ImGui combo index와 저장된 설정값을 이 enum으로 안전하게 되돌리는 용도이다.
 */
enum class ColorMapPreset {
    Grayscale = 0, ///< 흑백 선형 ramp.
    Rainbow = 1, ///< 파랑-초록-빨강으로 이어지는 기본 rainbow ramp.
    CoolToWarm = 2, ///< 차가운 파랑에서 흰색을 거쳐 따뜻한 빨강으로 이어지는 ramp.
    Viridis = 3, ///< perceptual colormap 계열의 Viridis 근사 ramp.
    Plasma = 4, ///< perceptual colormap 계열의 Plasma 근사 ramp.
    Count ///< 실제 preset이 아닌 개수 계산용 sentinel.
};

/// UI combo item 수와 preset index 검증 기준.
constexpr int kColorMapPresetCount = static_cast<int>(ColorMapPreset::Count);

/**
 * @brief 정수 index를 유효한 colormap preset index로 보정한다.
 *
 * @param[in] index UI 또는 저장 설정에서 읽은 후보 index.
 * @param[in] fallback index가 범위를 벗어났을 때 사용할 preset.
 * @return 유효한 preset index. fallback도 유효하지 않으면 Grayscale index를 반환한다.
 */
int ClampColorMapPresetIndex(int index, ColorMapPreset fallback = ColorMapPreset::Grayscale);

/**
 * @brief 정수 index를 ColorMapPreset 값으로 변환한다.
 *
 * @param[in] index UI 또는 저장 설정에서 읽은 후보 index.
 * @param[in] fallback index가 범위를 벗어났을 때 사용할 preset.
 * @return 유효한 ColorMapPreset 값.
 */
ColorMapPreset ColorMapPresetFromIndex(int index, ColorMapPreset fallback = ColorMapPreset::Grayscale);

/**
 * @brief ColorMapPreset 값을 UI/storage index로 변환한다.
 *
 * @param[in] preset 변환할 preset.
 * @return 유효한 preset index. 알 수 없는 값은 Grayscale index로 fallback한다.
 */
int ColorMapPresetToIndex(ColorMapPreset preset);

/**
 * @brief 단일 colormap preset의 UI 표시 label을 반환한다.
 *
 * @param[in] preset label을 조회할 preset.
 * @return 정적 저장 기간을 갖는 null-terminated label 문자열.
 */
const char* GetColorMapPresetLabel(ColorMapPreset preset);

/**
 * @brief ImGui combo 등에 전달할 colormap label 배열을 반환한다.
 *
 * @return kColorMapPresetCount개 label을 담은 정적 배열 포인터.
 * @warning 반환 포인터의 수명은 프로그램 전체와 같지만, item 개수는 반드시
 * kColorMapPresetCount를 함께 사용해 제한해야 한다.
 */
const char* const* GetColorMapPresetLabels();

/**
 * @brief 정규화 위치 t에서 preset 색상을 RGB로 평가한다.
 *
 * @param[in] preset 평가할 colormap preset.
 * @param[in] t 0.0~1.0 범위의 정규화 위치. 범위를 벗어나면 clamp된다.
 * @param[out] r 0.0~1.0 범위의 red 성분.
 * @param[out] g 0.0~1.0 범위의 green 성분.
 * @param[out] b 0.0~1.0 범위의 blue 성분.
 *
 * @note VTK 객체를 만들지 않는 가벼운 샘플링 경로이다.
 */
void EvaluateColorMap(ColorMapPreset preset, float t, float& r, float& g, float& b);

/**
 * @brief 기존 vtkLookupTable에 preset 색상 table 값을 채운다.
 *
 * @param[in,out] lut 색상 table을 갱신할 VTK lookup table. nullptr이면 아무 작업도 하지 않는다.
 * @param[in] preset 적용할 colormap preset.
 *
 * @post table value가 alpha 1.0의 RGB ramp로 채워지고 Build()가 호출된다.
 * @note 함수는 lut를 소유하지 않으며, table size가 0 이하이면 256개 table value를 사용한다.
 */
void ApplyColorMapToLookupTable(vtkLookupTable* lut, ColorMapPreset preset);

/**
 * @brief 기존 vtkColorTransferFunction에 preset stop을 등록한다.
 *
 * @param[in,out] ctf 색상 transfer function. nullptr이면 아무 작업도 하지 않는다.
 * @param[in] preset 적용할 colormap preset.
 * @param[in] rangeMin scalar 범위 최소값.
 * @param[in] midValue 호출부 window/level 중심값. 현재 point 배치에는 직접 쓰지 않고 범위 검증 호환 인자로 유지한다.
 * @param[in] rangeMax scalar 범위 최대값.
 * @param[in] midpoint VTK AddRGBPoint에 전달할 midpoint 값.
 * @param[in] sharpness VTK AddRGBPoint에 전달할 sharpness 값.
 *
 * @post 기존 point를 모두 지운 뒤 rangeMin~rangeMax에 preset stop을 다시 배치한다.
 * @warning rangeMax <= rangeMin이면 내부에서 rangeMax를 rangeMin + 1.0으로 보정한다.
 */
void ApplyColorMapToTransferFunction(vtkColorTransferFunction* ctf,
                                     ColorMapPreset preset,
                                     double rangeMin,
                                     double midValue,
                                     double rangeMax,
                                     double midpoint = 0.5,
                                     double sharpness = 0.0);

/**
 * @brief scalar 값 하나를 preset 기반 RGBA 색상으로 샘플링한다.
 *
 * @param[in] preset 평가할 colormap preset.
 * @param[in] value 색상을 얻을 scalar 값.
 * @param[in] rangeMin scalar 범위 최소값. finite하지 않으면 0.0으로 보정된다.
 * @param[in] rangeMax scalar 범위 최대값. finite하지 않거나 rangeMin 이하이면 보정된다.
 * @param[in] midpoint transfer function 생성 시 전달할 midpoint 값.
 * @param[in] sharpness transfer function 생성 시 전달할 sharpness 값.
 * @param[in] alpha 반환할 alpha 성분. 0.0~1.0으로 clamp된다.
 * @return 0.0~1.0 범위로 clamp된 RGBA 배열.
 *
 * @warning 호출할 때마다 vtkColorTransferFunction을 새로 만든다. 대량 voxel/point 반복 처리에는
 * EvaluateColorMap() 또는 호출부에서 재사용하는 transfer function을 우선 검토한다.
 */
std::array<float, 4> SampleColorMap(ColorMapPreset preset,
                                    double value,
                                    double rangeMin,
                                    double rangeMax,
                                    double midpoint,
                                    double sharpness,
                                    float alpha = 1.0f);

}  // namespace common
