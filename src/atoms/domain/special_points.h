/**
 * @file special_points.h
 * @brief Brillouin zone 경로 생성을 위한 특수 k-point, 기본 경로, 보간 헬퍼를 제공한다.
 */
#pragma once

#include "../../config/log_config.h"

#include <map>
#include <string>
#include <array>
#include <vector>

namespace atoms {
namespace domain {

/**
 * @brief reciprocal cell 기준의 특수 k-point 분수 좌표.
 *
 * 좌표 성분은 reciprocal basis에 대한 분수 좌표이며,
 * @ref SpecialPointsDatabase::fractionalToCartesian()에서 Cartesian k-space 좌표로 변환된다.
 */
using SpecialPoint = std::array<double, 3>;

/**
 * @brief 특수점 라벨과 분수 좌표를 연결하는 맵.
 *
 * 라벨은 `"G"`, `"X"`, `"M"`처럼 ASCII 문자열로 저장된다. UI에서 감마 기호가 필요하면
 * 표시 계층에서 `"G"`를 `Γ`로 변환한다.
 */
using SpecialPointsMap = std::map<std::string, SpecialPoint>;

/**
 * @brief 격자 유형별 특수점과 기본 BZ path를 제공하는 header-only 데이터베이스.
 *
 * Python 구현의 `get_cellinfo()` 및 `special_points` 역할을 C++ 정적 유틸리티로 옮긴
 * 모듈이다. 지원 lattice type 문자열은 `"cubic"`, `"fcc"`, `"bcc"`,
 * `"tetragonal"`, `"orthorhombic"`, `"hexagonal"`이다.
 *
 * @note 이 클래스는 상태를 보유하지 않으며 모든 함수는 값을 새로 반환한다.
 * @warning 지원되지 않는 lattice type은 cubic 특수점/경로로 폴백한다. BZ UI에서
 *          자동 판별 결과와 path 문자열을 함께 검증해야 한다.
 */
class SpecialPointsDatabase {
public:
    /**
     * @brief simple cubic 격자의 특수점 분수 좌표를 반환한다.
     *
     * @return `G`, `M`, `R`, `X` 라벨을 포함하는 특수점 맵.
     */
    static SpecialPointsMap getCubicPoints() {
        return {
            {"G", {0.0, 0.0, 0.0}},
            {"M", {0.5, 0.5, 0.0}},
            {"R", {0.5, 0.5, 0.5}},
            {"X", {0.0, 0.5, 0.0}}
        };
    }
    
    /**
     * @brief face-centered cubic primitive cell의 특수점 분수 좌표를 반환한다.
     *
     * @return `G`, `K`, `L`, `U`, `W`, `X` 라벨을 포함하는 특수점 맵.
     */
    static SpecialPointsMap getFCCPoints() {
        return {
            {"G", {0.0, 0.0, 0.0}},
            {"K", {3.0/8.0, 3.0/8.0, 3.0/4.0}},
            {"L", {0.5, 0.5, 0.5}},
            {"U", {5.0/8.0, 1.0/4.0, 5.0/8.0}},
            {"W", {0.5, 1.0/4.0, 3.0/4.0}},
            {"X", {0.5, 0.0, 0.5}}
        };
    }
    
    /**
     * @brief body-centered cubic primitive cell의 특수점 분수 좌표를 반환한다.
     *
     * @return `G`, `H`, `P`, `N` 라벨을 포함하는 특수점 맵.
     */
    static SpecialPointsMap getBCCPoints() {
        return {
            {"G", {0.0, 0.0, 0.0}},
            {"H", {0.5, -0.5, 0.5}},
            {"P", {0.25, 0.25, 0.25}},
            {"N", {0.0, 0.0, 0.5}}
        };
    }
    
    /**
     * @brief tetragonal 격자의 특수점 분수 좌표를 반환한다.
     *
     * @return `G`, `A`, `M`, `R`, `X`, `Z` 라벨을 포함하는 특수점 맵.
     */
    static SpecialPointsMap getTetragonalPoints() {
        return {
            {"G", {0.0, 0.0, 0.0}},
            {"A", {0.5, 0.5, 0.5}},
            {"M", {0.5, 0.5, 0.0}},
            {"R", {0.0, 0.5, 0.5}},
            {"X", {0.0, 0.5, 0.0}},
            {"Z", {0.0, 0.0, 0.5}}
        };
    }
    
