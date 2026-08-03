/**
 * @file atoms/infrastructure/magnetization_arrow_renderer.h
 * @brief 원자별 magnetization vector를 VTK arrow actor로 표시하는 renderer를 선언한다.
 *
 * @details MagnetizationArrowRenderer는 원자 위치와 magnetization vector sample을 받아 shaft cylinder와
 * cone head로 구성된 arrow geometry를 생성한다. public API 문서는 이 헤더에 두고, cpp에는 public API와
 * 중복되는 설명을 반복하지 않는다.
 *
 * @warning setSamples()와 scale 관련 setter는 내부 상태만 바꾸며 actor를 자동 재생성하지 않는다.
 * 표시 geometry에 반영하려면 호출자가 rebuild()를 호출해야 한다.
 */
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <vtkActor.h>
#include <vtkSmartPointer.h>

namespace atoms {
namespace infrastructure {

/**
 * @brief 하나의 magnetization arrow를 생성하기 위한 입력 sample.
 *
 * @details start는 arrow 시작점의 world/cartesian 좌표이고, vector는 방향과 상대 크기를 함께 담는
 * magnetization vector다. magnitude는 vector 길이로 사용되며, rebuild()에서 전체 sample 중 최대 magnitude를
 * 기준으로 arrow 길이를 정규화한다.
 */
struct MagnetizationArrowSample {
    std::array<double, 3> start = {0.0, 0.0, 0.0};  ///< arrow 시작점 world/cartesian 좌표.
    std::array<double, 3> vector = {0.0, 0.0, 0.0}; ///< arrow 방향과 크기를 담는 magnetization vector.
    double magnitude = 0.0;                         ///< vector 길이. 0 이하 sample은 rebuild()에서 제외된다.
    uint32_t atomId = 0;                            ///< 연결된 atom 고유 id.
    std::string element;                            ///< 표시/필터링에 사용할 원소 기호.
    std::string label;                              ///< UI나 debug 표시용 label.
    bool visible = true;                            ///< false이면 rebuild()에서 해당 arrow를 생성하지 않는다.
    bool isSurrounding = false;                     ///< 주변 원자에서 생성된 sample인지 여부.
    uint32_t originalAtomId = 0;                    ///< 주변 원자인 경우 원본 atom id.
};

/**
 * @brief magnetization vector sample들을 하나의 VTK actor로 병합해 관리하는 renderer.
 *
 * @details rebuild()는 visible sample마다 cylinder shaft와 cone head를 만들고, vtkAppendPolyData로 하나의
 * polydata actor에 병합한다. 생성된 actor는 VtkViewer::Instance().AddActor()로 scene에 등록되고,
 * clear()에서 제거된다.
 *
 * @note 이 클래스는 sample 계산이나 원자 선택 상태 계산을 담당하지 않는다. sample 구성은 상위 domain/UI
 * 경로에서 수행하고, 이 클래스는 rendering resource만 관리한다.
 */
class MagnetizationArrowRenderer {
public:
    /**
     * @brief 기본 표시 옵션을 가진 renderer를 생성한다.
     */
    MagnetizationArrowRenderer();

    /**
     * @brief 생성된 actor를 VtkViewer에서 제거한다.
     */
    ~MagnetizationArrowRenderer();

    /**
     * @brief rendering에 사용할 magnetization sample 목록을 교체한다.
     *
     * @param[in] samples 새 sample 목록.
     *
     * @post 기존 actor가 자동 재생성되지는 않는다. geometry 반영에는 rebuild()가 필요하다.
     */
    void setSamples(std::vector<MagnetizationArrowSample> samples);

    /**
     * @brief magnetization arrow actor의 전체 표시 상태를 설정한다.
     *
     * @details actor가 이미 있으면 VTK visibility에 즉시 반영하고 render를 요청한다.
     */
    void setVisible(bool visible);

    /**
     * @brief 전체 표시 상태를 반환한다.
     */
    bool isVisible() const { return m_visible; }

    /**
     * @brief arrow shaft 두께를 결정하는 scale factor를 설정한다.
     *
     * @details 값은 5.0~30.0으로 clamp된다. 값이 클수록 shaft radius가 작아진다.
     */
    void setArrowScaleFactor(float value);

    /**
     * @brief magnitude 정규화 뒤 적용할 arrow 길이 배율을 설정한다.
     *
     * @details 값은 0.1~10.0으로 clamp된다.
     */
    void setArrowLengthScale(float value);

    /**
     * @brief arrow head의 공통 크기 배율을 설정한다.
     *
     * @details 값은 1.0~5.0으로 clamp된다.
     */
    void setHeadScaleFactor(float value);

    /**
     * @brief arrow head cone radius 배율을 설정한다.
     *
     * @details 값은 1.0~5.0으로 clamp된다.
     */
    void setHeadRadiusFactor(float value);

    /**
     * @brief arrow head cone height 배율을 설정한다.
     *
     * @details 값은 1.0~5.0으로 clamp된다.
     */
    void setHeadHeightFactor(float value);

    /**
     * @brief arrow actor 색상을 RGB로 설정한다.
     *
     * @details 각 값은 0.0~1.0으로 clamp되며, actor가 이미 있으면 vtkProperty에 즉시 반영한다.
     */
    void setColor(float r, float g, float b);

    /**
     * @brief 현재 sample과 scale/color 상태로 VTK arrow actor를 재생성한다.
     *
     * @details 기존 actor는 clear()로 제거한 뒤 다시 만든다. sample이 없거나 최대 magnitude가 0이면 actor를
     * 생성하지 않는다.
     */
    void rebuild();

    /**
     * @brief 현재 생성된 VTK actor를 scene에서 제거한다.
     *
     * @note sample 목록과 표시 옵션 값은 유지한다.
     */
    void clear();

private:
    /**
     * @brief sample 목록에서 가장 큰 magnitude를 반환한다.
     */
    double maxSampleMagnitude() const;

    std::vector<MagnetizationArrowSample> m_samples; ///< 현재 renderer가 보유한 arrow sample 목록.
    vtkSmartPointer<vtkActor> m_actor;               ///< 병합된 magnetization arrow actor.
    bool m_visible = false;                          ///< actor 전체 visibility 상태.
    float m_arrowScaleFactor = 10.0f;                ///< shaft radius 산정용 scale factor.
    float m_arrowLengthScale = 1.0f;                 ///< magnitude 정규화 후 길이 배율.
    float m_headScaleFactor = 1.0f;                  ///< head radius/height 공통 배율.
    float m_headRadiusFactor = 1.0f;                 ///< head radius 추가 배율.
    float m_headHeightFactor = 1.0f;                 ///< head height 추가 배율.
    float m_color[3] = {0.95f, 0.25f, 0.15f};        ///< actor RGB color.
};

} // namespace infrastructure
} // namespace atoms
