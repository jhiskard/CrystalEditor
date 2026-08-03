/**
 * @file charge_density.h
 * @brief CHGCAR 계열 3D scalar grid를 보관하고 값 조회, 보간, slice 추출 API를 선언한다.
 *
 * @details ChargeDensity는 domain 계층의 데이터 표현이다. 파일 문법 처리는
 * infrastructure의 CHGCAR parser가 담당하고, isosurface/slice actor 생성은
 * charge density renderer가 담당한다.
 *
 * @warning `toFile()`, `getTransformed()`, `getCustomSlice()`, `smooth()`, `regridFFT()`는
 *          현재 헤더에 선언되어 있지만 이 파일 쌍의 cpp 구현이 없다. 새 호출 경로를
 *          추가하려면 구현 또는 선언 정리를 먼저 수행해야 한다.
 */
#pragma once

#include <vector>
#include <array>
#include <string>
#include <memory>
#include <cmath>

namespace atoms {
namespace domain {

/**
 * @brief 3D 전하 밀도 또는 scalar field grid를 저장하고 샘플링한다.
 *
 * pyrho의 `ChargeDensity` 개념을 C++ domain 객체로 옮긴 클래스이다. grid 값은
 * `[nx, ny, nz]` 차원의 주기적 3D scalar field이며, 내부 선형 배열은 z index가
 * 가장 빠르게 변하는 순서(`iz + iy * nz + ix * ny * nz`)를 사용한다.
 *
 * @note 이 클래스는 VTK actor, UI 상태, 파일 로딩 진행 상태를 직접 소유하지 않는다.
 * @warning grid shape와 data 크기 일치 여부는 생성 시 강제 검증하지 않는다. 호출자는
 *          `data.size() == nx * ny * nz` 조건을 보장해야 한다.
 */
class ChargeDensity {
public:
    /**
     * @brief 빈 charge density 객체를 생성한다.
     *
     * @note 기본 생성 후에는 grid shape가 초기화되지 않으므로 값 조회 전에 유효한
     *       데이터를 가진 객체로 대체해야 한다.
     */
    ChargeDensity() = default;
    
    /**
     * @brief grid data, grid shape, lattice matrix로 charge density 객체를 생성한다.
     *
     * @param[in] data z-fastest 순서의 scalar grid 값 배열.
     * @param[in] gridShape grid 차원 `[nx, ny, nz]`.
     * @param[in] lattice scalar field가 정의된 real-space lattice 3x3 행렬.
     *
     * @post lattice inverse와 min/max/total charge 통계가 계산된다.
     */
    ChargeDensity(
        const std::vector<float>& data,
        const std::array<int, 3>& gridShape,
        const float lattice[3][3]
    );
    
    /// @name 파일 I/O
    /// @{
    
    /**
     * @brief VASP CHGCAR 파일을 파싱해 ChargeDensity 객체를 생성한다.
     *
     * @param[in] filePath 읽을 CHGCAR 파일 경로.
     * @return 파싱에 성공하면 새 ChargeDensity 객체, 실패하면 `nullptr`.
     *
     * @see atoms::infrastructure::ChgcarParser
     */
    static std::unique_ptr<ChargeDensity> fromFile(const std::string& filePath);
    
    /**
     * @brief charge density를 CHGCAR 파일로 저장한다.
     *
     * @param[in] filePath 저장할 파일 경로.
     * @return 저장에 성공하면 `true`.
     *
     * @warning 현재 `charge_density.cpp`에 구현이 없다.
     */
    bool toFile(const std::string& filePath) const;

    /// @}
    
    /// @name 데이터 접근
    /// @{
    
    /**
     * @brief grid 차원 `[nx, ny, nz]`를 반환한다.
     *
     * @return 내부 grid shape 배열의 const 참조.
     */
    const std::array<int, 3>& gridShape() const { return m_gridShape; }
    