    /**
     * @brief orthorhombic 격자의 특수점 분수 좌표를 반환한다.
     *
     * @return `G`, `R`, `S`, `T`, `U`, `X`, `Y`, `Z` 라벨을 포함하는 특수점 맵.
     */
    static SpecialPointsMap getOrthorhombicPoints() {
        return {
            {"G", {0.0, 0.0, 0.0}},
            {"R", {0.5, 0.5, 0.5}},
            {"S", {0.5, 0.5, 0.0}},
            {"T", {0.0, 0.5, 0.5}},
            {"U", {0.5, 0.0, 0.5}},
            {"X", {0.5, 0.0, 0.0}},
            {"Y", {0.0, 0.5, 0.0}},
            {"Z", {0.0, 0.0, 0.5}}
        };
    }
    
    /**
     * @brief hexagonal 격자의 특수점 분수 좌표를 반환한다.
     *
     * @return `G`, `A`, `H`, `K`, `L`, `M` 라벨을 포함하는 특수점 맵.
     */
    static SpecialPointsMap getHexagonalPoints() {
        return {
            {"G", {0.0, 0.0, 0.0}},
            {"A", {0.0, 0.0, 0.5}},
            {"H", {1.0/3.0, 1.0/3.0, 0.5}},
            {"K", {1.0/3.0, 1.0/3.0, 0.0}},
            {"L", {0.5, 0.0, 0.5}},
            {"M", {0.5, 0.0, 0.0}}
        };
    }
    
    /**
     * @brief lattice type에 대응하는 기본 BZ path 문자열을 반환한다.
     *
     * @param latticeType 특수점 세트를 선택할 lattice type 문자열.
     * @return path parser가 해석할 기본 경로 문자열. 지원하지 않는 값은 cubic 경로를 반환한다.
     */
    static std::string getDefaultPath(const std::string& latticeType) {
        static const std::map<std::string, std::string> defaultPaths = {
            {"cubic", "GXMGRX,MR"},
            {"fcc", "GXWKGLUWLK,UX"},
            {"bcc", "GHNGPH,PN"},
            {"tetragonal", "GXMGZRAZXR,MA"},
            {"orthorhombic", "GXSYGZURTZ,YT,UX,SR"},
            {"hexagonal", "GMKGALHA,LM,KH"}
        };
        
        auto it = defaultPaths.find(latticeType);
        if (it != defaultPaths.end()) {
            return it->second;
        }
        
        // BZ path가 비어 렌더링이 중단되지 않도록 cubic 경로로 폴백한다.
        return "GXMGRX";
    }
    
    /**
     * @brief lattice type에 대응하는 특수점 맵을 반환한다.
     *
     * @param latticeType 특수점 세트를 선택할 lattice type 문자열.
     * @return 선택된 lattice type의 특수점 맵. 지원하지 않는 값은 cubic 특수점을 반환한다.
     */
    static SpecialPointsMap getSpecialPoints(const std::string& latticeType) {
        if (latticeType == "cubic") return getCubicPoints();
        if (latticeType == "fcc") return getFCCPoints();
        if (latticeType == "bcc") return getBCCPoints();
        if (latticeType == "tetragonal") return getTetragonalPoints();
        if (latticeType == "orthorhombic") return getOrthorhombicPoints();
        if (latticeType == "hexagonal") return getHexagonalPoints();
        
        // 지원되지 않는 lattice type은 가장 보편적인 cubic 특수점으로 처리한다.
        return getCubicPoints();
    }

    /**
     * @brief reciprocal basis 분수 좌표를 Cartesian k-space 좌표로 변환한다.
     *
     * Python 기준식은 `ckpts = np.dot(skpts, icell.T) * 2π`이다. 이 코드의
     * `icell`은 이미 `2π * inv(cell).T`가 반영된 행렬로 전달되므로 추가 2π
     * 배율은 적용하지 않는다.
     *
     * @param fractional 특수점 정의에 저장된 reciprocal fractional coordinate.
     * @param icell 2π 스케일이 포함된 3x3 역격자 행렬.
     * @return Cartesian k-space 좌표.
     */
    static std::array<double, 3> fractionalToCartesian(
        const SpecialPoint& fractional,
        const double icell[3][3])
    {
        std::array<double, 3> cartesian = {0.0, 0.0, 0.0};
        
        // fractional row vector와 icell.T의 곱을 성분별로 계산한다.
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                cartesian[i] += fractional[j] * icell[j][i];
            }
        }
        
