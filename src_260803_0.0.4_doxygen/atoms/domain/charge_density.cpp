/**
 * @file charge_density.cpp
 * @brief ChargeDensity의 CHGCAR 로딩, grid 샘플링, 통계, 축 정렬 slice 추출을 구현한다.
 *
 * @details 파일 문법 분석은 infrastructure::ChgcarParser에 위임하고, 이 파일은
 * 파싱 결과를 z-fastest 내부 grid 표현으로 보관한 뒤 periodic lookup과 보간을 제공한다.
 */
#include "charge_density.h"
#include "../infrastructure/chgcar_parser.h"
#include "../../config/log_config.h"

#include <algorithm>
#include <numeric>
#include <cmath>
#include <fstream>

namespace atoms {
namespace domain {

ChargeDensity::ChargeDensity(
    const std::vector<float>& data,
    const std::array<int, 3>& gridShape,
    const float lattice[3][3]
) : m_data(data), m_gridShape(gridShape) {
    // 1. 호출자가 전달한 lattice matrix를 내부 상태로 복사한다.
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            m_lattice[i][j] = lattice[i][j];
        }
    }

    // 2. 좌표 변환과 통계 값은 생성 직후 사용할 수 있도록 즉시 계산한다.
    computeInverseLattice();
    updateStatistics();
}

std::unique_ptr<ChargeDensity> ChargeDensity::fromFile(const std::string& filePath) {
    // CHGCAR 문법과 atom/lattice/density block 해석은 전용 parser에 위임한다.
    auto result = infrastructure::ChgcarParser::parse(filePath);
    
    if (!result.success) {
        SPDLOG_ERROR("Failed to parse CHGCAR: {}", result.errorMessage);
        return nullptr;
    }
    
    // Parser 결과의 density/grid/lattice payload만 domain 객체로 감싼다.
    auto cd = std::make_unique<ChargeDensity>(
        result.density,
        result.gridShape,
        result.lattice
    );
    
    return cd;
}

void ChargeDensity::computeInverseLattice() {
    // 1. 3x3 determinant를 계산해 inverse 가능 여부를 확인한다.
    float det = 
        m_lattice[0][0] * (m_lattice[1][1] * m_lattice[2][2] - m_lattice[1][2] * m_lattice[2][1]) -
        m_lattice[0][1] * (m_lattice[1][0] * m_lattice[2][2] - m_lattice[1][2] * m_lattice[2][0]) +
        m_lattice[0][2] * (m_lattice[1][0] * m_lattice[2][1] - m_lattice[1][1] * m_lattice[2][0]);
    
    if (std::abs(det) < 1e-10f) {
        SPDLOG_ERROR("Singular lattice matrix");
        return;
    }
    
    // 2. adjugate matrix에 1/det를 곱해 inverse lattice를 구성한다.
    float invDet = 1.0f / det;
    
    m_invLattice[0][0] = (m_lattice[1][1] * m_lattice[2][2] - m_lattice[1][2] * m_lattice[2][1]) * invDet;
    m_invLattice[0][1] = (m_lattice[0][2] * m_lattice[2][1] - m_lattice[0][1] * m_lattice[2][2]) * invDet;
    m_invLattice[0][2] = (m_lattice[0][1] * m_lattice[1][2] - m_lattice[0][2] * m_lattice[1][1]) * invDet;
    
    m_invLattice[1][0] = (m_lattice[1][2] * m_lattice[2][0] - m_lattice[1][0] * m_lattice[2][2]) * invDet;
    m_invLattice[1][1] = (m_lattice[0][0] * m_lattice[2][2] - m_lattice[0][2] * m_lattice[2][0]) * invDet;
    m_invLattice[1][2] = (m_lattice[0][2] * m_lattice[1][0] - m_lattice[0][0] * m_lattice[1][2]) * invDet;
    
    m_invLattice[2][0] = (m_lattice[1][0] * m_lattice[2][1] - m_lattice[1][1] * m_lattice[2][0]) * invDet;
    m_invLattice[2][1] = (m_lattice[0][1] * m_lattice[2][0] - m_lattice[0][0] * m_lattice[2][1]) * invDet;
    m_invLattice[2][2] = (m_lattice[0][0] * m_lattice[1][1] - m_lattice[0][1] * m_lattice[1][0]) * invDet;
}

