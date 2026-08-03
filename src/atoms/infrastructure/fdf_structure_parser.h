/**
 * @file fdf_structure_parser.h
 * @brief SIESTA FDF 구조 입력을 내부 원자/셀 데이터로 변환하는 파서 선언.
 */
#pragma once

#include <istream>
#include <string>
#include <vector>

namespace atoms {
namespace infrastructure {

/**
 * @brief FDF 구조 입력에서 추출한 셀, 원자 좌표, 경고 정보를 담는 결과 객체.
 *
 * 파싱 실패 시 `success`는 false로 유지되고 `errorMessage`에 실패 원인이 기록된다.
 * 복구 가능한 형식 차이 또는 표시상 대체가 필요한 상황은 `warnings`에 누적된다.
 */
struct FdfStructure {
    /// 파싱 성공 여부.
    bool success = false;

    /// 실패 시 사용자에게 전달할 진단 메시지.
    std::string errorMessage;

    /// 파싱은 성공했지만 사용자에게 알릴 필요가 있는 경고 목록.
    std::vector<std::string> warnings;

    /// 유효한 셀 벡터가 파싱되었는지 여부.
    bool hasCell = false;

    /// Angstrom 단위로 정규화된 3x3 셀 벡터.
    float cellVectors[3][3] = {
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f}
    };

    /**
     * @brief FDF 원자 좌표 한 개를 Angstrom 단위 Cartesian 좌표로 표현한다.
     */
    struct Atom {
        /// 렌더링에 사용할 원소 기호 또는 종 라벨.
        std::string symbol;

        /// Angstrom 단위 Cartesian 좌표.
        float cartesian[3] = {0.0f, 0.0f, 0.0f};
    };

    /// 파싱된 원자 목록.
    std::vector<Atom> atoms;
};

/**
 * @brief SIESTA FDF 구조 입력을 파싱하고 구조 파일 여부를 판별하는 무상태 유틸리티.
 */
class FdfStructureParser {
public:
    /**
     * @brief 스트림에서 FDF 구조 입력을 파싱한다.
     * @param stream 읽을 입력 스트림.
     * @return 파싱 결과와 구조 데이터.
     */
    static FdfStructure parse(std::istream& stream);

    /**
     * @brief 문자열 내용을 FDF 구조 입력으로 파싱한다.
     * @param content 파일 전체 내용 또는 FDF 구조 블럭 문자열.
     * @return 파싱 결과와 구조 데이터.
     */
    static FdfStructure parseFromString(const std::string& content);

    /**
     * @brief 스트림 내용이 FDF 구조 입력으로 보이는지 확인한다.
     * @param stream 검사할 입력 스트림. 가능한 경우 원래 읽기 위치로 복원된다.
     * @return 구조 관련 필수 블럭 또는 Z-matrix 블럭이 있으면 true.
     */
    static bool looksLikeFdfStructure(std::istream& stream);

    /**
     * @brief 파일 경로의 내용이 FDF 구조 입력으로 보이는지 확인한다.
     * @param filePath 검사할 파일 경로.
     * @return 파일을 열고 FDF 구조로 판별되면 true.
     */
    static bool looksLikeFdfStructureFile(const std::string& filePath);
};

} // namespace infrastructure
} // namespace atoms