        return cartesian;
    }

    /**
     * @brief float cell matrix에서 lattice type을 자동 추정한다.
     *
     * @param matrix 격자 벡터 3x3 행렬. `matrix[0]`, `matrix[1]`, `matrix[2]`는
     *        각각 a1, a2, a3 벡터이다.
     * @return `getSpecialPoints()`와 `getDefaultPath()`에 전달 가능한 lattice type 문자열.
     *
     * @note 내부 판별 로직은 double overload와 동일하며, 입력만 double로 승격한다.
     */
    static std::string detectLatticeType(const float matrix[3][3]) {
        // 판별 기준을 한 곳에 유지하기 위해 float 입력만 double 행렬로 변환한다.
        double matrixDouble[3][3];
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                matrixDouble[i][j] = static_cast<double>(matrix[i][j]);
            }
        }
        return detectLatticeType(matrixDouble);
    }
    
    /**
     * @brief double cell matrix의 길이와 각도를 기준으로 lattice type을 자동 추정한다.
     *
     * 지원 판별 순서는 simple cubic, FCC primitive, BCC primitive, tetragonal,
     * orthorhombic, hexagonal이다. 어떤 조건에도 맞지 않으면 cubic으로 폴백한다.
     *
     * @param matrix 격자 벡터 3x3 행렬. `matrix[0]`, `matrix[1]`, `matrix[2]`는
     *        각각 a1, a2, a3 벡터이다.
     * @return `getSpecialPoints()`와 `getDefaultPath()`에 전달 가능한 lattice type 문자열.
     *
     * @warning 영벡터 또는 거의 영벡터가 포함된 cell은 각도 계산에서 유효하지 않은
     *          결과를 만들 수 있으므로 호출 전에 cell 유효성을 보장해야 한다.
     */
    static std::string detectLatticeType(const double matrix[3][3]) {
        // 1. 각 cell basis vector의 길이를 계산한다.
        double a = std::sqrt(
            matrix[0][0] * matrix[0][0] +
            matrix[0][1] * matrix[0][1] +
            matrix[0][2] * matrix[0][2]
        );
        
        double b = std::sqrt(
            matrix[1][0] * matrix[1][0] +
            matrix[1][1] * matrix[1][1] +
            matrix[1][2] * matrix[1][2]
        );
        
        double c = std::sqrt(
            matrix[2][0] * matrix[2][0] +
            matrix[2][1] * matrix[2][1] +
            matrix[2][2] * matrix[2][2]
        );
        
        // 2. 벡터 내적으로 각도 계산에 사용할 cosine 값을 구한다.
        auto dotProduct = [&](int i, int j) -> double {
            return matrix[i][0] * matrix[j][0] +
                matrix[i][1] * matrix[j][1] +
                matrix[i][2] * matrix[j][2];
        };
        
        double cos_alpha = dotProduct(1, 2) / (b * c);  // a2 · a3
        double cos_beta  = dotProduct(0, 2) / (a * c);  // a1 · a3
        double cos_gamma = dotProduct(0, 1) / (a * b);  // a1 · a2
        
        // 3. acos 입력 범위를 보정한 뒤 degree 단위의 cell angle로 변환한다.
        double alpha = std::acos(std::max(-1.0, std::min(1.0, cos_alpha))) * 180.0 / M_PI;
        double beta  = std::acos(std::max(-1.0, std::min(1.0, cos_beta)))  * 180.0 / M_PI;
        double gamma = std::acos(std::max(-1.0, std::min(1.0, cos_gamma))) * 180.0 / M_PI;
        
        // 4. 자동 판별 결과를 추적할 수 있도록 입력 cell parameter를 로그로 남긴다.
        SPDLOG_INFO("========================================");
        SPDLOG_INFO("Lattice Type Detection - Cell Parameters");
        SPDLOG_INFO("========================================");
        SPDLOG_INFO("Lattice vectors:");
        SPDLOG_INFO("  a1 = ({:.6f}, {:.6f}, {:.6f})", matrix[0][0], matrix[0][1], matrix[0][2]);
        SPDLOG_INFO("  a2 = ({:.6f}, {:.6f}, {:.6f})", matrix[1][0], matrix[1][1], matrix[1][2]);
        SPDLOG_INFO("  a3 = ({:.6f}, {:.6f}, {:.6f})", matrix[2][0], matrix[2][1], matrix[2][2]);
        SPDLOG_INFO("");
        SPDLOG_INFO("Cell parameters:");
        SPDLOG_INFO("  Lengths: a = {:.6f}, b = {:.6f}, c = {:.6f}", a, b, c);
        SPDLOG_INFO("  Angles:  α = {:.3f}°, β = {:.3f}°, γ = {:.3f}°", alpha, beta, gamma);
        SPDLOG_INFO("");
        
        // 5. 실수 오차와 사용자 입력 흔들림을 흡수할 판별 허용 오차를 설정한다.
        const double LENGTH_TOL = 0.01;  // 길이 비교 허용 오차 (1%)
        const double ANGLE_TOL = 1.0;    // 각도 비교 허용 오차 (1도)
        
        // 6. Conventional simple cubic: a = b = c, alpha = beta = gamma = 90°.
        if (isLengthEqual(a, b, LENGTH_TOL) && 
            isLengthEqual(b, c, LENGTH_TOL) &&
            isAngleEqual(alpha, 90.0, ANGLE_TOL) &&
            isAngleEqual(beta, 90.0, ANGLE_TOL) &&
            isAngleEqual(gamma, 90.0, ANGLE_TOL)) {
            
            SPDLOG_INFO("Detected lattice type: CUBIC (simple cubic)");
            SPDLOG_INFO("  Criteria: a ≈ b ≈ c, α = β = γ = 90°");
            SPDLOG_INFO("========================================");
            return "cubic";
        }
        
        // 7. FCC primitive cell: 같은 길이의 세 basis vector가 60°로 만난다.
        if (isLengthEqual(a, b, LENGTH_TOL) && 
            isLengthEqual(b, c, LENGTH_TOL) &&
            isAngleEqual(alpha, 60.0, ANGLE_TOL) &&
            isAngleEqual(beta, 60.0, ANGLE_TOL) &&
            isAngleEqual(gamma, 60.0, ANGLE_TOL)) {
            
            SPDLOG_INFO("Detected lattice type: FCC (face-centered cubic, primitive cell)");
            SPDLOG_INFO("  Criteria: a ≈ b ≈ c, α = β = γ = 60°");
            SPDLOG_INFO("========================================");
            return "fcc";
        }
        
        // 8. BCC primitive cell: 같은 길이의 세 basis vector가 arccos(-1/3)로 만난다.
        const double BCC_ANGLE = std::acos(-1.0/3.0) * 180.0 / M_PI;  // ≈ 109.47°
        const double BCC_ANGLE_TOL = 2.0;  // BCC는 조금 더 넓은 허용 오차
        
        if (isLengthEqual(a, b, LENGTH_TOL) && 
            isLengthEqual(b, c, LENGTH_TOL) &&
            isAngleEqual(alpha, BCC_ANGLE, BCC_ANGLE_TOL) &&
            isAngleEqual(beta, BCC_ANGLE, BCC_ANGLE_TOL) &&
            isAngleEqual(gamma, BCC_ANGLE, BCC_ANGLE_TOL)) {
            
            SPDLOG_INFO("Detected lattice type: BCC (body-centered cubic, primitive cell)");
            SPDLOG_INFO("  Criteria: a ≈ b ≈ c, α = β = γ ≈ {:.3f}°", BCC_ANGLE);
            SPDLOG_INFO("========================================");
            return "bcc";
        }
        
        // 9. Tetragonal: a = b != c, alpha = beta = gamma = 90°.
        if (isLengthEqual(a, b, LENGTH_TOL) && 
            !isLengthEqual(a, c, LENGTH_TOL) &&
            isAngleEqual(alpha, 90.0, ANGLE_TOL) &&
            isAngleEqual(beta, 90.0, ANGLE_TOL) &&
            isAngleEqual(gamma, 90.0, ANGLE_TOL)) {
            
            SPDLOG_INFO("Detected lattice type: TETRAGONAL");
            SPDLOG_INFO("  Criteria: a ≈ b ≠ c, α = β = γ = 90°");
            SPDLOG_INFO("========================================");
            return "tetragonal";
        }
        
        // 10. Orthorhombic: 세 길이가 모두 다르고 세 각도는 모두 90°이다.
        if (!isLengthEqual(a, b, LENGTH_TOL) && 
            !isLengthEqual(b, c, LENGTH_TOL) && 
            !isLengthEqual(a, c, LENGTH_TOL) &&
            isAngleEqual(alpha, 90.0, ANGLE_TOL) &&
            isAngleEqual(beta, 90.0, ANGLE_TOL) &&
            isAngleEqual(gamma, 90.0, ANGLE_TOL)) {
            
            SPDLOG_INFO("Detected lattice type: ORTHORHOMBIC");
            SPDLOG_INFO("  Criteria: a ≠ b ≠ c, α = β = γ = 90°");
            SPDLOG_INFO("========================================");
            return "orthorhombic";
        }
        
        // 11. Hexagonal: a = b != c, alpha = beta = 90°, gamma = 120°.
        if (isLengthEqual(a, b, LENGTH_TOL) && 
            !isLengthEqual(a, c, LENGTH_TOL) &&
            isAngleEqual(alpha, 90.0, ANGLE_TOL) &&
            isAngleEqual(beta, 90.0, ANGLE_TOL) &&
            isAngleEqual(gamma, 120.0, ANGLE_TOL)) {
            
            SPDLOG_INFO("Detected lattice type: HEXAGONAL");
            SPDLOG_INFO("  Criteria: a ≈ b ≠ c, α = β = 90°, γ = 120°");
            SPDLOG_INFO("========================================");
            return "hexagonal";
        }
        
        // 12. 지원 규칙으로 판별하지 못한 cell은 기존 동작대로 cubic으로 폴백한다.
        SPDLOG_WARN("Could not match any standard lattice type");
        SPDLOG_WARN("  Defaulting to: CUBIC");
        SPDLOG_INFO("========================================");
        return "cubic";
    }