int ChargeDensity::flatIndex(int ix, int iy, int iz) const {
    // 1. 음수/초과 index를 periodic cell 안으로 되돌린다.
    ix = ((ix % m_gridShape[0]) + m_gridShape[0]) % m_gridShape[0];
    iy = ((iy % m_gridShape[1]) + m_gridShape[1]) % m_gridShape[1];
    iz = ((iz % m_gridShape[2]) + m_gridShape[2]) % m_gridShape[2];
    
    // 2. 내부 density order는 z-fastest이다: iz + iy * nz + ix * ny * nz.
    return iz + iy * m_gridShape[2] + ix * m_gridShape[1] * m_gridShape[2];
}

float ChargeDensity::getValue(int ix, int iy, int iz) const {
    return m_data[flatIndex(ix, iy, iz)];
}

float ChargeDensity::getInterpolatedValue(float fx, float fy, float fz) const {
    // 1. fractional coordinate를 [0, 1) 범위로 wrapping한다.
    fx = fx - std::floor(fx);
    fy = fy - std::floor(fy);
    fz = fz - std::floor(fz);
    
    // 2. fractional coordinate를 grid coordinate와 cell-local offset으로 나눈다.
    float gx = fx * m_gridShape[0];
    float gy = fy * m_gridShape[1];
    float gz = fz * m_gridShape[2];
    
    int ix0 = static_cast<int>(std::floor(gx));
    int iy0 = static_cast<int>(std::floor(gy));
    int iz0 = static_cast<int>(std::floor(gz));
    
    float dx = gx - ix0;
    float dy = gy - iy0;
    float dz = gz - iz0;
    
    // 3. 현재 cell corner 8개의 값을 periodic lookup으로 가져온다.
    float c000 = getValue(ix0, iy0, iz0);
    float c001 = getValue(ix0, iy0, iz0 + 1);
    float c010 = getValue(ix0, iy0 + 1, iz0);
    float c011 = getValue(ix0, iy0 + 1, iz0 + 1);
    float c100 = getValue(ix0 + 1, iy0, iz0);
    float c101 = getValue(ix0 + 1, iy0, iz0 + 1);
    float c110 = getValue(ix0 + 1, iy0 + 1, iz0);
    float c111 = getValue(ix0 + 1, iy0 + 1, iz0 + 1);
    
    // 4. x, y, z 순서로 삼선형 보간을 수행한다.
    float c00 = c000 * (1 - dx) + c100 * dx;
    float c01 = c001 * (1 - dx) + c101 * dx;
    float c10 = c010 * (1 - dx) + c110 * dx;
    float c11 = c011 * (1 - dx) + c111 * dx;
    
    float c0 = c00 * (1 - dy) + c10 * dy;
    float c1 = c01 * (1 - dy) + c11 * dy;
    
    return c0 * (1 - dz) + c1 * dz;
}

void ChargeDensity::getLattice(float lattice[3][3]) const {
    // 내부 lattice 배열을 호출자 제공 버퍼로 복사한다.
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            lattice[i][j] = m_lattice[i][j];
        }
    }
}