    /**
     * @brief lattice matrix를 출력 버퍼에 복사한다.
     *
     * @param[out] lattice `m_lattice` 값을 받을 3x3 행렬.
     */
    void getLattice(float lattice[3][3]) const;
    
    /**
     * @brief 원본 scalar grid 값 배열을 읽기 전용으로 반환한다.
     *
     * @return z-fastest 순서의 scalar grid 값 배열.
     */
    const std::vector<float>& data() const { return m_data; }

    /**
     * @brief 원본 scalar grid 값 배열을 수정 가능한 참조로 반환한다.
     *
     * @return z-fastest 순서의 scalar grid 값 배열.
     *
     * @warning 반환된 참조로 값을 변경한 뒤에는 `updateStatistics()`를 호출해야
     *          min/max/total charge가 최신 상태가 된다.
     */
    std::vector<float>& data() { return m_data; }
    
    /**
     * @brief 특정 grid index의 scalar 값을 반환한다.
     *
     * index는 periodic wrapping을 적용하므로 음수 또는 grid shape를 넘는 값도 허용된다.
     *
     * @param[in] ix x축 grid index.
     * @param[in] iy y축 grid index.
     * @param[in] iz z축 grid index.
     * @return 해당 grid point의 scalar 값.
     */
    float getValue(int ix, int iy, int iz) const;
    
    /**
     * @brief fractional coordinate에서 삼선형 보간된 scalar 값을 반환한다.
     *
     * @param[in] fx x축 fractional coordinate.
     * @param[in] fy y축 fractional coordinate.
     * @param[in] fz z축 fractional coordinate.
     * @return periodic wrapping 후 삼선형 보간으로 계산한 scalar 값.
     */
    float getInterpolatedValue(float fx, float fy, float fz) const;
    
    /**
     * @brief 현재 grid data의 최소값을 반환한다.
     *
     * @return 마지막 `updateStatistics()` 기준 최소 scalar 값.
     */
    float minValue() const { return m_minValue; }

    /**
     * @brief 현재 grid data의 최대값을 반환한다.
     *
     * @return 마지막 `updateStatistics()` 기준 최대 scalar 값.
     */
    float maxValue() const { return m_maxValue; }
    
    /**
     * @brief lattice volume이 반영된 총 전하량 추정값을 반환한다.
     *
     * @return 마지막 `updateStatistics()` 기준 총 전하량.
     */
    float totalCharge() const;

    /// @}
    
    /// @name 변환과 슬라이스
    /// @{
    
    /**
     * @brief supercell 또는 rotation 행렬로 grid를 변환한 ChargeDensity를 반환한다.
     *
     * pyrho의 `get_transformed()` 메서드에 대응하는 API 선언이다.
     *
     * @param[in] scMatrix 3x3 정수 변환 행렬.
     * @param[in] gridOut 출력 grid 크기. `nullptr`이면 자동 계산을 의도한다.
     * @param[in] upSample 업샘플링 계수.
     * @return 변환된 ChargeDensity 객체.
     *
     * @warning 현재 `charge_density.cpp`에 구현이 없다.
     */
    std::unique_ptr<ChargeDensity> getTransformed(
        const int scMatrix[3][3],
        const std::array<int, 3>* gridOut = nullptr,
        int upSample = 1
    ) const;
    
    /**
     * @brief 2D slice 결과와 표시 범위를 담는다.
     */
    struct Slice2D {
        std::vector<float> data; ///< row-major 2D scalar 값 배열.
        int width;               ///< slice x 방향 sample 수.
        int height;              ///< slice y 방향 sample 수.
        float minVal;            ///< slice 내부 최소 scalar 값.
        float maxVal;            ///< slice 내부 최대 scalar 값.
    };

    /**
     * @brief 축 정렬 평면의 2D slice를 추출한다.
     *
     * @param[in] plane slice 평면. `0=XY(z 고정)`, `1=XZ(y 고정)`, `2=YZ(x 고정)`.
     * @param[in] position 고정 축의 fractional position. periodic wrapping을 적용한다.
     * @return slice data, width, height, min/max를 담은 구조체.
     *
     * @pre `plane`은 0, 1, 2 중 하나여야 한다.
     */
    Slice2D getSlice(int plane, float position) const;
    