private:
    /**
     * @brief 두 길이가 상대 허용 오차 내에서 같은지 비교한다.
     *
     * @param val1 첫 번째 길이.
     * @param val2 두 번째 길이.
     * @param tolerance 상대 허용 오차. 예: `0.01`은 1% 허용 오차를 의미한다.
     * @return 두 길이의 차이가 상대 허용 오차보다 작으면 `true`.
     */
    static bool isLengthEqual(double val1, double val2, double tolerance) {
        return std::abs(val1 - val2) < tolerance * std::max(val1, val2);
    }
    
    /**
     * @brief 두 각도가 절대 허용 오차 내에서 같은지 비교한다.
     *
     * @param angle1 첫 번째 각도(degree).
     * @param angle2 두 번째 각도(degree).
     * @param tolerance 절대 허용 오차(degree).
     * @return 두 각도의 차이가 허용 오차보다 작으면 `true`.
     */
    static bool isAngleEqual(double angle1, double angle2, double tolerance) {
        return std::abs(angle1 - angle2) < tolerance;
    }
};

/**
 * @brief BZ path 문자열을 라벨 세그먼트 목록으로 파싱한다.
 *
 * Python 구현의 `parse_path_string()` 역할을 수행한다. 쉼표는 독립 branch를
 * 구분하며, 각 branch 안에서는 대문자로 시작하는 토큰을 하나의 특수점 라벨로
 * 해석한다.
 *
 * @code
 * PathParser::parse("GX");       // [["G", "X"]]
 * PathParser::parse("GXMGRX");   // [["G", "X", "M", "G", "R", "X"]]
 * PathParser::parse("GXMGRX,MR"); // [["G", "X", "M", "G", "R", "X"], ["M", "R"]]
 * @endcode
 */