void ChargeDensity::updateStatistics() {
    // 빈 grid는 시각화 범위와 total charge를 모두 0으로 취급한다.
    if (m_data.empty()) {
        m_minValue = m_maxValue = m_totalCharge = 0.0f;
        return;
    }
    
    // 1. scalar range는 renderer/UI slider의 기본 범위로 사용된다.
    auto [minIt, maxIt] = std::minmax_element(m_data.begin(), m_data.end());
    m_minValue = *minIt;
    m_maxValue = *maxIt;
    
    // 2. grid 값 합을 구한 뒤 cell volume을 곱해 총량 추정값으로 보정한다.
    m_totalCharge = std::accumulate(m_data.begin(), m_data.end(), 0.0f);
    
    float volume = 
        m_lattice[0][0] * (m_lattice[1][1] * m_lattice[2][2] - m_lattice[1][2] * m_lattice[2][1]) -
        m_lattice[0][1] * (m_lattice[1][0] * m_lattice[2][2] - m_lattice[1][2] * m_lattice[2][0]) +
        m_lattice[0][2] * (m_lattice[1][0] * m_lattice[2][1] - m_lattice[1][1] * m_lattice[2][0]);
    
    m_totalCharge *= std::abs(volume);
    
    SPDLOG_DEBUG("ChargeDensity stats: min={:.4f}, max={:.4f}, total={:.4f}", 
                 m_minValue, m_maxValue, m_totalCharge);
}

float ChargeDensity::totalCharge() const {
    return m_totalCharge;
}

ChargeDensity::Slice2D ChargeDensity::getSlice(int plane, float position) const {
    Slice2D slice;
    
    // 1. 고정 축 위치를 periodic fractional coordinate로 정규화한다.
    position = position - std::floor(position);
    
    // 2. 요청된 축 정렬 plane에 맞춰 width/height와 고정 index를 결정한다.
    switch (plane) {
        case 0: // XY plane (z = const)
        {
            int iz = static_cast<int>(position * m_gridShape[2]);
            slice.width = m_gridShape[0];
            slice.height = m_gridShape[1];
            slice.data.resize(slice.width * slice.height);
            
            // z index를 고정하고 x-y grid를 row-major 2D 배열로 복사한다.
            for (int iy = 0; iy < m_gridShape[1]; ++iy) {
                for (int ix = 0; ix < m_gridShape[0]; ++ix) {
                    slice.data[iy * slice.width + ix] = getValue(ix, iy, iz);
                }
            }
            break;
        }
        case 1: // XZ plane (y = const)
        {
            int iy = static_cast<int>(position * m_gridShape[1]);
            slice.width = m_gridShape[0];
            slice.height = m_gridShape[2];
            slice.data.resize(slice.width * slice.height);
            
            // y index를 고정하고 x-z grid를 row-major 2D 배열로 복사한다.
            for (int iz = 0; iz < m_gridShape[2]; ++iz) {
                for (int ix = 0; ix < m_gridShape[0]; ++ix) {
                    slice.data[iz * slice.width + ix] = getValue(ix, iy, iz);
                }
            }
            break;
        }
        case 2: // YZ plane (x = const)
        {
            int ix = static_cast<int>(position * m_gridShape[0]);
            slice.width = m_gridShape[1];
            slice.height = m_gridShape[2];
            slice.data.resize(slice.width * slice.height);
            
            // x index를 고정하고 y-z grid를 row-major 2D 배열로 복사한다.
            for (int iz = 0; iz < m_gridShape[2]; ++iz) {
                for (int iy = 0; iy < m_gridShape[1]; ++iy) {
                    slice.data[iz * slice.width + iy] = getValue(ix, iy, iz);
                }
            }
            break;
        }
        default:
            SPDLOG_ERROR("Invalid slice plane: {}", plane);
            return slice;
    }
    
    // 3. 추출된 slice만의 scalar range를 계산한다.
    auto [minIt, maxIt] = std::minmax_element(slice.data.begin(), slice.data.end());
    slice.minVal = *minIt;
    slice.maxVal = *maxIt;
    
    return slice;
}

void ChargeDensity::normalize() {
    if (m_maxValue <= m_minValue) return;
    
    // 현재 통계의 min/max를 기준으로 모든 scalar 값을 [0, 1] 범위로 이동한다.
    float range = m_maxValue - m_minValue;
    for (auto& v : m_data) {
        v = (v - m_minValue) / range;
    }
    
    m_minValue = 0.0f;
    m_maxValue = 1.0f;
}

} // namespace domain
} // namespace atoms