    /**
     * @brief 임의 평면 기준의 2D slice를 추출한다.
     *
     * @param[in] normal fractional coordinate 기준 평면 법선 벡터.
     * @param[in] origin fractional coordinate 기준 평면 원점.
     * @param[in] resolution 출력 slice의 가로/세로 해상도.
     * @return 임의 평면에서 샘플링한 slice 결과.
     *
     * @warning 현재 `charge_density.cpp`에 구현이 없다.
     */
    Slice2D getCustomSlice(
        const float normal[3],
        const float origin[3],
        int resolution = 256
    ) const;

    /// @}
    
    /// @name 유틸리티
    /// @{
    
    /**
     * @brief grid data의 min/max와 lattice volume 반영 total charge를 다시 계산한다.
     *
     * @post `m_minValue`, `m_maxValue`, `m_totalCharge`가 현재 `m_data` 기준으로 갱신된다.
     */
    void updateStatistics();
    
    /**
     * @brief scalar grid 값을 현재 min/max 기준으로 0~1 범위로 정규화한다.
     *
     * @post 정규화가 수행되면 `m_minValue=0`, `m_maxValue=1`로 갱신된다.
     * @note `m_totalCharge`는 이 함수에서 재계산하지 않는다.
     */
    void normalize();
    
    /**
     * @brief Gaussian smoothing을 적용한다.
     *
     * @param[in] sigma Gaussian kernel의 표준편차.
     *
     * @warning 현재 `charge_density.cpp`에 구현이 없다.
     */
    void smooth(float sigma = 1.0f);

    /// @}

private:
    std::vector<float> m_data;      ///< 3D scalar grid data. 선형 index는 z가 가장 빠르다.
    std::array<int, 3> m_gridShape; ///< Grid 차원 `[nx, ny, nz]`.
    float m_lattice[3][3];          ///< Scalar field가 정의된 real-space lattice vector 행렬.
    float m_invLattice[3][3];       ///< Fractional/Cartesian 변환에 사용할 inverse lattice 행렬.
    
    float m_minValue = 0.0f;    ///< 마지막 통계 갱신 기준 최소 scalar 값.
    float m_maxValue = 0.0f;    ///< 마지막 통계 갱신 기준 최대 scalar 값.
    float m_totalCharge = 0.0f; ///< 마지막 통계 갱신 기준 lattice volume 반영 총 전하량.
    
    /**
     * @brief `m_lattice`의 3x3 inverse matrix를 `m_invLattice`에 계산한다.
     *
     * @warning singular lattice이면 오류 로그를 남기고 기존 `m_invLattice` 값은 보장하지 않는다.
     */
    void computeInverseLattice();

    /**
     * @brief periodic wrapping을 적용한 3D grid index를 선형 index로 변환한다.
     *
     * @param[in] ix x축 grid index.
     * @param[in] iy y축 grid index.
     * @param[in] iz z축 grid index.
     * @return z-fastest 내부 배열의 선형 index.
     */
    int flatIndex(int ix, int iy, int iz) const;
    
    /**
     * @brief 3D FFT 기반 재격자화 보간을 수행한다.
     *
     * pyrho 방식의 regrid 처리를 의도한 helper 선언이다.
     *
     * @param[in] input 입력 scalar grid.
     * @param[in] inShape 입력 grid shape.
     * @param[out] output 출력 scalar grid.
     * @param[in] outShape 출력 grid shape.
     *
     * @warning 현재 `charge_density.cpp`에 구현이 없다.
     */
    void regridFFT(
        const std::vector<float>& input,
        const std::array<int, 3>& inShape,
        std::vector<float>& output,
        const std::array<int, 3>& outShape
    ) const;
};

} // namespace domain
} // namespace atoms