class PathParser {
public:
    /**
     * @brief path 문자열을 branch별 라벨 배열로 분리한다.
     *
     * @param pathString 입력 path 문자열. 예: `"GXMGRX,MR"`.
     * @return branch별 라벨 목록. 빈 입력은 빈 목록을 반환한다.
     */
    static std::vector<std::vector<std::string>> parse(const std::string& pathString) {
        std::vector<std::vector<std::string>> segments;
        
        if (pathString.empty()) {
            return segments;
        }
        
        // 1. 쉼표로 독립 branch를 분리한다.
        std::vector<std::string> branches = splitByComma(pathString);
        
        // 2. 각 branch를 특수점 라벨 시퀀스로 변환하고 빈 branch는 제외한다.
        for (const auto& branch : branches) {
            std::vector<std::string> labels = parseLabels(branch);
            if (!labels.empty()) {
                segments.push_back(labels);
            }
        }
        
        return segments;
    }
    
private:
    /**
     * @brief 쉼표를 기준으로 비어 있지 않은 branch 문자열을 분리한다.
     *
     * @param str 분리할 path 문자열.
     * @return 쉼표로 분리된 branch 문자열 목록.
     */
    static std::vector<std::string> splitByComma(const std::string& str) {
        std::vector<std::string> result;
        std::string current;
        
        // 연속 쉼표나 선행/후행 쉼표에서 생기는 빈 branch는 버린다.
        for (char c : str) {
            if (c == ',') {
                if (!current.empty()) {
                    result.push_back(current);
                    current.clear();
                }
            } else {
                current += c;
            }
        }
        
        if (!current.empty()) {
            result.push_back(current);
        }
        
        return result;
    }
    
    /**
     * @brief branch 문자열을 대문자로 시작하는 라벨 토큰으로 파싱한다.
     *
     * 숫자와 소문자는 직전 대문자 라벨의 일부로 취급한다.
     *
     * @param str branch 문자열. 예: `"GXMGRX"`, `"M1A"`.
     * @return 파싱된 라벨 목록. 예: `["G", "X", "M"]`, `["M1", "A"]`.
     */
    static std::vector<std::string> parseLabels(const std::string& str) {
        std::vector<std::string> labels;
        std::string current;
        
        // 대문자는 새 라벨의 시작, 숫자/소문자는 현재 라벨의 suffix로 처리한다.
        for (size_t i = 0; i < str.length(); i++) {
            char c = str[i];
            
            if (std::isupper(c)) {
                if (!current.empty()) {
                    labels.push_back(current);
                    current.clear();
                }
                current += c;
            }
            else if (std::isdigit(c) || std::islower(c)) {
                current += c;
            }
        }
        
        if (!current.empty()) {
            labels.push_back(current);
        }
        
        return labels;
    }
};

/**
 * @brief 특수점 path를 따라 Cartesian k-point 배열을 생성한다.
 *
 * Python 구현의 `bandpath()` 일부를 담당한다. 입력 특수점은 이미 Cartesian
 * k-space 좌표로 변환되어 있어야 한다.
 */
class KpointsInterpolator {
public:
    /**
     * @brief 두 k-point 사이를 선형 보간한다.
     *
     * @param start 시작 k-point.
     * @param end 끝 k-point.
     * @param numPoints 생성할 점 개수. 시작점과 끝점을 포함하며 2보다 작으면 2로 보정한다.
     * @return 보간된 Cartesian k-point 목록.
     */
    static std::vector<std::array<double, 3>> interpolate(
        const std::array<double, 3>& start,
        const std::array<double, 3>& end,
        int numPoints)
    {
        std::vector<std::array<double, 3>> points;
        
        // 선형 구간은 최소한 시작점과 끝점이 필요하다.
        if (numPoints < 2) {
            numPoints = 2;
        }
        
        // t = 0..1 범위의 등간격 parameter로 세 좌표 성분을 각각 보간한다.
        for (int i = 0; i < numPoints; i++) {
            double t = static_cast<double>(i) / (numPoints - 1);
            
            std::array<double, 3> point;
            for (int j = 0; j < 3; j++) {
                point[j] = start[j] + t * (end[j] - start[j]);
            }
            
            points.push_back(point);
        }
        
        return points;
    }
    
    /**
     * @brief path 세그먼트를 따라 k-point 배열을 생성한다.
     *
     * 전체 path 길이에 비례해 각 label-to-label 구간의 점 수를 배분한다. 서로
     * 이어지는 구간의 공통 끝점은 한 번만 포함되도록 중복을 제거한다.
     *
     * @param pathSegments @ref PathParser::parse()가 반환한 branch별 라벨 목록.
     * @param specialPoints 특수점 라벨과 Cartesian k-space 좌표의 맵.
     * @param totalPoints 전체 path에 배분할 목표 점 개수.
     * @return 생성된 Cartesian k-point 배열. 유효한 구간이 없으면 빈 배열을 반환한다.
     *
     * @note `specialPoints`에 없는 라벨이 포함된 구간은 건너뛴다.
     */
    static std::vector<std::array<double, 3>> generateKpoints(
        const std::vector<std::vector<std::string>>& pathSegments,
        const std::map<std::string, std::array<double, 3>>& specialPoints,
        int totalPoints)
    {
        std::vector<std::array<double, 3>> allKpoints;
        
        // 1. 유효한 label-to-label 구간의 거리와 전체 path 길이를 계산한다.
        std::vector<double> segmentLengths;
        double totalLength = 0.0;
        
        for (const auto& segment : pathSegments) {
            for (size_t i = 0; i < segment.size() - 1; i++) {
                const std::string& label1 = segment[i];
                const std::string& label2 = segment[i + 1];
                
                auto it1 = specialPoints.find(label1);
                auto it2 = specialPoints.find(label2);
                
                if (it1 != specialPoints.end() && it2 != specialPoints.end()) {
                    double length = distance(it1->second, it2->second);
                    segmentLengths.push_back(length);
                    totalLength += length;
                }
            }
        }
        
        // 유효한 구간이 없으면 보간할 기준 길이가 없으므로 빈 결과를 반환한다.
        if (totalLength < 1e-10) {
            return allKpoints;
        }
        
        // 2. 구간 길이에 비례해 점 수를 배분하고 순서대로 보간한다.
        int remainingPoints = totalPoints;
        size_t segmentIdx = 0;
        
        for (const auto& segment : pathSegments) {
            for (size_t i = 0; i < segment.size() - 1; i++) {
                const std::string& label1 = segment[i];
                const std::string& label2 = segment[i + 1];
                
                auto it1 = specialPoints.find(label1);
                auto it2 = specialPoints.find(label2);
                
                if (it1 == specialPoints.end() || it2 == specialPoints.end()) {
                    continue;
                }
                
                // 현재 구간 길이가 전체 path에서 차지하는 비율로 점 개수를 정한다.
                double ratio = segmentLengths[segmentIdx] / totalLength;
                int numPoints = std::max(2, static_cast<int>(ratio * totalPoints));
                
                // 마지막 유효 구간은 반올림/절삭 오차를 흡수하기 위해 남은 점을 모두 사용한다.
                if (segmentIdx == segmentLengths.size() - 1) {
                    numPoints = remainingPoints;
                }
                
                // 두 특수점 사이를 선형 보간한다.
                auto segmentPoints = interpolate(it1->second, it2->second, numPoints);
                
                // 이전 구간의 끝점과 현재 구간의 시작점이 같으면 현재 시작점을 제거한다.
                if (!allKpoints.empty() && segmentIdx > 0) {
                    segmentPoints.erase(segmentPoints.begin());
                }
                
                allKpoints.insert(allKpoints.end(), segmentPoints.begin(), segmentPoints.end());
                
                remainingPoints -= (numPoints - 1);
                segmentIdx++;
            }
        }
        
        return allKpoints;
    }
    
private:
    /**
     * @brief 두 Cartesian k-point 사이의 유클리드 거리를 계산한다.
     *
     * @param p1 첫 번째 k-point.
     * @param p2 두 번째 k-point.
     * @return 두 점 사이의 거리.
     */
    static double distance(
        const std::array<double, 3>& p1,
        const std::array<double, 3>& p2)
    {
        double dx = p2[0] - p1[0];
        double dy = p2[1] - p1[1];
        double dz = p2[2] - p1[2];
        return std::sqrt(dx*dx + dy*dy + dz*dz);
    }
};

} // namespace domain
} // namespace atoms
